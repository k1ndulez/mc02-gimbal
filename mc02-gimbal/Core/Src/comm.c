#include "comm.h"
#include "main.h"
#include "usart.h"

#define COMM_LINE_MAX  64u

static volatile char    s_line[COMM_LINE_MAX];
static volatile uint8_t s_len;
static volatile uint8_t s_ready;
static uint8_t          s_ch;      /* 单字节落点 */

void comm_init(void)
{
    s_len   = 0u;
    s_ready = 0u;
    HAL_UART_Receive_IT(&huart1, &s_ch, 1u);
}

/*读取数据并进行复制*/
uint8_t comm_read_line(char *dst, uint8_t max)
{
    if (!s_ready) return 0u;

    s_ready = 0u;                    /* 清标志 */

    uint8_t i = 0u;
    while (s_line[i] != '\0' && i < (uint8_t)(max - 1u)) 
    {
        dst[i] = s_line[i];
        i++;
    }
    dst[i] = '\0';
    return 1u;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        if (s_ch == '\n' || s_ch == '\r')//收到的为末端字节
        {
            if (s_len > 0u) {
                s_line[s_len] = '\0';
                s_ready = 1u;
            }
            s_len = 0u;
        }
        else
        {
            if (s_len < (uint8_t)(COMM_LINE_MAX - 1u)) 
            {
                s_line[s_len++] = (char)s_ch;
            } else {
                s_len = 0u;          /* 超长整行丢弃，和原来一样 */
            }
        }
        HAL_UART_Receive_IT(&huart1, &s_ch, 1u);
    }
}

/* 串口错误回调：ORE/FE 等错误发生后 HAL 会停止接收，
 * 必须清标志并重新挂上，否则之后一个字节都收不到 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_OREF | UART_CLEAR_FEF);
        HAL_UART_Receive_IT(&huart1, &s_ch, 1u);
    }
}
