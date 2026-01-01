//
// Created by capting on 2025/12/11.
//

#ifndef BOOTLODER_DEMO_FLASH_H
#define BOOTLODER_DEMO_FLASH_H
#include "W24Q64xxx_driver.h"
#include "stdint.h"
// #include "sfud.h"
//
// sfud_err flash_init(sfud_flash** pFlash);
uint8_t Flash_init(void);
extern BSP_W24Q64xx_Handle_t W24Q64xx_Handle;
#endif //BOOTLODER_DEMO_FLASH_H



