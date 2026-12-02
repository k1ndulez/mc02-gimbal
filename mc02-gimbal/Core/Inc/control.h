#ifndef CONTROL_H
#define CONTROL_H

#include <stdint.h>

/* 视觉误差 -> PID -> 云台角度 */

void control_init(void);

/*认 "E,ex,ey" */
void control_handle_line(const char *line);

/*视觉链路看门狗*/
void control_tick(uint32_t now);

#endif