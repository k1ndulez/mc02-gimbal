#ifndef PID_H
#define PID_H

typedef struct {
    float kp, ki, kd;
    float dir;
    float lim;
    float acc;
    float acc_lim;
    float prev;
} pid_t;

float pid_update(pid_t *p, float err, float dt);

#endif