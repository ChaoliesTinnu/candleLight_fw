#!/usr/bin/env python3
"""CAN FD 压力测试：gs_usb(CANable/budgetcan) <-> 原生 CAN 控制器。

在 **目标 Linux 板** 上运行，不是在固件构建机上运行。依赖 iproute2 的
candump/cangen 以及 sysfs 统计计数。

用法:
    can_stress.py            # 依次跑 Level 1~5
    can_stress.py 1          # 只跑 Level 1

接口名可用环境变量覆盖（默认对应 RK3572 + budgetcan 的实测环境）:
    CAN_A=can2 CAN_B=can5 can_stress.py

两个接口必须在物理上互联，且已按同一组位定时配置好，例如:

    ip link set can2 type can bitrate 250000 dbitrate 1000000 fd on
    ip link set can5 type can bitrate 250000 dbitrate 1000000 fd on
    ip link set can2 up
    ip link set can5 up

注意 cangen 的两个坑（已在本脚本内规避，改动时勿退回）:
  * 不加 -p 时高速发送会报 "No buffer space available"，只发十几帧就退出。
  * -g 0 在 socket 缓冲满时静默丢弃剩余帧且退出码仍为 0，并发测速会
    得出假失败；因此并发场景用 -g 1。
"""
import os
import subprocess
import sys
import time

CAN_A = os.environ.get("CAN_A", "can2")
CAN_B = os.environ.get("CAN_B", "can5")

STATS = ("rx_packets", "tx_packets", "rx_errors", "tx_errors",
         "rx_dropped", "tx_dropped", "rx_over_errors", "rx_fifo_errors")


def stat(iface, name):
    try:
        with open("/sys/class/net/%s/statistics/%s" % (iface, name)) as f:
            return int(f.read().strip())
    except OSError:
        return 0


def snap(iface):
    return {n: stat(iface, n) for n in STATS}


def berr(iface):
    out = subprocess.run(["ip", "-details", "link", "show", iface],
                         capture_output=True, text=True).stdout
    for line in out.splitlines():
        if "berr-counter" in line:
            return line.strip()
    return "?"


def gen(iface, count, dlc, fd=True, brs=True, idmode="i", data="i", gap=0):
    """用 cangen 发送 count 帧，-x 禁止本地回环，-p 避免 ENOBUFS 截断。"""
    cmd = ["cangen", iface, "-n", str(count), "-g", str(gap),
           "-I", idmode, "-L", str(dlc), "-D", data, "-x", "-p", "100"]
    if fd:
        cmd.append("-f")
    if brs:
        cmd.append("-b")
    r = subprocess.run(cmd, capture_output=True, text=True)
    return r.returncode


def run_case(title, sender, receiver, count, dlc, fd=True, brs=True,
             settle=0.8, check_berr=True):
    """单向发 count 帧，对比 receiver 的 rx_packets 增量。"""
    b0_s, b0_r = snap(sender), snap(receiver)
    e0_s, e0_r = berr(sender), berr(receiver)

    rc = gen(sender, count, dlc, fd, brs)
    time.sleep(settle)

    b1_s, b1_r = snap(sender), snap(receiver)
    e1_s, e1_r = berr(sender), berr(receiver)

    tx = b1_s["tx_packets"] - b0_s["tx_packets"]
    rx = b1_r["rx_packets"] - b0_r["rx_packets"]
    tx_drop = b1_s["tx_dropped"] - b0_s["tx_dropped"]
    rx_drop = b1_r["rx_dropped"] - b0_r["rx_dropped"]
    rx_err = b1_r["rx_errors"] - b0_r["rx_errors"]
    tx_err = b1_s["tx_errors"] - b0_s["tx_errors"]

    lost = tx - rx
    ok = (rc == 0 and tx >= count and rx >= count and
          rx_drop == 0 and rx_err == 0 and tx_err == 0)

    print("  %-38s" % title)
    print("    cangen rc=%d  tx=%-6d rx=%-6d lost=%-4d" %
          (rc, tx, rx, lost))
    print("    drop(tx/rx)=%d/%d  err(tx/rx)=%d/%d  %s" %
          (tx_drop, rx_drop, tx_err, rx_err,
           "PASS" if ok else "**FAIL**"))
    if check_berr and e0_s != e1_s:
        print("    [warn] sender berr 变化: %s -> %s" % (e0_s, e1_s))
    if check_berr and e0_r != e1_r:
        print("    [warn] receiver berr 变化: %s -> %s" % (e0_r, e1_r))
    return ok


def level1():
    print("\n########## Level 1: 吞吐与丢帧 (8B, 10000 帧) ##########")
    a = run_case("%s -> %s  8B x10000" % (CAN_A, CAN_B), CAN_A, CAN_B, 10000, 8)
    b = run_case("%s -> %s  8B x10000" % (CAN_B, CAN_A), CAN_B, CAN_A, 10000, 8)
    return a and b


def level2():
    print("\n########## Level 2: 全长度档 (每档 1000 帧, 双向) ##########")
    lens = [8, 12, 16, 20, 24, 32, 48, 64]
    allok = True
    for L in lens:
        allok &= run_case("%s -> %s  %2dB x1000" % (CAN_A, CAN_B, L),
                          CAN_A, CAN_B, 1000, L)
    for L in lens:
        allok &= run_case("%s -> %s  %2dB x1000" % (CAN_B, CAN_A, L),
                          CAN_B, CAN_A, 1000, L)
    return allok


def level3():
    print("\n########## Level 3: ID 压力 (标准帧 ID 递增) ##########")
    a = run_case("%s -> %s  0x000-0x7FF x1000" % (CAN_A, CAN_B),
                 CAN_A, CAN_B, 1000, 8)
    b = run_case("%s -> %s  0x000-0x7FF x1000" % (CAN_B, CAN_A),
                 CAN_B, CAN_A, 1000, 8)
    return a and b


def level4():
    print("\n########## Level 4: 双向并发 (同时各发 5000 帧) ##########")
    sA0, sB0 = snap(CAN_A), snap(CAN_B)

    # 用 -g 1 而非 -g 0：后者在缓冲满时会静默丢帧，导致假失败。
    pa = subprocess.Popen(
        ["cangen", CAN_A, "-n", "5000", "-g", "1", "-I", "i", "-L", "8",
         "-D", "i", "-x", "-p", "100", "-f", "-b"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    pb = subprocess.Popen(
        ["cangen", CAN_B, "-n", "5000", "-g", "1", "-I", "i", "-L", "8",
         "-D", "i", "-x", "-p", "100", "-f", "-b"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    pa.wait()
    pb.wait()
    time.sleep(1.0)

    sA1, sB1 = snap(CAN_A), snap(CAN_B)
    a_tx = sA1["tx_packets"] - sA0["tx_packets"]
    a_rx = sA1["rx_packets"] - sA0["rx_packets"]
    b_tx = sB1["tx_packets"] - sB0["tx_packets"]
    b_rx = sB1["rx_packets"] - sB0["rx_packets"]

    print("    %s: tx=%-6d rx=%-6d" % (CAN_A, a_tx, a_rx))
    print("    %s: tx=%-6d rx=%-6d" % (CAN_B, b_tx, b_rx))
    ok = (a_rx >= 5000 and b_rx >= 5000 and
          sA1["rx_dropped"] == sA0["rx_dropped"] and
          sB1["rx_dropped"] == sB0["rx_dropped"] and
          sA1["rx_errors"] == sA0["rx_errors"] and
          sB1["rx_errors"] == sB0["rx_errors"])
    print("    %s" % ("PASS" if ok else "**FAIL**"))
    return ok


def level5():
    print("\n########## Level 5: 边界与鲁棒性 ##########")
    allok = True

    allok &= run_case("%s -> %s  0B x1000" % (CAN_A, CAN_B), CAN_A, CAN_B, 1000, 0)
    allok &= run_case("%s -> %s  64B x1000" % (CAN_A, CAN_B), CAN_A, CAN_B, 1000, 64)

    print("  --- 经典 CAN 回归 ---")
    a = run_case("%s -> %s  classic 8B x1000" % (CAN_A, CAN_B),
                 CAN_A, CAN_B, 1000, 8, fd=False, brs=False)
    b = run_case("%s -> %s  classic 8B x1000" % (CAN_B, CAN_A),
                 CAN_B, CAN_A, 1000, 8, fd=False, brs=False)
    allok &= a and b

    print("  --- 持续负载 (gap=10ms) ---")
    b0_a, b0_b = snap(CAN_A), snap(CAN_B)
    p = subprocess.Popen(
        ["cangen", CAN_A, "-n", "1000", "-g", "10", "-I", "i", "-L", "8",
         "-D", "i", "-x", "-p", "100", "-f", "-b"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    p.wait()
    time.sleep(1.0)
    b1_a, b1_b = snap(CAN_A), snap(CAN_B)
    errs = (b1_a["rx_errors"] - b0_a["rx_errors"] +
            b1_b["rx_errors"] - b0_b["rx_errors"] +
            b1_a["tx_errors"] - b0_a["tx_errors"] +
            b1_b["tx_errors"] - b0_b["tx_errors"])
    print("    错误增量合计 = %d  %s" % (errs, "PASS" if errs == 0 else "**FAIL**"))
    allok &= (errs == 0)

    return allok


def main():
    which = sys.argv[1] if len(sys.argv) > 1 else "all"
    levels = {"1": level1, "2": level2, "3": level3, "4": level4, "5": level5}
    results = {}
    todo = ["1", "2", "3", "4", "5"] if which == "all" else [which]

    for k in todo:
        print("\n" + "=" * 60)
        print("测试前状态: %s=%s | %s=%s" %
              (CAN_A, berr(CAN_A), CAN_B, berr(CAN_B)))
        results[k] = levels[k]()
        print("Level %s 结果: %s" % (k, "PASS" if results[k] else "FAIL"))
        print("测试后状态: %s=%s | %s=%s" %
              (CAN_A, berr(CAN_A), CAN_B, berr(CAN_B)))

    print("\n" + "=" * 60)
    print("汇总:")
    for k in todo:
        print("  Level %s : %s" % (k, "PASS" if results[k] else "FAIL"))
    return 0 if all(results.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
