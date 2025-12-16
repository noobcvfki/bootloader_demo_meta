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
    uint32_t  write_sector_index;       // 当前写入的 subsector 编号（从0开始）
    uint32_t  total_written_bytes;      // 已写入总字节数（可选）
} W25Q_WriteContext_t;

#endif //BOOTLODER_DEMO_W24Q64XXX_HANDLER_H