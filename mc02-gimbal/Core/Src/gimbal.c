#include "gimbal.h"
#include "can_zdt.h"
#include "main.h"
#include <math.h>

gimbal_axis_t g_axis[4];

void gimbal_init(void)
{
/*初始化三个云台限位*/    
    g_axis[1].addr = ZDT_YAW;
    g_axis[1].min_deg = -170.0f;
    g_axis[1].max_deg = 170.0f;

    g_axis[2].addr = ZDT_R_PITCH;
    g_axis[2].min_deg = -75.0f;
    g_axis[2].max_deg = 75.0f;

    g_axis[3].addr = ZDT_L_PITCH;
    g_axis[3].min_deg = -75.0f;
    g_axis[3].max_deg = 75.0f;

    /*零点记录*/
    for (uint8_t i = 1; i <= 3; i++) {
        zdt_read_pos(g_axis[i].addr);
        HAL_Delay(10);
        zdt_poll();
        g_axis[i].zero = zdt_get_pos(g_axis[i].addr);
    }

    /* 解除堵转/过热/过流保护
     * 实测个别电机上电带锁，不发这条位置命令会被接受(02)但不执行 */
    for (uint8_t i = 1; i <= 3; i++) {
        zdt_clear_protect(g_axis[i].addr);
        HAL_Delay(10);
        zdt_poll();
    }

}

float gimbal_get_deg(uint8_t axis)
{
    uint8_t  a = g_axis[axis].addr;
    uint16_t before = zdt_pos_seq(a);

    /* X42 运动过程中可能延迟应答读位置命令：
     * 最多重试 5 次、每次等 10ms，直到收到新的位置应答再取值 */
    for (int i = 0; i < 5; i++) {
        zdt_read_pos(a);
        HAL_Delay(10);
        zdt_poll();
        if (zdt_pos_seq(a) != before) break;
    }

    int32_t pos = zdt_get_pos(a);
    return (pos - g_axis[axis].zero) * 360.0f / 65536.0f;
}

void gimbal_goto_deg(uint8_t axis, float deg)
{
    if (deg > g_axis[axis].max_deg) deg = g_axis[axis].max_deg;
    if (deg < g_axis[axis].min_deg) deg = g_axis[axis].min_deg;

    static float  last_target[4] = {0};
    
    if (fabsf(deg - last_target[axis]) < 1.0f) return;// 死区：1度以内不再发送指令

    last_target[axis] = deg;
    
    int32_t pulses = (int32_t)(deg * ZDT_PULSES_PER_REV / 360.0f);

    /* 解除保护：实测 2 号电机不解锁时命令被接受(02)但不执行 */
    zdt_clear_protect(g_axis[axis].addr);
    HAL_Delay(10);
    zdt_pos_setup(g_axis[axis].addr, 300, 250, ZDT_MODE_ABS);
    zdt_pos_move(g_axis[axis].addr, pulses);
}

void gimbal_set_pitch_roll(float pitch, float roll)
{
    if (pitch > GIMBAL_PITCH_MAX) pitch = GIMBAL_PITCH_MAX;
    if (pitch < -GIMBAL_PITCH_MAX) pitch = -GIMBAL_PITCH_MAX;
    if (roll > GIMBAL_ROLL_MAX) roll = GIMBAL_ROLL_MAX;
    if (roll < -GIMBAL_ROLL_MAX) roll = -GIMBAL_ROLL_MAX;

    float p2 = pitch + roll;
    float p3 = pitch - roll;

    gimbal_goto_deg(ZDT_L_PITCH, p3);
    HAL_Delay(50);
    gimbal_goto_deg(ZDT_R_PITCH, p2);
}

void gimbal_get_pitch_roll(float *pitch, float *roll)
{
    float a = gimbal_get_deg(ZDT_R_PITCH);   
    float b = gimbal_get_deg(ZDT_L_PITCH);

    *pitch = (a + b) / 2.0f;
    *roll = (a - b) / 2.0f;
}