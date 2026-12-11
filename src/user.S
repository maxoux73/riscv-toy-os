#riscv64-elf-gcc -march=rv64ima -mabi=lp64 -c src/user.S -o build/user.o
#riscv64-elf-objdump -d build/user.o

addi sp, sp, -16      # 1. Subtract 16 from sp (keeps sp 16-byte aligned) | instr = 0xff010113
sd   ra, 8(sp)        # 2. Store an 8-byte value (e.g., ra or zero) at 8(sp) | instr= 0x00113423
j    .                # 3. loop forever | instr = 0x0000006f


