#include "can_zdt.h"
#include "fdcan.h"   

static volatile uint32_t g_rx_cnt = 0;      /* 统计收到几帧, 以检测是否接收成功 */
static volatile uint8_t  g_last[8] = {0};     /* 电机应答的最后一帧数据 */
static volatile uint32_t g_tx_fail = 0;   /* 发送入队失败次数 */


/* 发送一帧 ZDT 命令*/
static void zdt_send(uint8_t addr, uint8_t packet, const uint8_t *data, uint8_t len)
{
    FDCAN_TxHeaderTypeDef tx = {0};
    tx.IdType = FDCAN_EXTENDED_ID;       //扩展帧模式，必须扩展帧：地址<<8 超出标准帧
    tx.Identifier = (addr << 8) | packet;//拼ID
    tx.DataLength = len;                 //数据长度
    tx.FDFormat = FDCAN_CLASSIC_CAN;          //选择 CAN 格式，X42 只支持经典 CAN
    tx.BitRateSwitch = FDCAN_BRS_OFF;          //BRS关
    tx.ErrorStateIndicator  = FDCAN_ESI_ACTIVE;
    
    tx.TxFrameType = FDCAN_DATA_FRAME;//数据帧：data[] 会被带上总线

    if (HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &tx, (uint8_t *)data) != HAL_OK)
    {
        g_tx_fail++;
    }
}

void  zdt_enable(uint8_t addr, uint8_t en)
{
    uint8_t data[5] = {ZDT_CMD_ENABLE, ZDT_EN_AUX, en, ZDT_SYNC_NOW, ZDT_CHECKSUM};
    zdt_send(addr, 0x00, data, sizeof(data));
}

void  zdt_poll(void)
{
    FDCAN_RxHeaderTypeDef rx;
    uint8_t buf[8];
    /*读取 FIFO：有帧说明电机回了应答*/
    while (HAL_FDCAN_GetRxMessage(&hfdcan1, FDCAN_RX_FIFO0, &rx, buf) == HAL_OK)
    {
        g_rx_cnt++;
        for (int i = 0; i < 8; i++)
        {
            g_last[i] = buf[i];
        }
    }
}

void zdt_speed(uint8_t addr, uint8_t dir, uint16_t rpm, uint8_t acc)
{
uint8_t data[7] = {ZDT_CMD_SPEED, dir, rpm >> 8, rpm & 0xFF, acc, ZDT_SYNC_NOW, ZDT_CHECKSUM};
    zdt_send(addr, 0x00, data, sizeof(data));
}

void zdt_pos_setup(uint8_t addr, uint16_t rpm, uint8_t acc, uint8_t mode)
{
    uint8_t data[7] = {ZDT_CMD_PARAM, rpm >> 8, rpm & 0xFF, acc, mode, ZDT_SYNC_NOW, ZDT_CHECKSUM};
    zdt_send(addr, 0x00, data, sizeof(data));
}

void zdt_pos_move(uint8_t addr, int32_t pulses)
{
    uint32_t u = (uint32_t)pulses;
    uint8_t data[6] = {ZDT_CMD_MOVE_FAST, u >> 24, u >> 16, u >> 8, u,
                       ZDT_CHECKSUM};
    zdt_send(addr, 0x00, data, sizeof(data));
}

uint32_t zdt_rx_count(void) 
{ 
    return g_rx_cnt; 
}

uint32_t zdt_tx_fail(void)  
{ 
    return g_tx_fail; 
}