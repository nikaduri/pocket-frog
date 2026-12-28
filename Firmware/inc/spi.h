/*
 * SPI1 master, transmit only (1-line bidirectional mode with the output on), 8-bit, mode
 * 0, 4 MHz. PA7 = MOSI, PB3 = SCK. The OLED driver handles CS and D/C as normal GPIOs.
 */
#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include <stddef.h>

void spi_init(void);
void spi_deinit(void);
void spi_write(const uint8_t *data, size_t len);   // returns when the last bit is out

#endif // SPI_H
