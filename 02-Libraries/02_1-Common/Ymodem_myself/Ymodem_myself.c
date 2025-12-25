#include "Ymodem_myself.h"
// #include "stm32f4xx_hal.h"
#include "string.h"
#include "Ymodem_port.h"

char file_name[FILE_NAME_LENGTH]; // 存储接收的文件名
int32_t app_size = 0; // 存储文件大小


void Str2Int(uint8_t *str, int32_t *size)
{
  *size = 0;
  while (*str >= '0' && *str <= '9')
  {
    *size = *size * 10 + (*str - '0');
    str++;
  }
}

uint16_t Calculate_CRC16(const uint8_t *data, size_t length) {
  uint16_t crc = 0x0000; // 初始值通常为 0x0000 (Ymodem) 或 0xFFFF
  for (size_t i = 0; i < length; i++) {
    crc ^= (uint16_t)data[i] << 8;
    for (int j = 0; j < 8; j++) {
      if (crc & 0x8000) {
        crc = (crc << 1) ^ 0x1021;
      } else {
        crc <<= 1;
      }
    }
  }
  return crc;
}

static YmodemResult_t Receive_Packet(uint8_t *data, int32_t *length, uint32_t timeout)
{
  uint16_t i = 0, packet_size = 0;
  uint8_t c = 0;
  *length = 0;
  if (uart_receive_8bit(&c, timeout) != 0)
  {
    return YMODEM_ERROR_TIMEOUT;
  }
  switch (c)
  {
    case SOH:
      packet_size = PACKET_SIZE;
      break;
    case STX:
      packet_size = PACKET_1K_SIZE;
      break;
    case EOT:
      return YMODEM_RESULT_OK;
    case CA:
      if ((uart_receive_8bit(&c, timeout) == 0) && (c == CA))
      {
        *length = -1;
        return YMODEM_RESULT_OK;
      } else
      {
        return YMODEM_ERROR_TIMEOUT;
      }
    case ABORT1:
    case ABORT2:
      return YMODEM_USER_ABORT;
    default:
      return YMODEM_ERROR_TIMEOUT;
  }

  data[0] = c;

  // 修正：循环条件 <=
  for (i = 1; i <= (packet_size + PACKET_OVERHEAD); i++)
  {
    if (uart_receive_8bit(data + i, timeout) != 0)
    {
      return YMODEM_ERROR_TIMEOUT;
    }
  }

  // 校验序号
  if (data[PACKET_SEQNO_INDEX] != ((data[PACKET_SEQNO_COMP_INDEX] ^ 0xff) & 0xff))
  {
    return YMODEM_ERROR_TIMEOUT;
  }

  uint16_t calculated_crc = Calculate_CRC16(&data[PACKET_DATA_INDEX],packet_size);
  uint16_t received_crc = (uint16_t)data[packet_size + 3] | ((uint16_t)data[packet_size + 4] << 8);

  // 3. 对比 CRC
  if (calculated_crc != received_crc)
  {
    // CRC 校验失败
    // 返回 TIMEOUT 或 ERROR 让外层循环发送 NAK (Negative Acknowledge) 请求重发
    return YMODEM_ERROR_TIMEOUT;
  }
  *length = packet_size;
  return YMODEM_RESULT_OK;
}
int32_t Ymodem_Receive(uint32_t erased_size)
{
    // [修正 1] 数组大小 +1，防止循环访问越界
    uint8_t packet_data[PACKET_1K_SIZE + PACKET_OVERHEAD + 2];
    uint8_t file_size_str[FILE_SIZE_LENGTH];
    uint8_t page_buffer[FLASH_PAGE_SIZE] __attribute__((aligned(4)));
    uint8_t *file_ptr;
    int32_t i, packet_length, session_done, file_done, packets_received, errors, session_begin, size = 0;
    uint32_t flash_addr = FLASH_START_ADDR;
    uint32_t buffer_offset = 0;

    uart_send_8bit(CRC16);

    for (session_done = 0, errors = 0, session_begin = 0; ;)
    {
        for (packets_received = 0, file_done = 0; ;)
        {
            YmodemResult_t result = Receive_Packet(packet_data, &packet_length, NAK_TIMEOUT);
            switch (result)
            {
            case YMODEM_RESULT_OK:
                errors = 0;
                switch (packet_length)
                {
                case -1:
                    uart_send_8bit(ACK);
                    return 0;
                case 0:
                    uart_send_8bit(ACK);
                    if (buffer_offset > 0)
                    {
                        uint32_t aligned_size = ((buffer_offset + 3) / 4) * 4;
                        if (aligned_size > buffer_offset) {
                            memset(page_buffer + buffer_offset, 0xFF, aligned_size - buffer_offset);
                        }
                        if (Flash_write(page_buffer, flash_addr, aligned_size) != YMODEM_RESULT_OK)
                        {
                            uart_send_8bit(CA);
                            uart_send_8bit(CA);
                            return YMODEM_ERROR_FLASH_WRITE_FAILED;
                        }
                        flash_addr += aligned_size;
                        buffer_offset = 0;
                    }
                    file_done = 1;
                    break;
                default:
                    if ((packet_data[PACKET_SEQNO_INDEX] & 0xff) != (packets_received & 0xff))
                    {
                        uart_send_8bit(NAK);
                    }
                    else
                    {
                        if (packets_received == 0)
                        {
                            if (packet_data[PACKET_DATA_INDEX] != 0)
                            {
                                for (i = 0, file_ptr = packet_data + PACKET_DATA_INDEX; (*file_ptr != 0) && (i < FILE_SIZE_LENGTH - 1);)
                                {
                                    file_name[i++] = *file_ptr++;
                                }
                                file_name[i] = '\0';
                                file_ptr++;
                                for (i = 0; (*file_ptr != ' ') && (*file_ptr != 0) && (i < FILE_SIZE_LENGTH);)
                                {
                                    file_size_str[i++] = *file_ptr++;
                                }
                                file_size_str[i] = '\0';
                                Str2Int(file_size_str, &size);
                                app_size = size;

                                if (size > erased_size) {
                                    uart_send_8bit(CA);
                                    uart_send_8bit(CA);
                                    return YMODEM_ERROR_FILE_TOO_LARGE;
                                }

                                uart_send_8bit(ACK);
                                uart_send_8bit(CRC16);
                            }
                            else
                            {
                                uart_send_8bit(ACK);
                                file_done = 1;
                                session_done = 1;
                                break;
                            }
                        }
                        else
                        {
                            // ==================== 防止脏数据写入逻辑开始 ====================
                            uint8_t *data_ptr = packet_data + PACKET_DATA_INDEX;

                            // 1. 计算当前包里实际有多少有效数据
                            // total_written = flash_addr + buffer_offset
                            uint32_t total_written = flash_addr - FLASH_START_ADDR + buffer_offset;
                            int32_t remaining_file = size - total_written;

                            // 初始假设接收整个包（128字节）
                            int32_t remaining_data = packet_length;

                            // 如果剩余文件小于包大小，截断数据，只读取有效部分
                            if (remaining_file < remaining_data && remaining_file > 0) {
                                remaining_data = remaining_file;
                            } else if (remaining_file <= 0) {
                                // 异常保护：如果文件已经接收完了还发包，忽略
                                remaining_data = 0;
                            }

                            while (remaining_data > 0)
                            {
                                uint32_t buffer_remaining = FLASH_PAGE_SIZE - buffer_offset;
                                uint32_t write_size = (remaining_data < buffer_remaining) ? remaining_data : buffer_remaining;

                                if ((flash_addr - FLASH_START_ADDR + buffer_offset + write_size) > erased_size) {
                                    uart_send_8bit(CA);
                                    uart_send_8bit(CA);
                                    return YMODEM_ERROR_FILE_TOO_LARGE;
                                }

                                // memcpy 会严格按照 remaining_data 复制，多余的填充数据不会进入 buffer
                                memcpy(page_buffer + buffer_offset, data_ptr, write_size);
                                buffer_offset += write_size;
                                data_ptr += write_size;
                                remaining_data -= write_size;

                                if (buffer_offset == FLASH_PAGE_SIZE)
                                {
                                    if (Flash_write(page_buffer, flash_addr, FLASH_PAGE_SIZE) != YMODEM_RESULT_OK)
                                    {
                                        uart_send_8bit(CA);
                                        uart_send_8bit(CA);
                                        return YMODEM_ERROR_FLASH_WRITE_FAILED;
                                    }
                                    flash_addr += FLASH_PAGE_SIZE;
                                    buffer_offset = 0;
                                }
                            }
                            // ==================== 防止脏数据写入逻辑结束 ====================

                            uart_send_8bit(ACK);
                        }
                        packets_received++;
                        session_begin = 1;
                    }
                }
                break;
            case YMODEM_USER_ABORT:
                uart_send_8bit(CA);
                uart_send_8bit(CA);
                return YMODEM_ERROR_SENDER_ABORT;
            default:
                if (session_begin > 0)
                {
                    errors++;
                }
                if (errors > MAX_ERRORS)
                {
                    uart_send_8bit(CA);
                    uart_send_8bit(CA);
                    // [修正 2] 超时终止应返回错误码，而不是 0
                    return YMODEM_ERROR_TIMEOUT;
                }
                uart_send_8bit(CRC16);
                break;
            }
            if (file_done != 0)
            {
                break;
            }
        }
        if (session_done != 0)
        {
            break;
        }
    }

    return (int32_t)size;
}
