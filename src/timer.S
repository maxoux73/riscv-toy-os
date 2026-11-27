.section .text.timer
.global timer_now
.global timer_set
.global timer_enable
.type timer_now, @function
.type timer_set, @function
.type timer_enable, @function

timer_now:
	csrr a0, time
	ret

timer_set:
	li a6, 0
	li a7, 0x54494D45
	ecall
	ret

timer_enable:
	li t0, 0x20 # 1 << 5 = 32 (0b00100000)
	csrs sie, t0 # Sets bit 5 to 1 (sie.STIE)
	csrs sstatus, 2 # Sets bit 1 to 1 (sstatus.SIE)
	ret
