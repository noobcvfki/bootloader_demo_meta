//
// Created by capting on 2025/12/16.
//

#ifndef BOOTLODER_DEMO_W24Q64XXX_HANDLER_H
#define BOOTLODER_DEMO_W24Q64XXX_HANDLER_H

#include "W24Q64xxx_driver.h"

typedef struct
{
    uint8_t  *databuf;                  // 数据缓冲区（建议外部提供）
    uint16_t  write_databuf_index;      // 当前缓冲区写入位置
    uint32_t  write_subsector_index;       // 当前写入的 subsector 编号（从0开始）
    uint32_t  total_written_bytes;      // 已写入总字节数（可选）
} W25Q_Write_Subsector_t;

/**
  * @brief  初始化写入上下文（需先分配 databuf）
  */
void W25Qx_Write_InitContext(W25Q_Write_Subsector_t *ctx, uint8_t *buffer);

/**
  * @brief  向 Flash 写入数据（可多次调用，内部缓存到 subsector 满后自动写入）
  */
flash_status_t W25Qx_Write_Stream(    BSP_Flash_Handle_t Flash_Handle,
                                  W25Q_Write_Subsector_t *ctx,
                                                 uint8_t *data,
                                                uint32_t length);

/**
  * @brief  结束写入，将剩余未满的数据刷入 Flash
  */
flash_status_t W25Qx_Write_Flush(    BSP_Flash_Handle_t Flash_Handle,
                                 W25Q_Write_Subsector_t *ctx);

#endif //BOOTLODER_DEMO_W24Q64XXX_HANDLER_H