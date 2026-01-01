//
// Created by capting on 2025/12/8.
//

#include "AT24C02.h"
#include "cmsis_gcc.h"
#include "stm32f4xx.h"
#include "core_cm4.h"


uint8_t write_eeprom(void)
{
    uint8_t deadbeef[] = {0xde,0xad,0xbe,0xef};
    EEPROM_Handle->pf_eeprom_write
                                 (EEPROM_Handle,0xAC,deadbeef,sizeof(deadbeef));
    uint8_t readdata[4] = {0,0,0,0};
    EEPROM_Handle->pf_eeprom_read(EEPROM_Handle,0xAC,readdata,sizeof(readdata));
    if (readdata[0] == 0xde &&
        readdata[1] == 0xad &&
        readdata[2] == 0xbe &&
        readdata[3] == 0xef)return 0;

    return 1;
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