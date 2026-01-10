#ifndef __EEPROM_HANDLER_H
#define __EEPROM_HANDLER_H

#include "at24c02_driver.h"
#include <stdint.h>

#define BLOCK_MAX_NAME_LEN  10

typedef enum
{
    EEP_HDL_OK             = 0,          //*操作执行成功
    EEP_HDL_ERROR          = 1,          //*无匹配场景的运行时错误
    EEP_HDL_ERRORTIMEOUT   = 2,          //*操作超时失败
    EEP_HDL_ERRORRESOURCE  = 3,          //*资源不可用
    EEP_HDL_ERRORPARAMETER = 4,          //*参数错误
    EEP_HDL_ERRORNOMEMORY  = 5,          //*内存不足
    EEP_HDL_ERRORISR       = 6,          //*不允许在ISR（中断服务程序）上下文使用
    EEP_HDL_RESERVED       = 0x7FFFFFFF, //*保留（预留）
} eep_hdl_status_t;

typedef enum
{
    EEP_BLOCK_UNREGISTERED = 0,
    EEP_BLOCK_REGISTERED = 1,
    EEP_BLOCK_USED = 2,
}eep_block_status_t;

typedef struct
{
                     char block_name[BLOCK_MAX_NAME_LEN];
                  uint8_t page_number;
                 uint32_t block_size_byte;
                 uint32_t start_address;
    eeprom_block_status_t block_status;

}eep_block_t;

typedef struct 
{
    bsp_eeprom_driver_t* eeprom_driver;
    eeprom_software_iic_driver_t* iic_handle;
    os_yield_t* os;
    
} eep_inst_t;


typedef struct eep_handler
{
    struct eep_handler* pEEPROM_Handler;
    bsp_eeprom_driver_t* p_eeprom_driver;
    eep_hdl_status_t (*pf_inst)            (struct eep_handler* pEEPROM_Handler,
                                                eep_inst_t pEEPROM_Inst);
    eep_hdl_status_t (*pf_registered_block)(struct eep_handler* pEEPROM_Handler,
                                                eep_block_t* pEEPROM_Block);

} bsp_eep_handler_t,*pEEP_Handle;

eep_hdl_status_t eep_handler_inst(pEEP_Handle EEP_Hdl,eep_inst_t* pEEP_inst);

#endif