//
// Created by capting on 2025/12/26.
//

#ifndef BOOTLOADER_DEMO_BOOT_FLASH_H
#define BOOTLOADER_DEMO_BOOT_FLASH_H

#include "stm32f4xx_hal_flash.h"
#include "stm32f4xx_hal_flash_ex.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 使用HAL库已有的定义 */
/* FLASH_TYPEPROGRAM_BYTE, FLASH_TYPEPROGRAM_HALFWORD, FLASH_TYPEPROGRAM_WORD, FLASH_TYPEPROGRAM_DOUBLEWORD 已在HAL库中定义 */
/* FLASH_SECTOR_0 到 FLASH_SECTOR_7 已在HAL库中定义 */

/* Boot Flash 错误码定义 */
typedef enum {
    BOOT_FLASH_OK = 0,
    BOOT_FLASH_ERROR_UNLOCK,
    BOOT_FLASH_ERROR_LOCK,
    BOOT_FLASH_ERROR_ERASE,
    BOOT_FLASH_ERROR_PROGRAM,
    BOOT_FLASH_ERROR_READ,
    BOOT_FLASH_ERROR_ADDRESS,
    BOOT_FLASH_ERROR_BUSY,
    BOOT_FLASH_ERROR_TIMEOUT,
    BOOT_FLASH_ERROR_WRITE_PROTECT,
    BOOT_FLASH_ERROR_READ_PROTECT,
    BOOT_FLASH_ERROR_OPTION_BYTE
} BOOT_FLASH_StatusTypeDef;

/* Boot Flash 配置结构体 */
typedef struct {
    uint32_t latency;          /* 等待状态数 (0-7 for STM32F411) */
    uint8_t prefetch_enable;   /* 预取使能 */
    uint8_t icache_enable;     /* 指令缓存使能 */
    uint8_t dcache_enable;     /* 数据缓存使能 */
} BOOT_FLASH_ConfigTypeDef;

/* 扇区信息结构体 */
typedef struct {
    uint32_t sector;           /* 扇区号 (FLASH_SECTOR_0 到 FLASH_SECTOR_7) */
    uint32_t start_address;    /* 起始地址 */
    uint32_t size;             /* 扇区大小 (字节) */
} BOOT_FLASH_SectorInfoTypeDef;

/* 常量定义 */
#define BOOT_FLASH_BASE_ADDRESS         0x08000000U
#define BOOT_FLASH_TOTAL_SIZE           0x00080000U  /* 512KB */
#define BOOT_FLASH_DEFAULT_TIMEOUT      50000U       /* 默认超时值 */

/* STM32F411CEU6 扇区大小定义 (字节) */
#define BOOT_FLASH_SECTOR_0_SIZE        (16 * 1024)   /* 16KB */
#define BOOT_FLASH_SECTOR_1_SIZE        (16 * 1024)   /* 16KB */
#define BOOT_FLASH_SECTOR_2_SIZE        (16 * 1024)   /* 16KB */
#define BOOT_FLASH_SECTOR_3_SIZE        (16 * 1024)   /* 16KB */
#define BOOT_FLASH_SECTOR_4_SIZE        (64 * 1024)   /* 64KB */
#define BOOT_FLASH_SECTOR_5_SIZE        (128 * 1024)  /* 128KB */
#define BOOT_FLASH_SECTOR_6_SIZE        (128 * 1024)  /* 128KB */
#define BOOT_FLASH_SECTOR_7_SIZE        (128 * 1024)  /* 128KB */

/* 函数声明 */

/* 初始化配置函数 */
BOOT_FLASH_StatusTypeDef BOOT_FLASH_Init(const BOOT_FLASH_ConfigTypeDef *config);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_DeInit(void);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_EnableCache(uint8_t icache_enable, uint8_t dcache_enable);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_DisableCache(void);

/* 解锁/锁定函数 */
BOOT_FLASH_StatusTypeDef BOOT_FLASH_Unlock(void);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_Lock(void);
uint8_t BOOT_FLASH_IsLocked(void);

/* 扇区操作函数 */
uint32_t BOOT_FLASH_GetSectorAddress(uint32_t sector);
uint32_t BOOT_FLASH_GetSectorSize(uint32_t sector);
uint32_t BOOT_FLASH_GetSectorFromAddress(uint32_t address);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_GetSectorInfo(uint32_t sector, BOOT_FLASH_SectorInfoTypeDef *info);

/* 擦除操作函数 */
BOOT_FLASH_StatusTypeDef BOOT_FLASH_EraseSector(uint32_t sector);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_EraseSectors(uint32_t start_sector, uint32_t end_sector);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_EraseAll(void);

/* 编程操作函数 */
BOOT_FLASH_StatusTypeDef BOOT_FLASH_ProgramByte(uint32_t address, uint8_t data);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_ProgramHalfWord(uint32_t address, uint16_t data);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_ProgramWord(uint32_t address, uint32_t data);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_ProgramDoubleWord(uint32_t address, uint64_t data);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_ProgramBuffer(uint32_t address, const uint8_t *data, uint32_t size, uint32_t type);

/* 读取操作函数 */
uint8_t BOOT_FLASH_ReadByte(uint32_t address);
uint16_t BOOT_FLASH_ReadHalfWord(uint32_t address);
uint32_t BOOT_FLASH_ReadWord(uint32_t address);
uint64_t BOOT_FLASH_ReadDoubleWord(uint32_t address);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_ReadBuffer(uint32_t address, uint8_t *buffer, uint32_t size);

/* 验证操作函数 */
BOOT_FLASH_StatusTypeDef BOOT_FLASH_VerifyByte(uint32_t address, uint8_t expected_data);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_VerifyHalfWord(uint32_t address, uint16_t expected_data);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_VerifyWord(uint32_t address, uint32_t expected_data);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_VerifyBuffer(uint32_t address, const uint8_t *expected_data, uint32_t size);

/* 选项字节操作函数 */
BOOT_FLASH_StatusTypeDef BOOT_FLASH_OB_Unlock(void);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_OB_Lock(void);
uint8_t BOOT_FLASH_OB_IsLocked(void);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_OB_WriteProtectionConfig(uint32_t sectors_mask);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_OB_ReadProtectionConfig(uint8_t level);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_OB_GetWriteProtectionStatus(uint32_t *sectors_mask);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_OB_GetReadProtectionStatus(uint8_t *level);

/* 状态检查函数 */
uint8_t BOOT_FLASH_IsBusy(void);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_WaitForReady(uint32_t timeout);
void BOOT_FLASH_ClearErrorFlags(void);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_GetStatus(void);

/* 工具函数 */
uint8_t BOOT_FLASH_IsAddressValid(uint32_t address);
uint8_t BOOT_FLASH_IsAddressAligned(uint32_t address, uint32_t type);
BOOT_FLASH_StatusTypeDef BOOT_FLASH_CheckAddressRange(uint32_t start_address, uint32_t size);

#ifdef __cplusplus
}
#endif

#endif /* BOOTLOADER_DEMO_BOOT_FLASH_H */
