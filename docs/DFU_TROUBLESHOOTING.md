# budgetcan DFU 升级排查记录

本文记录 STM32G0B1 budgetcan 板卡在 Windows 上做 DFU 升级时遇到的各类问题、
根因与解决方法，避免重复踩坑。

适用范围：`BOARD_budgetcan`（FDCAN1/FDCAN2、CA-IS2062A 隔离收发器、12 MHz 有源晶振、
D+ 外部 1.5 kΩ 上拉已拆除）。

---

## 一、当前 DFU 链路状态

DFU 升级分四步，目前卡在最后一步：

| 步骤 | 动作 | 状态 |
|---|---|---|
| 1 | 应用 → 进入 ROM DFU（`dfu-util -e`，DFU_DETACH） | ✅ 可用 |
| 2 | ROM DFU → 烧录固件（`dfu-util -D`） | ✅ 可用 |
| 3 | ROM DFU → 跳回应用（`:leave`） | ✅ 跳转发生 |
| 4 | 跳回后应用正常枚举 | ❌ **失败，需断电** |

**第 4 步的缺陷是 candleLight_fw 固有的**，用 git HEAD 原版固件（`5b88eb7`）
做基准测试，现象完全一致，不是某次改动引入的。

结论：**ST-Link 烧录完全可靠；DFU 目前只能用于"进入 DFU 并烧录"，
烧完仍需断电重启**。详见第四节。

---

## 二、MI_01 被误绑到 libusb-win32（已解决）

### 现象

设备管理器里 `budgetcan firmware upgrade interface (Interface 1)` 显示正常，
但 `dfu-util` 打不开：

```
Cannot open DFU device 1d50:606f found on devnum 5 (LIBUSB_ERROR_ACCESS)
```

### 根因

`libusb0.sys` 是 **libusb-win32**（老 libusb-0.1 API），而 `dfu-util` 链接的是
**libusb-1.0**。libusb-1.0 的 Windows 后端只支持 `WinUSB` 和 `libusbK`，
**不支持 libusb0**，所以设备能被枚举到但打不开。

### 为什么每块新板子都被"污染"

不是设备注册表残留，而是**系统级 INF 驱动包**在起作用。检查系统里所有
匹配 `VID_1D50&PID_606F&MI_01` 的 INF：

```
oem74.inf   libusb-win32   DriverVer = 02/22/2024, 1.4.0.0        ← 最新
oem104.inf  libwdi/WinUSB  DriverVer = 06/02/2012, 6.1.7600.16385
oem114.inf  libwdi/WinUSB  DriverVer = 06/02/2012, 6.1.7600.16385
```

三个 INF 的硬件 ID 匹配完全相同（`DeviceID = "VID_1D50&PID_606F&MI_01"`）。

**Windows 驱动选择规则：DriverVer 日期越新越优先。** oem74 是 2024 年，
另两个是 2012 年，所以任何硬件 ID 为 `VID_1D50&PID_606F&MI_01` 的设备插进来，
Windows 都会自动选 oem74 → `libusb0`。这就是"每块新板子都中招"的原因。

### 解决方法

管理员权限执行：

```cmd
pnputil /delete-driver oem74.inf /uninstall /force
pnputil /scan-devices
```

删除后 MI_01 自动绑定到 `oem114.inf`（WinUSB），`dfu-util -l` 恢复正常：

```
Found Runtime: [1d50:606f] ... name="budgetcan firmware upgrade interface"
```

验证方法：

```powershell
# 查 MI_01 当前驱动
$id = 'USB\VID_1D50&PID_606F&MI_01\8&3AB4E65C&0&0001'
(Get-PnpDeviceProperty -InstanceId $id -KeyName 'DEVPKEY_Device_Service').Data
# 期望: WinUSB    （不能是 libusb0）
```

### 教训

**不要用 Zadig 给 MI_01 装 libusb-win32。** Zadig 的驱动下拉里
`libusb-win32` 排得靠前，很容易误选。正确选择：

| 接口 | 正确驱动 | 用途 |
|---|---|---|
| MI_00（CAN） | WinUSB | cangaroo / gs_usb |
| MI_01（DFU） | **WinUSB** | dfu-util |

两者都必须带 `DeviceInterfaceGUIDs`，否则 libusb 无法 claim 接口。
固件端的 WCID 只给 interface 0 提供 GUID
（`USBD_MS_EXT_PROP_FEATURE_DESC` 只有 1 个 section，且仅在 `wValue == 0` 时返回），
所以 MI_01 的 GUID 必须靠驱动侧 INF 提供。

---

## 三、D+ 外部上拉电阻（已拆除，不要恢复）

### 两个不同层面的问题

| 问题 | 机制 | 拆电阻是否有用 |
|---|---|---|
| **外部上拉残留** | 板上 1.5 kΩ 让 D+ 持续拉高，**连冷启动（POR）都无法让主机看到断开** | ✅ 必须拆 |
| **DPPU 残留** | `NVIC_SystemReset()` 不复位 USB 外设，DPPU 保持置位 | ❌ 无关 |

未拆电阻时情况更糟：连正常上电都无法枚举。**拆电阻是 DFU 可用的前提，不要恢复。**

---

## 四、已知固件缺陷：DFU leave 后不重新枚举

### 现象

```
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D xxx.bin
  → File downloaded successfully
  → 设备从系统中消失
  → 设备管理器出现占位节点 USB\VID_0000&PID_0002  [Error]
  → 必须物理拔插 USB 才能恢复
```

### 根因分析

1. ROM bootloader 用 `NVIC_SystemReset()` 跳回应用
2. `NVIC_SystemReset()` **只复位 Cortex 内核，不复位 USB 外设寄存器**
3. `DPPU`（D+ 内部上拉，`USB_BCDR` bit 15）仍被 ROM bootloader 置位
4. 主机因此**从未观察到断开**，继续用旧地址寻址
5. 应用固件的控制器从地址 0 重新开始，两边地址不一致
6. 所有控制传输失败 → `ERROR_GEN_FAILURE` → 占位节点 `VID_0000&PID_0002`

只有 POR（断电重启）才会清 DPPU，这就是"必须断电"的原因。

### 代码中的错误假设

`src/gpio.c` 的 `gpio_usb_disconnect_pulse()` 原注释写着：

> Without the external resistor the MCU's own D+ pull-up (DPPU) is dropped by
> the reset, the host already sees a disconnect, and this pulse is pointless

**"DPPU 会随复位掉电"这个假设是错的** —— 软复位不掉，只有 POR 才掉。

### 未解决的修复尝试（全部失败，勿重复）

| # | 改动位置 | 思路 | 结果 |
|---|---|---|---|
| 1 | `usbd_conf.c` `HAL_PCD_MspInit` | 加 `USB_FORCE_RESET/RELEASE_RESET` | ❌ 无效 |
| 2 | `device_g0.c` | 改 `RCC_HSE_BYPASS`（有源晶振） | ⚠️ 撤回，与"之前能用"矛盾 |
| 3 | `device_g0.c` | 加 `HAL_RCC_DeInit()` | ❌ 无效 |
| 4 | `gpio.c` `gpio_usb_disconnect_pulse` | 清 DPPU | ❌ **导致设备完全无响应** |
| 5 | `usbd_conf.c` `USBD_LL_Start` | 清 DPPU + `HAL_Delay(100)` | ❌ **导致设备完全无响应** |

**第 4 次失败原因**：`gpio_usb_disconnect_pulse()` 在 `main.c` 第 87 行调用，
早于 `USBD_Init()`（第 89 行）。而 `VDDUSB` 是在 `USBD_Init()` →
`HAL_PCD_Init()` → `HAL_PCD_MspInit()` 里才使能的。**VDDUSB 未上电时访问
USB 寄存器会 HardFault。**

**第 5 次失败原因**：`USBD_LL_Start()` 里插 `HAL_Delay(100)`。此时
`HAL_PCD_MspInit()` 已执行 `HAL_NVIC_EnableIRQ(USB_INTERRUPT)`，但
`HAL_PCD_Start()` 里的 `__HAL_PCD_ENABLE()` 还没执行，状态不一致。
100 ms 窗口足够让残留挂起中断进来，在未就绪的 USB 栈上跑回调 → HardFault。

### 后续如果要继续修

正确的切入点应该是**在 VDDUSB 使能之后、`HAL_PCD_Start()` 之前，
且不插入任何阻塞延时**。建议先做隔离实验：

1. 烧一个只点灯的极简固件（不初始化 USB/CAN）
2. `dfu-util -e` 进 DFU，烧回极简固件，观察 leave 后 LED 是否亮
   - LED 亮 → 跳转正常，问题在 USB/CAN 初始化
   - LED 不亮 → 跳转本身失败（时钟/启动路径）
3. 确认后再针对性修改，避免在完整固件上反复试探

### 恢复方法

设备无响应时（USB 消失 + ST-Link 报 `Unable to get core ID`）：

**完全断电**（拔 USB 和 ST-Link 供电），等 10~30 秒再上电。
电容放电需要时间，3 秒可能不够。

---

## 五、手动命令速查

```powershell
$DFU = "D:\softwarei\msys64\clang64\bin\dfu-util.exe"
$FW  = "E:\DayTech\SgChip\st\canable\clmain\candleLight_fw\build-g0b1\budgetcan_fw.bin"
```

```powershell
# 1. 查看当前状态（应用模式应显示 Found Runtime: [1d50:606f]）
& $DFU -l

# 2. 进入 ROM DFU（末尾 "error detaching" 是正常的，设备主动断开）
& $DFU -d 1d50:606f -e

# 3. 确认已进入 ROM DFU（应显示 Found DFU: [0483:df11]，alt=0/1/2 三条）
& $DFU -l

# 4. 烧录（"Error during download get_status" 是正常的，:leave 已让设备断开）
& $DFU -d 0483:df11 -a 0 -s 0x08000000:leave -D $FW

# 5. 观察是否重新枚举
& $DFU -l
#    Found Runtime: [1d50:606f]  → 成功
#    无输出                       → 失败（已知缺陷），断电重启
#    Cannot open ... ACCESS       → MI_01 驱动不对，见第二节
```

**隔离实验**（只跳转不烧录，用于区分是烧录还是跳转的问题）：

```powershell
& $DFU -d 1d50:606f -e
& $DFU -l
& $DFU -d 0483:df11 -a 0 -s 0x08000000:leave    # 不带 -D，不写 Flash
& $DFU -l
```

### 使用封装脚本

```bash
cd E:/DayTech/SgChip/st/canable/clmain/candleLight_fw

./flash-dfu.sh status    # 查看状态
./flash-dfu.sh enter     # 进 ROM DFU
./flash-dfu.sh flash     # 烧录（含 enter）
./flash-dfu.sh leave     # 只跳回应用
./flash-dfu.sh ob        # 读 option bytes
```

环境变量覆盖：`FW=/path/to/xxx.bin ./flash-dfu.sh flash`

---

## 六、其他坑

### ST-Link 读寄存器会 halt CPU

`STM32_Programmer_CLI -r32` / `-coreReg` 会**停机**，读到的值不代表运行状态。
排查时曾把停机假象（`PC=0xFFFFFFFE`、`APBENR1=0`、USB 寄存器全 0）
误判为真故障，浪费了大量时间。

**判断设备是否在正常运行，只看 USB 是否枚举**，不要靠读寄存器。

### ST-Link 连不上内核时

`Unable to get core ID` / `No STM32 target found` 但 `Voltage` 正常，
通常是 MCU 停在无时钟状态或 HardFault。断电重启即可恢复。

如果 `UR`（connect under reset）模式也连不上，检查 ST-Link 的 NRST 是否接到板上。

### nBOOT_SEL 出厂值让 BOOT0 失效

STM32G0B1 出厂 `nBOOT_SEL = 1`，此时 BOOT0 引脚（PA14）**不参与启动决策**，
上拉无效。所以进入 ROM DFU 只能靠固件实现的 DFU_DETACH 软跳转，无法硬件兜底。

老固件若未实现 `DFU_DETACH`，`enter` 会失败并返回 `err=31`。
（上游 `3f06d8b USB DFU run-time support` 才加入该功能。）

### 脚本编码

`flash-dfu.sh` 曾用 GBK 编码保存，在 UTF-8 终端下中文全部乱码。
已转为 UTF-8。**新增含中文的脚本/文档请统一用 UTF-8（无 BOM）。**
