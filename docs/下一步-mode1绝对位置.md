# 下一步：切换到绝对位置模式（mode 1）

> 记录时间：2026-11-24
> 当前状态：mode 2（相对当前位置）已跑通，角度回读已验证（90° 命令 → 91° 实测）

## 为什么切

视觉跟踪需要快。mode 2 每次都要读当前位置（+10ms），mode 1 直接发目标角度，控制周期能压到 20ms。

## 前提：上电先清零

手册 5.2.3「将当前位置角度清零」：

```
发送：Addr 0A 6D 6B      ← 注意辅助码 0x6D、校验 0x6B
返回：Addr 0A 02 6B
```

清零后，电机把当前位置定义为 0，绝对模式的参照就是它。

## 要改三处

### 1. can_zdt.h / can_zdt.c

新增：

```c
#define ZDT_CMD_CLEAR_POS  0x0A
#define ZDT_CLEAR_AUX      0x6D

void zdt_clear_pos(uint8_t addr);   /* 数据域 {0x0A, 0x6D, 0x6B}，长度 3 */
```

### 2. gimbal.c 的 gimbal_init

```
对每个轴：
    1. zdt_clear_pos(addr)
    2. HAL_Delay(10)
    3. zdt_poll()
    4. g_axis[i].zero = 0        ← 清零后位置就是 0
```

### 3. gimbal.c 的 gimbal_goto_deg

```
1. 钳制到 [min_deg, max_deg]
2. 死区：和上次目标比（static float last_target[4]，初值给一个不可能的角度）
3. pulses = deg * 3200 / 360
4. zdt_pos_setup(addr, 300, 250, ZDT_MODE_ABS)
5. zdt_pos_move(addr, pulses)
```

不再需要读当前位置。

## 验收

| 步骤 | 期望 |
|---|---|
| 上电 | 位置读数 ≈ 0 |
| goto(1, 90) | 转 90°，读回 ≈ 90 |
| goto(1, 200) | 钳到 170 |
| 连续 goto(1, 90) | 第二次不动（死区） |
| 控制周期 | 可以 20ms 一次 |

## 已知代价

上电时云台朝向不定 → 每次开机"0°"朝向不同。要"永远朝正前方"必须加机械挡块 + 顶到位后清零。

## 其他待办

- 差动机构：pitch/roll 逆解（p2 = pitch+roll, p3 = pitch-roll），姿态层限位 ±45 / ±30，电机层 ±75
- MaixCAM ↔ MC02 串口（MaixCAM 4P：GND/TX/RX，交叉接 PA9/PA10）
- 协议建议：文本行，如 `YAW,45.0\n`
