//
// Created by capting on 2025/12/11.
//

#include "W24Q64xxx_driver.h"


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




