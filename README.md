# RISC-V Toy OS

An educational toy operating system for 64-bit RISC-V, built while learning boot, traps, interrupts, virtual memory, scheduling, and user mode. The longer-term goal is to run a small scripting-language interpreter as a user program.

The kernel currently runs in supervisor mode on QEMU's `virt` machine, with OpenSBI providing machine-mode firmware services.

## Current progress

- Custom linker script and Assembly entry point
- Boot stack setup and BSS initialization
- UART output through the QEMU 16550-compatible serial device
- Zeroing physical-page allocator and Sv39 page tables
- Kernel identity mappings, page permissions, and a page-fault recovery experiment
- Trap entry from supervisor and user mode, saving integer registers in a kernel trap frame and returning with `sret`
- Periodic supervisor timer interrupts programmed through OpenSBI
- Timer-driven switching between the kernel's main thread and one user-mode test thread
- Separate user code and stack mappings; the test program adjusts its stack pointer, stores a value on its stack, and loops

The user-mode test has reached its loop at `0x00500008` after storing to its mapped stack. The kernel observed the stack value change through its identity mapping.

This is still a learning kernel: scheduling is fixed to two threads, and there are no system calls, process loader, or scripting interpreter yet. A cooperative kernel-thread switching experiment is also present in the source but disabled in the default build.

## Requirements

- `riscv64-elf-gcc`
- RISC-V GNU binutils
- `qemu-system-riscv64`
- GNU Make

## Build

```sh
make
```

## Run

```sh
make run
```

When using QEMU in `-nographic` mode, press `Ctrl-A`, then `X`, to stop it.

## License

This project is licensed under the [MIT License](LICENSE).
