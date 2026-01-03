//
// Created by capting on 2025/12/8.
//

#include "Bootloader.h"
#include "AT24C02.h"
#include "cmsis_gcc.h"
#include "stm32f4xx.h"
#include "core_cm4.h"
#include <stdint.h>

#define EEPROM_WRITE_BOOTFLAG(__ADDRESS__,__PTROFDATA__,__LEN__)             \
do                                                                           \
{                                                                            \
    EEPROM_Handle->pf_eeprom_write                                           \
        (EEPROM_Handle,__ADDRESS__,__PTROFDATA__,__LEN__);                   \
}while(0)


#define EEPROM_READ_BOOTFLAG(__ADDRESS__,__PTROFDATA__,__LEN__)             \
do                                                                           \
{                                                                            \
    EEPROM_Handle->pf_eeprom_read                                            \
        (EEPROM_Handle,__ADDRESS__,__PTROFDATA__,__LEN__);                   \
}while(0)

/**
 * @brief 写入需要升级的标志位
 *
 * @param NULL NULL
 * @return [0]:正常
 *         [!0]:不正常
 */
uint8_t EEPROM_wirte_BootFlag(void)
{
    uint8_t deadbeef = BOOT_KEY;
    EEPROM_WRITE_BOOTFLAG(BOOT_FLAG_ADD, &deadbeef, sizeof(deadbeef));
    uint8_t readdata = 0;
    EEPROM_READ_BOOTFLAG(BOOT_FLAG_ADD, &readdata, sizeof(readdata));
    if (readdata != BOOT_KEY) 
    {
        return 1;
    }
    return 0;
}

uint8_t EEPROM_read_BootFlag(void)
{
    uint8_t read_data = 0;
    EEPROM_READ_BOOTFLAG(BOOT_FLAG_ADD, &read_data, sizeof(read_data));
    if (read_data != BOOT_KEY) {
        return 1;
    }
    return 0;
}


uint8_t EEPROM_clear_BootFlag(void)
{

    uint8_t senddata = 0x00;
    EEPROM_WRITE_BOOTFLAG(BOOT_FLAG_ADD, &senddata, sizeof(senddata));
    uint8_t readdata = 0;
    EEPROM_READ_BOOTFLAG(BOOT_FLAG_ADD, &readdata, sizeof(readdata));
    if (readdata != senddata) 
    {
        return 1;
    }
    return 0;
}


typedef void (*pFunction)(void);


void jump_to_App(void)
{
    volatile uint32_t app_msp;    // Application的栈指针
    volatile uint32_t app_reset;  // Application的复位向量

    // 1. 禁用所有中断
    __disable_irq();


    // 2. 重置SysTick
    SysTick->CTRL = 0;
    SysTick->VAL = 0;
    SysTick->LOAD = 0;

    // 3. 清除所有中断挂起位
    for (int i = 0; i < 8; i++) {
        NVIC->ICER[i] = 0xFFFFFFFF;  // 禁用所有中断
        NVIC->ICPR[i] = 0xFFFFFFFF;  // 清除所有挂起中断
    }

    // 4. 重置NVIC优先级分组
    SCB->AIRCR = (0x5FA << 16) | (0x3 << 8);  // 优先级分组3


    HAL_DeInit();
    HAL_GPIO_DeInit(GPIOB,GPIO_PIN_All);
    HAL_GPIO_DeInit(GPIOC,GPIO_PIN_All);
    // 3. 从Application向量表读取栈顶地址
    // Application向量表第一个字是初始栈指针值
    app_msp = *(volatile uint32_t*)0x08004000;

    // 4. 从Application向量表读取复位向量地址
    // Application向量表第二个字是复位向量地址
    app_reset = *(volatile uint32_t*)0x08004004;

    SCB->VTOR = 0x08004000;  // Application向量表地址

    // 6. 设置MSP为Application的栈指针
    __set_MSP(app_msp);

    // 8. 设置PC指针跳转到Application
    pFunction jump_to_app;
    jump_to_app = (pFunction)app_reset;

    // 9. 跳转到Application（永不返回）
    jump_to_app();
}