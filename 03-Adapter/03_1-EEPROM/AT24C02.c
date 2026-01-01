//
// Created by capting on 2025/12/8.
//

#include "iic_hal.h"
#include "at24c02_driver.h"
#include "AT24C02.h"

#include "DWT_delay.h"


static void gpio_clk_enable(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
}

iic_bus_t iic_bus = {
    .IIC_SDA_PORT = GPIOB,
    .IIC_SCL_PORT = GPIOB,
    .IIC_SDA_PIN = GPIO_PIN_7,
    .IIC_SCL_PIN = GPIO_PIN_6,
    .CLK_ENABLE =gpio_clk_enable
};



void *iic_handle = &iic_bus;

static in_flash_status_t iic_init(void *p_iic_handle)
{
    if (NULL == p_iic_handle)return EEPROM_ERRORPARAMETER;
    iic_bus_t* pIICbus = p_iic_handle;
    IICInit(pIICbus);
    return EEPROM_OK;
}

static in_flash_status_t iic_deinit(void *p_iic_handle)
{
    if (NULL == p_iic_handle)return EEPROM_ERRORPARAMETER;
    iic_bus_t* pIICbus = p_iic_handle;
    HAL_GPIO_DeInit(pIICbus->IIC_SCL_PORT,pIICbus->IIC_SCL_PIN);
    HAL_GPIO_DeInit(pIICbus->IIC_SDA_PORT,pIICbus->IIC_SDA_PIN);
    return EEPROM_OK;
}

static in_flash_status_t iic_start(void *p_iic_handle)
{
    if (NULL == p_iic_handle)return EEPROM_ERRORPARAMETER;
    IICStart(p_iic_handle);
    return EEPROM_OK;
}

static in_flash_status_t iic_send_byte(void *p_iic_handle, uint8_t data)
{
    if (NULL == p_iic_handle)return EEPROM_ERRORPARAMETER;
    IICSendByte(p_iic_handle,data);
    return EEPROM_OK;
}

static in_flash_status_t iic_wait_ack(void *p_iic_handle)
{
    if (NULL == p_iic_handle)return EEPROM_ERRORPARAMETER;
    uint8_t is_no_ack = IICWaitAck(p_iic_handle);
    if (is_no_ack)return EEPROM_ERRORTIMEOUT;
    return EEPROM_OK;
}

static in_flash_status_t iic_read_byte(void *p_iic_handle, uint8_t *p_data)
{
    if (NULL == p_iic_handle ||
        NULL == p_data         )return EEPROM_ERRORPARAMETER;
    *p_data = IICReceiveByte(p_iic_handle);
    return EEPROM_OK;
}

static in_flash_status_t iic_send_ack(void *p_iic_handle)
{
    if (NULL == p_iic_handle)return EEPROM_ERRORPARAMETER;
    IICSendAck(p_iic_handle);
    return EEPROM_OK;
}

static in_flash_status_t iic_no_ack(void *p_iic_handle)
{
    if (NULL == p_iic_handle)return EEPROM_ERRORPARAMETER;
    IICSendNotAck(p_iic_handle);
    return EEPROM_OK;
}

static in_flash_status_t iic_stop(void *p_iic_handle)
{
    if (NULL == p_iic_handle)return EEPROM_ERRORPARAMETER;
    IICStop(p_iic_handle);
    return EEPROM_OK;
}

void critical_enable(void)
{
    __disable_irq();
}

void critical_disable(void)
{
    __enable_irq();
}

eeprom_software_iic_driver_t eeprom_software_iic_driver = {
    .iic_handle = &iic_bus,
    .pf_iic_init = iic_init,
    .pf_iic_deinit = iic_deinit,
    .pf_iic_start = iic_start,
    .pf_iic_send_byte = iic_send_byte,
    .pf_iic_wait_ack = iic_wait_ack,
    .pf_iic_read_byte = iic_read_byte,
    .pf_iic_send_ack = iic_send_ack,
    .pf_iic_no_ack = iic_no_ack,
    .pf_iic_stop = iic_stop,
    .critical_enable = critical_enable,
    .critical_disable =critical_disable
};

os_yield_t os_yield = {
    .delay_ms = DWT_Delay_ms
};

bsp_eeprom_driver_t bsp_eeprom_driver = {0};

bsp_eeprom_driver_t* EEPROM_Handle = &bsp_eeprom_driver;

uint8_t EEPROM_Init(void)
{
    in_flash_status_t ret = eeprom_inst(&bsp_eeprom_driver,
                                      EEPROM_7BIT_ADDR,
                                      &os_yield,
                                      &eeprom_software_iic_driver);
    if (EEPROM_OK != ret)return EEPROM_ERROR;
    return 0;
}
