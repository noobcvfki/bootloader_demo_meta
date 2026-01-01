/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __W25QXX_H
#define __W25QXX_H

//******************************** Includes *********************************//
#include "stdint.h"
#include "W24Q64xxx_reg.h"
//******************************** Includes *********************************//
//---------------------------------------------------------------------------//
//******************************** Defines **********************************//
//******************************** Defines **********************************//
//---------------------------------------------------------------------------//
//******************************* Enumerations ******************************//
/**
 * @brief Flash操作状态枚举
 * @note  定义Flash驱动层所有可能的返回状态
 */
typedef enum
{
	FLASH_OK             = 0,          ///< 操作执行成功
	FLASH_ERROR          = 1,          ///< 无匹配场景的运行时错误
	FLASH_ERRORTIMEOUT   = 2,          ///< 操作超时失败
	FLASH_ERRORRESOURCE  = 3,          ///< 资源不可用
	FLASH_ERRORPARAMETER = 4,          ///< 参数错误
	FLASH_ERRORNOMEMORY  = 5,          ///< 内存不足
	FLASH_ERRORISR       = 6,          ///< 不允许在ISR（中断服务程序）上下文使用
	FLASH_ERRORNULL      = 7,          ///< 空指针错误
	FLASH_RESERVED       = 0x7FFFFFFF, ///< 保留（预留）
} flash_status_t;
//******************************* Enumerations ******************************//
//---------------------------------------------------------------------------//



//******************************** Structures *******************************//
/**
 * @brief Flash设备参数结构体
 * @note  存储Flash设备的容量、分区等关键参数信息
 */
typedef struct
{
	uint32_t FLASH_ID;         ///< Flash设备ID（如0xEF16表示W25Q64）
	uint32_t FLASH_SIZE;       ///< Flash总容量（字节）
	uint32_t SECTOR_COUNT;     ///< 64KB扇区总数
	uint32_t SECTOR_SIZE;      ///< 扇区大小（64KB = 0x10000）
	uint32_t SUBSECTOR_COUNT;  ///< 4KB子扇区总数
	uint32_t SUBSECTOR_SIZE;   ///< 子扇区大小（4KB = 0x1000）
	uint32_t PAGE_SIZE;        ///< 页大小（256字节）
} Flash_Parameter_t;

/**
 * @brief SPI通信接口函数指针结构体
 * @note  桥接模式：将SPI硬件操作抽象为函数指针，实现硬件无关性
 *        用户需实现具体的SPI读写和片选控制函数，并在初始化时绑定
 */
typedef struct
{
	/**
	 * @brief SPI字节写入函数指针
	 * @param para Flash参数句柄
	 * @param pData 待写入的数据缓冲区
	 * @param Size 写入字节数
	 * @param Timeout 超时时间（毫秒）
	 * @return flash_status_t 操作状态
	 */
	flash_status_t (*SPI_Write_Byte)(Flash_Parameter_t* para, uint8_t* pData, uint16_t Size, uint32_t Timeout);
	
	/**
	 * @brief SPI字节读取函数指针
	 * @param para Flash参数句柄
	 * @param pData 读取数据存储缓冲区
	 * @param Size 读取字节数
	 * @param Timeout 超时时间（毫秒）
	 * @return flash_status_t 操作状态
	 */
	flash_status_t (*SPI_Read_Byte)(Flash_Parameter_t* para, uint8_t* pData, uint16_t Size, uint32_t Timeout);
	
	/**
	 * @brief SPI片选使能函数指针（拉低CS）
	 * @return flash_status_t 操作状态
	 */
	flash_status_t (*SPI_CS_Enable)(void);
	
	/**
	 * @brief SPI片选禁用函数指针（拉高CS）
	 * @return flash_status_t 操作状态
	 */
	flash_status_t (*SPI_CS_Disable)(void);
} SPI_Input_API_t;

/**
 * @brief 系统核心接口函数指针结构体
 * @note  桥接模式：抽象系统延时和时间获取接口，支持不同平台移植
 */
typedef struct
{
	/**
	 * @brief 延时功能初始化函数指针（如DWT计时器初始化）
	 */
	void (*Delay_Init)(void);
	
	/**
	 * @brief 微秒级延时函数指针
	 * @param us 延时时长（微秒）
	 */
	void (*Delay_us)(uint32_t us);
	
	/**
	 * @brief 毫秒级延时函数指针
	 * @param ms 延时时长（毫秒）
	 */
	void (*Delay_ms)(uint32_t ms);
	
	/**
	 * @brief 系统时间戳获取函数指针
	 * @return 当前系统时间戳（毫秒）
	 */
	uint32_t (*Get_Tick)(void);
} Core_Input_API_t;



/**
 * @brief W25Q64 Flash驱动主控制结构体
 * @note  面向对象设计：封装Flash设备的所有依赖接口和参数
 *        采用桥接模式实现硬件抽象，便于跨平台移植
 */
typedef struct BSP_W24Q64xx_Driver
{
	struct BSP_W24Q64xx_Driver* BSP_Flash_Handle;  ///< 自引用句柄（用于递归调用）
	Flash_Parameter_t*          Flash_Init_Handle; ///< Flash设备参数句柄
	SPI_Input_API_t*            SPI_Handle;        ///< SPI通信接口句柄
	Core_Input_API_t*           Core_Handle;       ///< 系统核心接口句柄
} BSP_W24Q64xx_Driver_t;

/**
 * @brief 句柄类型定义（便于代码可读性）
 */
typedef SPI_Input_API_t*        Flash_SPI_Handle_t;
typedef Core_Input_API_t*       Flash_Core_Handle_t;
typedef Flash_Parameter_t*      Flash_Init_Handle_t;
typedef BSP_W24Q64xx_Driver_t*  BSP_W24Q64xx_Handle_t;
//******************************** Structures *******************************//
//---------------------------------------------------------------------------//

//*************************** Public Functions ******************************//
/**
 * @brief W25Q64 Flash驱动实例化函数
 * @note  绑定所有必需的接口句柄，并执行初始化流程
 * @param Flash_Handle [输入输出] Flash驱动主句柄
 * @param SPI_Handle [输入] SPI通信接口句柄
 * @param Core_Handle [输入] 系统核心接口句柄
 * @param Init_Handle [输入] Flash参数存储句柄
 * @return flash_status_t 实例化状态
 */
flash_status_t W25Qx_inst(BSP_W24Q64xx_Handle_t Flash_Handle,
                           Flash_SPI_Handle_t   SPI_Handle,
                           Flash_Core_Handle_t  Core_Handle,
                           Flash_Init_Handle_t  Init_Handle);

flash_status_t W25Qx_Init  (BSP_W24Q64xx_Handle_t Flash_Handle);
flash_status_t W25Qx_Reset (BSP_W24Q64xx_Handle_t Flash_Handle);
flash_status_t W25Qx_GetStatusReg1
                           (BSP_W24Q64xx_Handle_t Flash_Handle,uint8_t* sr1_val);
flash_status_t W25Qx_GetStatusReg2
						   (BSP_W24Q64xx_Handle_t Flash_Handle,uint8_t* sr1_val);
flash_status_t W25Qx_GetStatusReg3
						   (BSP_W24Q64xx_Handle_t Flash_Handle,uint8_t* sr1_val);
flash_status_t W25Qx_WriteEnable
                           (BSP_W24Q64xx_Handle_t Flash_Handle);
flash_status_t W25Qx_Read_ID
                           (BSP_W24Q64xx_Handle_t Flash_Handle,uint16_t *ID);
flash_status_t W25Qx_Read  (BSP_W24Q64xx_Handle_t Flash_Handle,uint8_t* pData,
	                                          uint32_t ReadAddr, uint32_t Size);
flash_status_t W25Qx_Write (BSP_W24Q64xx_Handle_t Flash_Handle,uint8_t* pData,
	                                         uint32_t WriteAddr, uint32_t Size);
flash_status_t W25Qx_Erase_32KBlock
                           (BSP_W24Q64xx_Handle_t Flash_Handle,uint32_t Address);
flash_status_t W25Qx_Erase_64KBlock(BSP_W24Q64xx_Handle_t Flash_Handle,
															   uint32_t Address);
flash_status_t W25Qx_Erase_Chip
                           (BSP_W24Q64xx_Handle_t Flash_Handle);
flash_status_t W25Qx_Get_Parameter
                           (BSP_W24Q64xx_Handle_t Flash_Handle);

#endif /* __W25Qx_H */

