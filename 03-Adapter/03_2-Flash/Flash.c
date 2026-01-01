//
// Created by capting on 2025/12/11.
//

#include "Flash.h"

#include "DWT_delay.h"
#include "W24Q64xxx_reg.h"
#include "elog.h"
#include "spi.h"
#include "W24Q64xxx_driver.h"
#include "stm32f4xx_ll_gpio.h"
#include <stdint.h>

#ifdef LOG_TAG
    #undef LOG_TAG
    #define LOG_TAG "flash_driver"
#else
    #define LOG_TAG "flash_driver"
#endif


#ifdef DEBUG
    #define DEBUG_LOG(x,...)   log_d(x,##__VA_ARGS__)
    #define ERROR_LOG(x,...)   log_e(x,##__VA_ARGS__)
#else
#define DEBUG_LOG(x,...)    do { (void)0; } while(0)
#define ERROR_LOG(x,...)    do { (void)0; } while(0)
#endif

#define NULL_CHECK(x)   do{                                   \
if(NULL == x){                    \
return FLASH_ERRORNULL;    \
}                                 \
}while (0)

#define SPI_SFUD_CS_PORT    GPIOA
#define SPI_SFUD_CS_PIN     LL_GPIO_PIN_4

__STATIC_INLINE void sfud_flash_cs_enable(void) {
    LL_GPIO_ResetOutputPin(SPI_SFUD_CS_PORT, SPI_SFUD_CS_PIN);
}

__STATIC_INLINE void sfud_flash_cs_disable(void) {
    LL_GPIO_SetOutputPin(SPI_SFUD_CS_PORT, SPI_SFUD_CS_PIN);
}



// 定义SPI接口实现
static flash_status_t spi_write_byte(Flash_Parameter_t* para, uint8_t* data, uint16_t size, uint32_t timeout) {
    if (para == NULL) {
        return FLASH_ERRORNULL;
    }
    DEBUG_LOG("SPI Write Byte: size=%d", size);
    if (spi_ll_transmit(data, size) != 0) {
        ERROR_LOG("SPI Write Failed");
        return FLASH_ERROR;
    }
    DEBUG_LOG("SPI Write Success");
    return FLASH_OK;
}

static flash_status_t spi_read_byte(Flash_Parameter_t* para, uint8_t* data, uint16_t size, uint32_t timeout) {
    if (para == NULL) {
        return FLASH_ERRORNULL;
    }
    DEBUG_LOG("SPI Read Byte: size=%d", size);
    if (spi_ll_receive(data, size) != 0) {
        ERROR_LOG("SPI Read Failed");
        return FLASH_ERROR;
    }
    DEBUG_LOG("SPI Read Success");
    return FLASH_OK;
}

static flash_status_t spi_cs_enable(void) {
    DEBUG_LOG("SPI CS Enable");
    // 这里需要根据实际硬件实现片选信号
    sfud_flash_cs_enable();
    return FLASH_OK;
}

static flash_status_t spi_cs_disable(void) {
    DEBUG_LOG("SPI CS Disable");
    // 这里需要根据实际硬件实现片选信号
    sfud_flash_cs_disable();
    return FLASH_OK;
}

// 定义核心接口实现
static void delay_init(void) {
    DEBUG_LOG("DWT Delay Init");
    DWT_Delay_Init();
}

static void delay_us(uint32_t us) {
    DWT_Delay_us(us);
}

static void delay_ms(uint32_t ms) {
    DWT_Delay_ms(ms);
}

static uint32_t get_tick(void) {
    // 使用DWT计数器作为tick值
    return  HAL_GetTick();
}

SPI_Input_API_t spi_input_api = {
    .SPI_Write_Byte = spi_write_byte,
    .SPI_Read_Byte = spi_read_byte,
    .SPI_CS_Enable = spi_cs_enable,
    .SPI_CS_Disable = spi_cs_disable
};

Core_Input_API_t core_input_api = {
    .Delay_Init = delay_init,
    .Delay_us = delay_us,
    .Delay_ms = delay_ms,
    .Get_Tick = get_tick
};
Flash_Parameter_t flash_parameter = {0};

Flash_SPI_Handle_t flash_spi_handle = &spi_input_api;
Flash_Core_Handle_t flash_core_handle = &core_input_api;
Flash_Init_Handle_t flash_init_handle = &flash_parameter;

// 定义实际的Flash驱动结构体（不是指针）
struct BSP_W24Q64xx_Driver W24Q64xx_Driver;

// 使用实际对象的地址作为Handle
BSP_W24Q64xx_Handle_t W24Q64xx_Handle = &W24Q64xx_Driver;


uint8_t Flash_init(void)
{
   flash_status_t ret = W25Qx_inst(W24Q64xx_Handle,
                                   flash_spi_handle,
                                   flash_core_handle,
                                   flash_init_handle);
    return ret;
}
