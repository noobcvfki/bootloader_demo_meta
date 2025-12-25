//
// Created by capting on 2025/12/23.
//

#include "Ymodem_myself.h"
#include "Ymodem_port.h"


uint8_t uart_send_8bit(uint8_t byte) {
    return 1;
}

uint8_t uart_receive_8bit(uint8_t *receive_data, uint32_t timeout) {
    return 1;
}

uint8_t Flash_write(uint8_t *page_buffer, uint32_t flash_addr, uint32_t buffer_size) {
    return 1;
}

