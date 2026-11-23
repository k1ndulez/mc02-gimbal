#ifndef CAN_ZDT_H
#define CAN_ZDT_H

#include <stdint.h>

/* 电机ID地址 */
#define ZDT_YAW   1     /* 底盘，独立轴 */
#define ZDT_R_PITCH  2  /* 2、3 同向 → pitch；反向 → roll */
#define ZDT_L_PITCH  3

/* 电机功能码 */
#define ZDT_CMD_ENABLE   0xF3
#define ZDT_CMD_SPEED    0xF6
#define ZDT_CMD_MOVE_FAST 0xFC
#define ZDT_CMD_PARAM    0xF1
#define ZDT_CMD_READ_POS 0x36
#define ZDT_CMD_SYNC     0xFF

/* 方向：FWD=正转  REV=反转 */
#define ZDT_DIR_FWD   0x00
#define ZDT_DIR_REV   0x01

/* 同步标志：00=立即执行  01=先缓存，等广播触发 */
#define ZDT_SYNC_NOW     0x00
#define ZDT_SYNC_CACHED  0x01

/* 校验码*/
#define ZDT_CHECKSUM     0x6B

/* 固定辅助码 */
#define ZDT_EN_AUX   0xAB

/* 位置模式 */
#define ZDT_MODE_REL_LAST  0x00   /* 相对上一目标位置 */
#define ZDT_MODE_ABS       0x01   /* 绝对坐标零点模式 ，视觉跟踪用这个模式*/
#define ZDT_MODE_REL_CUR   0x02   /* 相对当前实时位置 */


/* 角度换算数值（16 细分 1.8° 步进） */

#define ZDT_PULSES_PER_REV  3200    /* 指令脉冲：3200 脉冲/圈 */
#define ZDT_POS_UNITS_REV   65536   /* 位置回读：65536/圈 */

/* 位置模式 */
/* 设参数 （例如这次转动要多快 ） */
void zdt_pos_setup(uint8_t addr, uint16_t rpm, uint8_t acc, uint8_t mode);
/* 发位置 */
void zdt_pos_move(uint8_t addr, int32_t pulses);


/*  状态查询（只读） */
uint32_t zdt_rx_count(void);
uint32_t zdt_tx_fail(void);

/*发送函数*/
void     zdt_enable(uint8_t addr, uint8_t en);

/*接收应答*/
void zdt_poll(void);

/*速度设置*/
void zdt_speed(uint8_t addr, uint8_t dir, uint16_t rpm, uint8_t acc);



#endif