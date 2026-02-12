#include "nrf24l01.h"
#include "usart.h"

/* ===================== 基础控制宏 ===================== */

#define NRF24_CE_HIGH()     HAL_GPIO_WritePin(NRF24_CE_PORT, NRF24_CE_PIN, GPIO_PIN_SET)
#define NRF24_CE_LOW()      HAL_GPIO_WritePin(NRF24_CE_PORT, NRF24_CE_PIN, GPIO_PIN_RESET)

#define NRF24_CSN_HIGH()    HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, GPIO_PIN_SET)
#define NRF24_CSN_LOW()     HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, GPIO_PIN_RESET)

/* ===================== SPI 底层 ===================== */

static uint8_t NRF24_SPI_RW(uint8_t data)
{
    uint8_t rx;
    HAL_SPI_TransmitReceive(&hspi1, &data, &rx, 1, 100);
    return rx;
}

/* ===================== 寄存器读写 ===================== */

static uint8_t NRF24_ReadReg(uint8_t reg)
{
    uint8_t value;
    NRF24_CSN_LOW();
    NRF24_SPI_RW(NRF_CMD_R_REGISTER | reg);
    value = NRF24_SPI_RW(NRF_CMD_NOP);
    NRF24_CSN_HIGH();
    return value;
}

static void NRF24_WriteReg(uint8_t reg, uint8_t value)
{
    NRF24_CSN_LOW();
    NRF24_SPI_RW(NRF_CMD_W_REGISTER | reg);
    NRF24_SPI_RW(value);
    NRF24_CSN_HIGH();
}

static void NRF24_WriteBuf(uint8_t reg, uint8_t *buf, uint8_t len)
{
    NRF24_CSN_LOW();
    NRF24_SPI_RW(NRF_CMD_W_REGISTER | reg);
    for(uint8_t i=0;i<len;i++)
        NRF24_SPI_RW(buf[i]);
    NRF24_CSN_HIGH();
}

static void NRF24_ReadBuf(uint8_t cmd, uint8_t *buf, uint8_t len)
{
    NRF24_CSN_LOW();
    NRF24_SPI_RW(cmd);
    for(uint8_t i=0;i<len;i++)
        buf[i] = NRF24_SPI_RW(NRF_CMD_NOP);
    NRF24_CSN_HIGH();
}

/* ===================== 初始化 ===================== */

void NRF24_Init(void)
{
    NRF24_CE_LOW();
    HAL_Delay(5);

    /* CONFIG
       bit1 PWR_UP=1 上电
       bit0 PRIM_RX=0 发送模式
    */
    NRF24_WriteReg(NRF_REG_CONFIG, 0x0E);

    /* EN_AA
       bit0=1 开启PIPE0自动应答
    */
    NRF24_WriteReg(NRF_REG_EN_AA, 0x01);

    /* EN_RXADDR
       bit0=1 使能PIPE0
    */
    NRF24_WriteReg(NRF_REG_EN_RXADDR, 0x01);

    /* SETUP_AW
       0x03 = 5字节地址
    */
    NRF24_WriteReg(NRF_REG_SETUP_AW, 0x03);

    /* SETUP_RETR
       0x1F
       ARD=0001 500us
       ARC=1111 重发15次
    */
    NRF24_WriteReg(NRF_REG_SETUP_RETR, 0x1F);

    /* RF_CH
       设置频道40
    */
    NRF24_WriteReg(NRF_REG_RF_CH, NRF24_CHANNEL);

    /* RF_SETUP
       0x06
       1Mbps 0dBm
    */
    NRF24_WriteReg(NRF_REG_RF_SETUP, 0x06);

    /* 固定payload 16字节 */
    NRF24_WriteReg(NRF_REG_RX_PW_P0, NRF24_PAYLOAD_SIZE);

    /* 清除中断标志 */
    NRF24_WriteReg(NRF_REG_STATUS, 0x70);

    /* 清空FIFO */
    NRF24_CSN_LOW();
    NRF24_SPI_RW(NRF_CMD_FLUSH_TX);
    NRF24_CSN_HIGH();

    NRF24_CSN_LOW();
    NRF24_SPI_RW(NRF_CMD_FLUSH_RX);
    NRF24_CSN_HIGH();
}

/* ===================== 发送模式 ===================== */

void NRF24_SetTxMode(uint8_t *addr)
{
    NRF24_CE_LOW();

    NRF24_WriteBuf(NRF_REG_TX_ADDR, addr, NRF24_ADDR_WIDTH);
    NRF24_WriteBuf(NRF_REG_RX_ADDR_P0, addr, NRF24_ADDR_WIDTH);

    /* CONFIG:
       PWR_UP=1
       PRIM_RX=0
    */
    NRF24_WriteReg(NRF_REG_CONFIG, 0x0E);

    HAL_Delay(2);
}

/* ===================== 接收模式 ===================== */

void NRF24_SetRxMode(uint8_t *addr)
{
    NRF24_CE_LOW();

    NRF24_WriteBuf(NRF_REG_RX_ADDR_P0, addr, NRF24_ADDR_WIDTH);

    /* CONFIG:
       PWR_UP=1
       PRIM_RX=1
    */
    NRF24_WriteReg(NRF_REG_CONFIG, 0x0F);

    HAL_Delay(2);

    NRF24_CE_HIGH();
}

/* ===================== 发送数据 ===================== */

uint8_t NRF24_Send(uint8_t *data)
{
    NRF24_CE_LOW();

    NRF24_CSN_LOW();
    NRF24_SPI_RW(NRF_CMD_W_TX_PAYLOAD);
    for(uint8_t i=0;i<NRF24_PAYLOAD_SIZE;i++)
        NRF24_SPI_RW(data[i]);
    NRF24_CSN_HIGH();

    NRF24_CE_HIGH();
    HAL_Delay(1);
    NRF24_CE_LOW();

    uint8_t status = NRF24_ReadReg(NRF_REG_STATUS);

    if(status & (1<<NRF_STATUS_TX_DS))
    {
        NRF24_WriteReg(NRF_REG_STATUS, 1<<NRF_STATUS_TX_DS);
        return 1;
    }

    if(status & (1<<NRF_STATUS_MAX_RT))
    {
        NRF24_WriteReg(NRF_REG_STATUS, 1<<NRF_STATUS_MAX_RT);
        return 0;
    }

    return 0;
}

/* ===================== 读取数据 ===================== */

uint8_t NRF24_Read(uint8_t *data)
{
    uint8_t status = NRF24_ReadReg(NRF_REG_STATUS);

    if(status & (1<<NRF_STATUS_RX_DR))
    {
        NRF24_ReadBuf(NRF_CMD_R_RX_PAYLOAD, data, NRF24_PAYLOAD_SIZE);

        NRF24_WriteReg(NRF_REG_STATUS, 1<<NRF_STATUS_RX_DR);

        return 1;
    }

    return 0;
}

/* ===================== IRQ 中断处理 ===================== */

void NRF24_IRQ_Handler(void)
{
    uint8_t status = NRF24_ReadReg(NRF_REG_STATUS);

    /* 只要还有数据就一直读 */
    while(status & (1<<NRF_STATUS_RX_DR))
    {
        uint8_t rx_data[NRF24_PAYLOAD_SIZE];
        NRF24_ReadBuf(NRF_CMD_R_RX_PAYLOAD, rx_data, NRF24_PAYLOAD_SIZE);

        /* 在这里处理数据 */
        HAL_UART_Transmit_IT(&huart1, rx_data, NRF24_PAYLOAD_SIZE);

        /* 清 RX_DR */
        NRF24_WriteReg(NRF_REG_STATUS, (1<<NRF_STATUS_RX_DR));

        status = NRF24_ReadReg(NRF_REG_STATUS);
    }

    /* 防止异常残留 */
    NRF24_CSN_LOW();
    NRF24_SPI_RW(NRF_CMD_FLUSH_RX);
    NRF24_CSN_HIGH();
}

