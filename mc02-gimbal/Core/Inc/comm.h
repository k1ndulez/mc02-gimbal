#ifndef COMM_H
#define COMM_H

#include <stdint.h>

/* USART1 收行：中断里拼行，主循环取走 */
void    comm_init(void);
uint8_t comm_read_line(char *dst, uint8_t max);   /* 取到完整一行返回 1 */

#endif