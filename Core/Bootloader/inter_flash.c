#include "inter_flash.h"
#include "stm32f411xe.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_flash.h"
#include "stm32f4xx_hal_flash_ex.h"
#include "stm32f4xx_hal_pwr_ex.h"
#include <stdint.h>


uint8_t Inter_Flash_Erase(void)
{
    FLASH_EraseInitTypeDef flash_erase = {
        .TypeErase = FLASH_TYPEERASE_SECTORS,
        .NbSectors = FLASH_SECTOR_3,
        .VoltageRange = FLASH_VOLTAGE_RANGE_2
    };
    uint32_t sector_error = 0xFFFFFFFFU;
    HAL_FLASH_Unlock();
    HAL_StatusTypeDef flash_status = HAL_FLASHEx_Erase(&flash_erase, &sector_error);
    HAL_FLASH_Lock();
    if(flash_status != HAL_OK)
    {
        return 1;
    }
    return 0;
}
uint8_t Inter_Flash_write(void);