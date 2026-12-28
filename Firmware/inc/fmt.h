/*
 * Small vsnprintf so we don't have to link newlib's stdio. Handles %d %i %u %x %X %c %s
 * %%, the l modifier, field width, '0' padding and '-' for left align. %.Ns cuts a
 * string.
 */
#ifndef FMT_H
#define FMT_H

#include <stdarg.h>
#include <stddef.h>

int fmt_vsnprintf(char *buf, size_t size, const char *fmt, va_list ap);
int fmt_snprintf(char *buf, size_t size, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

#endif // FMT_H
