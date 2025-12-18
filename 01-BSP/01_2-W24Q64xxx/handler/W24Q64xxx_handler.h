//
// Created by capting on 2025/12/16.
//

#ifndef BOOTLODER_DEMO_W24Q64XXX_HANDLER_H
#define BOOTLODER_DEMO_W24Q64XXX_HANDLER_H

#include "W24Q64xxx_driver.h"
#include "W24Q64xxx_reg.h"
#include <stdint.h>
#include <string.h>

// 缓冲区大小定义（32KBit = 4KB，64KBit = 8KB）
#define W25Q64JV_HANDLER_BUF_32KBIT  4096UL   // 32KBit = 4096字节
#define W25Q64JV_HANDLER_BUF_64KBIT  8192UL   // 64KBit = 8192字节

// 写入阈值选择枚举
typedef enum {
    W25Q64JV_HANDLER_THRESHOLD_32KBIT = 0,  // 满32KBit（4KB）写入Flash
    W25Q64JV_HANDLER_THRESHOLD_64KBIT      // 满64KBit（8KB）写入Flash
} W25Q64JV_Handler_ThresholdTypeDef;

// 状态寄存器编号枚举
typedef enum {
    W25Q64JV_SR1 = 1,  // 状态寄存器1
    W25Q64JV_SR2,       // 状态寄存器2
    W25Q64JV_SR3        // 状态寄存器3
} W25Q64JV_SR_NumTypeDef;

// 寄存器写入类型（易失/非易失）
typedef enum {
    W25Q64JV_VOLATILE = 0,    // 写入易失寄存器（掉电丢失）
    W25Q64JV_NON_VOLATILE     // 写入非易失寄存器（掉电保存）
} W25Q64JV_WriteTypeDef;

// Handler对象结构体
typedef struct {
    BSP_Flash_Handle_t Flash_Handle;  // 关联的Flash Driver句柄
    uint8_t Buf[2][W25Q64JV_HANDLER_BUF_32KBIT];  // 双32KBit缓冲区（共64KBit）
    uint32_t Buf_CurrLen;  // 缓冲区当前已存储字节数
    uint32_t Flash_WriteAddr;  // 下一次写入Flash的起始地址（32K/64K对齐）
    W25Q64JV_Handler_ThresholdTypeDef WriteThreshold;  // 写入阈值（32K/64KBit）
    uint8_t IsInit;  // Handler初始化标志（1=已初始化）
} W25Q64JV_HandlerTypeDef;

// -------------------------- 1. Handler初始化与缓冲区操作 --------------------------
// 初始化Handler（指定Flash句柄、写入阈值、初始写入地址）
flash_status_t W25Q64JV_Handler_Init(W25Q64JV_HandlerTypeDef *Handler,
                                    BSP_Flash_Handle_t Flash_Handle,
                                    W25Q64JV_Handler_ThresholdTypeDef Threshold,
                                    uint32_t StartWriteAddr);

// 写入数据到Handler缓冲区（达到阈值自动写入Flash）
flash_status_t W25Q64JV_Handler_BufWrite(W25Q64JV_HandlerTypeDef *Handler,
                                         const uint8_t *pData,
                                         uint32_t Len);

// 收尾函数：将缓冲区剩余数据写入Flash
flash_status_t W25Q64JV_Handler_Flush(W25Q64JV_HandlerTypeDef *Handler);

// -------------------------- 2. Block/页操作函数 --------------------------
// 32KB Block写入（先擦除再编程，地址需32K对齐）
flash_status_t W25Q64JV_Handler_Block32K_Write(W25Q64JV_HandlerTypeDef *Handler,
                                              uint32_t BlockAddr,
                                              const uint8_t *pData);

// 64KB Block写入（先擦除再编程，地址需64K对齐）
flash_status_t W25Q64JV_Handler_Block64K_Write(W25Q64JV_HandlerTypeDef *Handler,
                                              uint32_t BlockAddr,
                                              const uint8_t *pData);

// 单页写入（256字节，地址需256对齐）
flash_status_t W25Q64JV_Handler_Page_Write(W25Q64JV_HandlerTypeDef *Handler,
                                           uint32_t PageAddr,
                                           const uint8_t *pData,
                                           uint32_t Len);

// 32KB Block擦除（地址需32K对齐）
flash_status_t W25Q64JV_Handler_Block32K_Erase(W25Q64JV_HandlerTypeDef *Handler,
                                              uint32_t BlockAddr);

// 64KB Block擦除（地址需64K对齐）
flash_status_t W25Q64JV_Handler_Block64K_Erase(W25Q64JV_HandlerTypeDef *Handler,
                                              uint32_t BlockAddr);

// 4KB Sector擦除（地址需4K对齐）
flash_status_t W25Q64JV_Handler_Sector_Erase(W25Q64JV_HandlerTypeDef *Handler,
                                            uint32_t SectorAddr);

// -------------------------- 3. 状态寄存器操控函数 --------------------------
// 读取指定状态寄存器值
flash_status_t W25Q64JV_Handler_SR_Read(W25Q64JV_HandlerTypeDef *Handler,
                                       W25Q64JV_SR_NumTypeDef SR_Num,
                                       uint16_t *SR_Val);

// 写入指定状态寄存器值（支持易失/非易失）
flash_status_t W25Q64JV_Handler_SR_Write(W25Q64JV_HandlerTypeDef *Handler,
                                        W25Q64JV_SR_NumTypeDef SR_Num,
                                        uint16_t SR_Val,
                                        W25Q64JV_WriteTypeDef WriteType);

// 保护指定Block/Sector（基于SR1/SR3配置，支持易失/非易失）
flash_status_t W25Q64JV_Handler_Protect(W25Q64JV_HandlerTypeDef *Handler,
                                        uint32_t ProtectAddr,
                                        uint32_t ProtectSize,
                                        W25Q64JV_WriteTypeDef WriteType);

// 解除全片保护（恢复默认无保护状态，支持易失/非易失）
flash_status_t W25Q64JV_Handler_Unprotect(W25Q64JV_HandlerTypeDef *Handler,
                                          W25Q64JV_WriteTypeDef WriteType);




#endif //BOOTLODER_DEMO_W24Q64XXX_HANDLER_H