/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __W25QXX_H
#define __W25QXX_H


/* Includes ------------------------------------------------------------------*/

#include "stdint.h"
#include "spi.h"



typedef enum
{
	FLASH_OK             = 0,          //*操作执行成功
	FLASH_ERROR          = 1,          //*无匹配场景的运行时错误
	FLASH_ERRORTIMEOUT   = 2,          //*操作超时失败
	FLASH_ERRORRESOURCE  = 3,          //*资源不可用
	FLASH_ERRORPARAMETER = 4,          //*参数错误
	FLASH_ERRORNOMEMORY  = 5,          //*内存不足
	FLASH_ERRORISR       = 6,          //*不允许在ISR（中断服务程序）上下文使用
	FLASH_RESERVED       = 0x7FFFFFFF, //*保留（预留）
} flash_status_t;

// #define W25Qx_OK            ((uint8_t)0x00)
// #define W25Qx_ERROR         ((uint8_t)0x01)
// #define W25Qx_BUSY          ((uint8_t)0x02)
// #define W25Qx_TIMEOUT				((uint8_t)0x03)

typedef struct
{
	uint32_t FLASH_ID;
	uint32_t FLASH_SIZE;
	uint32_t SECTOR_COUNT;
	uint32_t SECTOR_SIZE;
	uint32_t SUBSECTOR_COUNT;
	uint32_t SUBSECTOR_SIZE;
	uint32_t PAGE_SIZE;
}Flash_Init_t;

typedef struct
{
	flash_status_t (*SPI_Write_Byte)(Flash_Init_t*,uint8_t*,uint16_t,uint32_t);
	flash_status_t (*SPI_Read_Byte)(Flash_Init_t*,uint8_t*,uint16_t,uint32_t);
	flash_status_t (*SPI_CS_Enable)(void);
	flash_status_t (*SPI_CS_Disable)(void);
}SPI_Input_API_t;

typedef struct
{
	void (*Delay)(uint32_t ms);
	uint32_t (*Get_Tick)(void);
}Core_Input_API_t;



typedef  SPI_Input_API_t* Flash_SPI_Handle_t;
typedef Core_Input_API_t* Flash_Core_Handle_t;
typedef Flash_Init_t* Flash_Init_Handle_t;
typedef struct BSP_Flash_Driver* BSP_Flash_Handle_t;

struct BSP_Flash_Driver
{
	BSP_Flash_Handle_t BSP_Flash_Handle;
	Flash_Init_Handle_t Flash_Init_Handle;
	Flash_SPI_Handle_t SPI_Handle;
	Flash_Core_Handle_t Core_Handle;
};

// extern Flash_Init_t W25Qx_Para;

flash_status_t W25Qx_Init(BSP_Flash_Handle_t Flash_Handle);
flash_status_t W25Qx_Reset(BSP_Flash_Handle_t Flash_Handle);
flash_status_t W25Qx_GetStatus(BSP_Flash_Handle_t Flash_Handle);
flash_status_t W25Qx_WriteEnable(BSP_Flash_Handle_t Flash_Handle);
flash_status_t W25Qx_Read_ID(BSP_Flash_Handle_t Flash_Handle,uint16_t *ID);
flash_status_t W25Qx_Read(BSP_Flash_Handle_t Flash_Handle,uint8_t* pData, uint32_t ReadAddr, uint32_t Size);
flash_status_t W25Qx_Write(BSP_Flash_Handle_t Flash_Handle,uint8_t* pData, uint32_t WriteAddr, uint32_t Size);
flash_status_t W25Qx_Erase_Block(BSP_Flash_Handle_t Flash_Handle,uint32_t Address);
flash_status_t W25Qx_Erase_Chip(BSP_Flash_Handle_t Flash_Handle);

flash_status_t W25Qx_Get_Parameter(BSP_Flash_Handle_t Flash_Handle);


// __STATIC_INLINE void sfud_flash_cs_enable(void)
// {
// 	LL_GPIO_ResetOutputPin(SPI_SFUD_CS_PORT, SPI_SFUD_CS_PIN);
// }
//
// __STATIC_INLINE void sfud_flash_cs_disable(void)
// {
// 	LL_GPIO_SetOutputPin(SPI_SFUD_CS_PORT, SPI_SFUD_CS_PIN);
// }
//
// #define W25Qx_Enable() 			sfud_flash_cs_enable()
// #define W25Qx_Disable() 		sfud_flash_cs_disable()




#endif /* __W25Qx_H */

