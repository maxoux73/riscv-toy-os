#include "uart.h"

void uart_putc(const char c)
{
        volatile unsigned char *uart = (volatile unsigned char *) 0x10000000UL;

        while ((uart[5] & (1u << 5)) == 0);

        *uart = c;
}

void uart_put(const char *s)
{
	while (s[0] != '\0')
	{
		uart_putc(s[0]);
		s++;
	}
}

void uart_puthex(const unsigned long value)
{
	unsigned long nibble;
	int shift = (int)(sizeof(unsigned long) * 8) - 4;

	uart_put("0x");

	for (; shift >= 0; shift -= 4)
	{
		nibble = (value >> shift) & 0xF;
		if (nibble <= 9)
		{
			uart_putc('0' + nibble);
		}
		else
		{
			uart_putc('a' + (nibble - 10));
		}
	}

}

