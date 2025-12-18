//
// Created by capting on 2025/12/11.
//

#include "Flash.h"
// #include "sfud.h"
#include "elog.h"
#include "spi.h"

#ifdef LOG_TAG
    #undef LOG_TAG
    #define LOG_TAG "eeprom_driver"
#else
    #define LOG_TAG "eeprom_driver"
#endif


#ifdef DEBUG
    #define DEBUG_LOG(x,...)   log_d(x,##__VA_ARGS__)
    #define ERROR_LOG(x,...)   log_e(x,##__VA_ARGS__)
#else
#define DEBUG_LOG(x,...)    do { (void)0; } while(0)
#define ERROR_LOG(x,...)    do { (void)0; } while(0)
#endif

#define NULL_CHECK(x)   do{                                   \
if(NULL == x){                    \
return SFUD_ERR_NOT_FOUND;    \
}                                 \
}while (0)

// sfud_err flash_init(sfud_flash** pFlash)
// {
//     NULL_CHECK(pFlash);
//     *pFlash = NULL;
//     LL_SPI_Enable(SPI1);
//     sfud_err sfud_ret = sfud_init();
//     if (SFUD_SUCCESS != sfud_ret)
//     {
//         ERROR_LOG("sfud init is ng");
//         return sfud_ret;
//     }
//
//     *pFlash = sfud_get_device(SFUD_W25Q64JV_DEVICE_INDEX);
//     if (NULL == *pFlash)
//     {
//         ERROR_LOG("sfud_get_driver is ng");
//         return sfud_ret;
//     }
//     return sfud_ret;
// }