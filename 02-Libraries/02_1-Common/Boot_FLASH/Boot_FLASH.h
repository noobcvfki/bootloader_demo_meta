//
// Created by capting on 2025/12/26.
// Boot Flash Driver for STM32F411CEU6
// Using register-level operations (not HAL)
//

#ifndef __BOOT_FLASH_H
#define __BOOT_FLASH_H

//******************************** Includes *********************************//
#include <stdint.h>
//******************************** Includes *********************************//
//---------------------------------------------------------------------------//
//****************************** define enum ********************************//
typedef enum
{
    INFLASH_OK             = 0,          //*操作执行成功
    INFLASH_ERROR          = 1,          //*无匹配场景的运行时错误
    INFLASH_ERRORTIMEOUT   = 2,          //*操作超时失败
    INFLASH_ERRORRESOURCE  = 3,          //*资源不可用
    INFLASH_ERRORPARAMETER = 4,          //*参数错误
    INFLASH_ERRORNOMEMORY  = 5,          //*内存不足
    INFLASH_ERRORISR       = 6,          //*不允许在ISR（中断服务程序）上下文使用
    INFLASH_BUSY           = 7,          //*Flash忙
    INFLASH_ERRORWRITE     = 8,          //*写操作错误
    INFLASH_ERRORERASE     = 9,          //*擦除操作错误
    INFLASH_RESERVED       = 0x7FFFFFFF  //*保留（预留）
} in_flash_status_t;

typedef enum
{
    FLASH_SECTOR_0 = 0,  //* 16 KB  0x0800 0000 - 0x0800 3FFF
    FLASH_SECTOR_1 = 1,  //* 16 KB  0x0800 4000 - 0x0800 7FFF
    FLASH_SECTOR_2 = 2,  //* 16 KB  0x0800 8000 - 0x0800 BFFF
    FLASH_SECTOR_3 = 3,  //* 16 KB  0x0800 C000 - 0x0800 FFFF
    FLASH_SECTOR_4 = 4,  //* 64 KB  0x0801 0000 - 0x0801 FFFF
    FLASH_SECTOR_5 = 5,  //* 128 KB 0x0802 0000 - 0x0803 FFFF
    FLASH_SECTOR_6 = 6,  //* 128 KB 0x0804 0000 - 0x0805 FFFF
    FLASH_SECTOR_7 = 7,  //* 128 KB 0x0806 0000 - 0x0807 FFFF
} flash_sector_t;

typedef enum
{
    FLASH_PROGRAM_SIZE_BYTE = 0,    //* x8 programming
    FLASH_PROGRAM_SIZE_HALFWORD = 1,//* x16 programming
    FLASH_PROGRAM_SIZE_WORD = 2,    //* x32 programming
    FLASH_PROGRAM_SIZE_DOUBLEWORD = 3 //* x64 programming
} flash_program_size_t;
//****************************** define enum ********************************//
//---------------------------------------------------------------------------//
//******************************** macro ************************************//
//* Flash base addresses
#define FLASH_BASE_ADDR            0x08000000UL

//* Flash sector sizes
#define FLASH_SECTOR_SIZE_16K      (16 * 1024)
#define FLASH_SECTOR_SIZE_64K      (64 * 1024)
#define FLASH_SECTOR_SIZE_128K     (128 * 1024)

//* Flash unlock keys
#define FLASH_KEY1                 0x45670123UL
#define FLASH_KEY2                 0xCDEF89ABUL

//* Flash operation timeout
#define FLASH_TIMEOUT_VALUE        50000UL  //* 50ms in loops

//* Flash addresses for sectors
#define FLASH_SECTOR_0_ADDR        0x08000000UL
#define FLASH_SECTOR_1_ADDR        0x08004000UL
#define FLASH_SECTOR_2_ADDR        0x08008000UL
#define FLASH_SECTOR_3_ADDR        0x0800C000UL
#define FLASH_SECTOR_4_ADDR        0x08010000UL
#define FLASH_SECTOR_5_ADDR        0x08020000UL
#define FLASH_SECTOR_6_ADDR        0x08040000UL
#define FLASH_SECTOR_7_ADDR        0x08060000UL
//******************************** macro ************************************//
//---------------------------------------------------------------------------//
//******************************* struct ************************************//

typedef struct
{
    void (*delay_ms)(uint32_t ms);
} os_yield_t;

typedef struct
{
    void (*critical_enable)(void);
    void (*critical_disable)(void);
} critical_interface_t;

typedef struct inter_flash_driver inter_flash_driver_t;

typedef struct inter_flash_driver
{
    //* OS interface for delay
    os_yield_t* p_os_yield;
    //* Critical section interface
    critical_interface_t* p_critical;

    //* Core API functions
    in_flash_status_t (*pf_flash_init)(inter_flash_driver_t* p_flash);
    in_flash_status_t (*pf_flash_unlock)(inter_flash_driver_t* p_flash);
    in_flash_status_t (*pf_flash_lock)(inter_flash_driver_t* p_flash);
    in_flash_status_t (*pf_flash_erase_sector)(inter_flash_driver_t* p_flash,
                                                 flash_sector_t sector);
    in_flash_status_t (*pf_flash_mass_erase)(inter_flash_driver_t* p_flash);
    in_flash_status_t (*pf_flash_write)(inter_flash_driver_t* p_flash,
                                         uint32_t address,
                                         uint8_t* p_data,
                                         uint32_t len);
    in_flash_status_t (*pf_flash_read)(inter_flash_driver_t* p_flash,
                                        uint32_t address,
                                        uint8_t* p_data,
                                        uint32_t len);
    in_flash_status_t (*pf_flash_enable_write_protection)(inter_flash_driver_t* p_flash,
                                                           flash_sector_t sector);
    in_flash_status_t (*pf_flash_disable_write_protection)(inter_flash_driver_t* p_flash,
                                                             flash_sector_t sector);

} inter_flash_driver_t;

/**
 * @brief Instantiate Flash driver
 * @param p_flash Pointer to flash driver structure
 * @param p_os_yield Pointer to OS yield interface (delay function)
 * @param p_critical Pointer to critical section interface
 * @return in_flash_status_t
 */
in_flash_status_t flash_inst(inter_flash_driver_t* p_flash,
                             os_yield_t* p_os_yield,
                             critical_interface_t* p_critical);

#endif //__BOOT_FLASH_H
