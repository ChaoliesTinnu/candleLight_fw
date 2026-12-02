#!/usr/bin/env bash
#
# budgetcan 固件 DFU 烧录工具（STM32G0B1 + gs_usb）
#
# ---- 前提条件 ----
#
# 1) 板上 D+ 的外部 1.5kΩ 上拉电阻必须拆除。
#    若未拆，MCU 任何复位（含冷启动）后主机都看不到 USB 断开，会继续用
#    旧地址与已复位到地址 0 的控制器通信，表现为：
#        dfu-util 读到 name="UNKNOWN" / serial="UNKNOWN"
#        STM32_Programmer_CLI 报 DevID = 0x0000
#        设备从设备管理器里消失
#    这种情况拔插 USB 也救不回来（外部上拉始终有效），必须先拆电阻。
#
# 1b) 已知固件缺陷（尚未修复）：从 ROM DFU leave 回应用后不重新枚举。
#    ROM bootloader 用 NVIC_SystemReset() 跳转，只复位 Cortex 内核，
#    不复位 USB 外设，DPPU（D+ 内部上拉，USB_BCDR bit15）保持置位，
#    主机同样观察不到断开。表现为设备节点变成占位符
#        USB\VID_0000&PID_0002
#    处理：拔掉 USB 等 3~10 秒再插回（只有 POR 会清 DPPU）。
#    注意 HEAD 原版固件同样有此缺陷，不是某次改动引入的。
#
# 2) nBOOT_SEL 为 ST 出厂值 1 时，BOOT0 引脚（PA14）不参与启动决策，
#    上拉无效。因此本脚本依赖固件实现的 DFU_DETACH 软跳转进入 ROM DFU，
#    不依赖 BOOT0。老固件若未实现 DETACH，enter 会失败。
#
# 3) 【重要】DFU 接口（MI_01）必须注册 DeviceInterfaceGUIDs，否则 libusb
#    无法 claim interface 1，enter/flash 都会失败并报：
#        Cannot claim interface 1: LIBUSB_ERROR_NOT_SUPPORTED
#
#    两种会让 MI_01 丢失 GUID 的情形：
#      a) 只装了 libwdi 的通用 WinUSB INF（WinUSB_Generic_Device.inf /
#         oem*.inf 里的 NoDeviceInterfaceGUID 段）—— 该 INF 刻意不加 GUID；
#      b) 板子从没在 Windows 上被单独配置过 MI_01。
#
#    固件端的 WCID 只给 interface 0 提供 GUID（USBD_MS_EXT_PROP_FEATURE_DESC
#    只有 1 个 section，且仅在 wValue==0 时返回），所以 MI_01 必须靠驱动侧
#    的 INF 提供 GUID。
#
#    修复：用 Zadig 单独给 "USB\VID_1D50&PID_606F&MI_01" 安装 WinUSB，
#    它会写入一个 DeviceInterfaceGUIDs。此 INF 按 hardware ID 匹配，
#    装一次即对该型号所有板子生效；MI_00 不受影响（仍走 WCID 自动绑定）。
#
# ---- 用法 ----
#
#   ./flash-dfu.sh status    查看设备当前处于哪种模式
#   ./flash-dfu.sh enter     从应用模式进入 ROM DFU
#   ./flash-dfu.sh flash     烧录 build-g0b1/budgetcan_fw.bin
#   ./flash-dfu.sh leave     从 ROM DFU 退回应用模式（不烧录）
#   ./flash-dfu.sh ob        读取芯片 option bytes
#
# 环境变量（可选覆盖）：
#   FW=/path/to/xxx.bin      指定要烧录的固件
#

set -euo pipefail

cd "$(dirname "$0")"

FW="${FW:-build-g0b1/budgetcan_fw.bin}"

# ---- 工具定位：优先 PATH，其次常见安装位置 ----
find_tool() {
	local name="$1"
	shift
	if command -v "$name" >/dev/null 2>&1; then
		command -v "$name"
		return 0
	fi
	local p
	for p in "$@"; do
		if [ -x "$p" ]; then
			echo "$p"
			return 0
		fi
	done
	return 1
}

DFU_UTIL="$(find_tool dfu-util \
	"D:/softwarei/msys64/clang64/bin/dfu-util.exe" \
	"/d/softwarei/msys64/clang64/bin/dfu-util.exe" \
	"C:/msys64/clang64/bin/dfu-util.exe" \
	"/c/msys64/clang64/bin/dfu-util.exe")" || {
	echo "错误: 找不到 dfu-util，请安装或用 DFU_UTIL=... 指定" >&2
	exit 1
}

PROG_CLI="$(find_tool STM32_Programmer_CLI \
	"C:/ST/STM32CubeCLT_1.22.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI.exe" \
	"/c/ST/STM32CubeCLT_1.22.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI.exe" \
	"/c/Program Files/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_Programmer_CLI.exe")" || true

# dfu-util / Programmer 是原生 Windows 程序，路径要用 Windows 风格
to_win_path() {
	if command -v cygpath >/dev/null 2>&1; then
		cygpath -m "$1"
	else
		echo "$1"
	fi
}

# ---- 设备状态检测 ----
# 输出 rom / app / none
detect_state() {
	local out
	out="$("$DFU_UTIL" -l 2>&1 || true)"
	if echo "$out" | grep -q 'Found DFU:' && echo "$out" | grep -q '0483:df11'; then
		echo rom
	elif echo "$out" | grep -q 'Found Runtime:' && echo "$out" | grep -q '1d50:606f'; then
		echo app
	else
		echo none
	fi
}

state_text() {
	case "$1" in
	rom)  echo "ROM DFU (0483:df11) — 可以烧录" ;;
	app)  echo "应用模式 (1d50:606f) — 需先进入 DFU" ;;
	none) echo "未检测到设备" ;;
	esac
}

# ---- 命令实现 ----
cmd_status() {
	local st
	st="$(detect_state)"
	echo "状态: $(state_text "$st")"
	echo
	echo "--- dfu-util -l ---"
	"$DFU_UTIL" -l 2>&1 | grep -E 'Found|No DFU' || echo "(无输出)"
	if [ "$st" = "app" ]; then
		echo
		echo "提示: 运行 '$0 enter' 进入 ROM DFU，或 '$0 flash' 一步烧录"
	fi
}

cmd_enter() {
	local st
	st="$(detect_state)"
	case "$st" in
	rom)
		echo "设备已在 ROM DFU 模式，无需操作"
		return 0
		;;
	app)
		echo "发送 DFU_DETACH，请求设备跳转 ROM bootloader ..."
		# 末尾的 "error detaching" 是预期行为：设备收到 DETACH 后主动断开，
		# dfu-util 拿不到后续状态。
		"$DFU_UTIL" -d 1d50:606f -e 2>&1 | sed 's/^/  /' || true

		local i
		for i in $(seq 1 30); do
			sleep 0.5
			if [ "$(detect_state)" = "rom" ]; then
				echo "已进入 ROM DFU"
				return 0
			fi
		done
		echo "错误: 等待 ROM DFU 超时。" >&2
		echo "  老固件可能未实现 DFU_DETACH（表现为 DETACH 返回 err=31）。" >&2
		return 1
		;;
	none)
		echo "错误: 未检测到设备。检查 USB 连接 / 外部上拉电阻是否已拆。" >&2
		return 1
		;;
	esac
}

cmd_leave() {
	local st
	st="$(detect_state)"
	if [ "$st" != "rom" ]; then
		echo "设备不在 ROM DFU（当前: $(state_text "$st")），无需 leave"
		return 0
	fi
	echo "请求离开 DFU，跳回应用固件 ..."
	"$DFU_UTIL" -d 0483:df11 -a 0 -s 0x08000000:leave 2>&1 | grep -E 'leav|ERROR|error' || true

	local i
	for i in $(seq 1 30); do
		sleep 0.5
		if [ "$(detect_state)" = "app" ]; then
			echo "已回到应用模式"
			return 0
		fi
	done
	echo "警告: 未见设备重新枚举为 1d50:606f" >&2
	echo "  若固件未烧录或已损坏，装置会停在 ROM DFU；若外部上拉仍在，装置可能消失。" >&2
	return 1
}

cmd_flash() {
	if [ ! -f "$FW" ]; then
		echo "错误: 固件不存在: $FW" >&2
		echo "  先编译: cmake --build build-g0b1 --target budgetcan_fw" >&2
		return 1
	fi

	local fw_win
	fw_win="$(to_win_path "$FW")"
	local size
	size=$(wc -c <"$FW" | tr -d ' ')
	echo "固件: $FW ($size 字节)"

	# 1) 确保处于 ROM DFU
	cmd_enter || return 1

	# 2) 烧录
	echo
	echo "开始烧录 ..."
	local out rc=0
	out="$("$DFU_UTIL" -d 0483:df11 -a 0 -s 0x08000000:leave -D "$fw_win" 2>&1)" || rc=$?

	# 进度条用 \r 刷新，转成换行后只保留关键行
	echo "$out" | tr '\r' '\n' | grep -E \
		'(Erase +done|Download +done|File downloaded|Error|error|Invalid|Warning)' \
		| grep -v 'Invalid DFU suffix' || true

	# 成功判据只看 'File downloaded successfully'，不看退出码。
	# ':leave' 让设备烧完立即断开跳出 DFU，dfu-util 随后查状态必然失败
	# （报 "Error during download get_status"）并返回非零退出码，
	# 这是预期行为，不代表烧录失败。
	if ! echo "$out" | grep -q 'File downloaded successfully'; then
		echo
		echo "错误: 烧录失败 (dfu-util 退出码 $rc)" >&2
		return 1
	fi

	# 3) 等待跳回应用固件
	echo
	echo "等待设备跳回应用固件 ..."
	local i st
	for i in $(seq 1 30); do
		sleep 0.5
		st="$(detect_state)"
		if [ "$st" = "app" ]; then
			echo "烧录成功，设备已在应用模式 (1d50:606f)"
			return 0
		fi
	done

	echo "警告: 烧录报告成功，但设备未重新枚举为 1d50:606f" >&2
	echo "  当前状态: $(state_text "$(detect_state)")" >&2
	echo "  已知固件缺陷: ROM bootloader 用 NVIC_SystemReset() 跳回应用，只复位" >&2
	echo "  内核不复位 USB 外设，DPPU(D+ 内部上拉, USB_BCDR bit15) 保持置位，" >&2
	echo "  主机看不到断开，仍用旧地址寻址，枚举失败（节点显示 VID_0000&PID_0002）。" >&2
	echo "  处理: 拔掉 USB 等 3~10 秒再插回（只有 POR 才会清 DPPU）。" >&2
	return 1
}

cmd_ob() {
	if [ -z "$PROG_CLI" ]; then
		echo "错误: 找不到 STM32_Programmer_CLI" >&2
		return 1
	fi
	if [ "$(detect_state)" != "rom" ]; then
		echo "错误: 读 option bytes 需要设备处于 ROM DFU 模式" >&2
		echo "  当前: $(state_text "$(detect_state)")；先运行 '$0 enter'" >&2
		return 1
	fi
	"$PROG_CLI" -c port=USB1 -ob displ 2>&1 | grep -E \
		'RDP|BOOT|WDG|LOCK|PARITY|RESET|Error|error' || true
}

usage() {
	sed -n '3,30p' "$0" | sed 's/^# \{0,1\}//'
	echo
	echo "可用命令: status | enter | flash | leave | ob"
}

# ---- 入口 ----
if [ $# -lt 1 ]; then
	usage
	exit 1
fi

case "$1" in
status) cmd_status ;;
enter)  cmd_enter ;;
flash)  cmd_flash ;;
leave)  cmd_leave ;;
ob)     cmd_ob ;;
-h|--help|help) usage ;;
*)
	echo "未知命令: $1" >&2
	echo "可用命令: status | enter | flash | leave | ob" >&2
	exit 1
	;;
esac
