//
// Created by capting on 2025/12/26.
//

#ifndef BOOTLOADER_DEMO_BOOT_FLASH_H
#define BOOTLOADER_DEMO_BOOT_FLASH_H
// 优先包含HAL核心定义，确保基础类型和宏先被定义
// #include "stm32f4xx_hal_def.h"
// // 包含HAL FLASH相关头文件，复用标准宏定义
// #include "stm32f4xx_hal_flash.h"
// #include "stm32f4xx_hal_flash_ex.h"

// STM32F411xE FLASH分区定义（适配1MB FLASH）
#define APP_FLASH_BASE        0x08004000U  // 应用固件起始地址（扇区1，16KB偏移）
#define BOOT_LOADER_SECTOR    FLASH_SECTOR_0  // BootLoader占用扇区0（16KB）
#define FLASH_MAX_SECTOR      FLASH_SECTOR_7  // F411xE最大扇区编号

// 函数声明
uint8_t Boot_FLASH_Unlock(void);
void Boot_FLASH_Lock(void);
uint8_t Boot_FLASH_EraseSector(uint32_t sector);
uint8_t Boot_FLASH_EraseMultiSector(uint32_t start_sector, uint32_t end_sector);
uint8_t Boot_FLASH_WriteFirmware(uint32_t start_addr, const uint8_t *fw_data, uint32_t fw_len);
uint8_t Boot_FLASH_VerifyFirmware(uint32_t start_addr, const uint8_t *fw_data, uint32_t fw_len);
uint32_t Boot_FLASH_GetSector(uint32_t addr);


#endif //BOOTLOADER_DEMO_BOOT_FLASH_H