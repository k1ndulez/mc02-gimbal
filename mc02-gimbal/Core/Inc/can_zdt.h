#ifndef CAN_ZDT_H
#define CAN_ZDT_H

#include <stdint.h>

/* ---------------- 电机地址 ---------------- */
#define ZDT_YAW       1     /* 底盘，独立轴 */
#define ZDT_R_PITCH   2     /* 差动对：与 3 号同向 → pitch，反向 → roll */
#define ZDT_L_PITCH   3

/* ---------------- 功能码 ---------------- */
#define ZDT_CMD_CLEAR_POS      0x0A   /* 当前位置清零 */
#define ZDT_CMD_CLEAR_PROTECT  0x0E   /* 解除堵转/过热/过流保护 */
#define ZDT_CMD_READ_POS       0x36   /* 读实时位置 */
#define ZDT_CMD_PARAM          0xF1   /* 快速位置模式：设参数 */
#define ZDT_CMD_ENABLE         0xF3   /* 使能/失能 */
#define ZDT_CMD_SPEED          0xF6   /* 速度模式 */
#define ZDT_CMD_MOVE_FAST      0xFC   /* 快速位置模式：发位置 */
#define ZDT_CMD_SYNC           0xFF   /* 触发多机同步 */

/* ---------------- 固定辅助码 ---------------- */
#define ZDT_EN_AUX        0xAB
#define ZDT_CLEAR_AUX     0x6D
#define ZDT_PROTECT_AUX   0x52

/* ---------------- 通用字节 ---------------- */
#define ZDT_CHECKSUM      0x6B   /* 出厂固定校验字节 */

#define ZDT_DIR_FWD       0x00
#define ZDT_DIR_REV       0x01

#define ZDT_SYNC_NOW      0x00   /* 立即执行 */
#define ZDT_SYNC_CACHED   0x01   /* 先缓存，等广播触发 */

/* ---------------- 位置模式 ---------------- */
#define ZDT_MODE_REL_LAST 0x00   /* 相对上一目标位置 */
#define ZDT_MODE_ABS      0x01   /* 绝对位置（相对清零后的零点） */
#define ZDT_MODE_REL_CUR  0x02   /* 相对当前实时位置 */

/* ---------------- 单位换算 ---------------- */
#define ZDT_PULSES_PER_REV  3200    /* 指令：3200 脉冲/圈（1.8° 步进，16 细分） */
#define ZDT_POS_UNITS_REV   65536   /* 回读：65536/圈 */

/* ---------------- 接口 ---------------- */

/* 收发 */
void     zdt_poll(void);                    /* 主循环里调用，解析应答并处理 Bus Off */
uint32_t zdt_rx_count(void);                /* 累计收到帧数 */
uint32_t zdt_tx_fail(void);                 /* 发送入队失败次数 */

/* 位置/状态 */
int32_t  zdt_get_pos(uint8_t addr);         /* 最近一次解析到的位置（65536/圈） */
uint16_t zdt_pos_seq(uint8_t addr);         /* 位置应答序号，用于等待新应答 */

/* 命令 */
void zdt_enable(uint8_t addr, uint8_t en);
void zdt_clear_pos(uint8_t addr);
void zdt_clear_protect(uint8_t addr);
void zdt_speed(uint8_t addr, uint8_t dir, uint16_t rpm, uint8_t acc);
void zdt_pos_setup(uint8_t addr, uint16_t rpm, uint8_t acc, uint8_t mode);
void zdt_pos_move(uint8_t addr, int32_t pulses);
void zdt_read_pos(uint8_t addr);

#endif
