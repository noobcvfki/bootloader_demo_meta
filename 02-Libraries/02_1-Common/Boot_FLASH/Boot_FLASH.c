#include "Boot_FLASH.h"  // 仅包含头文件，避免重复包含HAL定义

/**
 * @brief  解锁FLASH（复用HAL的解锁密钥宏）
 * @retval 0-成功，1-失败
 */
uint8_t Boot_FLASH_Unlock(void)
{
    // 检查是否已解锁
    if((FLASH->CR & FLASH_CR_LOCK) == 0) return 0;

    // 写入标准解锁密钥（HAL宏定义）
    FLASH->KEYR = FLASH_KEY1;
    FLASH->KEYR = FLASH_KEY2;

    // 验证解锁结果
    return (FLASH->CR & FLASH_CR_LOCK) ? 1 : 0;
}

/**
 * @brief  锁定FLASH
 * @retval 无
 */
void Boot_FLASH_Lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

/**
 * @brief  等待FLASH操作完成（极简版）
 * @retval 0-完成，1-出错
 */
static uint8_t FLASH_WaitDone(void)
{
    // 等待忙标志清除
    while(__HAL_FLASH_GET_FLAG(FLASH_FLAG_BSY) != RESET);

    // 检查所有错误标志
    uint32_t err_flags = FLASH_FLAG_PGSERR | FLASH_FLAG_PGPERR |
                         FLASH_FLAG_PGAERR | FLASH_FLAG_WRPERR | FLASH_FLAG_OPERR;
    if(__HAL_FLASH_GET_FLAG(err_flags) != RESET)
    {
        __HAL_FLASH_CLEAR_FLAG(err_flags);  // 清除错误标志
        return 1;
    }

    // 清除操作完成标志
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP);
    return 0;
}

/**
 * @brief  擦除单个扇区（STM32F411xE适配）
 * @param  sector 扇区编号（FLASH_SECTOR_0 ~ FLASH_SECTOR_7）
 * @retval 0-成功，1-失败
 */
uint8_t Boot_FLASH_EraseSector(uint32_t sector)
{
    uint8_t ret = 1;

    // 校验扇区范围
    if(sector > FLASH_MAX_SECTOR) return 1;

    // 解锁FLASH
    if(Boot_FLASH_Unlock() != 0) return 1;

    // 等待上一次操作完成
    if(FLASH_WaitDone() != 0) goto __EXIT;

    // 配置扇区擦除（修正PSIZE宏：使用HAL标准32位宽度）
    FLASH->CR &= ~(FLASH_CR_SNB | FLASH_CR_MER | FLASH_CR_PSIZE);
    FLASH->CR |= FLASH_CR_SER | (sector << POSITION_VAL(FLASH_CR_SNB));
    FLASH->CR |= FLASH_CR_PSIZE_1;  // PSIZE=32位（适配3.3V电压）

    // 触发擦除
    FLASH->CR |= FLASH_CR_STRT;

    // 等待擦除完成
    ret = FLASH_WaitDone();

    // 关闭扇区擦除使能
    FLASH->CR &= ~FLASH_CR_SER;

__EXIT:
    Boot_FLASH_Lock();
    return ret;
}

/**
 * @brief  批量擦除多个连续扇区
 * @param  start_sector 起始扇区
 * @param  end_sector   结束扇区
 * @retval 0-成功，1-失败
 */
uint8_t Boot_FLASH_EraseMultiSector(uint32_t start_sector, uint32_t end_sector)
{
    uint8_t ret = 1;
    uint32_t sector;

    // 校验扇区范围（保护BootLoader区域）
    if(start_sector <= BOOT_LOADER_SECTOR || end_sector > FLASH_MAX_SECTOR || start_sector > end_sector)
        return 1;

    // 解锁FLASH
    if(Boot_FLASH_Unlock() != 0) return 1;

    // 逐个擦除扇区
    for(sector = start_sector; sector <= end_sector; sector++)
    {
        if(FLASH_WaitDone() != 0) goto __EXIT;

        // 配置扇区擦除
        FLASH->CR &= ~(FLASH_CR_SNB | FLASH_CR_MER | FLASH_CR_PSIZE);
        FLASH->CR |= FLASH_CR_SER | (sector << POSITION_VAL(FLASH_CR_SNB));
        FLASH->CR |= FLASH_CR_PSIZE_1;

        // 触发擦除
        FLASH->CR |= FLASH_CR_STRT;

        // 等待擦除完成
        if(FLASH_WaitDone() != 0) goto __EXIT;

        // 关闭扇区擦除使能
        FLASH->CR &= ~FLASH_CR_SER;
    }

    ret = 0;

__EXIT:
    Boot_FLASH_Lock();
    return ret;
}

/**
 * @brief  获取地址对应的扇区编号
 * @param  addr FLASH地址（0x08000000 ~ 0x080FFFFF）
 * @retval 扇区编号（FLASH_SECTOR_0 ~ FLASH_SECTOR_7）
 */
uint32_t Boot_FLASH_GetSector(uint32_t addr)
{
    uint32_t sector = 0;
    uint32_t flash_addr = addr - FLASH_BASE;  // 相对FLASH基地址的偏移

    if(flash_addr < 16384)        sector = FLASH_SECTOR_0;  // 0-16KB
    else if(flash_addr < 32768)   sector = FLASH_SECTOR_1;  // 16-32KB
    else if(flash_addr < 49152)   sector = FLASH_SECTOR_2;  // 32-48KB
    else if(flash_addr < 65536)   sector = FLASH_SECTOR_3;  // 48-64KB
    else if(flash_addr < 131072)  sector = FLASH_SECTOR_4;  // 64-128KB
    else if(flash_addr < 262144)  sector = FLASH_SECTOR_5;  // 128-256KB
    else if(flash_addr < 393216)  sector = FLASH_SECTOR_6;  // 256-384KB
    else if(flash_addr <= 1048576) sector = FLASH_SECTOR_7; // 384-1024KB

    return sector;
}

/**
 * @brief  批量写入固件（支持32位/8位混合写入）
 * @param  start_addr 起始地址（必须是字对齐，如APP_FLASH_BASE）
 * @param  fw_data    固件数据缓冲区
 * @param  fw_len     固件长度（字节）
 * @retval 0-成功，1-失败
 */
uint8_t Boot_FLASH_WriteFirmware(uint32_t start_addr, const uint8_t *fw_data, uint32_t fw_len)
{
    uint32_t addr = start_addr;
    uint32_t i = 0;
    uint32_t word_data;

    // 校验参数有效性
    if(fw_data == NULL || fw_len == 0 || addr < APP_FLASH_BASE || addr > (FLASH_BASE + 1048575))
        return 1;

    // 解锁FLASH
    if(Boot_FLASH_Unlock() != 0) return 1;

    // 优先按32位（WORD）写入（效率更高）
    while(i + 3 < fw_len)
    {
        if(FLASH_WaitDone() != 0) goto __EXIT;

        // 小端模式拼接4字节为32位数据
        word_data = (uint32_t)fw_data[i] |
                    (uint32_t)fw_data[i+1] << 8 |
                    (uint32_t)fw_data[i+2] << 16 |
                    (uint32_t)fw_data[i+3] << 24;

        // 配置32位写入（修正：使用HAL标准PSIZE宏）
        FLASH->CR &= ~(FLASH_CR_PSIZE | FLASH_CR_PG);
        FLASH->CR |= FLASH_CR_PSIZE_1 | FLASH_CR_PG;  // 32位写入

        // 写入数据（必须按字地址写入）
        *(__IO uint32_t*)addr = word_data;

        // 等待写入完成
        if(FLASH_WaitDone() != 0) goto __EXIT;

        addr += 4;
        i += 4;
    }

    // 处理剩余1~3字节（按字节写入）
    while(i < fw_len)
    {
        if(FLASH_WaitDone() != 0) goto __EXIT;

        // 配置8位写入（修正：使用HAL标准PSIZE宏）
        FLASH->CR &= ~(FLASH_CR_PSIZE | FLASH_CR_PG);
        FLASH->CR |= FLASH_CR_PSIZE_0 | FLASH_CR_PG;  // 8位写入

        // 写入1字节
        *(__IO uint8_t*)addr = fw_data[i];

        // 等待完成
        if(FLASH_WaitDone() != 0) goto __EXIT;

        addr += 1;
        i += 1;
    }

    // 关闭编程模式
    FLASH->CR &= ~FLASH_CR_PG;
    Boot_FLASH_Lock();
    return 0;

__EXIT:
    // 异常退出：关闭编程模式+锁定
    FLASH->CR &= ~FLASH_CR_PG;
    Boot_FLASH_Lock();
    return 1;
}

/**
 * @brief  校验固件（逐字节对比）
 * @param  start_addr 起始地址
 * @param  fw_data    原固件数据
 * @param  fw_len     固件长度
 * @retval 0-通过，1-失败
 */
uint8_t Boot_FLASH_VerifyFirmware(uint32_t start_addr, const uint8_t *fw_data, uint32_t fw_len)
{
    uint32_t i;
    uint32_t addr = start_addr;

    // 参数校验
    if(fw_data == NULL || fw_len == 0 || addr < APP_FLASH_BASE || addr > (FLASH_BASE + 1048575))
        return 1;

    // 逐字节校验
    for(i = 0; i < fw_len; i++)
    {
        if(*(__IO uint8_t*)addr != fw_data[i])
            return 1;
        addr++;
    }

    return 0;
}