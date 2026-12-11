CC       = riscv64-elf-gcc
LD       = riscv64-elf-ld
QEMU     = qemu-system-riscv64

CFLAGS = -march=rv64imac_zicsr_zifencei \
	 -mabi=lp64 \
	 -mcmodel=medany \
	 -ffreestanding \
	 -fno-stack-protector \
	 -fno-pic \
	 -Wall \
	 -Wextra

OBJS = build/boot.o build/kernel.o build/uart.o build/trap.o build/timer.o build/page.o build/vm.o build/paging.o build/thread.o

all: build/kernel.elf

run: build/kernel.elf
	$(QEMU) -machine virt -bios default -nographic -kernel $<

clean:
	rm -f $(OBJS) build/kernel.elf

build:
	mkdir -p build

build/boot.o: src/boot.S | build
	$(CC) $(CFLAGS) -c $< -o $@

build/trap.o: src/trap.S | build
	$(CC) $(CFLAGS) -c $< -o $@

build/timer.o: src/timer.S | build
	$(CC) $(CFLAGS) -c $< -o $@

build/paging.o: src/paging.S | build
	$(CC) $(CFLAGS) -c $< -o $@

build/thread.o: src/thread.S | build
	$(CC) $(CFLAGS) -c $< -o $@

build/uart.o: src/uart.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/page.o: src/page.c | build
	$(CC) $(CFLAGS) -c $< -o $@
	
build/vm.o: src/vm.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/kernel.o: src/kernel.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/kernel.elf: linker.ld $(OBJS)
	$(LD) -T linker.ld $(OBJS) -o $@

.PHONY: all run clean
