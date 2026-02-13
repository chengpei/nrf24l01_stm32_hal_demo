#ifndef __NRF24_H
#define __NRF24_H

#include "stm32f1xx_hal.h"

/* ===================== 引脚定义 ===================== */

#define NRF24_CE_PORT       GPIOC
#define NRF24_CE_PIN        GPIO_PIN_5

#define NRF24_CSN_PORT      GPIOC
#define NRF24_CSN_PIN       GPIO_PIN_6

#define NRF24_IRQ_PORT      GPIOC
#define NRF24_IRQ_PIN       GPIO_PIN_4

/* ===================== SPI 句柄 ===================== */

extern SPI_HandleTypeDef hspi1;

/* ===================== 基本命令 ===================== */

#define NRF_CMD_R_REGISTER      0x00
#define NRF_CMD_W_REGISTER      0x20
#define NRF_CMD_R_RX_PAYLOAD    0x61
#define NRF_CMD_W_TX_PAYLOAD    0xA0
#define NRF_CMD_FLUSH_TX        0xE1
#define NRF_CMD_FLUSH_RX        0xE2
#define NRF_CMD_NOP             0xFF

/* ===================== 寄存器地址 ===================== */

#define NRF_REG_CONFIG          0x00
#define NRF_REG_EN_AA           0x01
#define NRF_REG_EN_RXADDR       0x02
#define NRF_REG_SETUP_AW        0x03
#define NRF_REG_SETUP_RETR      0x04
#define NRF_REG_RF_CH           0x05
#define NRF_REG_RF_SETUP        0x06
#define NRF_REG_STATUS          0x07
#define NRF_REG_RX_ADDR_P0      0x0A
#define NRF_REG_TX_ADDR         0x10
#define NRF_REG_RX_PW_P0        0x11
#define NRF_REG_FIFO_STATUS     0x17

/* ===================== 位定义 ===================== */

#define NRF_CONFIG_PWR_UP       1
#define NRF_CONFIG_PRIM_RX      0

#define NRF_STATUS_RX_DR        6
#define NRF_STATUS_TX_DS        5
#define NRF_STATUS_MAX_RT       4

/* ===================== 固定参数 ===================== */

#define NRF24_ADDR_WIDTH        5
#define NRF24_PAYLOAD_SIZE      16
#define NRF24_CHANNEL           40

/* ===================== 函数声明 ===================== */

void NRF24_Init(void);
void NRF24_SetTxMode(uint8_t *addr);
void NRF24_SetRxMode(uint8_t *addr);
uint8_t NRF24_Send(uint8_t *data);
uint8_t NRF24_Read(uint8_t *data);
void NRF24_IRQ_Handler(volatile uint8_t nrf_rx_buffer[NRF24_PAYLOAD_SIZE], volatile uint8_t* nrf_rx_flag);

#endif
