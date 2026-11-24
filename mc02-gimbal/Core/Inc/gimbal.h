#ifndef GIMBAL_H
#define GIMBAL_H

#include <stdint.h>

/* 姿态限位常量 */
#define GIMBAL_PITCH_MAX  45.0f
#define GIMBAL_ROLL_MAX   30.0f

typedef struct {
    uint8_t addr;
    float   min_deg;   /* 软限位下限 */
    float   max_deg;   /* 软限位上限 */
    int32_t zero;       /* 零点位置*/
    } gimbal_axis_t;

extern gimbal_axis_t g_axis[4];/* 1=Yaw, 2=ZDT_R_PITCH, 3=ZDT_L_PITCH */

void gimbal_init(void);

/*读相对角度并进行角度换算*/
float gimbal_get_deg(uint8_t axis);

/* 转到指定角度（限位+死区+换算） */
void gimbal_goto_deg(uint8_t axis, float deg);

/* 电机差速 pitch roll轴 */
void gimbal_set_pitch_roll(float pitch, float roll);
void gimbal_get_pitch_roll(float *pitch, float *roll);

#endif