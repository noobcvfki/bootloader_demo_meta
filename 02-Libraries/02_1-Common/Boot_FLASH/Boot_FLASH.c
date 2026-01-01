//
// Created by capting on 2025/12/26.
// Boot Flash Driver for STM32F411CEU6
// Using register-level operations (not HAL)
// STM32F411CEU6 Flash驱动程序实现 - 使用寄存器级操作（不使用HAL库）
//

#include "Boot_FLASH.h"
#include <stddef.h>

#include "stm32f4xx.h"
#include "stm32f411xe.h"

//*****************************************************************************//
//******************************** Includes *********************************//
//*****************************************************************************//
//*****************************************************************************//
//********************************* define **********************************//
//*****************************************************************************//
//*****************************************************************************//
// 日志配置宏定义
//*****************************************************************************//
#ifdef LOG_TAG
    #undef LOG_TAG
    #define LOG_TAG "boot_flash"  //* 设置日志标签
#else
    #define LOG_TAG "boot_flash"  //* 设置日志标签
#endif

#ifdef DEBUG
#undef DEBUG
#define DEBUG
#else
#define DEBUG
#endif

#undef DEBUG

//*****************************************************************************//
// 日志输出宏定义
//*****************************************************************************//
#ifdef DEBUG
    #define DEBUG_LOG(x,...)   log_d(x,##__VA_ARGS__)  //* 调试日志输出
    #define ERROR_LOG(x,...)   log_e(x,##__VA_ARGS__)  //* 错误日志输出
#else
    #define DEBUG_LOG(x,...)    do { (void)0; } while(0)  //* 调试日志（Release模式为空）
    #define ERROR_LOG(x,...)    do { (void)0; } while(0)  //* 错误日志（Release模式为空）
#endif

//*****************************************************************************//
// 参数检查宏定义
//*****************************************************************************//
#define NULL_CHECK(x) do{                                     \
                            if(NULL == x){                    \
                                ERROR_LOG("check null ptr");  \
                                goto NULL_ERROR;              \
                            }                                 \
                      }while (0)

#define RETURN_CHECK(x) do{                                   \
                            if(INFLASH_OK != x){              \
                                ERROR_LOG("function is ng");  \
                                goto RETURN_ERROR;            \
                            }                                 \
                         }while (0)

//*****************************************************************************//
// 临界区和延时宏定义
//*****************************************************************************//
#define CRITICAL_ENABLE()  p_flash->p_critical->critical_enable()  //* 进入临界区
#define CRITICAL_DISABLE() p_flash->p_critical->critical_disable() //* 退出临界区
#define DELAY_MS(ms)       p_flash->p_os_yield->delay_ms(ms)       //* 延时函数

//*****************************************************************************//
// Flash寄存器地址定义（来自STM32F4xx.h）
//*****************************************************************************//
#define FLASH_REG_BASE          0x40023C00UL  //* Flash寄存器基地址
#define FLASH_KEYR              (*((volatile uint32_t*)(FLASH_REG_BASE + 0x04UL)))  //* Flash密钥寄存器
#define FLASH_SR                (*((volatile uint32_t*)(FLASH_REG_BASE + 0x0CUL)))  //* Flash状态寄存器
#define FLASH_CR                (*((volatile uint32_t*)(FLASH_REG_BASE + 0x10UL)))  //* Flash控制寄存器
#define FLASH_OPTCR             (*((volatile uint32_t*)(FLASH_REG_BASE + 0x14UL)))  //* Flash选项控制寄存器
#define FLASH_ACR               (*((volatile uint32_t*)(FLASH_REG_BASE + 0x00UL)))  //* Flash访问控制寄存器

//*****************************************************************************//
// Flash状态标志宏定义
//*****************************************************************************//
#define FLASH_SR_ALL_ERRORS     (FLASH_SR_OPERR | FLASH_SR_WRPERR | FLASH_SR_PGAERR | FLASH_SR_PGPERR | FLASH_SR_PGSERR)  //* 所有错误标志位

#define FLASH_IS_LOCKED()       (FLASH_CR & FLASH_CR_LOCK)  //* 检查Flash是否锁定
#define FLASH_IS_BUSY()         (FLASH_SR & FLASH_SR_BSY)   //* 检查Flash是否忙
//*****************************************************************************//
//********************************* define **********************************//
//*****************************************************************************//
//*****************************************************************************//
//******************************** Function *********************************//
//*****************************************************************************//

/**
 * @brief 清除所有Flash错误标志
 * @note 通过向状态寄存器写入1来清除相应的错误标志位
 */
static void flash_clear_errors(void)
{
    FLASH_SR |= FLASH_SR_ALL_ERRORS;  //* 清除所有错误标志
}

/**
 * @brief 等待Flash操作完成
 * @param p_flash Flash驱动结构体指针
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK Flash操作完成且无错误
 * @retval INFLASH_ERRORTIMEOUT 等待超时
 * @retval INFLASH_ERROR Flash操作发生错误
 * @note 使用轮询方式等待Flash忙标志清除，同时检查超时和错误标志
 */
static in_flash_status_t flash_wait_ready(inter_flash_driver_t* p_flash)
{
    uint32_t timeout = FLASH_TIMEOUT_VALUE;  //* 初始化超时计数器

    //* 等待Flash忙标志清除（BSY位为0）
    while (FLASH_IS_BUSY() && (timeout > 0))
    {
        timeout--;  //* 超时计数递减
    }

    //* 检查是否超时
    if (timeout == 0)
    {
        ERROR_LOG("flash wait timeout");
        return INFLASH_ERRORTIMEOUT;
    }

    //* 检查是否有错误标志
    if (FLASH_SR & FLASH_SR_ALL_ERRORS)
    {
        ERROR_LOG("flash error flags: 0x%08X", FLASH_SR);
        return INFLASH_ERROR;
    }

    return INFLASH_OK;  //* 操作成功完成
}

/**
 * @brief 解锁Flash控制寄存器
 * @param p_flash Flash驱动结构体指针
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 解锁成功
 * @retval INFLASH_ERROR 解锁失败
 * @retval INFLASH_ERRORPARAMETER 参数错误
 * @note 必须按顺序写入KEY1和KEY2两个密钥才能解锁Flash
 */
static in_flash_status_t flash_unlock(inter_flash_driver_t* p_flash)
{
    NULL_CHECK(p_flash);

    //* 检查Flash是否已经解锁
    if (!FLASH_IS_LOCKED())
    {
        DEBUG_LOG("flash already unlocked");
        return INFLASH_OK;
    }

    //* 在临界区内写入解锁密钥（防止中断干扰）
    CRITICAL_ENABLE();
    FLASH_KEYR = FLASH_KEY1;  //* 写入密钥1
    FLASH_KEYR = FLASH_KEY2;  //* 写入密钥2
    CRITICAL_DISABLE();

    //* 验证解锁是否成功
    if (FLASH_IS_LOCKED())
    {
        ERROR_LOG("flash unlock failed");
        return INFLASH_ERROR;
    }

    DEBUG_LOG("flash unlock success");
    return INFLASH_OK;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief 锁定Flash控制寄存器
 * @param p_flash Flash驱动结构体指针
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 锁定成功
 * @retval INFLASH_ERRORPARAMETER 参数错误
 * @note 锁定后无法进行写入和擦除操作，直到重新解锁
 */
static in_flash_status_t flash_lock(inter_flash_driver_t* p_flash)
{
    NULL_CHECK(p_flash);

    //* 在临界区内设置LOCK位（防止中断干扰）
    CRITICAL_ENABLE();
    FLASH_CR |= FLASH_CR_LOCK;  //* 设置LOCK位
    CRITICAL_DISABLE();

    DEBUG_LOG("flash lock success");
    return INFLASH_OK;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief 擦除指定的Flash扇区
 * @param p_flash Flash驱动结构体指针
 * @param sector 要擦除的扇区号（0-7）
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 擦除成功
 * @retval INFLASH_ERROR 擦除失败
 * @retval INFLASH_ERRORTIMEOUT 擦除超时
 * @retval INFLASH_ERRORPARAMETER 参数错误
 * @note 擦除操作会将扇区所有数据置为0xFF，必须先解锁Flash
 */
static in_flash_status_t flash_erase_sector(inter_flash_driver_t* p_flash,
                                             flash_sector_t sector)
{
    in_flash_status_t ret = INFLASH_OK;

    NULL_CHECK(p_flash);

    //* 检查扇区号是否有效
    if (sector > FLASH_SECTOR_7)
    {
        ERROR_LOG("invalid sector number: %d", sector);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("erase sector %d start", sector);

    //* 等待Flash准备就绪
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* 清除错误标志
    flash_clear_errors();

    //* 设置扇区擦除模式并选择扇区
    FLASH_CR &= ~FLASH_CR_MER;            //* 清除批量擦除位
    FLASH_CR |= FLASH_CR_SER;             //* 设置扇区擦除位
    FLASH_CR &= ~FLASH_CR_SNB_Msk;        //* 清除扇区选择位
    FLASH_CR |= ((uint32_t)sector << FLASH_CR_SNB_Pos);  //* 设置要擦除的扇区号

    //* 启动擦除操作
    FLASH_CR |= FLASH_CR_STRT;            //* 设置启动位
    CRITICAL_DISABLE();

    //* 等待擦除操作完成
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* 清除扇区擦除位
    FLASH_CR &= ~FLASH_CR_SER;
    CRITICAL_DISABLE();

    DEBUG_LOG("erase sector %d success", sector);
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("erase sector %d failed", sector);
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief 批量擦除所有Flash扇区
 * @param p_flash Flash驱动结构体指针
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 批量擦除成功
 * @retval INFLASH_ERROR 批量擦除失败
 * @retval INFLASH_ERRORTIMEOUT 批量擦除超时
 * @retval INFLASH_ERRORPARAMETER 参数错误
 * @warning 此操作会擦除整个Flash存储器，请谨慎使用！
 * @note 擦除时间较长（约几秒），建议在Bootloader阶段使用
 */
static in_flash_status_t flash_mass_erase(inter_flash_driver_t* p_flash)
{
    in_flash_status_t ret = INFLASH_OK;

    NULL_CHECK(p_flash);

    DEBUG_LOG("mass erase start");

    //* 等待Flash准备就绪
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* 清除错误标志
    flash_clear_errors();

    //* 设置批量擦除模式
    FLASH_CR &= ~FLASH_CR_SER;  //* 清除扇区擦除位
    FLASH_CR |= FLASH_CR_MER;   //* 设置批量擦除位

    //* 启动批量擦除
    FLASH_CR |= FLASH_CR_STRT;  //* 设置启动位
    CRITICAL_DISABLE();

    //* 等待批量擦除完成
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* 清除批量擦除位
    FLASH_CR &= ~FLASH_CR_MER;
    CRITICAL_DISABLE();

    DEBUG_LOG("mass erase success");
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("mass erase failed");
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief 向Flash写入数据
 * @param p_flash Flash驱动结构体指针
 * @param address 目标地址（必须字对齐，即4字节对齐）
 * @param p_data 数据缓冲区指针
 * @param len 数据长度（字节）
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 写入成功
 * @retval INFLASH_ERROR 写入失败
 * @retval INFLASH_ERRORTIMEOUT 写入超时
 * @retval INFLASH_ERRORPARAMETER 参数错误
 * @note 
 *   - 使用字编程（32位）方式
 *   - 写入前必须先擦除目标区域（Flash只能从1编程为0）
 *   - 地址必须字对齐（address % 4 == 0）
 */
static in_flash_status_t flash_write(inter_flash_driver_t* p_flash,
                                     uint32_t address,
                                     uint8_t* p_data,
                                     uint32_t len)
{
    in_flash_status_t ret = INFLASH_OK;
    uint32_t i;
    uint32_t* p_dest = (uint32_t*)address;  //* 目标地址（字指针）
    uint32_t* p_src = (uint32_t*)p_data;    //* 源数据（字指针）
    uint32_t word_count = (len + 3) / 4;    //* 计算需要写入的字数（向上取整）

    NULL_CHECK(p_flash);
    NULL_CHECK(p_data);

    //* 检查数据长度
    if (0 == len)
    {
        ERROR_LOG("input len is 0");
        return INFLASH_ERRORPARAMETER;
    }

    //* 检查地址是否在Flash存储范围内（STM32F411CEU6有512KB Flash）
    if (address < FLASH_BASE_ADDR || address > (FLASH_BASE_ADDR + 512 * 1024))
    {
        ERROR_LOG("invalid flash address: 0x%08X", address);
        return INFLASH_ERRORPARAMETER;
    }

    //* 检查地址是否字对齐
    if (address & 0x3)
    {
        ERROR_LOG("address not word-aligned: 0x%08X", address);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("flash write to 0x%08X, len %d bytes", address, len);

    //* 等待Flash准备就绪
    ret = flash_wait_ready(p_flash);

    CRITICAL_ENABLE();
    //* 清除错误标志
    flash_clear_errors();

    //* 设置编程模式为字编程（32位）
    FLASH_CR &= ~FLASH_CR_PSIZE_Msk;  //* 清除编程大小位
    FLASH_CR |= (FLASH_PROGRAM_SIZE_WORD << FLASH_CR_PSIZE_Pos);  //* 设置为字编程

    //* 启用编程
    FLASH_CR |= FLASH_CR_PG;  //* 设置编程位
    CRITICAL_DISABLE();

    //* 逐字写入数据
    for (i = 0; i < word_count; i++)
    {
        p_dest[i] = p_src[i];  //* 直接赋值写入（会触发Flash编程）

        //* 等待编程完成
        ret = flash_wait_ready(p_flash);
        if (INFLASH_OK != ret)
        {
            ERROR_LOG("flash write failed at word %d", i);
            goto WRITE_ERROR;
        }
    }

    CRITICAL_ENABLE();
    //* 禁用编程
    FLASH_CR &= ~FLASH_CR_PG;  //* 清除编程位
    CRITICAL_DISABLE();

    DEBUG_LOG("flash write success");
    return ret;

WRITE_ERROR:
    CRITICAL_DISABLE();
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief 从Flash读取数据
 * @param p_flash Flash驱动结构体指针
 * @param address 源地址
 * @param p_data 数据缓冲区指针
 * @param len 数据长度（字节）
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 读取成功
 * @retval INFLASH_ERRORPARAMETER 参数错误
 * @note Flash可以直接像普通内存一样读取，无需特殊操作
 */
static in_flash_status_t flash_read(inter_flash_driver_t* p_flash,
                                    uint32_t address,
                                    uint8_t* p_data,
                                    uint32_t len)
{
    uint8_t* p_src = (uint8_t*)address;  //* 源地址（字节指针）
    uint32_t i;

    NULL_CHECK(p_flash);
    NULL_CHECK(p_data);

    //* 检查数据长度
    if (0 == len)
    {
        ERROR_LOG("input len is 0");
        return INFLASH_ERRORPARAMETER;
    }

    //* 检查地址是否在Flash存储范围内
    if (address < FLASH_BASE_ADDR || address > (FLASH_BASE_ADDR + 512 * 1024))
    {
        ERROR_LOG("invalid flash address: 0x%08X", address);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("flash read from 0x%08X, len %d bytes", address, len);

    //* 直接内存访问 - Flash可以像普通内存一样读取
    for (i = 0; i < len; i++)
    {
        p_data[i] = p_src[i];  //* 逐字节复制数据
    }

    DEBUG_LOG("flash read success");
    return INFLASH_OK;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief 启用指定扇区的写保护
 * @param p_flash Flash驱动结构体指针
 * @param sector 要保护的扇区号（0-7）
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 写保护启用成功
 * @retval INFLASH_ERROR 写保护启用失败
 * @retval INFLASH_ERRORTIMEOUT 操作超时
 * @retval INFLASH_ERRORPARAMETER 参数错误
 * @note 写保护启用后，该扇区将无法被擦除或编程，除非重新加载选项字节
 */
static in_flash_status_t flash_enable_write_protection(inter_flash_driver_t* p_flash,
                                                         flash_sector_t sector)
{
    in_flash_status_t ret = INFLASH_OK;
    uint32_t optcr_value;

    NULL_CHECK(p_flash);

    //* 检查扇区号是否有效
    if (sector > FLASH_SECTOR_7)
    {
        ERROR_LOG("invalid sector number: %d", sector);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("enable write protection for sector %d", sector);

    //* 等待Flash准备就绪
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* 解锁选项字节
    FLASH_OPTCR &= ~FLASH_OPTCR_OPTLOCK;

    //* 等待选项解锁完成
    while (FLASH_OPTCR & FLASH_OPTCR_OPTLOCK)
    {
        asm("nop");  //* 等待OPTLOCK位清零
    }

    //* 清除该扇区的nWRP位（启用写保护）
    optcr_value = FLASH_OPTCR;
    optcr_value &= ~(1UL << (FLASH_OPTCR_nWRP_Pos + sector));  //* 清除对应的写保护位

    //* 写入新的选项配置
    FLASH_OPTCR = optcr_value;

    //* 启动选项编程
    FLASH_OPTCR |= FLASH_OPTCR_OPTSTRT;  //* 设置选项启动位
    CRITICAL_DISABLE();

    //* 等待操作完成
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    DEBUG_LOG("write protection enabled for sector %d", sector);
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("enable write protection failed for sector %d", sector);
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief 禁用指定扇区的写保护
 * @param p_flash Flash驱动结构体指针
 * @param sector 要取消保护的扇区号（0-7）
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 写保护禁用成功
 * @retval INFLASH_ERROR 写保护禁用失败
 * @retval INFLASH_ERRORTIMEOUT 操作超时
 * @retval INFLASH_ERRORPARAMETER 参数错误
 * @note 写保护禁用后，该扇区可以正常进行擦除和编程操作
 */
static in_flash_status_t flash_disable_write_protection(inter_flash_driver_t* p_flash,
                                                           flash_sector_t sector)
{
    in_flash_status_t ret = INFLASH_OK;
    uint32_t optcr_value;

    NULL_CHECK(p_flash);

    //* 检查扇区号是否有效
    if (sector > FLASH_SECTOR_7)
    {
        ERROR_LOG("invalid sector number: %d", sector);
        return INFLASH_ERRORPARAMETER;
    }

    DEBUG_LOG("disable write protection for sector %d", sector);

    //* 等待Flash准备就绪
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* 解锁选项字节
    FLASH_OPTCR &= ~FLASH_OPTCR_OPTLOCK;

    //* 等待选项解锁完成
    while (FLASH_OPTCR & FLASH_OPTCR_OPTLOCK)
    {
        asm("nop");  //* 等待OPTLOCK位清零
    }

    //* 设置该扇区的nWRP位（禁用写保护）
    optcr_value = FLASH_OPTCR;
    optcr_value |= (1UL << (FLASH_OPTCR_nWRP_Pos + sector));  //* 设置对应的写保护位

    //* 写入新的选项配置
    FLASH_OPTCR = optcr_value;

    //* 启动选项编程
    FLASH_OPTCR |= FLASH_OPTCR_OPTSTRT;  //* 设置选项启动位
    CRITICAL_DISABLE();

    //* 等待操作完成
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    DEBUG_LOG("write protection disabled for sector %d", sector);
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("disable write protection failed for sector %d", sector);
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief 初始化Flash驱动（配置延迟和预取）
 * @param p_flash Flash驱动结构体指针
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 初始化成功
 * @retval INFLASH_ERROR 初始化失败
 * @retval INFLASH_ERRORPARAMETER 参数错误
 * @note 
 *   - 配置Flash延迟以匹配系统时钟频率（100MHz需要5个等待周期）
 *   - 启用预取和缓存以提高性能
 *   - 必须在增加系统时钟之前配置Flash延迟
 */
static in_flash_status_t flash_init(inter_flash_driver_t* p_flash)
{
    in_flash_status_t ret = INFLASH_OK;

    NULL_CHECK(p_flash);

    DEBUG_LOG("flash init start");

    //* 等待Flash准备就绪
    ret = flash_wait_ready(p_flash);
    RETURN_CHECK(ret);

    CRITICAL_ENABLE();
    //* 配置Flash延迟为5个等待周期（适用于100MHz系统时钟）
    FLASH_ACR &= ~FLASH_ACR_LATENCY_Msk;  //* 清除延迟位
    FLASH_ACR |= (5UL << FLASH_ACR_LATENCY_Pos);  //* 设置为5个等待周期

    //* 启用预取功能
    FLASH_ACR |= FLASH_ACR_PRFTEN;  //* 设置预取使能位

    //* 启用指令缓存
    FLASH_ACR |= FLASH_ACR_ICEN;  //* 设置指令缓存使能位

    //* 启用数据缓存
    FLASH_ACR |= FLASH_ACR_DCEN;  //* 设置数据缓存使能位
    CRITICAL_DISABLE();

    DEBUG_LOG("flash init success");
    return ret;

RETURN_ERROR:
    CRITICAL_DISABLE();
    ERROR_LOG("flash init failed");
    return ret;

NULL_ERROR:
    return INFLASH_ERRORPARAMETER;
}

/**
 * @brief 实例化Flash驱动程序
 * @param p_flash Flash驱动结构体指针
 * @param p_os_yield OS让步接口指针（用于延时）
 * @param p_critical 临界区接口指针（用于中断保护）
 * @return in_flash_status_t 操作状态码
 * @retval INFLASH_OK 实例化成功
 * @retval INFLASH_ERROR 实例化失败
 * @note 
 *   - 初始化驱动结构体并分配函数指针
 *   - 验证所有接口指针的有效性
 *   - 自动调用flash_init完成Flash硬件初始化
 * @details 使用示例：
 *   @code
 *   inter_flash_driver_t flash_driver;
 *   os_yield_t os_yield = { .delay_ms = HAL_Delay };
 *   critical_interface_t critical = { .critical_enable = __disable_irq, .critical_disable = __enable_irq };
 *   flash_inst(&flash_driver, &os_yield, &critical);
 *   @endcode
 */
in_flash_status_t flash_inst(inter_flash_driver_t* p_flash,
                             os_yield_t* p_os_yield,
                             critical_interface_t* p_critical)
{
    in_flash_status_t ret = INFLASH_OK;

    DEBUG_LOG("=============flash inst start==========");

    //* 参数有效性检查
    NULL_CHECK(p_flash);
    NULL_CHECK(p_os_yield);
    NULL_CHECK(p_os_yield->delay_ms);  //* 检查延时函数指针
    NULL_CHECK(p_critical);
    NULL_CHECK(p_critical->critical_enable);   //* 检查临界区进入函数指针
    NULL_CHECK(p_critical->critical_disable);  //* 检查临界区退出函数指针

    //* 初始化驱动结构体 - 保存接口指针
    p_flash->p_os_yield = p_os_yield;      //* 保存OS接口
    p_flash->p_critical = p_critical;      //* 保存临界区接口

    //* 分配函数指针 - 绑定所有Flash操作API
    p_flash->pf_flash_init = flash_init;                                    //* 初始化函数
    p_flash->pf_flash_unlock = flash_unlock;                                //* 解锁函数
    p_flash->pf_flash_lock = flash_lock;                                    //* 锁定函数
    p_flash->pf_flash_erase_sector = flash_erase_sector;                    //* 扇区擦除函数
    p_flash->pf_flash_mass_erase = flash_mass_erase;                        //* 批量擦除函数
    p_flash->pf_flash_write = flash_write;                                  //* 写入函数
    p_flash->pf_flash_read = flash_read;                                    //* 读取函数
    p_flash->pf_flash_enable_write_protection = flash_enable_write_protection;    //* 启用写保护函数
    p_flash->pf_flash_disable_write_protection = flash_disable_write_protection;  //* 禁用写保护函数

    //* 初始化Flash硬件（配置延迟和缓存）
    ret = flash_init(p_flash);
    if (INFLASH_OK != ret)
    {
        ERROR_LOG("flash init is ng");
        return ret;
    }

    DEBUG_LOG("======flash inst is end=========");
    return ret;

NULL_ERROR:
    ERROR_LOG("flash inst check null ptr");
    return INFLASH_ERROR;
}
