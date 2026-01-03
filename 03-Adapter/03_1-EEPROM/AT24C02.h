//
// Created by capting on 2025/12/8.
//

#ifndef BOOTLODER_DEMO_AT24C02_H
#define BOOTLODER_DEMO_AT24C02_H

#include <stdint.h>

#include "at24c02_driver.h"

uint8_t EEPROM_Init(void);

extern bsp_eeprom_driver_t* EEPROM_Handle;

#endif //BOOTLODER_DEMO_AT24C02_H