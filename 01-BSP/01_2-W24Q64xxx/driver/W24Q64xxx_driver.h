/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __W25QXX_H
#define __W25QXX_H


/* Includes ------------------------------------------------------------------*/

#include "stdint.h"
#include "spi.h"

#define SPI_SFUD_CS_PORT    GPIOA
#define SPI_SFUD_CS_PIN     LL_GPIO_PIN_4

#define W25Qx_OK            ((uint8_t)0x00)
#define W25Qx_ERROR         ((uint8_t)0x01)
#define W25Qx_BUSY          ((uint8_t)0x02)
#define W25Qx_TIMEOUT				((uint8_t)0x03)

typedef struct
{
	uint32_t FLASH_ID;
	uint32_t FLASH_SIZE;
	uint32_t SECTOR_COUNT;
	uint32_t SECTOR_SIZE;
	uint32_t SUBSECTOR_COUNT;
	uint32_t SUBSECTOR_SIZE;
	uint32_t PAGE_SIZE;
}BSP_Flash_Instence_t;


extern BSP_Flash_Instence_t W25Qx_Para;

uint8_t W25Qx_Init(void);
static void	W25Qx_Reset(void);
static uint8_t W25Qx_GetStatus(void);
uint8_t W25Qx_WriteEnable(void);
void W25Qx_Read_ID(uint16_t *ID);
uint8_t W25Qx_Read(uint8_t* pData, uint32_t ReadAddr, uint32_t Size);
uint8_t W25Qx_Write(uint8_t* pData, uint32_t WriteAddr, uint32_t Size);
uint8_t W25Qx_Erase_Block(uint32_t Address);
uint8_t W25Qx_Erase_Chip(void);

uint8_t W25Qx_Get_Parameter(BSP_Flash_Instence_t *Para);


__STATIC_INLINE void sfud_flash_cs_enable(void)
{
	LL_GPIO_ResetOutputPin(SPI_SFUD_CS_PORT, SPI_SFUD_CS_PIN);
}

__STATIC_INLINE void sfud_flash_cs_disable(void)
{
	LL_GPIO_SetOutputPin(SPI_SFUD_CS_PORT, SPI_SFUD_CS_PIN);
}

#define W25Qx_Enable() 			sfud_flash_cs_enable()
#define W25Qx_Disable() 		sfud_flash_cs_disable()


#endif /* __W25Qx_H */

