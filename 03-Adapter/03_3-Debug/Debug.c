//
// Created by capting on 2025/10/28.
//

#include "Debug.h"

#include "elog.h"
#include "SEGGER_RTT.h"
// #include "SEGGER_SYSVIEW.h"

//输出等级，输出TAG，输出时间，函数名字，第几行
#define ELOG_FMT_AVAILABLE (ELOG_FMT_LVL | ELOG_FMT_TAG  | ELOG_FMT_FUNC | ELOG_FMT_LINE)
//函数名
#define ELOG_FMT_DEFAULT (ELOG_FMT_AVAILABLE & ~(ELOG_FMT_DIR))

void user_debug_init(void)
{
    SEGGER_RTT_Init();
    // SEGGER_SYSVIEW_Conf();
    ElogErrCode ret = elog_init();
    if (ELOG_NO_ERR != ret) SEGGER_RTT_printf(0,"elog is ng");
    elog_set_text_color_enabled(true);

    elog_set_fmt(ELOG_LVL_ASSERT, ELOG_FMT_DEFAULT);
    elog_set_fmt(ELOG_LVL_ERROR, ELOG_FMT_DEFAULT);
    elog_set_fmt(ELOG_LVL_WARN, ELOG_FMT_DEFAULT);
    elog_set_fmt(ELOG_LVL_INFO, ELOG_FMT_DEFAULT);
    elog_set_fmt(ELOG_LVL_DEBUG, ELOG_FMT_DEFAULT);
    elog_set_fmt(ELOG_LVL_VERBOSE, ELOG_FMT_LVL | ELOG_FMT_TAG);

    elog_start();
    // elog_flush();
}

int __write(int file, char *ptr, int len) {
    (void)file;
    SEGGER_RTT_Write(0,ptr,len);
    return len;
}