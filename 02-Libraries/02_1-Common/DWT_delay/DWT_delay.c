//
// Created by capting on 2025/11/22.
//

#include "DWT_delay.h"
#include "stm32f411xe.h"
#include <stdbool.h>

// 初始化时添加一个自检
void DWT_Delay_Init(void) {
    // 检查是否支持DWT
    if ((CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk) == 0) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    }
    // 清零并启用计数器
    DWT->CYCCNT = 0x00000000;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

// 安全的微秒延时函数
void DWT_Delay_us(uint32_t us) {
    // 计算需要的周期数
    uint32_t cycles = us * CPU_FREQ_MHZ;
    // 如果延时时间过长，分割成多次
    // 最大延时限制（约500ms，防止溢出问题）
    const uint32_t MAX_CYCLES = (CPU_FREQ_MHZ * 500000UL);

    while (cycles > MAX_CYCLES) {
        DWT_Delay_us(500000); // 先延时500ms
        cycles -= (CPU_FREQ_MHZ * 500000UL);
    }

    // 方法1：使用绝对时间点（推荐）
    uint32_t start_cnt = DWT->CYCCNT;
    uint32_t end_cnt = start_cnt + cycles;

    // 处理可能的溢出
    if (end_cnt >= start_cnt) {
        // 没有溢出或正好在溢出点
        while (DWT->CYCCNT < end_cnt);
    } else {
        // 发生溢出：等待计数器先到达最大值，然后从0开始到达end_cnt
        while (DWT->CYCCNT >= start_cnt);
        while (DWT->CYCCNT < end_cnt);
    }
}

// 方法2：使用差值但正确处理溢出
void DWT_Delay_us_safe(uint32_t us) {
    uint32_t cycles = us * CPU_FREQ_MHZ;
    uint32_t start_cnt = DWT->CYCCNT;

    // 循环直到经过足够的周期数
    while (1) {
        uint32_t current_cnt = DWT->CYCCNT;
        uint32_t elapsed;

        if (current_cnt >= start_cnt) {
            // 没有发生溢出
            elapsed = current_cnt - start_cnt;
        } else {
            // 发生溢出：计算经过的总周期数
            elapsed = (0xFFFFFFFF - start_cnt) + current_cnt + 1;
        }

        if (elapsed >= cycles) {
            break;
        }
    }
}

// 毫秒延时 - 分割成多个微秒延时
void DWT_Delay_ms(uint32_t ms) {
    // 每次最多延时1000ms，防止溢出
    while (ms > 0) {
        if (ms > 1000) {
            DWT_Delay_us(1000000UL); // 延时1秒
            ms -= 1000;
        } else {
            DWT_Delay_us(ms * 1000UL);
            ms = 0;
        }
    }
}

// 短延时函数（<1ms），性能更优
void DWT_Delay_short_us(uint32_t us) {
    uint32_t cycles = us * CPU_FREQ_MHZ;
    uint32_t start_cnt = DWT->CYCCNT;
    uint32_t end_cnt = start_cnt + cycles;

    // 对于短延时，假设不会溢出
    if (end_cnt >= start_cnt) {
        while (DWT->CYCCNT < end_cnt);
    }
}

// 检查DWT是否可用
bool DWT_Is_Available(void) {
    return (DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) != 0;
}
