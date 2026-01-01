//
// Created by capting on 2025/12/26.
// Boot Flash Driver for STM32F411CEU6
// Using register-level operations (not HAL)
// STM32F411CEU6 Flash驱动程序 - 使用寄存器级操作（不使用HAL库）
//

#ifndef __BOOT_FLASH_H
#define __BOOT_FLASH_H

//*****************************************************************************//
//******************************** Includes *********************************//
//*****************************************************************************//
#include <stdint.h>
//*****************************************************************************//
//******************************** Includes *********************************//
//*****************************************************************************//
//*****************************************************************************//
//****************************** define enum ********************************//
//*****************************************************************************//

/**
 * @brief Flash操作状态枚举
 * @note 用于标识Flash操作的执行结果状态
 */
typedef enum
{
    INFLASH_OK             = 0,          //* 操作执行成功
    INFLASH_ERROR          = 1,          //* 无匹配场景的运行时错误
    INFLASH_ERRORTIMEOUT   = 2,          //* 操作超时失败
    INFLASH_ERRORRESOURCE  = 3,          //* 资源不可用
    INFLASH_ERRORPARAMETER = 4,          //* 参数错误
    INFLASH_ERRORNOMEMORY  = 5,          //* 内存不足
    INFLASH_ERRORISR       = 6,          //* 不允许在ISR（中断服务程序）上下文使用
    INFLASH_BUSY           = 7,          //* Flash忙
    INFLASH_ERRORWRITE     = 8,          //* 写操作错误
    INFLASH_ERRORERASE     = 9,          //* 擦除操作错误
    INFLASH_RESERVED       = 0x7FFFFFFF  //* 保留（预留）
} in_flash_status_t;

/**
 * @brief Flash扇区枚举
 * @note STM32F411CEU6共有8个扇区，大小分别为16KB/64KB/128KB
 * @details
 *   - 扇区0-3: 每个16KB (用于Bootloader或关键数据)
 *   - 扇区4: 64KB
 *   - 扇区5-7: 每个128KB (用于应用程序存储)
 */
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

/**
 * @brief Flash编程大小枚举
 * @note STM32F4支持多种编程宽度，本驱动使用字编程（32位）
 */
typedef enum
{
    FLASH_PROGRAM_SIZE_BYTE = 0,    //* x8 编程（字节）
    FLASH_PROGRAM_SIZE_HALFWORD = 1,//* x16 编程（半字）
    FLASH_PROGRAM_SIZE_WORD = 2,    //* x32 编程（字）- 本驱动使用
    FLASH_PROGRAM_SIZE_DOUBLEWORD = 3 //* x64 编程（双字）
} flash_program_size_t;
//*****************************************************************************//
//****************************** define enum ********************************//
//*****************************************************************************//
//*****************************************************************************//
//******************************** macro ************************************//
//*****************************************************************************//
//*****************************************************************************//
// Flash基础地址定义
//*****************************************************************************//
#define FLASH_BASE_ADDR            0x08000000UL  //* Flash存储器起始地址

//*****************************************************************************//
// Flash扇区大小定义
//*****************************************************************************//
#define FLASH_SECTOR_SIZE_16K      (16 * 1024)   //* 16KB扇区大小
#define FLASH_SECTOR_SIZE_64K      (64 * 1024)   //* 64KB扇区大小
#define FLASH_SECTOR_SIZE_128K     (128 * 1024)  //* 128KB扇区大小

//*****************************************************************************//
// Flash解锁密钥
//*****************************************************************************//
#define FLASH_KEY1                 0x45670123UL  //* Flash解锁密钥1（必须按顺序写入）
#define FLASH_KEY2                 0xCDEF89ABUL  //* Flash解锁密钥2（必须按顺序写入）

//*****************************************************************************//
// Flash操作超时配置
//*****************************************************************************//
#define FLASH_TIMEOUT_VALUE        50000UL       //* 操作超时值（循环次数，约50ms）

//*****************************************************************************//
// Flash扇区起始地址定义
//*****************************************************************************//
#define FLASH_SECTOR_0_ADDR        0x08000000UL  //* 扇区0起始地址
#define FLASH_SECTOR_1_ADDR        0x08004000UL  //* 扇区1起始地址
#define FLASH_SECTOR_2_ADDR        0x08008000UL  //* 扇区2起始地址
#define FLASH_SECTOR_3_ADDR        0x0800C000UL  //* 扇区3起始地址
#define FLASH_SECTOR_4_ADDR        0x08010000UL  //* 扇区4起始地址
#define FLASH_SECTOR_5_ADDR        0x08020000UL  //* 扇区5起始地址
#define FLASH_SECTOR_6_ADDR        0x08040000UL  //* 扇区6起始地址
#define FLASH_SECTOR_7_ADDR        0x08060000UL  //* 扇区7起始地址

//*****************************************************************************//
//******************************** macro ************************************//
//*****************************************************************************//
//*****************************************************************************//
//******************************* struct ************************************//
//*****************************************************************************//

/**
 * @brief OS让步接口结构体
 * @note 用于在不同RTOS环境下提供延时功能
 */
typedef struct
{
    void (*delay_ms)(uint32_t ms);  //* 延时函数指针（毫秒）
} os_yield_t;

/**
 * @brief 临界区接口结构体
 * @note 用于保护Flash操作的原子性，防止中断干扰
 */
typedef struct
{
    void (*critical_enable)(void);   //* 进入临界区（禁用中断）
    void (*critical_disable)(void);  //* 退出临界区（恢复中断）
} critical_interface_t;

//*****************************************************************************//
// Flash驱动结构体前置声明
//*****************************************************************************//
typedef struct inter_flash_driver inter_flash_driver_t;

/**
 * @brief Flash驱动程序结构体
 * @note 采用函数指针方式实现接口，便于测试和移植
 * @details
 *   包含：
 *   - OS和临界区接口指针
 *   - Flash操作的核心API函数指针
 *   - 支持读写、擦除、写保护等完整功能
 */
typedef struct inter_flash_driver
{
    //* OS接口指针 - 用于延时操作
    os_yield_t* p_os_yield;
    
    //* 临界区接口指针 - 用于保护Flash操作的原子性
    critical_interface_t* p_critical;

    //* 核心API函数指针 - Flash初始化
    in_flash_status_t (*pf_flash_init)(inter_flash_driver_t* p_flash);
    
    //* 解锁Flash控制寄存器
    in_flash_status_t (*pf_flash_unlock)(inter_flash_driver_t* p_flash);
    
    //* 锁定Flash控制寄存器
    in_flash_status_t (*pf_flash_lock)(inter_flash_driver_t* p_flash);
    
    //* 擦除指定扇区
    in_flash_status_t (*pf_flash_erase_sector)(inter_flash_driver_t* p_flash,
                                                 flash_sector_t sector);
    
    //* 批量擦除所有扇区
    in_flash_status_t (*pf_flash_mass_erase)(inter_flash_driver_t* p_flash);
    
    //* 向Flash写入数据
    in_flash_status_t (*pf_flash_write)(inter_flash_driver_t* p_flash,
                                         uint32_t address,
                                         uint8_t* p_data,
                                         uint32_t len);
    
    //* 从Flash读取数据
    in_flash_status_t (*pf_flash_read)(inter_flash_driver_t* p_flash,
                                        uint32_t address,
                                        uint8_t* p_data,
                                        uint32_t len);
    
    //* 启用写保护
    in_flash_status_t (*pf_flash_enable_write_protection)(inter_flash_driver_t* p_flash,
                                                           flash_sector_t sector);
    
    //* 禁用写保护
    in_flash_status_t (*pf_flash_disable_write_protection)(inter_flash_driver_t* p_flash,
                                                             flash_sector_t sector);

} inter_flash_driver_t;

/**
 * @brief 实例化Flash驱动程序
 * @note 初始化Flash驱动并分配函数指针
 * @param p_flash Flash驱动结构体指针
 * @param p_os_yield OS让步接口指针（延时函数）
 * @param p_critical 临界区接口指针（中断保护）
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 初始化成功
 * @retval INFLASH_ERROR 初始化失败
 */
in_flash_status_t flash_inst(inter_flash_driver_t* p_flash,
                             os_yield_t* p_os_yield,
                             critical_interface_t* p_critical);

#endif //__BOOT_FLASH_H
