#include "EEPROM_handler.h"

#define LOG_ERR(x)   do{(void)}while(0)

#define NULL_CHECK(x) do         \
{                                \
    if(x==NULL)                  \
    {                            \
        LOG_ERR(#x"is NULL");    \
        return EEP_HDL_ERROR;    \
    }                            \
}while(0)