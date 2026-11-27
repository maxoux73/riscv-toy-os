#include "page.h"

void uart_putc(const char c);
void uart_put(const char *s);
void uart_puthex(const unsigned long value);
unsigned long timer_now(void);
long timer_set(unsigned long deadline);
void timer_enable(void);

typedef struct trap_frame {
	unsigned long x[32];
	unsigned long sepc;
	unsigned long sstatus;
	unsigned long scause;
	unsigned long stval;
} trap_frame_t;

_Static_assert(sizeof(struct trap_frame) == 288,
               "unexpected trap-frame size");

void trap_handler(trap_frame_t *trap_frame)
{
        uart_put("cause = ");
        uart_puthex(trap_frame->scause);
        uart_putc('\n');
        uart_put("sepc = ");
        uart_puthex(trap_frame->sepc);         
        uart_putc('\n');
        uart_put("stval = ");
        uart_puthex(trap_frame->stval);
        uart_putc('\n');

	//interrupt flag = bit 63
	if ((trap_frame->scause >> 63) == 1)
	{
		if ((trap_frame->scause & ~(1UL << 63)) == 5)
		{
			static unsigned long tick = 0;
			long ret = 0;
	        	unsigned long deadline = timer_now() + 10000000UL;
        		ret = timer_set(deadline);
			if (ret != 0)
			{
				uart_put("timer_set error, ret = ");
				uart_puthex(ret);
				uart_putc('\n');
				while (1);
			}
			uart_put("tick ");
			uart_puthex(++tick);
			uart_putc('\n');
        		uart_put("timer is armed\n");
		}
		else
		{
			// not supported
			uart_put("unsupported, interrupt bit set and cause != 5\n");
			while (1);
		}
	}
	else //interrupt bit is 0 (not set)
	{
		if (trap_frame->scause == 3)
		{
			const unsigned short instr = *((const unsigned short *)trap_frame->sepc);

			if ((instr & 0b11) != 0b11)
			{
				//16 bits instruction
				trap_frame->sepc += 2;
			}
			else
			{
				//at least 32 bits instruction
				trap_frame->sepc += 4;
			}
		}
		else
		{
			//not supported
			uart_put("unsupported, interrupt bit not set and cause != 3\n");
			while (1);
		}	
	}
}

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

void kernel_main(unsigned long hart_id, const void *device_tree)
{
	(void)hart_id;

	long ret = 0;

	uart_put("ebreak\n");

	__asm__ volatile ("ebreak");

	uart_put("returned from ebreak\n");

	page_allocator_init(device_tree);
	unsigned long page = 0;

	for (unsigned long i = 1; i <= 3; i++)
	{

		page = (unsigned long)page_alloc();
		if (page)
		{
			uart_put("page ");
			uart_puthex(i);
			uart_putc(' ');
			uart_puthex(page);
			uart_putc('\n');
		}
		else
		{
			uart_put("ENOMEM page ");
			uart_puthex(i);
			uart_putc('\n');
		}
	}

	unsigned long deadline = timer_now() + 10000000UL;
	ret = timer_set(deadline);
	if (ret != 0)
	{
		uart_put("timer_set error, ret = ");
		uart_puthex(ret);
		uart_putc('\n');
		while (1);
	}
	timer_enable(); // only call it here, after the handler sret does reset the registers
	uart_put("timer is armed\n");
	while (1)
	{
		__asm__ volatile ("wfi");
	}
}
