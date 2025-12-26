#include "Ymodem.h"
#include "string.h"
#include "elog.h"  // 添加日志支持

#define LOG_TAG "Ymodem"

char file_name[FILE_NAME_LENGTH]; // 存储接收的文件名
int32_t app_size = 0; // 存储文件大小

// Ymodem接收上下文结构体
typedef struct
{
    uint8_t *packet_data_ptr; // 指向接收数据包的缓冲区
    uint8_t *file_size_str_ptr; // 指向文件大小字符串的缓冲区
    uint8_t *page_buffer_ptr; // 指向页缓存的指针
    uint32_t flash_addr; // 当前Flash写入地址
    uint32_t buffer_offset; // 当前缓存偏移
    int32_t file_size; // 文件总大小
    uint32_t erased_size; // 已擦除空间大小
    uint8_t session_done; // 会话是否完成
    uint8_t file_done; // 当前文件是否完成
    uint8_t errors; // 错误计数
    uint8_t session_begin; // 会话是否已开始
    uint8_t packets_received; // 已接收的数据包数量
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
// 正确的 CRC 计算函数
uint16_t Calculate_CRC16(const uint8_t *data, size_t length) {
    uint16_t crc = 0x0000;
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

/**
 * @brief  接收Ymodem协议单个数据包并完成解包、校验
 * @param  data: 存储接收到的数据包内容的缓冲区指针
 * @param  length: 输出参数，返回有效数据长度（正常为数据包大小；中止时为-1）
 * @param  timeout: 串口接收超时时间（单位：ms）- 用于等待包头
 * @retval YmodemResult_t: 解包结果（成功/超时/用户中止/错误）
 * @note   核心流程：解析包头标识→接收数据包内容→校验序号+CRC→返回结果
 */
static YmodemResult_t Receive_Packet(uint8_t *data, int32_t *length, uint32_t timeout)
{
    uint16_t i = 0, packet_size = 0; // 循环计数器/数据包有效数据长度
    uint8_t c = 0; // 存储包头标识字符
    *length = 0; // 初始化有效数据长度

    // 1. 解析包头标识：读取第一个字节作为包头，判断数据包类型
    // 1.1 读取包头标识字节，超时则返回超时错误
    if (uart_receive_8bit(&c, timeout) != 0) // Use the main timeout for the header
    {
        // DEBUG_LOG("Failed to receive header byte (timeout=%u ms)", timeout);
        return YMODEM_ERROR_TIMEOUT;
    }

    // 1.2 根据包头标识字符，解析数据包类型并设置对应参数
    switch (c)
    {
        case SOH: // 包头标识为SOH（0x01）：表示数据包有效数据长度为128字节
            packet_size = PACKET_SIZE; // PACKET_SIZE = 128
            break;
        case STX: // 包头标识为STX（0x02）：表示数据包有效数据长度为1024字节
            packet_size = PACKET_1K_SIZE; // PACKET_1K_SIZE = 1024
            break;
        case EOT: // 包头标识为EOT（0x04）：表示发送方数据传输结束
            // DEBUG_LOG("Received EOT packet header.");
            return YMODEM_RESULT_OK; // 无数据需接收，直接返回成功
        case CA: // 包头标识为CA（0x18）：表示接收方请求中止传输（需二次确认）
            // 1.2.1 读取第二个CA字符，确认中止指令
            // Use the shorter timeout for the second CA byte within this specific sequence
            if ((uart_receive_8bit(&c, BYTE_RECEIVE_TIMEOUT_MS) == 0) && (c == CA))
            {
                *length = -1; // 标记为“中止传输”状态
                // DEBUG_LOG("Received double CA, transmission aborted by sender.");
                return YMODEM_RESULT_OK;
            } else
            {
                // DEBUG_LOG("Expected second CA byte after first CA, but didn't get it (timeout=%u ms).", BYTE_RECEIVE_TIMEOUT_MS);
                return YMODEM_ERROR_TIMEOUT; // 二次确认超时，返回超时错误
            }
        case ABORT1: // 包头标识为ABORT1（0x41/'A'）：用户主动中止传输
        case ABORT2: // 包头标识为ABORT2（0x61/'a'）：用户主动中止传输
            // DEBUG_LOG("Received user abort signal (%c).", c);
            return YMODEM_USER_ABORT; // 返回用户中止错误
        default: // 包头标识为未知字符：判定为超时/无效包
            // DEBUG_LOG("Received invalid header byte: 0x%02X.", c);
            return YMODEM_ERROR_TIMEOUT;
    }

    // 2. 接收数据包内容：将包头存入缓冲区，再接收剩余数据包字节
    // 2.1 存储包头标识到数据缓冲区首地址
    data[0] = c;
    // DEBUG_LOG("Received valid header byte: 0x%02X, expecting packet size: %u", c, packet_size);

    // 2.2 接收数据包剩余内容（包含序号、反序序号、数据、CRC）
    //     循环条件说明：packet_size=有效数据长度，PACKET_OVERHEAD=5（序号2+反序序号1+CRC2）
    //     总接收长度 = 1(包头) + packet_size + 5(开销) = packet_size + 6
    //     循环从 i=1 开始，需要接收 packet_size + PACKET_OVERHEAD (5) 个字节
    for (i = 1; i <= (packet_size + PACKET_OVERHEAD); i++)
    {
        // 2.2.1 逐个字节接收，使用较短的单字节超时时间，超时则返回超时错误（触发重发）
        if (uart_receive_8bit(data + i, BYTE_RECEIVE_TIMEOUT_MS) != 0) // Use shorter timeout here
        {
            // DEBUG_LOG("Failed to receive byte at index %u within packet (timeout=%u ms).", i, BYTE_RECEIVE_TIMEOUT_MS);
            // The sending side likely stopped sending or there's a gap longer than BYTE_RECEIVE_TIMEOUT_MS
            // Return timeout to signal failure for this packet attempt
            return YMODEM_ERROR_TIMEOUT;
        }
        // Optional: Add debug log for each received byte if needed for detailed tracing
        // DEBUG_LOG("Received byte at index %u: 0x%02X", i, data[i]);
    }
    // DEBUG_LOG("Successfully received all %u bytes of packet content.", packet_size + PACKET_OVERHEAD);

    // 3. 数据包校验：验证序号合法性 + CRC完整性
    // 3.1 校验数据包序号：序号与反序序号需满足 (序号 ^ 0xff) == 反序序号
    //     PACKET_SEQNO_INDEX = 1（序号字节位置），PACKET_SEQNO_COMP_INDEX = 2（反序序号字节位置）
    if (data[PACKET_SEQNO_INDEX] != ((data[PACKET_SEQNO_COMP_INDEX] ^ 0xff) & 0xff))
    {
        // DEBUG_LOG("Sequence number check failed: seq=0x%02X, comp_seq=0x%02X", data[PACKET_SEQNO_INDEX], data[PACKET_SEQNO_COMP_INDEX]);
        return YMODEM_ERROR_TIMEOUT; // 序号校验失败，返回超时触发重发
    }
    // DEBUG_LOG("Sequence number check passed.");
    // 在Receive_Packet函数中添加
    log_d("计算CRC的数据（128字节）：");
    for(int i = 0; i < 128; i++) {
        if(i % 16 == 0) log_d("\n");
        log_d("%02X ", data[PACKET_DATA_INDEX + i]);
    }
    log_d("\n");
    // 3.2 计算接收数据的CRC16校验值
    //     PACKET_DATA_INDEX = 3（有效数据起始位置）
    uint16_t calculated_crc = Calculate_CRC16(&data[PACKET_DATA_INDEX], packet_size);
    // 3.3 提取数据包中携带的CRC16校验值（高位在后，低位在前）
    //     CRC存储位置：packet_size+3（低字节）、packet_size+4（高字节）
    uint16_t received_crc = (((uint16_t) data[packet_size + 4]) | ((uint16_t) data[packet_size + 3])<<8);
    log_d("calculated_crc = 0x%04X", calculated_crc);
    log_d("received_crc = 0x%04X", received_crc);
    // 3.4 对比计算CRC与接收CRC：校验数据完整性
    if (calculated_crc != received_crc)
    {
        // DEBUG_LOG("CRC check failed: calculated=0x%04X, received=0x%04X", calculated_crc, received_crc);
        // CRC校验失败，返回超时错误让外层循环发送NAK请求重发
        return YMODEM_ERROR_TIMEOUT;
    }
    // DEBUG_LOG("CRC check passed.");

    // 4. 解包完成：设置有效数据长度，返回成功
    *length = packet_size; // 输出有效数据长度（128/1024字节）
    // DEBUG_LOG("Packet reception and validation successful. Data length: %d", *length);
    return YMODEM_RESULT_OK;
}
// 初始化接收会话
static void Initialize_Receive_Session(YmodemContext_t *context)
{
    uart_send_8bit(CRC16); // 发送C请求以启用CRC16模式
    context->flash_addr = FLASH_START_ADDR;
    context->buffer_offset = 0;
    context->session_done = 0;
    context->file_done = 0;
    context->errors = 0;
    context->session_begin = 0;
    context->packets_received = 0;
    context->file_size = 0;
}

/**
 * @brief  解析Ymodem协议文件头数据包，提取文件名/文件大小并做合法性校验
 * @param  context: Ymodem协议上下文指针，包含数据包缓存、文件信息、传输状态等
 * @retval YmodemResult_t: 处理结果（成功/文件过大错误）
 * @note   核心流程：判断文件头有效性→提取文件名→提取文件大小→校验文件大小→协议应答
 */
static YmodemResult_t Process_File_Header(YmodemContext_t *context)
{
    // 1. 判断文件头有效性：数据区首字节非0表示有效文件头，0表示传输结束
    if (context->packet_data_ptr[PACKET_DATA_INDEX] != 0)
    {
        // 2. 提取文件头信息：解析文件名和文件大小（Ymodem文件头格式：文件名\0文件大小\0/空格）
        // 2.1 提取文件名：从数据区起始位置读取，直到空字符或达到文件名长度上限
        int32_t i; // 循环计数器
        uint8_t *file_ptr; // 文件头解析指针
        // 2.1.1 初始化指针：指向数据包有效数据起始位置（PACKET_DATA_INDEX=3）
        for (i = 0, file_ptr = context->packet_data_ptr + PACKET_DATA_INDEX;
             (*file_ptr != 0) && (i < FILE_SIZE_LENGTH - 1);)
        {
            file_name[i++] = *file_ptr++; // 逐字节复制文件名到全局缓冲区
        }
        file_name[i] = '\0'; // 文件名末尾添加字符串结束符

        // 2.1.2 跳过文件名后的空字符分隔符，指向文件大小起始位置
        file_ptr++;

        // 2.2 提取文件大小：从空字符后读取，直到空格/空字符或达到大小字符串长度上限
        // 2.2.1 逐字节复制文件大小字符串到上下文缓冲区
        for (i = 0; (*file_ptr != ' ') && (*file_ptr != 0) && (i < FILE_SIZE_LENGTH);)
        {
            context->file_size_str_ptr[i++] = *file_ptr++;
        }
        context->file_size_str_ptr[i] = '\0'; // 文件大小字符串添加结束符

        // 2.2.2 转换文件大小字符串为整数，存入上下文并同步到全局变量app_size
        Str2Int(context->file_size_str_ptr, &context->file_size);
        app_size = context->file_size;

        // 3. 文件大小合法性校验：检查是否超出预擦除空间上限
        if (context->file_size > (int32_t) context->erased_size)
        {
            // 3.1 校验失败：发送双CA（0x18）中止传输，返回文件过大错误
            uart_send_8bit(CA);
            uart_send_8bit(CA);
            return YMODEM_ERROR_FILE_TOO_LARGE;
        }

        // 4. 协议应答：文件头校验通过，发送ACK（0x06）确认 + CRC16（0x43）表示使用CRC校验
        uart_send_8bit(ACK);
        uart_send_8bit(CRC16);
    } else
    {
        // 1.1 空文件名场景：表示Ymodem传输会话结束
        // 1.2 协议应答：发送ACK（0x06）确认结束，返回会话结束成功标识
        uart_send_8bit(ACK);
        return YMODEM_RESULT_OK; // 表示会话结束
    }

    // 5. 文件头处理完成：返回成功标识（进入数据传输阶段）
    return YMODEM_RESULT_OK;
}


/**
 * @brief  处理Ymodem数据数据包，将有效数据分页写入Flash（含防脏数据/越界保护）
 * @param  context: Ymodem协议上下文指针，包含Flash地址、缓冲区、文件大小等信息
 * @param  packet_length: 当前接收的数据包有效数据长度（128/1024字节）
 * @retval YmodemResult_t: 处理结果（成功/文件过大/Flash写入失败）
 * @note   核心流程：计算数据边界→截断无效数据→分页填充缓冲区→满页写入Flash→防越界/脏数据
 */
static YmodemResult_t Process_Data_Packet(YmodemContext_t *context, int32_t packet_length)
{
    // ===================== 防止脏数据写入逻辑开始 =====================
    // 1. 初始化数据指针：指向数据包有效数据起始位置（跳过包头/序号/CRC等开销）
    uint8_t *data_ptr = context->packet_data_ptr + PACKET_DATA_INDEX;

    // 2. 计算数据边界：确定当前已写入量、剩余待接收量，为数据截断做准备
    // 2.1 计算已写入Flash的总数据量（起始地址偏移 + 缓冲区未刷写偏移）
    uint32_t total_written = context->flash_addr - FLASH_START_ADDR + context->buffer_offset;
    // 2.2 计算文件剩余未接收的有效数据量
    int32_t remaining_file = context->file_size - total_written;

    // 2.3 初始化待处理数据量：默认接收整个数据包的有效数据
    int32_t remaining_data = packet_length;

    // 2.4 数据截断：只保留文件剩余的有效数据，丢弃填充的脏数据
    // 2.4.1 剩余文件小于包大小：截断为剩余文件大小，只处理有效部分
    if (remaining_file < remaining_data && remaining_file > 0)
    {
        remaining_data = remaining_file;
    }
    // 2.4.2 异常保护：文件已接收完成仍收到数据包，直接置0忽略所有数据
    else if (remaining_file <= 0)
    {
        remaining_data = 0;
    }

    // 3. 分页写入Flash：按Flash页大小填充缓冲区，满页则刷写到Flash
    while (remaining_data > 0)
    {
        // 3.1 计算当前缓冲区剩余可填充空间（Flash页大小 - 已填充偏移）
        uint32_t buffer_remaining = FLASH_PAGE_SIZE - context->buffer_offset;
        // 3.2 确定本次写入缓冲区的大小：取「剩余待处理数据」和「缓冲区剩余空间」的较小值
        uint32_t write_size = (remaining_data < buffer_remaining) ? remaining_data : buffer_remaining;

        // 3.3 越界保护：校验本次写入后是否超出预擦除的Flash空间
        if ((context->flash_addr - FLASH_START_ADDR + context->buffer_offset + write_size) > context->erased_size)
        {
            // 越界则发送双CA（0x18）中止传输，返回文件过大错误
            uart_send_8bit(CA);
            uart_send_8bit(CA);
            return YMODEM_ERROR_FILE_TOO_LARGE;
        }

        // 3.4 填充缓冲区：仅复制有效数据（剩余数据量），避免脏数据进入缓冲区
        memcpy(context->page_buffer_ptr + context->buffer_offset, data_ptr, write_size);
        // 3.5 更新指针和偏移：缓冲区偏移/数据指针/剩余待处理数据同步更新
        context->buffer_offset += write_size;
        data_ptr += write_size;
        remaining_data -= write_size;

        // 3.6 缓冲区满页处理：缓冲区偏移等于页大小时，刷写到Flash
        if (context->buffer_offset == FLASH_PAGE_SIZE)
        {
            // 3.6.1 写入Flash：整页写入目标地址
            if (Flash_write(context->page_buffer_ptr, context->flash_addr, FLASH_PAGE_SIZE) != 0)
            {
                // 写入失败则发送双CA中止传输，返回Flash写入失败错误
                uart_send_8bit(CA);
                uart_send_8bit(CA);
                return YMODEM_ERROR_FLASH_WRITE_FAILED;
            }
            // 3.6.2 更新Flash地址和缓冲区偏移：指向下一页，重置缓冲区偏移
            context->flash_addr += FLASH_PAGE_SIZE;
            context->buffer_offset = 0;
        }
    }
    // ===================== 防止脏数据写入逻辑结束 =====================

    // 4. 数据处理完成：所有有效数据已填充/写入Flash，返回成功
    return YMODEM_RESULT_OK;
}

/**
 * @brief  完成Ymodem传输末期的剩余数据写入：将缓冲区未满页的剩余数据对齐后写入Flash
 * @param  context: Ymodem协议上下文指针，包含Flash地址、缓冲区、剩余数据偏移等信息
 * @retval YmodemResult_t: 处理结果（成功/Flash写入失败）
 * @note   核心流程：判断剩余数据→按4字节对齐→填充空白区域→写入Flash→重置偏移
 * @attention Flash硬件要求：多数MCU Flash需按4字节（字）对齐写入，未对齐会导致写入失败
 */
static YmodemResult_t Finalize_Page_Write(YmodemContext_t *context)
{
    // 1. 判断缓冲区是否有未写入的剩余数据（偏移>0表示有剩余）
    if (context->buffer_offset > 0)
    {
        // 2. Flash写入对齐处理：按4字节（字）向上对齐剩余数据长度
        // 2.1 计算对齐后的写入长度：(当前偏移+3)整除4后再乘4，确保是4的整数倍
        uint32_t aligned_size = ((context->buffer_offset + 3) / 4) * 4;

        // 2.2 填充空白区域：对齐后超出原数据的部分用0xFF填充（Flash擦除后默认值）
        if (aligned_size > context->buffer_offset)
        {
            memset(context->page_buffer_ptr + context->buffer_offset, 0xFF, aligned_size - context->buffer_offset);
        }

        // 3. 写入对齐后的数据到Flash
        // 3.1 执行Flash写入操作，写入长度为对齐后的字节数
        if (Flash_write(context->page_buffer_ptr, context->flash_addr, aligned_size) != 0)
        {
            // 3.2 写入失败：发送双CA（0x18）中止传输，返回Flash写入失败错误
            uart_send_8bit(CA);
            uart_send_8bit(CA);
            return YMODEM_ERROR_FLASH_WRITE_FAILED;
        }

        // 4. 更新上下文状态：Flash地址偏移对齐后的长度，重置缓冲区偏移
        context->flash_addr += aligned_size;
        context->buffer_offset = 0;
    }

    // 5. 处理完成：无剩余数据/剩余数据已成功写入，返回成功
    return YMODEM_RESULT_OK;
}


/**
 * @brief  处理Ymodem传输过程中的错误和重试逻辑，控制最大错误次数
 * @param  context: Ymodem协议上下文指针，包含错误计数、会话状态等信息
 * @retval YmodemResult_t: 处理结果（成功/超时错误）
 * @note   核心流程：错误计数累加→判断最大错误次数→超阈值则中止传输→未超则发送CRC16请求重发
 */
static YmodemResult_t Handle_Error_Condition(YmodemContext_t *context)
{
    // 1. 错误计数累加：仅当会话已开始（session_begin>0）时，才统计错误次数
    if (context->session_begin > 0)
    {
        context->errors++;
    }

    // 2. 最大错误次数判断：超过阈值则中止传输
    if (context->errors > MAX_ERRORS)
    {
        // 2.1 发送双CA（0x18）指令中止传输，返回超时错误
        uart_send_8bit(CA);
        uart_send_8bit(CA);
        return YMODEM_ERROR_TIMEOUT;
    }

    // 3. 未超错误阈值：发送CRC16（0x43）指令，请求发送方重发数据包
    uart_send_8bit(CRC16);
    return YMODEM_RESULT_OK;
}

/**
 * @brief  Ymodem协议主接收函数（模块化重构版）：接收文件并写入Flash，优化栈空间占用
 * @param  erased_size: Flash预擦除的总空间大小（字节），用于校验文件是否超限
 * @retval int32_t: 成功返回接收的文件大小；失败返回对应错误码（YmodemResult_t枚举值）
 * @note   核心流程：初始化会话→主会话循环→单文件接收循环→解包/校验/写入Flash→错误处理→收尾写入
 * @attention 内存优化：栈上缓冲区大小可控，上下文结构体轻量化（约几十字节），避免栈溢出
 */
int32_t Ymodem_Receive(uint32_t erased_size)
{
    // 1. 栈空间优化：定义可控大小的缓冲区，避免大数组占用过多栈空间
    // 1.1 数据包缓冲区：兼容1024字节最大包+协议开销+预留字节
    uint8_t packet_data[PACKET_1K_SIZE + PACKET_OVERHEAD + 2];
    // 1.2 文件大小字符串缓冲区：存储解析后的文件大小字符
    uint8_t file_size_str[FILE_SIZE_LENGTH];
    // 1.3 Flash页缓冲区：4字节对齐（__attribute__((aligned(4)))），满足Flash写入硬件要求
    uint8_t page_buffer[FLASH_PAGE_SIZE] __attribute__((aligned(4)));

    // 2. 初始化Ymodem上下文：结构体清零，绑定缓冲区指针和预擦除空间大小
    YmodemContext_t context = {0};
    context.packet_data_ptr = packet_data; // 绑定数据包缓冲区指针
    context.file_size_str_ptr = file_size_str; // 绑定文件大小字符串缓冲区指针
    context.page_buffer_ptr = page_buffer; // 绑定Flash页缓冲区指针
    context.erased_size = erased_size; // 设置Flash预擦除空间大小

    // 3. 初始化接收会话：重置会话状态、错误计数、Flash地址等
    Initialize_Receive_Session(&context);

    // 4. 主会话循环：处理多文件传输（Ymodem支持），session_done置1则退出
    while (!context.session_done)
    {
        // 4.1 重置单文件接收状态：文件未完成、数据包接收计数清零
        context.file_done = 0;
        context.packets_received = 0;

        // 5. 单文件接收循环：接收单个文件的所有数据包，file_done置1则退出
        while (!context.file_done)
        {
            int32_t packet_length = 0; // 存储当前接收数据包的有效长度（输出参数）

            // 5.1 接收单个数据包：解包并返回结果，超时时间为NAK_TIMEOUT
            YmodemResult_t result = Receive_Packet(context.packet_data_ptr, &packet_length, NAK_TIMEOUT);

            // 5.2 根据数据包接收结果分支处理
            switch (result)
            {
                case YMODEM_RESULT_OK: // 数据包接收成功
                    // 5.2.1 重置错误计数：接收成功则清空历史错误
                    context.errors = 0;

                    // 5.2.2 分支1：传输取消（packet_length=-1，双CA指令触发）
                    if (packet_length == -1)
                    {
                        uart_send_8bit(ACK); // 发送ACK（0x06）确认取消
                        return 0; // 返回0表示传输取消
                    }
                    // 5.2.3 分支2：文件传输结束（packet_length=0，EOT指令触发）
                    else if (packet_length == 0)
                    {
                        uart_send_8bit(ACK); // 发送ACK确认文件结束

                        // 5.2.3.1 收尾写入：将缓冲区剩余数据对齐后写入Flash
                        YmodemResult_t finalize_result = Finalize_Page_Write(&context);
                        if (finalize_result != YMODEM_RESULT_OK)
                        {
                            return finalize_result; // 写入失败则返回对应错误
                        }

                        context.file_done = 1; // 标记单文件接收完成
                    }
                    // 5.2.4 分支3：有效数据数据包（packet_length=128/1024）
                    else
                    {
                        // 5.2.4.1 校验数据包序号：确保接收顺序正确
                        if ((context.packet_data_ptr[PACKET_SEQNO_INDEX] & 0xff) != (context.packets_received & 0xff))
                        {
                            uart_send_8bit(NAK); // 序号错误，发送NAK（0x15）请求重发
                        } else
                        {
                            // 5.2.4.2 子分支1：文件头数据包（第一个数据包，序号0）
                            if (context.packets_received == 0)
                            {
                                // 解析文件头：提取文件名、文件大小并校验空间
                                YmodemResult_t header_result = Process_File_Header(&context);
                                if (header_result == YMODEM_RESULT_OK)
                                {
                                    // 检查是否为空文件名（表示整个Ymodem会话结束）
                                    if (context.packet_data_ptr[PACKET_DATA_INDEX] == 0)
                                    {
                                        context.file_done = 1; // 标记单文件完成
                                        context.session_done = 1; // 标记整个会话完成
                                    }
                                }
                                // 文件头处理失败（如文件过大），直接返回错误
                                else if (header_result != YMODEM_RESULT_OK)
                                {
                                    return header_result;
                                }
                            }
                            // 5.2.4.3 子分支2：数据数据包（非文件头，序号≥1）
                            else
                            {
                                // 处理数据并写入Flash：含防脏数据、分页写入逻辑
                                YmodemResult_t data_result = Process_Data_Packet(&context, packet_length);
                                if (data_result != YMODEM_RESULT_OK)
                                {
                                    return data_result; // 写入失败则返回对应错误
                                }

                                uart_send_8bit(ACK); // 数据写入成功，发送ACK确认
                            }
                            // 5.2.4.4 更新会话状态：数据包计数+1，标记会话已开始
                            context.packets_received++;
                            context.session_begin = 1;
                        }
                    }
                    break;

                case YMODEM_USER_ABORT: // 发送方主动中止（ABORT1/ABORT2指令）
                    // 发送双CA中止传输，返回发送方中止错误
                    uart_send_8bit(CA);
                    uart_send_8bit(CA);
                    return YMODEM_ERROR_SENDER_ABORT;

                default: {
                    // 其他错误（超时/CRC失败/序号错误等）
                    // 处理错误并重试：累加错误计数，判断是否超限
                    YmodemResult_t error_result = Handle_Error_Condition(&context);
                    if (error_result != YMODEM_RESULT_OK)
                    {
                        return error_result; // 错误超限则返回对应错误
                    }
                    break;
                }
            }
        }
    }

    // 6. 整个Ymodem会话完成：返回接收的文件总大小
    return (int32_t) context.file_size;
}