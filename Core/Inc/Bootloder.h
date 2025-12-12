//
// Created by capting on 2025/12/8.
//

#ifndef BOOTLODER_DEMO_BOOTLODER_H
#define BOOTLODER_DEMO_BOOTLODER_H

#include "at24c02_driver.h"

void jump_to_App(void);
uint8_t write_eeprom(void);

#endif //BOOTLODER_DEMO_BOOTLODER_H