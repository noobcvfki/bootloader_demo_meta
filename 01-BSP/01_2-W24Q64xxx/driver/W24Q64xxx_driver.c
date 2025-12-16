#include "W24Q64xxx_driver.h"
#include "W24Q64xxx_reg.h"
#include "stddef.h"
// #include "spi.h"



flash_status_t W25Qx_Init(BSP_Flash_Handle_t Flash_Handle)
{
    flash_status_t status;

    if (Flash_Handle == NULL) {
        return FLASH_ERRORPARAMETER;
    }

    status = W25Qx_Reset(Flash_Handle);
    if (status != FLASH_OK) {
        return status;
    }

    status = W25Qx_Get_Parameter(Flash_Handle);
    return status;
}

/**
  * @brief  This function reset the W25Qx.
  * @retval None
  */
flash_status_t W25Qx_Reset(BSP_Flash_Handle_t Flash_Handle)
{
    flash_status_t status;
    uint8_t cmd[2] = {RESET_ENABLE_CMD, RESET_MEMORY_CMD};

    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL) {
        return FLASH_ERRORPARAMETER;
    }

    /* 使能片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();
    }

    /* 发送复位命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte(Flash_Handle->Flash_Init_Handle,
                                                          cmd, 2, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 禁用片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();
    }

    return FLASH_OK;
}

/**
  * @brief  Reads current status of the W25QXXXX.
  * @retval W25QXXXX memory status
  */
flash_status_t W25Qx_GetStatus(BSP_Flash_Handle_t Flash_Handle)
{
    flash_status_t status;
    uint8_t cmd[] = {READ_STATUS_REG1_CMD};
    uint8_t reg_status;

    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL) {
        return FLASH_ERROR;
    }

    /* 使能片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();
    }

    /* 发送读取状态寄存器命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte(Flash_Handle->Flash_Init_Handle,
                                                          cmd, 1, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 读取状态寄存器值 */
    if (Flash_Handle->SPI_Handle->SPI_Read_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Read_Byte(Flash_Handle->Flash_Init_Handle,
                                                         &reg_status, 1, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 禁用片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();
    }

    /* 检查寄存器值 */
    if ((reg_status & W25QXXXX_FSR_BUSY) != 0) {
        return FLASH_ERROR;  /* 设备忙 */
    } else {
        return FLASH_OK;     /* 设备就绪 */
    }
}

/**
  * @brief  This function send a Write Enable and wait it is effective.
  * @retval None
  */
flash_status_t W25Qx_WriteEnable(BSP_Flash_Handle_t Flash_Handle)
{
    flash_status_t status;
    uint8_t cmd[] = {WRITE_ENABLE_CMD};
    uint32_t tickstart;

    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL ||
        Flash_Handle->Core_Handle == NULL) {
        return FLASH_ERRORPARAMETER;
    }

    /* 使能片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();
    }

    /* 发送写使能命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte(Flash_Handle->Flash_Init_Handle,
                                                          cmd, 1, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 禁用片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();
    }

    /* 等待写使能生效 */
    if (Flash_Handle->Core_Handle->Get_Tick != NULL) {
        tickstart = Flash_Handle->Core_Handle->Get_Tick();
    } else {
        return FLASH_ERRORRESOURCE;
    }

    while (1) {
        status = W25Qx_GetStatus(Flash_Handle);
        if (status != FLASH_ERROR) {  /* 不再是忙状态 */
            break;
        }

        /* 检查超时 */
        if (Flash_Handle->Core_Handle->Get_Tick != NULL) {
            if ((Flash_Handle->Core_Handle->Get_Tick() - tickstart) > W25QXXXX_TIMEOUT_VALUE) {
                return FLASH_ERRORTIMEOUT;
            }
        } else {
            return FLASH_ERRORRESOURCE;
        }

        /* 延时 */
        if (Flash_Handle->Core_Handle->Delay != NULL) {
            Flash_Handle->Core_Handle->Delay(1);
        }
    }

    return FLASH_OK;
}

/**
  * @brief  Read Manufacture/Device ID.
  * @param  ID: Device ID pointer
  * @retval flash_status_t
  */
flash_status_t W25Qx_Read_ID(BSP_Flash_Handle_t Flash_Handle, uint16_t *ID)
{
    flash_status_t status;
    uint8_t idt[2];
    uint8_t cmd[4] = {READ_ID_CMD, 0x00, 0x00, 0x00};

    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL || ID == NULL) {
        return FLASH_ERRORPARAMETER;
    }

    /* 使能片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();
    }

    /* 发送读取ID命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte(Flash_Handle->Flash_Init_Handle,
                                                          cmd, 4, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 读取ID数据 */
    if (Flash_Handle->SPI_Handle->SPI_Read_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Read_Byte(Flash_Handle->Flash_Init_Handle,
                                                         idt, 2, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 组合ID值 */
    *ID = ((uint16_t)idt[0] << 8) | idt[1];

    /* 禁用片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();
    }

    return FLASH_OK;
}

/**
  * @brief  Get W25QX Parameter.
  * @param  Flash_Handle: Flash handle
  * @retval flash_status_t
  */
flash_status_t W25Qx_Get_Parameter(BSP_Flash_Handle_t Flash_Handle)
{
    flash_status_t status;
    uint16_t id;
    uint32_t size;
    Flash_Parameter_t *Para;

    if (Flash_Handle == NULL || Flash_Handle->Flash_Init_Handle == NULL) {
        return FLASH_ERRORPARAMETER;
    }

    Para = Flash_Handle->Flash_Init_Handle;

    /* 设置固定参数 */
    Para->PAGE_SIZE = 256;
    Para->SUBSECTOR_SIZE = 4096;
    Para->SECTOR_SIZE = 0x10000;

    /* 读取设备ID */
    status = W25Qx_Read_ID(Flash_Handle, &id);
    if (status != FLASH_OK) {
        return status;
    }

    /* 检查ID是否在有效范围内 */
    if (id < W25Q80 || id > W25Q128) {
        return FLASH_ERROR;
    }

    /* 计算容量 (不使用浮点数，用移位替代powf) */
    /* id - 0xEF13: W25Q80->0, W25Q16->1, W25Q32->2, W25Q64->3, W25Q128->4 */
    size = (1UL << (id - 0xEF13)) * 1024 * 1024;

    /* 填充参数结构体 */
    Para->FLASH_ID = id;
    Para->FLASH_SIZE = size;
    Para->SUBSECTOR_COUNT = Para->FLASH_SIZE / Para->SUBSECTOR_SIZE;
    Para->SECTOR_COUNT = Para->FLASH_SIZE / Para->SECTOR_SIZE;

    return FLASH_OK;
}

/**
  * @brief  Reads an amount of data from the QSPI memory.
  * @param  Flash_Handle: Flash handle
  * @param  pData: Pointer to data to be read
  * @param  ReadAddr: Read start address
  * @param  Size: Size of data to read
  * @retval QSPI memory status
  */
flash_status_t W25Qx_Read(BSP_Flash_Handle_t Flash_Handle, uint8_t* pData,
                          uint32_t ReadAddr, uint32_t Size)
{
    flash_status_t status;
    uint8_t cmd[4];

    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL || pData == NULL) {
        return FLASH_ERRORPARAMETER;
    }

    /* 配置读取命令 */
    cmd[0] = READ_CMD;
    cmd[1] = (uint8_t)(ReadAddr >> 16);
    cmd[2] = (uint8_t)(ReadAddr >> 8);
    cmd[3] = (uint8_t)(ReadAddr);

    /* 使能片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();
    }

    /* 发送读取命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte(Flash_Handle->Flash_Init_Handle,
                                                          cmd, 4, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 读取数据 */
    if (Flash_Handle->SPI_Handle->SPI_Read_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Read_Byte(Flash_Handle->Flash_Init_Handle,
                                                         pData, Size, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 禁用片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();
    }

    return FLASH_OK;
}

/**
  * @brief  Writes an amount of data to the QSPI memory.
  * @param  Flash_Handle: Flash handle
  * @param  pData: Pointer to data to be written
  * @param  WriteAddr: Write start address
  * @param  Size: Size of data to write, No more than 256byte.
  * @retval QSPI memory status
  */
flash_status_t W25Qx_Write(BSP_Flash_Handle_t Flash_Handle, uint8_t* pData,
                           uint32_t WriteAddr, uint32_t Size)
{
    flash_status_t status;
    uint8_t cmd[4];
    uint32_t end_addr, current_size, current_addr;
    uint32_t tickstart;
    uint8_t *pData_current = pData;

    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL ||
        Flash_Handle->Core_Handle == NULL || pData == NULL) {
        return FLASH_ERRORPARAMETER;
    }

    if (Flash_Handle->Core_Handle->Get_Tick == NULL) {
        return FLASH_ERRORRESOURCE;
    }

    tickstart = Flash_Handle->Core_Handle->Get_Tick();

    /* 计算从写入地址到页尾的大小 */
    current_addr = 0;
    while (current_addr <= WriteAddr) {
        current_addr += W25QXXXX_PAGE_SIZE;
    }
    current_size = current_addr - WriteAddr;

    /* 检查数据大小是否小于页内剩余空间 */
    if (current_size > Size) {
        current_size = Size;
    }

    /* 初始化地址变量 */
    current_addr = WriteAddr;
    end_addr = WriteAddr + Size;

    /* 逐页写入 */
    do {
        /* 配置页编程命令 */
        cmd[0] = PAGE_PROG_CMD;
        cmd[1] = (uint8_t)(current_addr >> 16);
        cmd[2] = (uint8_t)(current_addr >> 8);
        cmd[3] = (uint8_t)(current_addr);

        /* 使能写操作 */
        status = W25Qx_WriteEnable(Flash_Handle);
        if (status != FLASH_OK) {
            return status;
        }

        /* 使能片选 */
        if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
            Flash_Handle->SPI_Handle->SPI_CS_Enable();
        }

        /* 发送页编程命令 */
        if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
            status = Flash_Handle->SPI_Handle->SPI_Write_Byte(Flash_Handle->Flash_Init_Handle,
                                                              cmd, 4, W25QXXXX_TIMEOUT_VALUE);
            if (status != FLASH_OK) {
                return status;
            }
        } else {
            return FLASH_ERRORRESOURCE;
        }

        /* 发送数据 */
        if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
            status = Flash_Handle->SPI_Handle->SPI_Write_Byte(Flash_Handle->Flash_Init_Handle,
                                                              pData_current, current_size,
                                                              W25QXXXX_TIMEOUT_VALUE);
            if (status != FLASH_OK) {
                return status;
            }
        } else {
            return FLASH_ERRORRESOURCE;
        }

        /* 禁用片选 */
        if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
            Flash_Handle->SPI_Handle->SPI_CS_Disable();
        }

        /* 等待写入完成 */
        while (1) {
            status = W25Qx_GetStatus(Flash_Handle);
            if (status != FLASH_ERROR) {  /* 不再是忙状态 */
                break;
            }

            /* 检查超时 */
            if ((Flash_Handle->Core_Handle->Get_Tick() - tickstart) > W25QXXXX_TIMEOUT_VALUE) {
                return FLASH_ERRORTIMEOUT;
            }
        }

        /* 更新地址和大小变量用于下一页编程 */
        current_addr += current_size;
        pData_current += current_size;
        current_size = ((current_addr + W25QXXXX_PAGE_SIZE) > end_addr) ?
                      (end_addr - current_addr) : W25QXXXX_PAGE_SIZE;

    } while (current_addr < end_addr);

    return FLASH_OK;
}

/**
  * @brief  Erases the specified block of the QSPI memory.
  * @param  Flash_Handle: Flash handle
  * @param  Address: Block address to erase
  * @retval QSPI memory status
  */
flash_status_t W25Qx_Erase_Block(BSP_Flash_Handle_t Flash_Handle, uint32_t Address)
{
    flash_status_t status;
    uint8_t cmd[4];
    uint32_t tickstart;

    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL ||
        Flash_Handle->Core_Handle == NULL) {
        return FLASH_ERRORPARAMETER;
    }

    if (Flash_Handle->Core_Handle->Get_Tick == NULL) {
        return FLASH_ERRORRESOURCE;
    }

    tickstart = Flash_Handle->Core_Handle->Get_Tick();

    cmd[0] = SECTOR_ERASE_CMD;
    cmd[1] = (uint8_t)(Address >> 16);
    cmd[2] = (uint8_t)(Address >> 8);
    cmd[3] = (uint8_t)(Address);

    /* 使能写操作 */
    status = W25Qx_WriteEnable(Flash_Handle);
    if (status != FLASH_OK) {
        return status;
    }

    /* 使能片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();
    }

    /* 发送扇区擦除命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte(Flash_Handle->Flash_Init_Handle,
                                                          cmd, 4, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 禁用片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();
    }

    /* 等待擦除完成 */
    while (1) {
        status = W25Qx_GetStatus(Flash_Handle);
        if (status != FLASH_ERROR) {  /* 不再是忙状态 */
            break;
        }

        /* 检查超时 */
        if ((Flash_Handle->Core_Handle->Get_Tick() - tickstart) > W25QXXXX_SECTOR_ERASE_MAX_TIME) {
            return FLASH_ERRORTIMEOUT;
        }
    }

    return FLASH_OK;
}

/**
  * @brief  Erases the entire QSPI memory.This function will take a very long time.
  * @param  Flash_Handle: Flash handle
  * @retval QSPI memory status
  */
flash_status_t W25Qx_Erase_Chip(BSP_Flash_Handle_t Flash_Handle)
{
    flash_status_t status;
    uint8_t cmd[] = {CHIP_ERASE_CMD};
    uint32_t tickstart;

    if (Flash_Handle == NULL || Flash_Handle->SPI_Handle == NULL ||
        Flash_Handle->Core_Handle == NULL) {
        return FLASH_ERRORPARAMETER;
    }

    if (Flash_Handle->Core_Handle->Get_Tick == NULL) {
        return FLASH_ERRORRESOURCE;
    }

    tickstart = Flash_Handle->Core_Handle->Get_Tick();

    /* 使能写操作 */
    status = W25Qx_WriteEnable(Flash_Handle);
    if (status != FLASH_OK) {
        return status;
    }

    /* 使能片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Enable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Enable();
    }

    /* 发送全片擦除命令 */
    if (Flash_Handle->SPI_Handle->SPI_Write_Byte != NULL) {
        status = Flash_Handle->SPI_Handle->SPI_Write_Byte(Flash_Handle->Flash_Init_Handle,
                                                          cmd, 1, W25QXXXX_TIMEOUT_VALUE);
        if (status != FLASH_OK) {
            return status;
        }
    } else {
        return FLASH_ERRORRESOURCE;
    }

    /* 禁用片选 */
    if (Flash_Handle->SPI_Handle->SPI_CS_Disable != NULL) {
        Flash_Handle->SPI_Handle->SPI_CS_Disable();
    }

    /* 等待擦除完成 */
    while (1) {
        status = W25Qx_GetStatus(Flash_Handle);
        if (status != FLASH_ERROR) {  /* 不再是忙状态 */
            break;
        }

        /* 检查超时 */
        if ((Flash_Handle->Core_Handle->Get_Tick() - tickstart) > W25QXXXX_BULK_ERASE_MAX_TIME) {
            return FLASH_ERRORTIMEOUT;
        }
    }

    return FLASH_OK;
}
