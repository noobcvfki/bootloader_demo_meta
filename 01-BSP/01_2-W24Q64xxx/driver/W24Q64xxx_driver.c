#include "W24Q64xxx_driver.h"
#include "W24Q64xxx_reg.h"
#include "stddef.h"
// #include "spi.h"
flash_status_t W25Qx_Init(BSP_W24Q64xx_Handle_t Flash_Handle);


flash_status_t W25Qx_inst(BSP_W24Q64xx_Handle_t Flash_Handle,
                             Flash_SPI_Handle_t SPI_Handle,
                             Flash_Core_Handle_t Core_Handle,
                             Flash_Init_Handle_t Init_Handle)
{
    if (Flash_Handle == NULL) return FLASH_ERRORNULL;
    if (SPI_Handle == NULL) return FLASH_ERRORNULL;
    if (Core_Handle == NULL) return FLASH_ERRORNULL;
    if (Init_Handle == NULL) return FLASH_ERRORNULL;

    Flash_Handle ->SPI_Handle = SPI_Handle;
    Flash_Handle->Core_Handle = Core_Handle;
    Flash_Handle->Flash_Init_Handle = Init_Handle;

    flash_status_t ret = W25Qx_Init(Flash_Handle);
    return ret;

}

/**
 * @brief  初始化W25Qx Flash设备，包括复位和获取参数
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_Init(BSP_W24Q64xx_Handle_t Flash_Handle)
{
    flash_status_t status;

    // 输入参数检查
    if (Flash_Handle == NULL) {
        return FLASH_ERRORNULL;  // 返回空指针错误
    }

    // 初始化延迟函数（确保DWT计时器就绪）
    if (Flash_Handle->Core_Handle != NULL && Flash_Handle->Core_Handle->Delay_Init != NULL) {
        Flash_Handle->Core_Handle->Delay_Init();
    }

    // 执行设备复位操作
    status = W25Qx_Reset(Flash_Handle);
    if (status != FLASH_OK) {
        return status;  // 复位失败，返回错误状态
    }

    // 获取设备参数信息
    status = W25Qx_Get_Parameter(Flash_Handle);
    return status;  // 返回参数获取结果
}

/**
 * @brief  复位W25Qx Flash设备
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_Reset(BSP_W24Q64xx_Handle_t Flash_Handle)
{
    flash_status_t status;
    // 复位命令序列：先发送使能复位命令，再发送复位设备命令
    uint8_t cmd[2] = {W25Q64JV_CMD_ENABLE_RESET, W25Q64JV_CMD_RESET_DEVICE};

    // 输入参数检查
    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL) {
        return FLASH_ERRORNULL;  // 句柄或SPI接口为空，返回错误
    }

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 通过SPI发送复位命令序列 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        // 发送两个字节的复位命令
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 2, 1000);
        if (status != FLASH_OK) {
            return status;  // 发送失败，返回错误状态
        }
    } else {
        return FLASH_ERRORRESOURCE;  // SPI写函数未初始化，返回资源错误
    }

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    // 等待复位完成，延时一段时间
    Flash_Handle->Core_Handle->Delay_us(W25Q64JV_DELAY_RESET);
    return FLASH_OK;  // 复位成功
}

/**
 * @brief  读取W25Qx Flash的状态寄存器1
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @param  sr1_val: [输出] 指向存储状态寄存器1值的变量指针
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_GetStatusReg1
                              (BSP_W24Q64xx_Handle_t Flash_Handle, uint8_t* sr1_val)
{
    flash_status_t status = FLASH_OK;
    // 读取状态寄存器1的命令
    uint8_t cmd[] = {W25Q64JV_CMD_READ_SR1};
    uint8_t reg_status;  // 临时存储读取到的状态寄存器值

    // 输入参数检查
    if (Flash_Handle == NULL ||
        Flash_Handle->SPI_Handle == NULL||
        sr1_val == NULL) {
        return FLASH_ERRORNULL;  // 任意参数为空，返回空指针错误
    }

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 发送读取状态寄存器命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 1, 1000);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 发送失败，先禁用片选
            return status;  // 返回错误状态
        }
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 资源未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    /* 读取状态寄存器的实际值 */
    if (Flash_Handle->SPI_Handle->SPI_Read_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Read_Byte
                         (Flash_Handle->Flash_Init_Handle, &reg_status, 1, 1000);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 读取失败，禁用片选
            return status;  // 返回错误状态
        }
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 资源未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    *sr1_val = reg_status;  // 将读取到的值复制到输出参数
    return status;  // 返回操作状态
}

/**
 * @brief  读取W25Qx Flash的状态寄存器2
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @param  sr2_val: [输出] 指向存储状态寄存器2值的变量指针
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_GetStatusReg2
                              (BSP_W24Q64xx_Handle_t Flash_Handle, uint8_t* sr2_val)
{
    flash_status_t status = FLASH_OK;
    // 读取状态寄存器2的命令
    uint8_t cmd[] = {W25Q64JV_CMD_READ_SR2};
    uint8_t reg_status;  // 临时存储读取到的状态寄存器值

    // 输入参数检查
    if (Flash_Handle == NULL ||
        Flash_Handle->SPI_Handle == NULL||
        sr2_val == NULL) {
        return FLASH_ERRORNULL;  // 任意参数为空，返回空指针错误
    }

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 发送读取状态寄存器命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 1, 1000);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 发送失败，先禁用片选
            return status;  // 返回错误状态
        }
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 资源未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    /* 读取状态寄存器的实际值 */
    if (Flash_Handle->SPI_Handle->SPI_Read_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Read_Byte
                         (Flash_Handle->Flash_Init_Handle, &reg_status, 1, 1000);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 读取失败，禁用片选
            return status;  // 返回错误状态
        }
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 资源未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    *sr2_val = reg_status;  // 将读取到的值复制到输出参数
    return status;  // 返回操作状态
}

/**
 * @brief  读取W25Qx Flash的状态寄存器3
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @param  sr3_val: [输出] 指向存储状态寄存器3值的变量指针
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_GetStatusReg3
                              (BSP_W24Q64xx_Handle_t Flash_Handle, uint8_t* sr3_val)
{
    flash_status_t status = FLASH_OK;
    // 读取状态寄存器3的命令
    uint8_t cmd[] = {W25Q64JV_CMD_READ_SR3};
    uint8_t reg_status;  // 临时存储读取到的状态寄存器值

    // 输入参数检查
    if (Flash_Handle == NULL ||
        Flash_Handle->SPI_Handle == NULL||
        sr3_val == NULL) {
        return FLASH_ERRORNULL;  // 任意参数为空，返回空指针错误
    }

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 发送读取状态寄存器命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 1, 1000);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 发送失败，先禁用片选
            return status;  // 返回错误状态
        }
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 资源未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    /* 读取状态寄存器的实际值 */
    if (Flash_Handle->SPI_Handle->SPI_Read_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Read_Byte
                         (Flash_Handle->Flash_Init_Handle, &reg_status, 1, 1000);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 读取失败，禁用片选
            return status;  // 返回错误状态
        }
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 资源未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    *sr3_val = reg_status;  // 将读取到的值复制到输出参数
    return status;  // 返回操作状态
}

/**
 * @brief  发送写使能命令并等待其生效
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_WriteEnable(BSP_W24Q64xx_Handle_t Flash_Handle)
{
    flash_status_t status;
    // 写使能命令
    uint8_t cmd[] = {W25Q64JV_CMD_WRITE_ENABLE};
    uint32_t tickstart;  // 用于计算超时的时间戳

    // 输入参数检查
    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL ||
        Flash_Handle->Core_Handle == NULL) {
        return FLASH_ERRORNULL;  // 任意关键句柄为空，返回空指针错误
    }

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 发送写使能命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 1, 1000);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 发送失败，先禁用片选
            return status;  // 返回错误状态
        }
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 资源未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    /* 等待写使能生效 - 检查WEL位是否置1 */
    if (Flash_Handle->Core_Handle->Get_Tick != NULL) {
        tickstart = Flash_Handle->Core_Handle->Get_Tick();  // 记录开始时间
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 时间获取函数未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    // 循环检查WEL位直到置1或超时
    while (1) {
        uint8_t sr1_val = 0;  // 存储状态寄存器1的值
        status = W25Qx_GetStatusReg1(Flash_Handle, &sr1_val);  // 读取状态寄存器
        if (status != FLASH_OK) return status;  // 读取失败，直接返回错误

        if (sr1_val & W25Q64JV_SR1_WEL_BIT) {  // 检查WEL位（Write Enable Latch）是否置1
            break;  // WEL位已置1，写使能生效，退出循环
        }

        /* 检查超时 - 防止无限等待 */
        if (Flash_Handle->Core_Handle->Get_Tick != NULL) {
            if ((Flash_Handle->Core_Handle->Get_Tick() - tickstart) > 1000) {
                return FLASH_ERRORTIMEOUT;  // 超时，返回超时错误
            }
        } else {
            return FLASH_ERRORRESOURCE;  // 时间获取函数未初始化，返回资源错误
        }

        /* 延时1微秒，避免频繁读取造成总线占用 */
        if (Flash_Handle->Core_Handle->Delay_us != NULL) {
            Flash_Handle->Core_Handle->Delay_us(1);
        }
    }

    return FLASH_OK;  // 写使能成功
}

/**
 * @brief  读取制造商/设备ID
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @param  ID: [输出] 设备ID存储指针
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_Read_ID(BSP_W24Q64xx_Handle_t Flash_Handle, uint16_t *ID)
{
    flash_status_t status;
    uint8_t idt[2];  // 存储读取到的ID数据
    // 读取制造商/设备ID命令，后面跟三个空字节（地址）
    uint8_t cmd[4] = {W25Q64JV_CMD_READ_MFG_DEV_ID, 0x00, 0x00, 0x00};

    // 输入参数检查
    if (Flash_Handle == NULL ||
        Flash_Handle->SPI_Handle == NULL ||
        ID == NULL) {
        return FLASH_ERRORNULL;  // 任意参数为空，返回空指针错误
    }

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 发送读取ID命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 4, 1000);
        if (status != FLASH_OK) {
            return status;  // 发送命令失败，返回错误状态
        }
    } else {
        return FLASH_ERRORRESOURCE;  // SPI写函数未初始化，返回资源错误
    }

    /* 读取ID数据 */
    if (Flash_Handle->SPI_Handle->SPI_Read_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Read_Byte
                                 (Flash_Handle->Flash_Init_Handle, idt, 2, 1000);
        if (status != FLASH_OK) {
            return status;  // 读取数据失败，返回错误状态
        }
    } else {
        return FLASH_ERRORRESOURCE;  // SPI读函数未初始化，返回资源错误
    }

    /* 组合ID值 - 将两个字节组合成16位ID */
    *ID = ((uint16_t)idt[0] << 8) | idt[1];  // 高字节在前，低字节在后

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    return FLASH_OK;  // 读取ID成功
}

/**
 * @brief  获取W25Qx Flash设备参数
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_Get_Parameter(BSP_W24Q64xx_Handle_t Flash_Handle)
{
    flash_status_t status;
    uint16_t id;  // 存储读取到的设备ID
    uint32_t size;  // 计算得到的Flash容量
    Flash_Parameter_t *Para;  // 参数结构体指针

    // 输入参数检查
    if (Flash_Handle == NULL || Flash_Handle->Flash_Init_Handle == NULL) {
        return FLASH_ERRORNULL;  // 句柄为空，返回空指针错误
    }

    Para = Flash_Handle->Flash_Init_Handle;  // 获取参数结构体指针

    /* 设置固定参数 - 这些参数对所有W25Qx系列都相同 */
    Para->PAGE_SIZE = 256;        // 每页大小为256字节
    Para->SUBSECTOR_SIZE = 4096;  // 每子扇区大小为4096字节(4KB)
    Para->SECTOR_SIZE = 0x10000;  // 每扇区大小为65536字节(64KB)

    /* 读取设备ID */
    status = W25Qx_Read_ID(Flash_Handle, &id);
    if (status != FLASH_OK) {
        return status;  // 读取ID失败，返回错误状态
    }

    /* 检查ID是否在有效范围内 - 验证是否为W25Qx系列设备 */
    if (id < 0xEF13 || id > 0xEF17) {
        return FLASH_ERROR;  // ID不在预期范围内，返回错误
    }

    /* 计算Flash容量 - 根据ID确定具体型号 */
    /*
     * ID映射关系：
     * 0xEF13 -> W25Q80 (1MB)
     * 0xEF14 -> W25Q16 (2MB)
     * 0xEF15 -> W25Q32 (4MB)
     * 0xEF16 -> W25Q64 (8MB)
     * 0xEF17 -> W25Q128 (16MB)
     *
     * 计算公式：容量 = 2^(ID - 0xEF13) * 1024 * 1024 字节
     */
    size = (1UL << (id - 0xEF13)) * 1024 * 1024;

    /* 填充参数结构体 - 根据容量计算其他参数 */
    Para->FLASH_ID = id;                    // 存储设备ID
    Para->FLASH_SIZE = size;                // 存储Flash总容量
    Para->SUBSECTOR_COUNT = Para->FLASH_SIZE / Para->SUBSECTOR_SIZE;  // 计算子扇区数量
    Para->SECTOR_COUNT = Para->FLASH_SIZE / Para->SECTOR_SIZE;        // 计算扇区数量

    return FLASH_OK;  // 参数获取成功
}

/**
 * @brief  从W25Qx Flash中读取指定数量的数据
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @param  pData: [输出] 指向存储读取数据的缓冲区指针
 * @param  ReadAddr: [输入] 读取起始地址
 * @param  Size: [输入] 要读取的数据大小（字节数）
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_Read(BSP_W24Q64xx_Handle_t Flash_Handle, uint8_t* pData,
                          uint32_t ReadAddr, uint32_t Size)
{
    flash_status_t status;
    uint8_t cmd[4];  // 存储读取命令及地址

    // 输入参数检查
    if (Flash_Handle == NULL ||
        Flash_Handle->SPI_Handle == NULL ||
        pData == NULL) {
        return FLASH_ERRORNULL;  // 句柄或数据指针为空，返回空指针错误
    }

    /* 配置读取命令和地址 */
    cmd[0] = W25Q64JV_CMD_READ_DATA;           // 读取数据命令
    cmd[1] = (uint8_t)(ReadAddr >> 16);       // 地址高字节（A23-A16）
    cmd[2] = (uint8_t)(ReadAddr >> 8);        // 地址中字节（A15-A8）
    cmd[3] = (uint8_t)(ReadAddr);             // 地址低字节（A7-A0）

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 发送读取命令及地址 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 4, 1000);
        if (status != FLASH_OK) {
            return status;  // 发送命令失败，返回错误状态
        }
    } else {
        return FLASH_ERRORRESOURCE;  // SPI写函数未初始化，返回资源错误
    }

    /* 读取指定数量的数据 */
    if (Flash_Handle->SPI_Handle->SPI_Read_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Read_Byte
                            (Flash_Handle->Flash_Init_Handle, pData, Size, 1000);
        if (status != FLASH_OK) {
            return status;  // 读取数据失败，返回错误状态
        }
    } else {
        return FLASH_ERRORRESOURCE;  // SPI读函数未初始化，返回资源错误
    }

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    return FLASH_OK;  // 读取操作成功
}

/**
 * @brief  向W25Qx Flash写入指定数量的数据
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @param  pData: [输入] 指向要写入数据的缓冲区指针
 * @param  WriteAddr: [输入] 写入起始地址
 * @param  Size: [输入] 要写入的数据大小（字节数），支持跨页写入
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_Write(BSP_W24Q64xx_Handle_t Flash_Handle, uint8_t* pData,
                           uint32_t WriteAddr, uint32_t Size)
{
    flash_status_t status;
    uint8_t cmd[4];  // 存储页编程命令及地址
    uint32_t end_addr, current_size, current_addr;  // 计算用的地址变量
    uint32_t tickstart;  // 用于计算超时的时间戳
    uint8_t *pData_current = pData;  // 当前写入数据的位置指针

    // 输入参数检查
    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL ||
        Flash_Handle->Core_Handle == NULL || pData == NULL) {
        return FLASH_ERRORNULL;  // 任意关键参数为空，返回空指针错误
    }


    // 检查时间获取函数是否可用
    if (Flash_Handle->Core_Handle->Get_Tick == NULL) {
        return FLASH_ERRORRESOURCE;  // 时间获取函数未初始化，返回资源错误
    }

    tickstart = Flash_Handle->Core_Handle->Get_Tick();  // 记录开始时间

    /* 计算从写入地址到页尾的大小 - 确保写入不超过页边界 */
    current_addr = 0;
    // 找到包含写入地址的页的结束地址
    // while (current_addr <= WriteAddr) {
    //     current_addr += W25Q64JV_PAGE_SIZE;  // 页大小为256字节
    // }
    // current_size = current_addr - WriteAddr;  // 计算当前页剩余空间

    current_size = W25Q64JV_PAGE_SIZE - (WriteAddr % W25Q64JV_PAGE_SIZE);//计算使用的页
    // if (current_size > Size) current_size = Size;//赋值
    /* 检查数据大小是否小于页内剩余空间 */
    if (current_size > Size) {
        current_size = Size;  // 如果数据量小于页剩余空间，则只写入数据量大小
    }

    /* 初始化地址变量 */
    current_addr = WriteAddr;  // 当前写入地址
    end_addr = WriteAddr + Size;  // 写入结束地址

    /* 逐页写入数据 - 处理跨页情况 */
    do {
        /* 配置页编程命令及地址 */
        cmd[0] = W25Q64JV_CMD_PAGE_PROGRAM;     // 页编程命令
        cmd[1] = (uint8_t)(current_addr >> 16); // 地址高字节（A23-A16）
        cmd[2] = (uint8_t)(current_addr >> 8);  // 地址中字节（A15-A8）
        cmd[3] = (uint8_t)(current_addr);       // 地址低字节（A7-A0）

        /* 使能写操作 - 必须在每次页编程前调用 */
        status = W25Qx_WriteEnable(Flash_Handle);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();
            return status;  // 写使能失败，返回错误状态
        }

        /* 使能片选信号 */
        if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
            Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
        }

        /* 发送页编程命令及地址 */
        if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
            status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 4, 1000);
            if (status != FLASH_OK) {
                Flash_Handle->SPI_Handle->SPI_CS_Disable();
                return status;  // 发送命令失败，返回错误状态
            }
        } else {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();
            return FLASH_ERRORRESOURCE;  // SPI写函数未初始化，返回资源错误
        }

        /* 发送要写入的数据 */
        if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
            status = Flash_Handle->SPI_Handle->SPI_Write_Byte
             (Flash_Handle->Flash_Init_Handle, pData_current, current_size, 1000);
            if (status != FLASH_OK) {
                Flash_Handle->SPI_Handle->SPI_CS_Disable();
                return status;  // 写入数据失败，返回错误状态
            }
        } else {
            return FLASH_ERRORRESOURCE;  // SPI写函数未初始化，返回资源错误
        }

        /* 禁用片选信号 */
        if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
        }

        /* 等待写入完成 - 检查BUSY位是否清零 */
        while (1) {
            uint8_t sr1_val = 0;  // 存储状态寄存器1的值
            status = W25Qx_GetStatusReg1(Flash_Handle, &sr1_val);
            if (status != FLASH_OK) {  // 读取状态失败，返回错误
                Flash_Handle->SPI_Handle->SPI_CS_Disable();
                return status;
            }
            if (!(sr1_val & W25Q64JV_SR1_BUSY_BIT)) {  // BUSY位为0，写入完成
                break;  // 写入完成，退出等待循环
            }

            /* 检查超时 - 防止无限等待 */
            if ((Flash_Handle->Core_Handle->Get_Tick() - tickstart) > 1000) {
                return FLASH_ERRORTIMEOUT;  // 超时，返回超时错误
            }
        }

        /* 更新地址和大小变量用于下一页编程 */
        current_addr += current_size;      // 移动到下一页的起始地址
        pData_current += current_size;     // 移动到数据缓冲区的下一个位置
        // 计算下一页要写入的大小 - 如果剩余数据不足一页，则只写入剩余数据
        current_size = ((current_addr + W25Q64JV_PAGE_SIZE) > end_addr) ?
                      (end_addr - current_addr) : W25Q64JV_PAGE_SIZE;

    } while (current_addr < end_addr);  // 继续写入直到所有数据完成

    return FLASH_OK;  // 写入操作成功
}

/**
 * @brief  擦除W25Qx Flash的32KB块
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @param  Address: [输入] 要擦除的块地址（必须是32KB边界的倍数）
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_Erase_32KBlock(BSP_W24Q64xx_Handle_t Flash_Handle,
                                                               uint32_t Address)
{
    flash_status_t status;
    uint8_t cmd[4];  // 存储块擦除命令及地址
    uint32_t tickstart;  // 用于计算超时的时间戳

    // 输入参数检查
    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL ||
        Flash_Handle->Core_Handle == NULL) {
        return FLASH_ERRORNULL;  // 任意关键参数为空，返回空指针错误
    }

    // 检查时间获取函数是否可用
    if (Flash_Handle->Core_Handle->Get_Tick == NULL) {
        return FLASH_ERRORRESOURCE;  // 时间获取函数未初始化，返回资源错误
    }

    tickstart = Flash_Handle->Core_Handle->Get_Tick();  // 记录开始时间

    // 2. 地址对齐检查（32KB=0x8000，地址必须是0x8000的整数倍）
    if ((Address & 0x7FFF) != 0) {  // 检查地址是否为32KB边界的倍数
        return FLASH_ERRORPARAMETER;  // 地址未对齐，返回参数错误
    }

    /* 配置32KB块擦除命令及地址 */
    cmd[0] = W25Q64JV_CMD_BLOCK32_ERASE;      // 32KB块擦除命令
    cmd[1] = (uint8_t)(Address >> 16);       // 地址高字节（A23-A16）
    cmd[2] = (uint8_t)(Address >> 8);        // 地址中字节（A15-A8）
    cmd[3] = (uint8_t)(Address);             // 地址低字节（A7-A0）

    /* 使能写操作 - 必须在擦除操作前调用 */
    status = W25Qx_WriteEnable(Flash_Handle);
    if (status != FLASH_OK) {
        return status;  // 写使能失败，返回错误状态
    }

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 发送32KB块擦除命令及地址 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 4, 1000);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 发送失败，先禁用片选
            return status;  // 返回错误状态
        }
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 资源未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    /* 等待擦除完成 - 检查BUSY位是否清零 */
    while (1) {
        uint8_t sr1_val = 0;  // 存储状态寄存器1的值
        status = W25Qx_GetStatusReg1(Flash_Handle, &sr1_val);
        if (status != FLASH_OK) return status;  // 读取状态失败，返回错误
        if (!(sr1_val & W25Q64JV_SR1_BUSY_BIT)) {  /* BUSY位为0，擦除完成 */
            break;  // 擦除完成，退出等待循环
        }

        /* 检查超时 - 使用更大的超时时间，因为块擦除耗时较长 */
        if ((Flash_Handle->Core_Handle->Get_Tick() - tickstart) >
                                                W25Q64JV_TIME_BLOCK32_ERASE*2) {
            return FLASH_ERRORTIMEOUT;  // 超时，返回超时错误
        }
    }

    return FLASH_OK;  // 32KB块擦除成功
}

/**
 * @brief  擦除W25Qx Flash的64KB块
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @param  Address: [输入] 要擦除的块地址（必须是64KB边界的倍数）
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_Erase_64KBlock(BSP_W24Q64xx_Handle_t Flash_Handle,
                                                               uint32_t Address)
{
    flash_status_t status;
    uint8_t cmd[4];  // 存储块擦除命令及地址
    uint32_t tickstart;  // 用于计算超时的时间戳

    // 输入参数检查
    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL ||
        Flash_Handle->Core_Handle == NULL) {
        return FLASH_ERRORNULL;  // 任意关键参数为空，返回空指针错误
    }

    // 检查时间获取函数是否可用
    if (Flash_Handle->Core_Handle->Get_Tick == NULL) {
        return FLASH_ERRORRESOURCE;  // 时间获取函数未初始化，返回资源错误
    }

    tickstart = Flash_Handle->Core_Handle->Get_Tick();  // 记录开始时间

    // 2. 地址对齐检查（64KB=0x10000，地址必须是0x10000的整数倍）
    if ((Address & 0xFFFF) != 0) {  // 检查地址是否为64KB边界的倍数
        return FLASH_ERRORPARAMETER;  // 地址未对齐，返回参数错误
    }

    /* 配置64KB块擦除命令及地址 */
    cmd[0] = W25Q64JV_CMD_BLOCK64_ERASE;      // 32KB块擦除命令
    cmd[1] = (uint8_t)(Address >> 16);       // 地址高字节（A23-A16）
    cmd[2] = (uint8_t)(Address >> 8);        // 地址中字节（A15-A8）
    cmd[3] = (uint8_t)(Address);             // 地址低字节（A7-A0）

    /* 使能写操作 - 必须在擦除操作前调用 */
    status = W25Qx_WriteEnable(Flash_Handle);
    if (status != FLASH_OK) {
        return status;  // 写使能失败，返回错误状态
    }

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 发送64KB块擦除命令及地址 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 4, 1000);
        if (status != FLASH_OK) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 发送失败，先禁用片选
            return status;  // 返回错误状态
        }
    } else {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 资源未初始化，先禁用片选
        return FLASH_ERRORRESOURCE;  // 返回资源错误
    }

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    /* 等待擦除完成 - 检查BUSY位是否清零 */
    while (1) {
        uint8_t sr1_val = 0;  // 存储状态寄存器1的值
        status = W25Qx_GetStatusReg1(Flash_Handle, &sr1_val);
        if (status != FLASH_OK) return status;  // 读取状态失败，返回错误
        if (!(sr1_val & W25Q64JV_SR1_BUSY_BIT)) {  /* BUSY位为0，擦除完成 */
            break;  // 擦除完成，退出等待循环
        }

        /* 检查超时 - 使用更大的超时时间，因为块擦除耗时较长 */
        if ((Flash_Handle->Core_Handle->Get_Tick() - tickstart) >
                                                W25Q64JV_TIME_BLOCK64_ERASE*2) {
            return FLASH_ERRORTIMEOUT;  // 超时，返回超时错误
        }
    }

    return FLASH_OK;  // 64KB块擦除成功
}

/**
 * @brief  擦除整个W25Qx Flash芯片
 * @note   此函数耗时很长，需要耐心等待
 * @param  Flash_Handle: [输入] Flash操作句柄指针
 * @return flash_status_t: 函数运行状态，FLASH_OK表示成功
 */
flash_status_t W25Qx_Erase_Chip(BSP_W24Q64xx_Handle_t Flash_Handle)
{
    flash_status_t status;
    // 芯片擦除命令
    uint8_t cmd[] = {W25Q64JV_CMD_CHIP_ERASE1};
    uint32_t tickstart;  // 用于计算超时的时间戳

    // 输入参数检查
    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL ||
        Flash_Handle->Core_Handle == NULL) {
        return FLASH_ERRORNULL;  // 任意关键参数为空，返回空指针错误
    }

    // 检查时间获取函数是否可用
    if (Flash_Handle->Core_Handle->Get_Tick == NULL) {
        return FLASH_ERRORNULL;  // 时间获取函数未初始化，返回错误
    }

    tickstart = Flash_Handle->Core_Handle->Get_Tick();  // 记录开始时间

    /* 使能写操作 - 必须在擦除操作前调用 */
    status = W25Qx_WriteEnable(Flash_Handle);
    if (status != FLASH_OK) {
        return status;  // 写使能失败，返回错误状态
    }

    /* 使能片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();  // 拉低CS引脚，选中设备
    }

    /* 发送全片擦除命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte
                                 (Flash_Handle->Flash_Init_Handle, cmd, 1, 1000);
        if (status != FLASH_OK) {
            return status;  // 发送命令失败，返回错误状态
        }
    } else {
        return FLASH_ERRORRESOURCE;  // SPI写函数未初始化，返回资源错误
    }

    /* 禁用片选信号 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();  // 拉高CS引脚，取消选中设备
    }

    /* 等待擦除完成 - 检查BUSY位是否清零 */
    while (1) {
        uint8_t sr1_val = 0;  // 存储状态寄存器1的值
        status = W25Qx_GetStatusReg1(Flash_Handle, &sr1_val);
        if (status != FLASH_OK) return status;  // 读取状态失败，返回错误
        if (!(sr1_val & W25Q64JV_SR1_BUSY_BIT)) {  // BUSY位为0，擦除完成
            break;  // 擦除完成，退出等待循环
        }

        /* 检查超时 - 使用非常大的超时时间，因为全片擦除耗时极长 */
        if ((Flash_Handle->Core_Handle->Get_Tick() - tickstart) >
                                                   W25Q64JV_TIME_CHIP_ERASE*5) {
            return FLASH_ERRORTIMEOUT;  // 超时，返回超时错误
        }
    }

    return  FLASH_OK;  // 全片擦除成功
}



