#ifndef UART_H
#define UART_H

void uart_putc(const char c);
void uart_put(const char *s);
void uart_puthex(const unsigned long value);

#endif /* UART_H */
