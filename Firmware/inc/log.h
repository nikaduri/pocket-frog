/*
 * Debug log on CON5 (pin 1 = PA10, pin 2 = GND). 115200 8N1, 3.0 V, TX only.
 *
 * PA10 can only be USART1_RX, so the TX/RX swap (CR2.SWAP) is on to send from it.
 * Connect the RX of a USB-UART adapter to CON5 pin 1.
 */
#ifndef LOG_H
#define LOG_H

#define LOG_BAUD 115200UL

void log_init(void);
void log_write(const char *s);
void log_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void log_flush(void);

#endif // LOG_H
