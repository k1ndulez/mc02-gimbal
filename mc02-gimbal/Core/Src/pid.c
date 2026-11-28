#include "pid.h"

/* 限幅函数 */
static float clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

float pid_update(pid_t *p, float err, float dt)
{
    if (dt <= 0.0f) dt = 0.033f;//dt保护
    err *= p->dir;
    float de = (err - p->prev) / dt;
    p->prev = err;
    p->acc += p->ki * err * dt;
    p->acc = clampf(p->acc, -p->acc_lim, p->acc_lim);
    float u = p->kp * err + p->acc + p->kd * de;
    u = clampf(u, -p->lim, p->lim);
    return u;
}