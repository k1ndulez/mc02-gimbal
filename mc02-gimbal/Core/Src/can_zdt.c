#include "can_zdt.h"
#include "fdcan.h"

static volatile uint32_t g_rx_cnt   = 0;        /* 累计收到帧数 */
static volatile uint32_t g_tx_fail  = 0;        /* 发送入队失败次数 */
static volatile int32_t  g_pos[4]   = {0};      /* 每轴实时位置（65536/圈） */
static volatile uint16_t g_pos_seq[4] = {0};    /* 每轴位置应答序号，用于等待新应答 */

/* 发送一帧 ZDT 命令
 * ID = (地址 << 8) | 包序号，数据域 = [功能码][数据][校验 0x6B] */
static void zdt_send(uint8_t addr, uint8_t packet, const uint8_t *data, uint8_t len)
{
    FDCAN_TxHeaderTypeDef tx = {0};
    tx.Identifier          = ((uint32_t)addr << 8) | packet;
    tx.IdType              = FDCAN_EXTENDED_ID;   /* 必须扩展帧：地址<<8 超出标准帧范围 */
    tx.TxFrameType         = FDCAN_DATA_FRAME;
    tx.DataLength          = len;
    tx.FDFormat            = FDCAN_CLASSIC_CAN;   /* X42 只支持经典 CAN */
    tx.BitRateSwitch       = FDCAN_BRS_OFF;
    tx.ErrorStateIndicator = FDCAN_ESI_ACTIVE;

    /* 发送队列只有 4 格，多轴连发会溢出丢帧：先等空位（最多 5ms） */
    uint32_t t0 = HAL_GetTick();
    while (HAL_FDCAN_GetTxFifoFreeLevel(&hfdcan1) == 0) {
        if (HAL_GetTick() - t0 > 5) break;
    }

    if (HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &tx, (uint8_t *)data) != HAL_OK) {
        g_tx_fail++;
    }
}

/* 接收：从 FIFO 取出所有帧并解析位置应答 */
void zdt_poll(void)
{
    FDCAN_RxHeaderTypeDef rx;
    uint8_t buf[8];

    /* Bus Off 自动恢复：进入总线关闭后必须 Stop/Start 才能恢复收发 */
    if (hfdcan1.Instance->PSR & FDCAN_PSR_BO) {
        HAL_FDCAN_Stop(&hfdcan1);
        HAL_FDCAN_Start(&hfdcan1);
        return;
    }

    while (HAL_FDCAN_GetRxMessage(&hfdcan1, FDCAN_RX_FIFO0, &rx, buf) == HAL_OK) {
        g_rx_cnt++;

        uint8_t a = (uint8_t)((rx.Identifier >> 8) & 0xFF);
        if (a < 1 || a > 3) continue;

        /* 位置应答：36 | 符号 | pos[4] | 6B */
        if (buf[0] == ZDT_CMD_READ_POS && rx.DataLength >= 7) {
            int32_t p = ((int32_t)buf[2] << 24) | ((int32_t)buf[3] << 16)
                      | ((int32_t)buf[4] << 8)  |  (int32_t)buf[5];
            g_pos[a] = (buf[1] == 0x00) ? p : -p;
            g_pos_seq[a]++;
        }
    }
}

/* ---------------- 命令 ---------------- */

void zdt_enable(uint8_t addr, uint8_t en)
{
    uint8_t data[5] = {ZDT_CMD_ENABLE, ZDT_EN_AUX, en, ZDT_SYNC_NOW, ZDT_CHECKSUM};
    zdt_send(addr, 0, data, sizeof(data));
}

void zdt_clear_pos(uint8_t addr)
{
    uint8_t data[3] = {ZDT_CMD_CLEAR_POS, ZDT_CLEAR_AUX, ZDT_CHECKSUM};
    zdt_send(addr, 0, data, sizeof(data));
}

void zdt_clear_protect(uint8_t addr)
{
    uint8_t data[3] = {ZDT_CMD_CLEAR_PROTECT, ZDT_PROTECT_AUX, ZDT_CHECKSUM};
    zdt_send(addr, 0, data, sizeof(data));
}

void zdt_speed(uint8_t addr, uint8_t dir, uint16_t rpm, uint8_t acc)
{
    uint8_t data[7] = {ZDT_CMD_SPEED, dir,
                       (uint8_t)(rpm >> 8), (uint8_t)(rpm & 0xFF),
                       acc, ZDT_SYNC_NOW, ZDT_CHECKSUM};
    zdt_send(addr, 0, data, sizeof(data));
}

void zdt_pos_setup(uint8_t addr, uint16_t rpm, uint8_t acc, uint8_t mode)
{
    uint8_t data[7] = {ZDT_CMD_PARAM,
                       (uint8_t)(rpm >> 8), (uint8_t)(rpm & 0xFF),
                       acc, mode, ZDT_SYNC_NOW, ZDT_CHECKSUM};
    zdt_send(addr, 0, data, sizeof(data));
}

void zdt_pos_move(uint8_t addr, int32_t pulses)
{
    uint32_t u = (uint32_t)pulses;
    uint8_t data[6] = {ZDT_CMD_MOVE_FAST,
                       (uint8_t)(u >> 24), (uint8_t)(u >> 16),
                       (uint8_t)(u >> 8),  (uint8_t)u,
                       ZDT_CHECKSUM};
    zdt_send(addr, 0, data, sizeof(data));
}

void zdt_read_pos(uint8_t addr)
{
    uint8_t data[2] = {ZDT_CMD_READ_POS, ZDT_CHECKSUM};
    zdt_send(addr, 0, data, sizeof(data));
}

/* ---------------- 状态查询 ---------------- */

uint32_t zdt_rx_count(void)
{
    return g_rx_cnt;
}

uint32_t zdt_tx_fail(void)
{
    return g_tx_fail;
}

int32_t zdt_get_pos(uint8_t addr)
{
    return g_pos[addr];
}

uint16_t zdt_pos_seq(uint8_t addr)
{
    return g_pos_seq[addr];
}
