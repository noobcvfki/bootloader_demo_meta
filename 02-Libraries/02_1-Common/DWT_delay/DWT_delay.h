#ifndef __DWT_DELAY_H
#define __DWT_DELAY_H

#include <stdbool.h>
#include <stdint.h>

// 根据实际CPU频率修改
// 注意：根据系统时钟配置计算实际CPU频率
// 本项目配置：HSE=12MHz, PLLM=12, PLLN=96, PLLP=2 => 系统时钟=48MHz
#ifndef CPU_FREQ_MHZ
#define CPU_FREQ_MHZ 100  // STM32F411通常运行在72MHz
#endif

// 函数声明
void DWT_Delay_Init(void);
void DWT_Delay_us(uint32_t us);
void DWT_Delay_us_safe(uint32_t us);
void DWT_Delay_ms(uint32_t ms);
void DWT_Delay_short_us(uint32_t us);
bool DWT_Is_Available(void);

#endif // __DWT_DELAY_H