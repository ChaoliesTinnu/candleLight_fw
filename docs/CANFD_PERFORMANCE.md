# budgetcan 传输性能分析与压测记录

本文记录 STM32G0B1 budgetcan 板卡（gs_usb 固件）在 CAN FD 下的传输能力上限、
瓶颈定位和压力测试方法，供后续选型与优化参考。

适用范围：`BOARD_budgetcan`（FDCAN1/FDCAN2、CA-IS2062A 隔离收发器、
`CAN_CLOCK_SPEED = 40000000`、USB 2.0 Full Speed 12 Mbps）。

测试对端：RK3572-Tronlong（`rk3572_canfd`，CAN 时钟 297 MHz）。

---

## 一、结论速览

| 项目 | 结论 |
|---|---|
| USB 速率等级 | Full Speed 12 Mbps，理论 19 个 64 B 包/ms |
| 单通道实测上限（8 B FD） | 约 **8000 帧/s** @ 1M/2M |
| 实际瓶颈 | 250k/1M 时受 **CAN 总线**限制；1M/2M 小帧时接近 **USB 包**上限 |
| 数据段位速率上限 | **2 Mbps**（受 40 MHz 时钟与对端时钟整除关系共同约束） |
| 双通道并发 | 共享同一对 USB 端点与同一上行队列，总带宽不叠加 |

---

## 二、USB 侧的带宽模型

设备实际枚举为 **USB 2.0 Full Speed（12 Mbps）**：

```
信令速率        12 Mbps = 1.5 MB/s
USB 帧周期      1 ms/frame
每帧 Bulk 上限   19 个 64 字节包 = 1216 字节/ms ≈ 1.19 MB/s
扣除协议开销     实测有效约 1.0 MB/s
```

### 关键问题：FD 帧长度固定

固件上行发送的 FD 帧始终使用固定布局，长度为结构体全尺寸：

```c
/* src/usbd_gs_can.c */
if (channel->feature & GS_CAN_FEATURE_HW_TIMESTAMP)
    len = struct_size(frame, canfd_ts, 1);
else
    len = struct_size(frame, canfd, 1);
```

`struct gs_host_frame` 的 FD 变体为 **12 字节头 + 64 字节数据区 = 76 字节**，
与实际数据长度无关。由此产生两个后果：

1. **76 字节跨两个 USB 包**（64 + 12），第二个包有 52 字节是纯填充。
2. 每帧固定占用 2 个包，即 **上限 ≈ 19 / 2 = 9.5 帧/ms ≈ 9500 帧/s**，
   与数据长度无关。

这意味着小帧时 USB 字节利用率不足一半：

| 实际数据 | USB 占用 | 字节利用率 |
|---|---|---|
| 8 B | 76 B | 11% |
| 24 B | 76 B | 32% |
| 64 B | 76 B | 84% |

若改成变长布局（只传实际字节），8 B 帧仅需 20 字节，一包可容纳 3 帧，
理论上限可提升到 5 万帧/s 以上，远超 CAN 总线能力。

---

## 三、CAN 侧的帧时间模型

CAN FD 标准帧（11 位 ID、BRS 开启）的位数构成：

```
名义段（按仲裁位速率）：
  SOF 1 + ID 11 + RTR 1 + IDE 1 + FDF 1 + res 1 + BRS 1
  + CRCdel 1 + ACK 1 + ACKdel 1 + EOF 7 + IFS 3        = 30 bit

数据段（按数据位速率）：
  ESI 1 + DLC 4 + Data(8N) + CRC(17 若 N<=16，否则 21)
```

帧率上限：

```
fps = 1 / (30 / 仲裁速率 + 数据段位数 / 数据速率)
```

---

## 四、实测结果

### 4.1 单向接收上限（can2 → can5）

| 配置 | 长度 | CAN 理论 | 实测 | 实测/理论 | USB 包占用 |
|---|---|---|---|---|---|
| 250k / 1M | 8 B | 4854 | 4456 | 92% | 47% |
| 250k / 1M | 24 B | 2959 | 2614 | 88% | 28% |
| 250k / 1M | 64 B | 1520 | 1307 | 86% | 14% |
| 1M / 2M | 8 B | 13699 | 7986 | 58% | **84%** |
| 1M / 2M | 24 B | 7194 | 5965 | 83% | 63% |
| 1M / 2M | 64 B | 3344 | 2770 | 83% | 29% |

（USB 包占用 = 实测帧率 × 2 包/帧 ÷ 19 包/ms）

**判读：**

- **250k/1M 三档全部是 CAN 总线瓶颈**——实测达到 CAN 理论的 86~92%，
  USB 仅用掉 14~47%。此时提高 USB 性能不会有任何收益。
- **1M/2M 的 8 B 档最接近 USB 上限**（84%），但 CAN 侧仍有 42% 余量，
  说明该数字来自固件流水线延迟，并非任一侧撞墙的硬限。

### 4.2 双向并发

`can2` 与 `can5` 同时各发 5000 帧（`-g 1`，8 B FD）：

```
can2: tx=5000  rx=5000
can5: tx=5000  rx=5000
零丢弃、零错误，两端保持 ERROR-ACTIVE
```

### 4.3 压力测试汇总

| Level | 内容 | 结果 |
|---|---|---|
| 1 | 8 B × 10000 帧，双向 | PASS（零丢失） |
| 2 | 8/12/16/20/24/32/48/64 B × 1000 帧，双向共 16 项 | PASS |
| 3 | 标准帧 ID 0x000–0x7FF 递增，双向 | PASS |
| 4 | 双向并发各 5000 帧 | PASS |
| 5 | 0 B / 64 B 边界、经典 CAN 回归、持续负载 | PASS（错误增量 = 0） |

全程两端 `berr-counter` 恒为 `tx 0 rx 0`。

---

## 五、数据段位速率为什么止步 2 Mbps

不是"时钟无法适应 CAN FD"，而是三重约束叠加。

### 约束 1：budgetcan 的 40 MHz CAN 时钟

```
数据速率 = 40 MHz / (dbrp × tq)
```

| 数据速率 | tq/bit | 评价 |
|---|---|---|
| 1 Mbps | 40 | 舒适 |
| 2 Mbps | 20 | 舒适 |
| 4 Mbps | 10 | 可用 |
| **5 Mbps** | **8** | **规范下限，SJW 容错趋近于零** |
| 8 Mbps | 5 | 不可用 |

CAN FD 数据段通常要求 tq ≥ 8（部分实现建议 ≥ 10）。5 Mbps 时同步跳转宽度
只能取 1，对晶振偏差与总线传播延迟几乎无容错能力。

### 约束 2：对端 297 MHz 时钟除不尽 5 Mbps

```
297 / 5 = 59.4   ← 非整数，dbrp × tq 必须为整数
```

最接近的可达值为 `297 / 60 = 4.95 Mbps`（dbrp=6, tq=10）。

### 约束 3：两端在 5 Mbps 附近没有公共精确速率

```
40 MHz : 40 / 4.95 = 8.081   ← 非整数，无法产生
297 MHz: 297 / 5.00 = 59.4   ← 非整数，无法产生
```

一端只能给 5.000 Mbps，另一端只能给 4.950 Mbps，两者相差 1%，且各自都无法
精确匹配对方。实测把数据段配到 5 Mbps 时对端收不到任何帧（0 帧），
根因即在此，而非配置错误。

### 其他待确认项

板载 CA-IS2062A 隔离收发器的数据段速率上限需查器件手册，本文未做结论。
提高数据段位速率还需同时评估物理层 SI 表现。

---

## 六、双通道并发的共享资源

**注意：当前硬件上 FDCAN1 的 PCB 走线有误，只能使用 FDCAN2。**
以下为软件层面的分析，供 FDCAN1 修复后参考。

| 资源 | 代码位置 | 性质 |
|---|---|---|
| USB 端点 | `EP 0x02 OUT` / `EP 0x81 IN` | 两个通道共用一对端点 |
| 上行队列 | `hcan->list_to_host` | 全局单一链表，不按通道分离 |
| 帧缓冲池 | `msgbuf[64 × NUM_CAN_CHANNEL]` = 128 个 | 两通道共抢 |
| 下行缓冲 | `from_host_buf[2]` | 仅 2 个，极浅 |
| 主循环 | `src/main.c` `while(1)` | 轮询，每轮每通道各处理 1 帧 |

### 风险点

**1. 带宽共享而非叠加**

```
总上限 ≈ 8000 帧/s（8 B FD）
├─ 单通道    → 8000 帧/s
└─ 双通道并发 → 各约 4000 帧/s，而非各 8000
```

**2. echo 帧使上行流量翻倍**

固件每发一帧都会回送 echo 帧（`echo_id != 0xFFFFFFFF`）。双通道双向并发时，
USB 上行需同时承载：通道 0 echo + 通道 1 echo + 通道 0 rx + 通道 1 rx，
合计为单通道单向的 4 倍流量。

**3. 缓冲池耗尽时静默丢帧**

```c
/* src/can_common.c */
frame_object = gs_host_frame_object_get_locked(hcan);
if (!frame_object) {
    return;   /* 不计数、不报错 */
}
```

此时 `rx_dropped`、`rx_errors` 均不增长，主机侧统计看起来完全正常。
128 个缓冲对象按 8000 帧/s 计算仅能缓冲约 16 ms。

**4. FDCAN 硬件 RX FIFO 深度未配置**

`src/can/m_can.c`、`src/device/device_g0.c` 以及 HAL 的
`stm32g0xx_hal_fdcan.c` 中均**未出现** `RxFifo0ElmtsNbr` / `RxFifo0ElmtSize`
等字段的赋值，全部沿用结构体默认值 0。HAL 对 0 的解释行为尚未实测确认，
若等价于深度 1，则主循环两轮之间硬件只能缓存 1 帧，双通道同时来帧时必然溢出。

### 优化优先级

1. 核实并显式配置 FDCAN RX FIFO 深度
2. 上行队列按通道分离或加权，避免通道间饿死
3. 评估 echo 帧能否按需关闭（可直接省掉一半上行带宽）
4. 改变长帧布局，把 USB 字节利用率从 50% 提高到 90% 以上
5. 缓冲池耗尽时增加丢弃计数，使问题可见

---

## 七、压测工具

脚本位于 `tools/can_stress.py`，在目标 Linux 板上运行：

```bash
# 两端配置（示例：250k 仲裁 / 1M 数据）
ip link set can2 type can bitrate 250000 dbitrate 1000000 fd on
ip link set can5 type can bitrate 250000 dbitrate 1000000 fd on
ip link set can2 up
ip link set can5 up

# 跑全部 Level
python3 tools/can_stress.py

# 只跑 Level 2
python3 tools/can_stress.py 2

# 自定义接口名
CAN_A=can0 CAN_B=can4 python3 tools/can_stress.py
```

### cangen 的两个陷阱（脚本已规避）

**1. 不加 `-p` 会因 ENOBUFS 提前退出**

```
$ cangen can2 -n 100 -g 0 -I i -L 8 -D i -x -f -b
write: No buffer space available
```

只发出十余帧就结束。加 `-p 100`（轮询重试）可解决。

**2. `-g 0` 会让并发测试产生假失败**

实测对比（双向并发各 5000 帧）：

```
-g 0 : can2 耗时   49 ms → tx=+31    （cangen 提前放弃，退出码仍为 0）
-g 1 : can2 耗时 5331 ms → tx=+5000  （正常）
```

`socket` 缓冲区满时 `cangen` 会静默丢弃剩余帧，**且退出码仍为 0**，
因此判据不能只看返回值。脚本中并发场景统一使用 `-g 1`。

---

## 八、复现环境

| 项目 | 值 |
|---|---|
| 板卡固件 | budgetcan，`CAN_CLOCK_SPEED = 40000000`，`CONFIG_CANFD = 1` |
| USB | Full Speed，12 Mbps，端点 Bulk 64 B（`0x02` OUT / `0x81` IN） |
| 对端 | RK3572-Tronlong，`rk3572_canfd`，CAN 时钟 297 MHz |
| 内核 | 6.12.69（gs_usb 驱动内建于内核） |
| 工具 | iproute2（`candump` / `cangen`），`ip link` |

### 已知平台限制

- `ip link set ... restart-ms` 对 gs_usb 返回 `EOPNOTSUPP`：内核 gs_usb 驱动
  未实现 `do_set_mode`，非固件问题。
- `<FD>` 设备必须同时提供 `dbitrate`，否则 `ip link set ... up` 报
  `Invalid argument`。
