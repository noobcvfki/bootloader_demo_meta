//
// Created by capting on 2025/12/15.
//

#ifndef BOOTLODER_DEMO_W24Q64XXX_REG_H
#define BOOTLODER_DEMO_W24Q64XXX_REG_H
#include "stdint.h"

// 存储容量定义
#define W25Q64JV_TOTAL_BYTES     0x800000UL  // 8MB (64M-bit)
#define W25Q64JV_PAGE_SIZE       256UL       // 页大小：256字节
#define W25Q64JV_SECTOR_SIZE     0x1000UL    // 扇区大小：4KB
#define W25Q64JV_BLOCK32_SIZE    0x8000UL    // 32KB块大小
#define W25Q64JV_BLOCK64_SIZE    0x10000UL   // 64KB块大小

// 存储结构数量
#define W25Q64JV_TOTAL_PAGES     32768UL     // 总页数：32768
#define W25Q64JV_TOTAL_SECTORS   2048UL      // 总扇区数：2048
#define W25Q64JV_TOTAL_BLOCK32   256UL       // 32KB块总数：256
#define W25Q64JV_TOTAL_BLOCK64   128UL       // 64KB块总数：128

// 电压与温度范围
#define W25Q64JV_VCC_MIN         2.7F        // 最小工作电压：2.7V
#define W25Q64JV_VCC_MAX         3.6F        // 最大工作电压：3.6V
#define W25Q64JV_TEMP_MIN        -40         // 最小工作温度：-40℃
#define W25Q64JV_TEMP_MAX        85          // 标准工作温度：85℃
#define W25Q64JV_TEMP_MAX_PLUS   105         // 扩展工作温度：105℃

// 时钟频率
#define W25Q64JV_SPI_MAX_FREQ    133000000UL // 最大SPI时钟：133MHz
#define W25Q64JV_READ_MAX_FREQ   50000000UL  // 普通读时钟：50MHz

// 基础指令
#define W25Q64JV_CMD_WRITE_ENABLE       0x06    // 写使能
#define W25Q64JV_CMD_VOLATILE_WE        0x50    // volatile状态寄存器写使能
#define W25Q64JV_CMD_WRITE_DISABLE      0x04    // 写禁止
#define W25Q64JV_CMD_POWER_DOWN         0xB9    // 掉电模式
#define W25Q64JV_CMD_RELEASE_PD_ID      0xAB    // 释放掉电/读器件ID
#define W25Q64JV_CMD_ENABLE_RESET       0x66    // 使能复位
#define W25Q64JV_CMD_RESET_DEVICE       0x99    // 器件复位

// 读指令
#define W25Q64JV_CMD_READ_DATA          0x03    // 普通读
#define W25Q64JV_CMD_FAST_READ          0x0B    // 快速读
#define W25Q64JV_CMD_FAST_READ_DUAL_OUT 0x3B    // 双路输出快速读
#define W25Q64JV_CMD_FAST_READ_QUAD_OUT 0x6B    // 四路输出快速读
#define W25Q64JV_CMD_FAST_READ_DUAL_IO  0xBB    // 双路I/O快速读
#define W25Q64JV_CMD_FAST_READ_QUAD_IO  0xEB    // 四路I/O快速读
#define W25Q64JV_CMD_SET_BURST_WRAP     0x77    // 设置突发包裹模式

// 标识读指令
#define W25Q64JV_CMD_READ_JEDEC_ID      0x9F    // 读JEDEC ID
#define W25Q64JV_CMD_READ_MFG_DEV_ID    0x90    // 读厂商/器件ID
#define W25Q64JV_CMD_READ_DUAL_ID       0x92    // 双路I/O读标识
#define W25Q64JV_CMD_READ_QUAD_ID       0x94    // 四路I/O读标识
#define W25Q64JV_CMD_READ_UNIQUE_ID     0x4B    // 读唯一ID（64位）
#define W25Q64JV_CMD_READ_SFDP          0x5A    // 读SFDP寄存器

// 擦除指令
#define W25Q64JV_CMD_SECTOR_ERASE       0x20    // 4KB扇区擦除
#define W25Q64JV_CMD_BLOCK32_ERASE      0x52    // 32KB块擦除
#define W25Q64JV_CMD_BLOCK64_ERASE      0xD8    // 64KB块擦除
#define W25Q64JV_CMD_CHIP_ERASE1        0xC7    // 整片擦除（指令1）
#define W25Q64JV_CMD_CHIP_ERASE2        0x60    // 整片擦除（指令2）
#define W25Q64JV_CMD_ERASE_SUSPEND      0x75    // 擦除/编程暂停
#define W25Q64JV_CMD_ERASE_RESUME       0x7A    // 擦除/编程恢复

// 编程指令
#define W25Q64JV_CMD_PAGE_PROGRAM       0x02    // 页编程（1-256字节）
#define W25Q64JV_CMD_QUAD_PAGE_PROGRAM  0x32    // 四路I/O页编程

// 状态寄存器指令
#define W25Q64JV_CMD_READ_SR1           0x05    // 读状态寄存器1
#define W25Q64JV_CMD_READ_SR2           0x35    // 读状态寄存器2
#define W25Q64JV_CMD_READ_SR3           0x15    // 读状态寄存器3
#define W25Q64JV_CMD_WRITE_SR1          0x01    // 写状态寄存器1
#define W25Q64JV_CMD_WRITE_SR2          0x31    // 写状态寄存器2
#define W25Q64JV_CMD_WRITE_SR3          0x11    // 写状态寄存器3

// 安全寄存器指令
#define W25Q64JV_CMD_READ_SECURITY      0x48    // 读安全寄存器
#define W25Q64JV_CMD_PROGRAM_SECURITY   0x42    // 编程安全寄存器
#define W25Q64JV_CMD_ERASE_SECURITY     0x44    // 擦除安全寄存器

// 块/扇区锁定指令
#define W25Q64JV_CMD_LOCK_BLOCK         0x36    // 单独块/扇区锁定
#define W25Q64JV_CMD_UNLOCK_BLOCK       0x39    // 单独块/扇区解锁
#define W25Q64JV_CMD_READ_LOCK_STATUS   0x3D    // 读块/扇区锁定状态
#define W25Q64JV_CMD_GLOBAL_LOCK        0x7E    // 全局锁定
#define W25Q64JV_CMD_GLOBAL_UNLOCK      0x98    // 全局解锁

// 状态寄存器1（SR1）位定义
#define W25Q64JV_SR1_BUSY_BIT           0x01    // 忙状态位（1=忙）
#define W25Q64JV_SR1_WEL_BIT            0x02    // 写使能锁存位（1=使能）
#define W25Q64JV_SR1_BP0_BIT            0x04    // 块保护位0
#define W25Q64JV_SR1_BP1_BIT            0x08    // 块保护位1
#define W25Q64JV_SR1_BP2_BIT            0x10    // 块保护位2
#define W25Q64JV_SR1_TB_BIT             0x20    // 上下块保护选择位（0=上，1=下）
#define W25Q64JV_SR1_SEC_BIT            0x40    // 扇区/块保护选择位（0=64KB，1=4KB）
#define W25Q64JV_SR1_SRP0_BIT           0x80    // 状态寄存器保护位0

// 状态寄存器2（SR2）位定义
#define W25Q64JV_SR2_SUS_BIT            0x8000  // 暂停状态位（1=暂停）
#define W25Q64JV_SR2_CMP_BIT            0x4000  // 互补保护位
#define W25Q64JV_SR2_LB1_BIT            0x2000  // 安全寄存器锁定位1
#define W25Q64JV_SR2_LB2_BIT            0x1000  // 安全寄存器锁定位2
#define W25Q64JV_SR2_LB3_BIT            0x0800  // 安全寄存器锁定位3
#define W25Q64JV_SR2_QE_BIT             0x0200  // 四路I/O使能位（1=使能）
#define W25Q64JV_SR2_SRL_BIT            0x0100  // 状态寄存器锁定位

// 状态寄存器3（SR3）位定义
#define W25Q64JV_SR3_WPS_BIT            0x0800  // 写保护方案选择位（0=默认，1=单独锁定）
#define W25Q64JV_SR3_DRV0_BIT           0x0400  // 输出驱动强度位0
#define W25Q64JV_SR3_DRV1_BIT           0x0200  // 输出驱动强度位1

// 安全寄存器地址（24位）
#define W25Q64JV_SECURITY_ADDR1         0x001000UL  // 安全寄存器1（256字节）
#define W25Q64JV_SECURITY_ADDR2         0x002000UL  // 安全寄存器2（256字节）
#define W25Q64JV_SECURITY_ADDR3         0x003000UL  // 安全寄存器3（256字节）
#define W25Q64JV_SECURITY_SIZE          256UL       // 单个安全寄存器大小

// 厂商与器件ID
#define W25Q64JV_MFG_ID                 0xEF    // 厂商ID（Winbond）
#define W25Q64JV_DEVICE_ID              0x16    // 器件ID
#define W25Q64JV_JEDEC_ID_MFG           0xEF    // JEDEC厂商ID
#define W25Q64JV_JEDEC_ID_TYPE          0x40    // JEDEC器件类型（IQ/JQ版本）
#define W25Q64JV_JEDEC_ID_CAP           0x17    // JEDEC容量ID（64M-bit）
#define W25Q64JV_JEDEC_ID_TYPE_IM       0x70    // JEDEC器件类型（IM/JM版本）

#define W25Q64JV_DELAY_RESET            30UL    // 复位延时：30μs
#define W25Q64JV_DELAY_POWER_DOWN       3UL     // 掉电延时：3μs
#define W25Q64JV_DELAY_RELEASE_PD       3UL     // 释放掉电延时：3μs
#define W25Q64JV_DELAY_SUSPEND          20UL    // 暂停后延时：20μs
#define W25Q64JV_DELAY_RESET_PIN        1UL     // 硬件复位最小延时：1μs

// 操作耗时（典型值）
#define W25Q64JV_TIME_PAGE_PROGRAM      400UL   // 页编程时间：400μs
#define W25Q64JV_TIME_SECTOR_ERASE      45UL    // 扇区擦除时间：45ms
#define W25Q64JV_TIME_BLOCK32_ERASE     120UL   // 32KB块擦除时间：120ms
#define W25Q64JV_TIME_BLOCK64_ERASE     150UL   // 64KB块擦除时间：150ms
#define W25Q64JV_TIME_CHIP_ERASE        20000UL // 整片擦除时间：20s
#define W25Q64JV_TIME_WRITE_SR          10UL    // 状态寄存器写时间：10ms

#define FLASH_ADDRESS_BASE     0x00000000UL
#define FLASH_32K_SIZE         0x8000UL

#define FLASH_32K_ADDRESS_NUM(x)   (x<=255)?\
                                   (FLASH_ADDRESS_BASE + (x) * FLASH_32K_SIZE):\
                                   (FLASH_ADDRESS_BASE + (255) * FLASH_32K_SIZE)



#endif //BOOTLODER_DEMO_W24Q64XXX_REG_H