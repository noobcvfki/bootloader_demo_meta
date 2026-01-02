#ifndef BOOTLODER_DEMO_BOOTLODER_H
#define BOOTLODER_DEMO_BOOTLODER_H

#include "at24c02_driver.h"
#include <stdint.h>

#define    BOOT_FLAG_ADD       0x00
#define         BOOT_KEY       0xde
#define NEED_BOOT_UPDATA(x)    (x==BOOT_KEY)

void jump_to_App(void);
uint8_t write_eeprom(void);

uint8_t EEPROM_wirte_BootFlag(void);
uint8_t EEPROM_read_BootFlag(void);
uint8_t EEPROM_clear_BootFlag(void);
#endif //BOOTLODER_DEMO_BOOTLODER_H