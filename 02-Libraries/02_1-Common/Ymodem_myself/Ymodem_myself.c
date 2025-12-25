#include "Ymodem_myself.h"
#include "string.h"
#include "Ymodem_port.h"

char file_name[FILE_NAME_LENGTH]; // 存储接收的文件名
int32_t app_size = 0; // 存储文件大小

// Ymodem接收上下文结构体
typedef struct {
    uint8_t *packet_data_ptr;       // 指向接收数据包的缓冲区
    uint8_t *file_size_str_ptr;     // 指向文件大小字符串的缓冲区
    uint8_t *page_buffer_ptr;       // 指向页缓存的指针
    uint32_t flash_addr;            // 当前Flash写入地址
    uint32_t buffer_offset;         // 当前缓存偏移
    int32_t file_size;              // 文件总大小
    uint32_t erased_size;           // 已擦除空间大小
    uint8_t session_done;           // 会话是否完成
    uint8_t file_done;              // 当前文件是否完成
    uint8_t errors;                 // 错误计数
    uint8_t session_begin;          // 会话是否已开始
    uint8_t packets_received;       // 已接收的数据包数量
} YmodemContext_t;

// 解析字符串为整数（文件大小）
void Str2Int(uint8_t *str, int32_t *size)
{
    *size = 0;
    while (*str >= '0' && *str <= '9')
    {
        *size = *size * 10 + (*str - '0');
        str++;
    }
}

// 计算CRC16校验值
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

// 接收单个数据包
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

    uint16_t calculated_crc = Calculate_CRC16(&data[PACKET_DATA_INDEX], packet_size);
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

// 初始化接收会话
static void Initialize_Receive_Session(YmodemContext_t *context)
{
    uart_send_8bit(CRC16);  // 发送C请求以启用CRC16模式
    context->flash_addr = FLASH_START_ADDR;
    context->buffer_offset = 0;
    context->session_done = 0;
    context->file_done = 0;
    context->errors = 0;
    context->session_begin = 0;
    context->packets_received = 0;
    context->file_size = 0;
}

// 处理文件头信息
static YmodemResult_t Process_File_Header(YmodemContext_t *context)
{
    if (context->packet_data_ptr[PACKET_DATA_INDEX] != 0)
    {
        // 提取文件名
        int32_t i;
        uint8_t *file_ptr;
        for (i = 0, file_ptr = context->packet_data_ptr + PACKET_DATA_INDEX;
             (*file_ptr != 0) && (i < FILE_SIZE_LENGTH - 1);)
        {
            file_name[i++] = *file_ptr++;
        }
        file_name[i] = '\0';

        file_ptr++; // 跳过空字符

        // 提取文件大小
        for (i = 0; (*file_ptr != ' ') && (*file_ptr != 0) && (i < FILE_SIZE_LENGTH);)
        {
            context->file_size_str_ptr[i++] = *file_ptr++;
        }
        context->file_size_str_ptr[i] = '\0';

        Str2Int(context->file_size_str_ptr, &context->file_size);
        app_size = context->file_size;

        // 检查文件大小是否超出擦除空间
        if (context->file_size > (int32_t)context->erased_size) {
            uart_send_8bit(CA);
            uart_send_8bit(CA);
            return YMODEM_ERROR_FILE_TOO_LARGE;
        }

        uart_send_8bit(ACK);
        uart_send_8bit(CRC16);
    }
    else
    {
        // 空文件名，表示传输结束
        uart_send_8bit(ACK);
        return YMODEM_RESULT_OK; // 表示会话结束
    }

    return YMODEM_RESULT_OK;
}

// 处理数据包写入Flash
static YmodemResult_t Process_Data_Packet(YmodemContext_t *context, int32_t packet_length)
{
    // 防止脏数据写入逻辑开始
    uint8_t *data_ptr = context->packet_data_ptr + PACKET_DATA_INDEX;

    // 计算当前已写入的数据量
    uint32_t total_written = context->flash_addr - FLASH_START_ADDR + context->buffer_offset;
    int32_t remaining_file = context->file_size - total_written;

    // 初始假设接收整个包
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
        uint32_t buffer_remaining = FLASH_PAGE_SIZE - context->buffer_offset;
        uint32_t write_size = (remaining_data < buffer_remaining) ? remaining_data : buffer_remaining;

        if ((context->flash_addr - FLASH_START_ADDR + context->buffer_offset + write_size) > context->erased_size) {
            uart_send_8bit(CA);
            uart_send_8bit(CA);
            return YMODEM_ERROR_FILE_TOO_LARGE;
        }

        // memcpy 会严格按照 remaining_data 复制，多余的填充数据不会进入 buffer
        memcpy(context->page_buffer_ptr + context->buffer_offset, data_ptr, write_size);
        context->buffer_offset += write_size;
        data_ptr += write_size;
        remaining_data -= write_size;

        if (context->buffer_offset == FLASH_PAGE_SIZE)
        {
            if (Flash_write(context->page_buffer_ptr, context->flash_addr, FLASH_PAGE_SIZE) != 0)
            {
                uart_send_8bit(CA);
                uart_send_8bit(CA);
                return YMODEM_ERROR_FLASH_WRITE_FAILED;
            }
            context->flash_addr += FLASH_PAGE_SIZE;
            context->buffer_offset = 0;
        }
    }
    // 防止脏数据写入逻辑结束

    return YMODEM_RESULT_OK;
}

// 完成当前页写入
static YmodemResult_t Finalize_Page_Write(YmodemContext_t *context)
{
    if (context->buffer_offset > 0)
    {
        uint32_t aligned_size = ((context->buffer_offset + 3) / 4) * 4;
        if (aligned_size > context->buffer_offset) {
            memset(context->page_buffer_ptr + context->buffer_offset, 0xFF, aligned_size - context->buffer_offset);
        }
        if (Flash_write(context->page_buffer_ptr, context->flash_addr, aligned_size) != 0)
        {
            uart_send_8bit(CA);
            uart_send_8bit(CA);
            return YMODEM_ERROR_FLASH_WRITE_FAILED;
        }
        context->flash_addr += aligned_size;
        context->buffer_offset = 0;
    }
    return YMODEM_RESULT_OK;
}

// 处理错误和重试
static YmodemResult_t Handle_Error_Condition(YmodemContext_t *context)
{
    if (context->session_begin > 0)
    {
        context->errors++;
    }
    if (context->errors > MAX_ERRORS)
    {
        uart_send_8bit(CA);
        uart_send_8bit(CA);
        return YMODEM_ERROR_TIMEOUT;
    }
    uart_send_8bit(CRC16);
    return YMODEM_RESULT_OK;
}

// 主接收函数 - 已重构为模块化结构，使用指针优化栈空间
int32_t Ymodem_Receive(uint32_t erased_size)
{
    // 在栈上定义缓冲区，但大小可控
    uint8_t packet_data[PACKET_1K_SIZE + PACKET_OVERHEAD + 2];
    uint8_t file_size_str[FILE_SIZE_LENGTH];
    uint8_t page_buffer[FLASH_PAGE_SIZE] __attribute__((aligned(4)));

    // 定义上下文结构体（小体积，约几十字节）
    YmodemContext_t context = {0};
    context.packet_data_ptr = packet_data;
    context.file_size_str_ptr = file_size_str;
    context.page_buffer_ptr = page_buffer;
    context.erased_size = erased_size;

    Initialize_Receive_Session(&context);

    // 主会话循环
    while (!context.session_done)
    {
        context.file_done = 0;
        context.packets_received = 0;

        // 单文件接收循环
        while (!context.file_done)
        {
            int32_t packet_length = 0; // 专门用于存储数据包长度

            YmodemResult_t result = Receive_Packet(context.packet_data_ptr, &packet_length, NAK_TIMEOUT);

            switch (result)
            {
                case YMODEM_RESULT_OK:
                    context.errors = 0;

                    if (packet_length == -1) // 传输取消
                    {
                        uart_send_8bit(ACK);
                        return 0;
                    }
                    else if (packet_length == 0) // 文件结束
                    {
                        uart_send_8bit(ACK);

                        // 完成当前页写入
                        YmodemResult_t finalize_result = Finalize_Page_Write(&context);
                        if (finalize_result != YMODEM_RESULT_OK) {
                            return finalize_result;
                        }

                        context.file_done = 1;
                    }
                    else // 数据包
                    {
                        // 检查序号是否正确
                        if ((context.packet_data_ptr[PACKET_SEQNO_INDEX] & 0xff) != (context.packets_received & 0xff))
                        {
                            uart_send_8bit(NAK);
                        }
                        else
                        {
                            if (context.packets_received == 0) // 文件头包
                            {
                                YmodemResult_t header_result = Process_File_Header(&context);
                                if (header_result == YMODEM_RESULT_OK) {
                                    // 检查是否为空文件名（会话结束）
                                    if (context.packet_data_ptr[PACKET_DATA_INDEX] == 0) {
                                        context.file_done = 1;
                                        context.session_done = 1;
                                    }
                                } else if (header_result != YMODEM_RESULT_OK) {
                                    return header_result;
                                }
                            }
                            else // 数据包
                            {
                                YmodemResult_t data_result = Process_Data_Packet(&context, packet_length);
                                if (data_result != YMODEM_RESULT_OK) {
                                    return data_result;
                                }

                                uart_send_8bit(ACK);
                            }
                            context.packets_received++;
                            context.session_begin = 1;
                        }
                    }
                    break;

                case YMODEM_USER_ABORT:
                    uart_send_8bit(CA);
                    uart_send_8bit(CA);
                    return YMODEM_ERROR_SENDER_ABORT;

                default:
                    YmodemResult_t error_result = Handle_Error_Condition(&context);
                    if (error_result != YMODEM_RESULT_OK) {
                        return error_result;
                    }
                    break;
            }
        }
    }

    return (int32_t)context.file_size;
}
