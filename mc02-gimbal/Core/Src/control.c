#include "control.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "main.h"
#include "can_zdt.h"
#include "gimbal.h"
#include "pid.h"

#define E_DEAD          0.03f       /* 死区 */
#define E_TIMEOUT_MS    500u        /* 视觉超时 */

static pid_t pid_yaw   = { .kp = 45.0f, .ki = 0.0f, .kd = 1.5f,   .dir = -1.0f, .lim = 150.0f, .acc_lim = 110.0f };
static pid_t pid_pitch = { .kp = 30.0f, .ki = 20.0f, .kd = 1.0f,   .dir = -1.0f, .lim = 45.0f, .acc_lim = 27.0f };

static uint32_t s_last_frame;   /* 上次收到有效视觉帧的时刻；0 = 还没收到过 */

void control_init(void)
{
    s_last_frame = 0u;
}


void control_handle_line(const char *line)
{
    if (line[0] != 'E' || line[1] != ',' ) return;

    const char *s = &line[2];
    float ex = atof(s);

    const char *c = strchr(s, ',');
    float ey = c ? atof(c + 1) : 0.0f;

    uint32_t now = HAL_GetTick();
    float dt = (float)(now - s_last_frame) / 1000.0f;
    if (dt <= 0.0f || dt > 0.2f) dt = 0.033f;
    s_last_frame = now;

     if (fabsf(ex) > E_DEAD)
        gimbal_goto_deg(ZDT_YAW, pid_update(&pid_yaw, ex, dt));

    if (fabsf(ey) > E_DEAD)
        gimbal_set_pitch_roll(pid_update(&pid_pitch, ey, dt), 0.0f);

}

/*视觉链路看门狗*/
void control_tick(uint32_t now)
{
    if (s_last_frame != 0u && (now - s_last_frame) > E_TIMEOUT_MS)
    {
        s_last_frame = 0u;
        pid_yaw.acc    = 0.0f;
        pid_pitch.acc  = 0.0f;
        pid_yaw.prev   = 0.0f;
        pid_pitch.prev = 0.0f;
    }
}