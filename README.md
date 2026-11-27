# RISC-V Toy OS

An educational toy operating system for 64-bit RISC-V, built from scratch while learning boot, traps, interrupts, memory management, processes, and user mode.

The kernel currently runs in supervisor mode on QEMU's `virt` machine, with OpenSBI providing machine-mode firmware services.

## Current features

- Custom linker script and Assembly entry point
- Boot stack setup and BSS initialization
- UART output through the QEMU 16550-compatible serial device
- Supervisor trap entry with a complete integer-register trap frame
- Synchronous exception handling and return with `sret`
- OpenSBI timer programming
- Periodic supervisor timer interrupts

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
