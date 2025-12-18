//
// Created by capting on 2025/12/16.
//

#ifndef BOOTLODER_DEMO_W24Q64XXX_HANDLER_H
#define BOOTLODER_DEMO_W24Q64XXX_HANDLER_H

//******************************** Includes *********************************//
#include "W24Q64xxx_driver.h"
#include "W24Q64xxx_reg.h"
#include <stdint.h>
#include <string.h>
//******************************** Includes *********************************//
//---------------------------------------------------------------------------//
//******************************** Defines **********************************//
// 缓冲区大小定义（32KBit = 4KB，64KBit = 8KB）
#define W25Q64JV_HANDLER_BUF_32KBIT  4096UL   // 32KBit = 4096字节
#define W25Q64JV_HANDLER_BUF_64KBIT  8192UL   // 64KBit = 8192字节
//******************************** Defines **********************************//
//---------------------------------------------------------------------------//
//******************************** Typedefs *********************************//
// 写入阈值选择枚举
typedef enum {
    W25Q64JV_HANDLER_NOT_WRITE = 0,
    W25Q64JV_HANDLER_THRESHOLD_32KBIT = 4096UL,  // 满32KBit（4KB）写入Flash
    W25Q64JV_HANDLER_THRESHOLD_64KBIT = 8192UL      // 满64KBit（8KB）写入Flash

} W25Q64JV_Handler_Threshold_t;

// 读写模式枚举（区分场景，避免冗余参数）
typedef enum {
    W25Q64JV_HANDLER_MODE_READ = 0,  // 仅读取模式（不使用写入相关参数）
    W25Q64JV_HANDLER_MODE_WRITE,     // 仅写入模式（使用缓冲区+WriteAddr）
    W25Q64JV_HANDLER_MODE_RW       // 读写模式（兼容两种场景）
} W25Q64JV_Handler_Mode_t;

// 状态寄存器编号枚举
typedef enum {
    W25Q64JV_SR1 = 1,  // 状态寄存器1
    W25Q64JV_SR2,       // 状态寄存器2
    W25Q64JV_SR3        // 状态寄存器3
} W25Q64JV_SR_Num_t;

// 寄存器写入类型（易失/非易失）
typedef enum {
    W25Q64JV_VOLATILE = 0,    // 写入易失寄存器（掉电丢失）
    W25Q64JV_NON_VOLATILE     // 写入非易失寄存器（掉电保存）
} W25Q64JV_WriteMod_t;
//******************************** Typedefs *********************************//
//---------------------------------------------------------------------------//
//**************************** Interface Structs ****************************//
// Handler对象结构体
// 修正后的 Handler 结构体（轻量化，无内嵌大数组）
typedef struct {
    BSP_W24Q64xx_Handle_t Flash_Handle;  // 关联的 Flash Driver 句柄
    W25Q64JV_Handler_Mode_t Mode;  // 读写模式（核心区分）
    uint8_t *Buf;  // 外部缓冲区首地址（用户创建，传入）
    uint32_t Buf_Size;  // 外部缓冲区总大小（用户指定）
    uint32_t Buf_CurrLen;  // 缓冲区当前已用长度（仅写模式有效）
    W25Q64JV_Handler_Threshold_t WriteThreshold;  // 写入阈值（仅写模式有效）
    uint32_t Flash_WriteAddr;  // 写入起始地址（仅写模式有效，需对齐）
    uint32_t Flash_ReadAddr;  // 读取起始地址（仅读模式有效，可选）
    uint8_t IsInit;  // 初始化标志
} Flash_Handler_t;

typedef Flash_Handler_t*  Flash_Handle_t;
//**************************** Interface Structs ****************************//
//---------------------------------------------------------------------------//
//******************************** 函数声明 ***********************************//
// -------------------------- 1. Handler初始化与缓冲区操作 --------------------------
// 初始化 Handler（外部缓冲区+读写模式+参数配置）
// 注：写模式需传入 Buf、Buf_Size、WriteThreshold、StartWriteAddr；读模式可省略写相关参数
flash_status_t W25Q64JV_Handler_Init(
    Flash_Handle_t Handler,
    BSP_W24Q64xx_Handle_t Flash_Handle,
    W25Q64JV_Handler_Mode_t Mode,
    uint8_t *ExternalBuf,  // 外部缓冲区首地址（写模式必填，读模式可选）
    uint32_t Buf_Size,     // 外部缓冲区大小（写模式需≥阈值，读模式可选）
    W25Q64JV_Handler_Threshold_t WriteThreshold,  // 写模式必填，读模式填0
    uint32_t StartAddr     // 写模式=起始写入地址（需对齐）；读模式=起始读取地址（可选）
);

// 写入数据到外部缓冲区（仅写模式有效）
flash_status_t W25Q64JV_Handler_BufWrite(
    Flash_Handle_t Handler,
    const uint8_t *pData,
    uint32_t Len
);

// 收尾函数：刷新缓冲区剩余数据到 Flash（仅写模式有效）
flash_status_t W25Q64JV_Handler_Flush(Flash_Handle_t *Handler);

// 从 Flash 读取数据到外部缓冲区（仅读/读写模式有效）
flash_status_t W25Q64JV_Handler_BufRead(
    Flash_Handle_t Handler,
    uint8_t *pData,
    uint32_t ReadAddr,
    uint32_t Len
);

// -------------------------- 原有 Block/页/寄存器操作（适配读写模式） --------------------------
// 32KB Block 写入（仅写模式有效）
flash_status_t W25Q64JV_Handler_Block32K_Write(
    Flash_Handle_t Handler,
    uint32_t BlockAddr,
    const uint8_t *pData
);

// 32KB Block 读取（仅读/读写模式有效）
flash_status_t W25Q64JV_Handler_Block32K_Read(
    Flash_Handle_t Handler,
    uint32_t BlockAddr,
    uint8_t *pData
);

// 状态寄存器操控（所有模式有效）
flash_status_t W25Q64JV_Handler_SR_Read(
    Flash_Handle_t Handler,
    W25Q64JV_SR_Num_t SR_Num,
    uint16_t *SR_Val
);

flash_status_t W25Q64JV_Handler_SR_Write(
    Flash_Handle_t Handler,
    W25Q64JV_SR_Num_t SR_Num,
    uint16_t SR_Val,
    W25Q64JV_WriteMod_t WriteType
);

// 保护/解除保护（所有模式有效）
flash_status_t W25Q64JV_Handler_Protect(
    Flash_Handle_t Handler,
    uint32_t ProtectAddr,
    uint32_t ProtectSize,
    W25Q64JV_WriteMod_t WriteType
);

flash_status_t W25Q64JV_Handler_Unprotect(
    Flash_Handle_t Handler,
    W25Q64JV_WriteMod_t WriteType
);


//******************************** 函数声明 ***********************************//

#endif //BOOTLODER_DEMO_W24Q64XXX_HANDLER_H