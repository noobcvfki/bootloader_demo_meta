//
// Created by capting on 2025/12/15.
//

#ifndef BOOTLODER_DEMO_W24Q64XXX_REG_H
#define BOOTLODER_DEMO_W24Q64XXX_REG_H
/* === W25Qxx 系列 Flash 参数定义 (此处以 W25Q32 为例) === */
// 注意: 这些宏定义可能需要根据实际使用的芯片型号 (如 W25Q64) 进行调整

/** Flash 总容量 (字节) - 对应 W25Q32 (4MB) */
#define W25QXXXX_FLASH_SIZE                  0x0400000 /* 32 Mbits => 4 MBytes (4 * 1024 * 1024 = 0x400000) */

/** 主扇区 (Sector) 数量 - 每个 Sector 64KB */
#define W25QXXXX_SECTOR_COUNT                0x40      /* 64 个主扇区 */

/** 主扇区 (Sector) 大小 (字节) */
#define W25QXXXX_SECTOR_SIZE                 0x10000   /* 64 KBytes (64 * 1024 = 0x10000) */

/** 子扇区 (Subsector/Block) 数量 - 每个 Subsector 4KB */
#define W25QXXXX_SUBSECTOR_COUNT             0x0400    /* 1024 个子扇区 (4MB / 4KB = 1024) */

/** 子扇区 (Subsector/Block) 大小 (字节) - 也称为擦除块大小 */
#define W25QXXXX_SUBSECTOR_SIZE              0x1000    /* 4 KBytes (4 * 1024 = 0x1000) */

/** 页面 (Page) 大小 (字节) - 写入的基本单位 */
#define W25QXXXX_PAGE_SIZE                   0x100     /* 256 Bytes */


/* === 支持的 W25Qxx 芯片 ID === */
/** W25Q80 容量 ID (JEDEC ID的一部分) */
#define W25Q80                               0XEF13    /* 8 Mbit */
/** W25Q16 容量 ID */
#define W25Q16                               0XEF14    /* 16 Mbit */
/** W25Q32 容量 ID */
#define W25Q32                               0XEF15    /* 32 Mbit */
/** W25Q64 容量 ID */
#define W25Q64                               0XEF16    /* 64 Mbit */
/** W25Q128 容量 ID */
#define W25Q128                              0XEF17    /* 128 Mbit */


/* === 操作时序和超时设置 === */
/** 标准读取命令所需的空闲周期数 */
#define W25QXXXX_DUMMY_CYCLES_READ           4
/** 四线快速读取命令所需的空闲周期数 */
#define W25QXXXX_DUMMY_CYCLES_READ_QUAD      10

/** 整片擦除最大耗时 (毫秒) */
#define W25QXXXX_BULK_ERASE_MAX_TIME         250000
/** 主扇区擦除最大耗时 (毫秒) */
#define W25QXXXX_SECTOR_ERASE_MAX_TIME       3000
/** 子扇区(4KB)擦除最大耗时 (毫秒) */
#define W25QXXXX_SUBSECTOR_ERASE_MAX_TIME    800
/** 通用操作超时值 (毫秒) */
#define W25QXXXX_TIMEOUT_VALUE               1000


/**
  * @brief  W25QXX Flash 指令集
  */


/* --- 复位操作指令 --- */
/** 复位使能命令 */
#define RESET_ENABLE_CMD                     0x66
/** 执行复位命令 */
#define RESET_MEMORY_CMD                     0x99

/** 进入四路 SPI (QPI) 模式命令 */
#define ENTER_QPI_MODE_CMD                   0x38
/** 退出 QPI 模式命令 (发送 F/F/F/F/...) */
#define EXIT_QPI_MODE_CMD                    0xFF


/* --- 识别操作指令 --- */
/** 读取 ID 命令 (Manufacturer/Device ID) */
#define READ_ID_CMD                          0x90
/** 双线读取 ID 命令 */
#define DUAL_READ_ID_CMD                     0x92
/** 四线读取 ID 命令 */
#define QUAD_READ_ID_CMD                     0x94
/** 读取 JEDEC ID 命令 (标准三字节 ID: Manuf.ID + Mem.Type + Capacity) */
#define READ_JEDEC_ID_CMD                    0x9F


/* --- 读取操作指令 --- */
/** 标准读取命令 */
#define READ_CMD                             0x03
/** 快速读取命令 (需要一个空闲字节周期) */
#define FAST_READ_CMD                        0x0B
/** 双线输出快速读取命令 */
#define DUAL_OUT_FAST_READ_CMD               0x3B
/** 双线输入/输出快速读取命令 */
#define DUAL_INOUT_FAST_READ_CMD             0xBB
/** 四线输出快速读取命令 */
#define QUAD_OUT_FAST_READ_CMD               0x6B
/** 四线输入/输出快速读取命令 */
#define QUAD_INOUT_FAST_READ_CMD             0xEB


/* --- 写入操作指令 --- */
/** 写使能命令 (必须在每次写/擦除前发送) */
#define WRITE_ENABLE_CMD                     0x06
/** 写禁止命令 */
#define WRITE_DISABLE_CMD                    0x04


/* --- 寄存器操作指令 --- */
/** 读取状态寄存器 1 */
#define READ_STATUS_REG1_CMD                 0x05
/** 读取状态寄存器 2 */
#define READ_STATUS_REG2_CMD                 0x35
/** 读取状态寄存器 3 */
#define READ_STATUS_REG3_CMD                 0x15

/** 写入状态寄存器 1 */
#define WRITE_STATUS_REG1_CMD                0x01
/** 写入状态寄存器 2 */
#define WRITE_STATUS_REG2_CMD                0x31
/** 写入状态寄存器 3 */
#define WRITE_STATUS_REG3_CMD                0x11


/* --- 编程 (写入) 操作指令 --- */
/** 页编程命令 (Page Program) */
#define PAGE_PROG_CMD                        0x02
/** 四线输入页编程命令 */
#define QUAD_INPUT_PAGE_PROG_CMD             0x32


/* --- 擦除操作指令 --- */
/** 子扇区擦除命令 (4KB) */
#define SECTOR_ERASE_CMD                     0x20 // 注意: 命令名与宏名略有不符，这里指4KB擦除
/** 整片擦除命令 */
#define CHIP_ERASE_CMD                       0xC7

/** 编程/擦除恢复命令 */
#define PROG_ERASE_RESUME_CMD                0x7A
/** 编程/擦除挂起命令 */
#define PROG_ERASE_SUSPEND_CMD               0x75


/* --- 状态寄存器位定义 --- */
/** 状态寄存器 1 - Busy 位: 1=忙, 0=空闲 */
#define W25QXXXX_FSR_BUSY                    ((uint8_t)0x01)
/** 状态寄存器 1 - Write Enable Latch 位: 1=写使能, 0=写禁止 */
#define W25QXXXX_FSR_WREN                    ((uint8_t)0x02)
/** 状态寄存器 2 - Quad Enable 位: 1=启用四线模式, 0=禁用 */
#define W25QXXXX_FSR_QE                      ((uint8_t)0x02) // 注意: QE 位在状态寄存器 2 中

#endif //BOOTLODER_DEMO_W24Q64XXX_REG_H