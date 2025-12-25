//
// Created by capting on 2025/12/24.
//

#ifndef YMODEMTEST_YMODEM_PORT_H
#define YMODEMTEST_YMODEM_PORT_H

#include "stdint.h"

#ifdef __cplusplus
extern "C"{
#endif

uint8_t uart_send_8bit(uint8_t byte);

uint8_t uart_receive_8bit(uint8_t *receive_data, uint32_t timeout);

uint8_t Flash_write(uint8_t *page_buffer, uint32_t flash_addr, uint32_t buffer_size);



#ifdef __cplusplus
}
#endif
#endif //YMODEMTEST_YMODEM_PORT_H