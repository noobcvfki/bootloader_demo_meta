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

#define RETURN_CHECK(x,log) do{                                   \
                            if(FLASH_OK != x){                    \
                                ERROR_LOG(log);                   \
                                return x;                         \
                            }                                     \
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
//
// // 检查地址是否64K对齐(大block
// static uint8_t W25Q64JV_Handler_Is64KAligned(uint32_t Addr) {
//     return (Addr & 0xFFFF) == 0 ? 1 : 0;
// }
//
// // 检查地址是否32K对齐（小block
// static uint8_t W25Q64JV_Handler_Is32KAligned(uint32_t Addr) {
//     return (Addr & 0x7FFF) == 0 ? 1 : 0;
// }
//
// // 检查地址是否4K对齐(扇区
// static uint8_t W25Q64JV_Handler_Is4KAligned(uint32_t Addr) {
//     return (Addr & 0x0FFF) == 0 ? 1 : 0;
// }
//
// // 检查地址是否256对齐（页对齐）
// static uint8_t W25Q64JV_Handler_IsPageAligned(uint32_t Addr) {
//     return (Addr & 0x00FF) == 0 ? 1 : 0;
// }
// flash_status_t W25Q64JV_Handler_Init(
//     Flash_Handle_t Handler,
//     BSP_W24Q64xx_Handle_t Flash_Handle,
//     W25Q64JV_Handler_Mode_t Mode,
//     uint8_t *ExternalBuf,  // 外部缓冲区首地址（写模式必填，读模式可选）
//     uint32_t Buf_Size,     // 外部缓冲区大小（写模式需≥阈值，读模式可选）
//     W25Q64JV_Handler_Threshold_t WriteThreshold,  // 写模式必填，读模式填0
//     uint32_t StartAddr     // 写模式=起始写入地址（需对齐）；读模式=起始读取地址（可选）
// )
// {
//     NULL_CHECK(Handler);
//     NULL_CHECK(Flash_Handle);
//     memset(Handler,0,sizeof(Flash_Handler_t));
//     Handler->Flash_Handle = Flash_Handle;
//     Handler->Mode = Mode;
//     Handler->IsInit = 0;
//     switch (Mode) {
//         //只读模式，参数：
//         //ExternalBuf缓冲区地址，，读取开始地址StartAddr，缓冲区大小buf_size
//         case W25Q64JV_HANDLER_MODE_READ:
//             DEBUG_LOG("only read mod ");
//             // 读模式：仅初始化读取地址（可选）
//             Handler->Flash_ReadAddr = StartAddr;
//             // 读模式可传入缓冲区（用于存储读取数据），也可省略
//             Handler->Buf = ExternalBuf;
//             Handler->Buf_Size = Buf_Size;
//             break;
//             //只写模式，参数：
//             //ExternalBuf缓冲区地址，，写入开始地址StartAddr，缓冲区大小buf_size
//         case W25Q64JV_HANDLER_MODE_WRITE:
//             DEBUG_LOG("only write mod ");
//             // 写模式：强制校验缓冲区和阈值
//             if (ExternalBuf == NULL ||
//                 Buf_Size == 0       ||
//                 WriteThreshold == W25Q64JV_HANDLER_NOT_WRITE) {
//                 ERROR_LOG("write mod but ng in PARAMETER");
//                 return FLASH_ERRORPARAMETER;
//             }
//             if (Buf_Size < WriteThreshold) {
//                 ERROR_LOG("write mod but Buf_Size is ng");
//                 return FLASH_ERRORPARAMETER;  // 缓冲区需≥阈值
//             }
//             // 校验起始地址对齐
//             if (((WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_32KBIT) &&
//                  (!W25Q64JV_Handler_Is32KAligned(StartAddr))))
//             {
//                 ERROR_LOG("32KBit write but start address is ng");
//                 return FLASH_ERRORPARAMETER;
//             }
//             if ((WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_64KBIT) &&
//                 (!W25Q64JV_Handler_Is64KAligned(StartAddr)))
//             {
//                 ERROR_LOG("64KBit write but start address is ng");
//                 return FLASH_ERRORPARAMETER;
//             }
//             // 初始化写模式参数
//             Handler->Buf = ExternalBuf;
//             Handler->Buf_Size = Buf_Size;
//             Handler->WriteThreshold = WriteThreshold;
//             Handler->Flash_WriteAddr = StartAddr;
//             Handler->Buf_CurrLen = 0;
//             break;
//
//         case W25Q64JV_HANDLER_MODE_RW:
//             DEBUG_LOG("read and write mod ");
//             // 读写模式：兼顾两者，缓冲区需满足写模式要求
//             if (ExternalBuf == NULL ||
//                 Buf_Size == 0       ||
//                 WriteThreshold == W25Q64JV_HANDLER_NOT_WRITE) {
//                 ERROR_LOG("read and write but write parameter is ng");
//                 return FLASH_ERRORPARAMETER;
//                 }
//             if (Buf_Size < WriteThreshold) {
//                 return FLASH_ERRORPARAMETER;
//             }
//             // 校验起始地址对齐
//             if (((WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_32KBIT) &&
//                  (!W25Q64JV_Handler_Is32KAligned(StartAddr))))
//             {
//                 ERROR_LOG("read and write but start address is ng");
//                 return FLASH_ERRORPARAMETER;
//             }
//             if ((WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_64KBIT) &&
//                 (!W25Q64JV_Handler_Is64KAligned(StartAddr)))
//             {
//                 ERROR_LOG("read and write but start address is ng");
//                 return FLASH_ERRORPARAMETER;
//             }
//             Handler->Buf = ExternalBuf;
//             Handler->Buf_Size = Buf_Size;
//             Handler->WriteThreshold = WriteThreshold;
//             Handler->Flash_WriteAddr = StartAddr;
//             Handler->Flash_ReadAddr = StartAddr;  // 读写起始地址可不同，这里默认一致
//             Handler->Buf_CurrLen = 0;
//             break;
//
//         default:
//             ERROR_LOG("not have mod");
//             return FLASH_ERRORPARAMETER;
//     }
//
//     Handler->IsInit = 1;
//     return FLASH_OK;
// }
//
// // 写入数据到外部缓冲区（仅写模式有效）
// flash_status_t W25Q64JV_Handler_BufWrite(
//     Flash_Handle_t Handler,
//     const uint8_t *pData,
//     uint32_t Len
// )
// {
//     NULL_CHECK(Handler);
//     NULL_CHECK(pData);
//     if (0 == Len)
//     {
//         ERROR_LOG("write but len is 0");
//         return FLASH_ERRORPARAMETER;
//     }
//     if (Handler->Mode == W25Q64JV_HANDLER_MODE_READ)
//     {
//         ERROR_LOG("read mod but want write");
//         return FLASH_ERRORPARAMETER;
//     }
//     uint32_t remaining = Len;
//     flash_status_t ret = FLASH_OK;
//     while (remaining > 0)
//     {
//         // 计算缓冲区剩余空间
//         uint32_t buf_free = Handler->Buf_Size - Handler->Buf_CurrLen;
//         if (buf_free == 0 || buf_free > Handler->Buf_Size) {
//             ERROR_LOG("buf not have space");
//             return FLASH_ERRORNOMEMORY;  // 缓冲区已满，需先Flush
//         }
//         //如果剩余空间可以容纳需要搬运的数据
//         if (buf_free >= remaining)
//         {
//             memcpy(&Handler->Buf[Handler->Buf_CurrLen],
//                                           pData + (Len - remaining), remaining);
//             Handler->Buf_CurrLen += remaining;
//         }
//         else
//         {
//             memcpy(&Handler->Buf[Handler->Buf_CurrLen],
//                                           pData + (Len - remaining), buf_free);
//             Handler->Buf_CurrLen += buf_free;
//             remaining -= buf_free;
//         }
//         // 达到阈值，写入Flash
//         if (Handler->Buf_CurrLen >= Handler->WriteThreshold) {
//             // 擦除目标Block
//             if (Handler->WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_32KBIT)
//             {
//                 ret = W25Qx_Erase_32KBlock(Handler->Flash_Handle, Handler->Flash_WriteAddr);
//                 RETURN_CHECK(ret,"erase 32K block is ng");
//             }
//             else if (Handler->WriteThreshold == W25Q64JV_HANDLER_THRESHOLD_64KBIT)
//             {
//                 ret = W25Qx_Erase_64KBlock(Handler->Flash_Handle, Handler->Flash_WriteAddr);
//                 RETURN_CHECK(ret,"erase 64K block is ng");
//             }
//             else
//             {
//                 ERROR_LOG("read mod but write");
//                 return FLASH_ERRORPARAMETER;
//             }
//
//             // 逐页写入Flash
//             uint32_t write_len = Handler->WriteThreshold;
//             uint32_t write_addr = Handler->Flash_WriteAddr;
//             uint8_t *write_buf = Handler->Buf;
//
//             while (write_len > 0) {
//                 //写入长度是否能写满一个页
//                 if (write_len > W25Q64JV_PAGE_SIZE)
//                 {
//                     //如果不够写入一个页,就先写一个页
//                     ret = W25Qx_Write(Handler->Flash_Handle, write_buf,
//                                                 write_addr, W25Q64JV_PAGE_SIZE);
//                     RETURN_CHECK(ret,"write to flash is ng");
//                     write_addr += W25Q64JV_PAGE_SIZE;
//                     write_buf += W25Q64JV_PAGE_SIZE;
//                     write_len -= W25Q64JV_PAGE_SIZE;
//                 }
//                 else
//                 {
//                     //如果够写入,就写完
//                     ret = W25Qx_Write(Handler->Flash_Handle, write_buf,
//                                                 write_addr, write_len);
//                     RETURN_CHECK(ret,"write to flash is ng");
//                     write_addr += write_len;
//                     write_buf += write_len;
//                     write_len = 0;
//                 }
//             }
//
//             // 更新状态
//             Handler->Flash_WriteAddr += Handler->WriteThreshold;
//             Handler->Buf_CurrLen -= Handler->WriteThreshold;  // 剩余未达阈值的数据保留
//             // 移动剩余数据到缓冲区起始位置
//             if (Handler->Buf_CurrLen > 0) {
//                 memmove(Handler->Buf,&Handler->Buf[Handler->WriteThreshold],
//                                                           Handler->Buf_CurrLen);
//             }
//         }
//     }
//     return ret;
// }
//
// // 收尾函数：刷新缓冲区剩余数据到 Flash（仅写模式有效）
// flash_status_t W25Q64JV_Handler_Flush(Flash_Handle_t Handler)
// {
//     NULL_CHECK(Handler);
//     if (0 == Handler->IsInit) return FLASH_ERRORRESOURCE;
//     if (Handler->Mode == W25Q64JV_HANDLER_MODE_READ)
//     {
//         ERROR_LOG("is read but want write");
//         return FLASH_ERRORPARAMETER;
//     }
//     flash_status_t ret = FLASH_OK;
//     uint32_t erase_addr = Handler->Flash_WriteAddr;
// }
//
// // 从 Flash 读取数据到外部缓冲区（仅读/读写模式有效）
// flash_status_t W25Q64JV_Handler_BufRead(
//     Flash_Handle_t Handler,
//     uint8_t *pData,
//     uint32_t ReadAddr,
//     uint32_t Len
// );
//
// // -------------------------- 原有 Block/页/寄存器操作（适配读写模式） --------------------------
// // 32KB Block 写入（仅写模式有效）
// flash_status_t W25Q64JV_Handler_Block32K_Write(
//     Flash_Handle_t Handler,
//     uint32_t BlockAddr,
//     const uint8_t *pData
// );
//
// // 32KB Block 读取（仅读/读写模式有效）
// flash_status_t W25Q64JV_Handler_Block32K_Read(
//     Flash_Handle_t Handler,
//     uint32_t BlockAddr,
//     uint8_t *pData
// );
//
// // 状态寄存器操控（所有模式有效）
// flash_status_t W25Q64JV_Handler_SR_Read(
//     Flash_Handle_t Handler,
//     W25Q64JV_SR_Num_t SR_Num,
//     uint16_t *SR_Val
// );
//
// flash_status_t W25Q64JV_Handler_SR_Write(
//     Flash_Handle_t Handler,
//     W25Q64JV_SR_Num_t SR_Num,
//     uint16_t SR_Val,
//     W25Q64JV_WriteMod_t WriteType
// );
//
// // 保护/解除保护（所有模式有效）
// flash_status_t W25Q64JV_Handler_Protect(
//     Flash_Handle_t Handler,
//     uint32_t ProtectAddr,
//     uint32_t ProtectSize,
//     W25Q64JV_WriteMod_t WriteType
// );
//
// flash_status_t W25Q64JV_Handler_Unprotect(
//     Flash_Handle_t Handler,
//     W25Q64JV_WriteMod_t WriteType
// );