# mc02-gimbal — 达妙 MC02 + 3×ZDT X42 三轴云台

用 STM32H723 主控 + 三个闭环步进做一台"指哪停哪"的三轴云台：方位轴 / 俯仰轴 / 横滚轴。

> 不是航拍增稳云台（那种要用无刷 + FOC + IMU），这是**定位型转台**：
> 停得准、停得稳、能读回位置，代价是高速段力矩小、有噪音。

## 当前状态

| 阶段 | 状态 |
|---|---|
| 硬件方案（选型 / 电源 / 接线） | ✅ 已定稿，有机器校验 |
| CAN 总线控制（FDCAN1 + ZDT X42） | ✅ 三轴使能 / 位置模式 / 差动逆解已通（2026-11-24 实测） |
| 视觉接入（MaixCAM Pro，YOLOv8-pose） | ✅ USART1 打通，双轴卡尔曼输出 `ex/ey/vx/vy` |
| 固件控制环（误差 → PID → 角度） | 🟡 方位轴能跟手（滞后明显）；俯仰方向待上机验证 |
| 固件模块化（`comm` / `control` 分层） | ✅ 已完成（2026-12-02），`main` 只剩 8 行主循环 |
| 在线调参 / 阶跃录制 | ⬜ 方案已定，未落地 |
| 整机联调（装配后） | ⬜ 未开始 |

## 硬件

| 部件 | 型号 / 参数 |
|---|---|
| 主控 | 达妙 DM-MC02（STM32H723VGT6，Cortex-M7 550MHz，3× CANFD） |
| 执行器 | 3× ZDT X42S 闭环步进（1.8°，16 细分，3200 脉冲/圈） |
| 电源 | 24V 10A + 自制 24V 分电板（1 入 5 出，主保险 10A） |
| 控制方式 | CAN（FDCAN1，经典帧，扩展 ID，1 Mbps） |
| 视觉 | MaixCAM Pro（SG2002，YOLOv8-pose），USART1 115200 8N1 |

## 引脚速查

| 功能 | 引脚 / 接口 |
|---|---|
| USART1（视觉 / 调试） | `PA9` TX、`PA10` RX，板上 3P 排针（含 GND） |
| FDCAN1（控制三轴） | 板载 CAN1 接口：CAN_H / CAN_L / GND（两端 120Ω） |
| CAN 收发器 5V 使能 | `PC15` 输出高 |
| X42 `COM` / `En` | 扩展口 #8 的 **3.3V**（共阳光耦） |

> 早期方案是 STEP/DIR 脉冲（TIM1/TIM2），已改为 CAN 控制；旧的 STEP/DIR 引脚映射不再使用。
> 完整接线（电源树 / 端子 / 信号 / 自检）见 `docs/hardware/` 和 `docs/交接文档.md`。

## 三条硬约束

1. **X42 的 `COM` 只能接 3.3V**。接 5V/24V 会经光耦把高压灌进 MCU，直接烧板。
2. **`V+`/`Gnd` 禁止杜邦线**。电源走 2P 端子（或 XH2.54 / 焊接），杜邦只走信号。
3. **24V 只在分电板熔断**。主保险 10A，X42 三路各 3A，MC02 1.5A，备用 2A。

## 固件结构

```text
mc02-gimbal/Core/Src/
  main.c       初始化 + 8 行主循环
  comm.c       USART1 收行（只做传输，不懂协议）
  control.c    认 E 帧 → 死区 → PID → 下发角度（含 500ms 断流超时）
  pid.c        通用 PID（纯算法，可脱离硬件单测）
  gimbal.c     角度换算、软限位、差动逆解 pitch/roll
  can_zdt.c    ZDT X42 CAN 驱动（收发队列、Bus Off 恢复、位置应答）
```

## 目录

```text
docs/
  交接文档.md                        项目交接：目标 / 接线 / 协议 / 参数 / 已知问题
  CAN差动调试记录-2026-11-24.md      差动联调全过程（含走过的弯路）
  下一步-mode1绝对位置.md            切绝对位置模式的记录
docs/hardware/
  MC02+3xX42+24V分电板-接线表.md    完整接线表（电源树 / 端子 / 信号 / 自检 / BOM）
  MC02+3xX42+24V分电板-接线图.png   一页速查图
  wiring-mc02-x42.json              机器可校验的引脚注册表
  check_wiring.py                   自检脚本（0 FAIL 才算接线表自洽）
  make_wiring_diagram.py            重新生成速查图
```

## 编译与烧录

```bash
# 编译（Windows 上 cmake / ninja / Programmer 不在 PATH，用 STM32Cube 安装目录里的全路径）
cmake --build build/Debug

# 烧录
STM32_Programmer_CLI -c port=SWD -w build/Debug/mc02-gimbal.elf -v -rst
```

## 怎么用（接线表自检）

在仓库根目录运行：

```bash
# 校验接线表（引脚冲突 / 电源 / 保险丝 / 自检覆盖度）
python -X utf8 docs/hardware/check_wiring.py
# 期望：结果 0 FAIL

# 重新生成接线速查图（需要 Pillow + 微软雅黑）
python -X utf8 docs/hardware/make_wiring_diagram.py
```

## 资料

- 达妙科技《DM-MC-Board02 电机开发板使用说明书 V1.1》2025.07.23
- 张大头《ZDT_X42S 第二代闭环步进电机用户手册 V1.0.5》2026.05.27

## 相关仓库

- `C:\Users\liangshanyou\Documents\stm32f103-diff-car` — 上一代项目，F103 差速小车（航向闭环 + 体感遥控）
- `C:\Users\liangshanyou\Documents\gimbal` — 更早的 ESP32 二轴云台骨架（未写代码）
