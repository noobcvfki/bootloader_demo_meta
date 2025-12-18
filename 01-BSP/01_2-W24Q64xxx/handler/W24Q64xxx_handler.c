//
// Created by capting on 2025/12/16.
//
//******************************** Includes *********************************//
#include "W24Q64xxx_handler.h"
#include "elog.h"
//******************************** Includes *********************************//
//---------------------------------------------------------------------------//
//******************************** Defines **********************************//
#ifdef LOG_TAG
    #undef LOG_TAG
    #define LOG_TAG "eeprom_driver"
#else
    #define LOG_TAG "eeprom_driver"
#endif

#ifdef DEBUG
#undef DEBUG
#define DEBUG
#else
#define DEBUG
#endif

// #undef DEBUG

#ifdef DEBUG
    #define DEBUG_LOG(x,...)   log_d(x,##__VA_ARGS__)
    #define ERROR_LOG(x,...)   log_e(x,##__VA_ARGS__)
#else
#define DEBUG_LOG(x,...)    do { (void)0; } while(0)
#define ERROR_LOG(x,...)    do { (void)0; } while(0)
#endif

#define NULL_CHECK(x) do{                                     \
                            if(NULL == x){                    \
                                ERROR_LOG("check null ptr");  \
                          return FLASH_ERRORNULL;             \
                            }                                 \
                        }while (0)

#define RETURN_CHECK(x) do{                                   \
                            if(FLASH_OK != x){                \
                                ERROR_LOG("function is ng");  \
                                ret = x;                      \
                            }                                 \
                        }while (0)
//******************************** Defines **********************************//
//---------------------------------------------------------------------------//
//******************************** Macros ***********************************//
//******************************** Macros ***********************************//
//---------------------------------------------------------------------------//
//******************************** 函数声明   *********************************//
//******************************** 函数声明   *********************************//
//---------------------------------------------------------------------------//
//******************************** Variables ********************************//
//******************************** Variables ********************************//
//---------------------------------------------------------------------------//
//******************************** Functions ********************************//
//******************************** Functions ********************************//
//---------------------------------------------------------------------------//

// -------------------------- 私有工具函数 --------------------------

// 检查地址是否64K对齐(大block
static uint8_t W25Q64JV_Handler_Is64KAligned(uint32_t Addr) {
    return (Addr & 0xFFFF) == 0 ? 1 : 0;
}

// 检查地址是否32K对齐（小block
static uint8_t W25Q64JV_Handler_Is32KAligned(uint32_t Addr) {
    return (Addr & 0x7FFF) == 0 ? 1 : 0;
}

// 检查地址是否4K对齐(扇区
static uint8_t W25Q64JV_Handler_Is4KAligned(uint32_t Addr) {
    return (Addr & 0x0FFF) == 0 ? 1 : 0;
}

// 检查地址是否256对齐（页对齐）
static uint8_t W25Q64JV_Handler_IsPageAligned(uint32_t Addr) {
    return (Addr & 0x00FF) == 0 ? 1 : 0;
}
flash_status_t W25Q64JV_Handler_Init(
    Flash_Handle_t Handler,
    BSP_W24Q64xx_Handle_t Flash_Handle,
    W25Q64JV_Handler_Mode_t Mode,
    uint8_t *ExternalBuf,  // 外部缓冲区首地址（写模式必填，读模式可选）
    uint32_t Buf_Size,     // 外部缓冲区大小（写模式需≥阈值，读模式可选）
    W25Q64JV_Handler_Threshold_t WriteThreshold,  // 写模式必填，读模式填0
    uint32_t StartAddr     // 写模式=起始写入地址（需对齐）；读模式=起始读取地址（可选）
)
{
    NULL_CHECK(Handler);
    NULL_CHECK(Flash_Handle);
    NULL_CHECK(ExternalBuf);
    memset(Handler,0,sizeof(Flash_Handler_t));
    Handler->Flash_Handle = Flash_Handle;
    Handler->Mode = Mode;
    Handler->IsInit = 0;
    switch (Mode) {
        case W25Q64JV_HANDLER_MODE_READ:
            // 读模式：仅初始化读取地址（可选）
            Handler->Flash_ReadAddr = StartAddr;
            // 读模式可传入缓冲区（用于存储读取数据），也可省略
            Handler->Buf = ExternalBuf;
            Handler->Buf_Size = Buf_Size;
            break;

        case W25Q64JV_HANDLER_MODE_WRITE:
            // 写模式：强制校验缓冲区和阈值
            if (Buf_Size == 0 || WriteThreshold == 0) {
                return FLASH_ERRORPARAMETER;
            }
            if (Buf_Size < WriteThreshold) {
                return FLASH_ERRORPARAMETER;  // 缓冲区需≥阈值
            }
            // 校验起始地址对齐
            if (((WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_32KBIT) &&
                 (!W25Q64JV_Handler_Is32KAligned(StartAddr))))
            {
                return FLASH_ERRORPARAMETER;
            }
            if ((WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_64KBIT) &&
                (!W25Q64JV_Handler_Is64KAligned(StartAddr)))
            {
                return FLASH_ERRORPARAMETER;
            }
            // 初始化写模式参数
            Handler->Buf = ExternalBuf;
            Handler->Buf_Size = Buf_Size;
            Handler->WriteThreshold = WriteThreshold;
            Handler->Flash_WriteAddr = StartAddr;
            Handler->Buf_CurrLen = 0;
            break;

        case W25Q64JV_HANDLER_MODE_RW:
            // 读写模式：兼顾两者，缓冲区需满足写模式要求
            if (ExternalBuf == NULL || Buf_Size == 0 || WriteThreshold == 0) {
                return FLASH_ERRORPARAMETER;
            }
            if (Buf_Size < WriteThreshold) {
                return FLASH_ERRORPARAMETER;
            }
            // 校验起始地址对齐
            if (((WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_32KBIT) &&
                 (!W25Q64JV_Handler_Is32KAligned(StartAddr))))
            {
                return FLASH_ERRORPARAMETER;
            }
            if ((WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_64KBIT) &&
                (!W25Q64JV_Handler_Is64KAligned(StartAddr)))
            {
                return FLASH_ERRORPARAMETER;
            }
            Handler->Buf = ExternalBuf;
            Handler->Buf_Size = Buf_Size;
            Handler->WriteThreshold = WriteThreshold;
            Handler->Flash_WriteAddr = StartAddr;
            Handler->Flash_ReadAddr = StartAddr;  // 读写起始地址可不同，这里默认一致
            Handler->Buf_CurrLen = 0;
            break;

        default:
            return FLASH_ERRORPARAMETER;
    }

    Handler->IsInit = 1;
    return FLASH_OK;
}

// 写入数据到外部缓冲区（仅写模式有效）
flash_status_t W25Q64JV_Handler_BufWrite(
    Flash_Handle_t Handler,
    const uint8_t *pData,
    uint32_t Len
);

// 收尾函数：刷新缓冲区剩余数据到 Flash（仅写模式有效）
flash_status_t W25Q64JV_Handler_Flush(Flash_Handle_t *Handler);

// 从 Flash 读取数据到外部缓冲区（仅读/读写模式有效）
flash_status_t W25Q64JV_Handler_BufRead(
    Flash_Handle_t Handler,
    uint8_t *pData,
    uint32_t ReadAddr,
    uint32_t Len
);

// -------------------------- 原有 Block/页/寄存器操作（适配读写模式） --------------------------
// 32KB Block 写入（仅写模式有效）
flash_status_t W25Q64JV_Handler_Block32K_Write(
    Flash_Handle_t Handler,
    uint32_t BlockAddr,
    const uint8_t *pData
);

// 32KB Block 读取（仅读/读写模式有效）
flash_status_t W25Q64JV_Handler_Block32K_Read(
    Flash_Handle_t Handler,
    uint32_t BlockAddr,
    uint8_t *pData
);

// 状态寄存器操控（所有模式有效）
flash_status_t W25Q64JV_Handler_SR_Read(
    Flash_Handle_t Handler,
    W25Q64JV_SR_Num_t SR_Num,
    uint16_t *SR_Val
);

flash_status_t W25Q64JV_Handler_SR_Write(
    Flash_Handle_t Handler,
    W25Q64JV_SR_Num_t SR_Num,
    uint16_t SR_Val,
    W25Q64JV_WriteMod_t WriteType
);

// 保护/解除保护（所有模式有效）
flash_status_t W25Q64JV_Handler_Protect(
    Flash_Handle_t Handler,
    uint32_t ProtectAddr,
    uint32_t ProtectSize,
    W25Q64JV_WriteMod_t WriteType
);

flash_status_t W25Q64JV_Handler_Unprotect(
    Flash_Handle_t Handler,
    W25Q64JV_WriteMod_t WriteType
);