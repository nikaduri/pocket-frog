/*
 * APP_LOG() prints to the UART log (CON5, PA10, 115200 8N1) if CFG_UART_LOG is 1, and
 * compiles to nothing if it's 0 (make app LOG=0). Each character takes about 90 us, so
 * log events or once a second, not every frame.
 */
#ifndef APP_LOG_H
#define APP_LOG_H

#include "../config.h"

#if CFG_UART_LOG
#include "log.h"
#define APP_LOG(...) log_printf(__VA_ARGS__)
#else
#define APP_LOG(...) ((void)0)
#endif

#endif // APP_LOG_H
