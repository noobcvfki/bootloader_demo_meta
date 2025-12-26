/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    spi.c
  * @brief   This file provides code for the configuration
  *          of the SPI instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "spi.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* SPI1 init function */
void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  LL_SPI_InitTypeDef SPI_InitStruct = {0};

  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Peripheral clock enable */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SPI1);

  LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
  /**SPI1 GPIO Configuration
  PA5   ------> SPI1_SCK
  PA6   ------> SPI1_MISO
  PA7   ------> SPI1_MOSI
  */
  GPIO_InitStruct.Pin = LL_GPIO_PIN_5|LL_GPIO_PIN_6|LL_GPIO_PIN_7;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_5;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  SPI_InitStruct.TransferDirection = LL_SPI_FULL_DUPLEX;
  SPI_InitStruct.Mode = LL_SPI_MODE_MASTER;
  SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_8BIT;
  SPI_InitStruct.ClockPolarity = LL_SPI_POLARITY_LOW;
  SPI_InitStruct.ClockPhase = LL_SPI_PHASE_1EDGE;
  SPI_InitStruct.NSS = LL_SPI_NSS_SOFT;
  SPI_InitStruct.BaudRate = LL_SPI_BAUDRATEPRESCALER_DIV2;
  SPI_InitStruct.BitOrder = LL_SPI_MSB_FIRST;
  SPI_InitStruct.CRCCalculation = LL_SPI_CRCCALCULATION_DISABLE;
  SPI_InitStruct.CRCPoly = 10;
  LL_SPI_Init(SPI1, &SPI_InitStruct);
  LL_SPI_SetStandard(SPI1, LL_SPI_PROTOCOL_MOTOROLA);
  /* USER CODE BEGIN SPI1_Init 2 */
  /* 使能SPI外设 - 必须在配置完成后启用 */
  LL_SPI_Enable(SPI1);
  /* USER CODE END SPI1_Init 2 */

}

/* USER CODE BEGIN 1 */

/**
 * @brief  LL库SPI发送一个字节（阻塞式）
 * @param  data: 要发送的字节
 * @retval 0: 成功, -1: 失败
 */
uint8_t spi_ll_send_byte(uint8_t data) {
    /* 等待发送缓冲区为空 */
    while (!LL_SPI_IsActiveFlag_TXE(SPI1));
    /* 发送字节 */
    LL_SPI_TransmitData8(SPI1, data);
    /* 等待传输完成（接收缓冲区有数据） */
    while (!LL_SPI_IsActiveFlag_RXNE(SPI1));
    /* 读取接收缓冲区（清除RXNE标志，全双工模式必须读取） */
    LL_SPI_ReceiveData8(SPI1);
    /* 等待SPI总线空闲（传输完全完成） */
    while (LL_SPI_IsActiveFlag_BSY(SPI1));
    /* 检查是否有错误 */
    if (LL_SPI_IsActiveFlag_OVR(SPI1) || LL_SPI_IsActiveFlag_MODF(SPI1) || LL_SPI_IsActiveFlag_CRCERR(SPI1)) {
        /* 清除错误标志 */
        LL_SPI_ClearFlag_OVR(SPI1);
        LL_SPI_ClearFlag_MODF(SPI1);
        LL_SPI_ClearFlag_CRCERR(SPI1);
        return -1;
    }
    return 0;
}

/**
 * @brief  LL库SPI接收一个字节（阻塞式，需发送0xFF作为dummy字节）
 * @param  read_data: 存储接收的字节
 * @retval 0: 成功, -1: 失败
 */
uint8_t spi_ll_receive_byte(uint8_t *read_data) {
    /* 等待发送缓冲区为空 */
    while (!LL_SPI_IsActiveFlag_TXE(SPI1));
    /* 发送dummy字节（0xFF）触发SPI时钟 */
    LL_SPI_TransmitData8(SPI1, 0xFF);
    /* 等待接收缓冲区非空 */
    while (!LL_SPI_IsActiveFlag_RXNE(SPI1));
    /* 读取接收的字节 */
    *read_data = LL_SPI_ReceiveData8(SPI1);
    /* 检查是否有错误 */
    if (LL_SPI_IsActiveFlag_OVR(SPI1) || LL_SPI_IsActiveFlag_MODF(SPI1) || LL_SPI_IsActiveFlag_CRCERR(SPI1)) {
        /* 清除错误标志 */
        LL_SPI_ClearFlag_OVR(SPI1);
        LL_SPI_ClearFlag_MODF(SPI1);
        LL_SPI_ClearFlag_CRCERR(SPI1);
        return -1;
    }
    return 0;
}

/**
 * @brief  LL库SPI批量发送数据（阻塞式）
 * @param  write_buf: 发送缓冲区
 * @param  write_size: 发送字节数
 * @retval 0: 成功, -1: 失败
 */
uint8_t spi_ll_transmit(const uint8_t *write_buf, size_t write_size) {
    if (write_buf == NULL || write_size == 0) {
        return 0;
    }
    for (size_t i = 0; i < write_size; i++) {
        if (spi_ll_send_byte(write_buf[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

/**
 * @brief  LL库SPI批量接收数据（阻塞式，发送0xFF作为dummy字节）
 * @param  read_buf: 接收缓冲区
 * @param  read_size: 接收字节数
 * @retval 0: 成功, -1: 失败
 */
uint8_t spi_ll_receive(uint8_t *read_buf, size_t read_size) {
    if (read_buf == NULL || read_size == 0) {
        return 0;
    }
    for (size_t i = 0; i < read_size; i++) {
        if (spi_ll_receive_byte(&read_buf[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

/* USER CODE END 1 */
