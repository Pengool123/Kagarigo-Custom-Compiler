.globl main
.section .rodata
floatFmt:	.asciz " %f "
byteFmt:	.asciz " %b "
stringFmt:	.asciz "%s"
charFmt:	.asciz "%c"
newlineFmt:	.asciz "\n"

.section .data
x:	.float 2.000000
a:	.byte 'i'
string1:	.asciz "Hello World!"
truthNuke:	.byte 1

.section .bss
stringTemp:	.skip 64
floatTemp:	.skip 4
y:	.skip 4
b:	.skip 1
string2:	.skip 64
falsity:	.skip 1

.section .text
main:
	sub $8, %rsp

	movl $0x40800000, y(%rip)

	movb $'z', b(%rip)

# This is changing the variable string2 to value "Goodbye World!"
	movb $'G', string2+0(%rip)
	movb $'o', string2+1(%rip)
	movb $'o', string2+2(%rip)
	movb $'d', string2+3(%rip)
	movb $'b', string2+4(%rip)
	movb $'y', string2+5(%rip)
	movb $'e', string2+6(%rip)
	movb $' ', string2+7(%rip)
	movb $'W', string2+8(%rip)
	movb $'o', string2+9(%rip)
	movb $'r', string2+10(%rip)
	movb $'l', string2+11(%rip)
	movb $'d', string2+12(%rip)
	movb $'!', string2+13(%rip)
	movb $0, string2+14(%rip)

	movb $0, falsity(%rip)

	movl $0x41c00000, floatTemp(%rip)

# print the float
	lea floatFmt(%rip), %rdi
	movss floatTemp(%rip), %xmm0
	cvtss2sd %xmm0, %xmm0
	mov $1, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# print the float
	lea floatFmt(%rip), %rdi
	movss x(%rip), %xmm0
	cvtss2sd %xmm0, %xmm0
	mov $1, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# Print the character
	lea charFmt(%rip), %rdi
	mov $106, %esi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# Print the character
	lea charFmt(%rip), %rdi
	movzbl a(%rip), %esi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# This is changing the variable stringTemp to value "hi"
	movb $'h', stringTemp+0(%rip)
	movb $'i', stringTemp+1(%rip)
	movb $0, stringTemp+2(%rip)

# Printing string
	lea stringFmt(%rip), %rdi
	lea stringTemp(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# Printing string
	lea stringFmt(%rip), %rdi
	lea string1(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# This is changing the variable stringTemp to value "true"
	movb $'t', stringTemp+0(%rip)
	movb $'r', stringTemp+1(%rip)
	movb $'u', stringTemp+2(%rip)
	movb $'e', stringTemp+3(%rip)
	movb $0, stringTemp+4(%rip)

# Printing string
	lea stringFmt(%rip), %rdi
	lea stringTemp(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# This is changing the variable stringTemp to value "false"
	movb $'f', stringTemp+0(%rip)
	movb $'a', stringTemp+1(%rip)
	movb $'l', stringTemp+2(%rip)
	movb $'s', stringTemp+3(%rip)
	movb $'e', stringTemp+4(%rip)
	movb $0, stringTemp+5(%rip)

# Printing string
	lea stringFmt(%rip), %rdi
	lea stringTemp(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# print the float
	lea floatFmt(%rip), %rdi
	movss x(%rip), %xmm0
	cvtss2sd %xmm0, %xmm0
	mov $1, %eax
	call printf@PLT

# Printing string
	lea stringFmt(%rip), %rdi
	lea string1(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

	mov $20, %eax
	add $8, %rsp
	ret
.globl main
.section .rodata
floatFmt:	.asciz " %f "
byteFmt:	.asciz " %b "
stringFmt:	.asciz "%s"
charFmt:	.asciz "%c"
newlineFmt:	.asciz "\n"

.section .data

.section .bss
stringTemp:	.skip 64
floatTemp:	.skip 4
y:	.skip 4

.section .text
main:
	sub $8, %rsp

	movl $0x42280000, y(%rip)

.globl main
.section .rodata
floatFmt:	.asciz " %f "
byteFmt:	.asciz " %b "
stringFmt:	.asciz "%s"
charFmt:	.asciz "%c"
newlineFmt:	.asciz "\n"

.section .data
x:	.float 2.000000
a:	.byte 'i'
string1:	.asciz "Hello World!"
truthNuke:	.byte 1

.section .bss
stringTemp:	.skip 64
floatTemp:	.skip 4
y:	.skip 4
b:	.skip 1
string2:	.skip 64
falsity:	.skip 1

.section .text
main:
	sub $8, %rsp

	movl $0x42280000, y(%rip)

	movb $'z', b(%rip)

# This is changing the variable string2 to value "Goodbye World!"
	movb $'G', string2+0(%rip)
	movb $'o', string2+1(%rip)
	movb $'o', string2+2(%rip)
	movb $'d', string2+3(%rip)
	movb $'b', string2+4(%rip)
	movb $'y', string2+5(%rip)
	movb $'e', string2+6(%rip)
	movb $' ', string2+7(%rip)
	movb $'W', string2+8(%rip)
	movb $'o', string2+9(%rip)
	movb $'r', string2+10(%rip)
	movb $'l', string2+11(%rip)
	movb $'d', string2+12(%rip)
	movb $'!', string2+13(%rip)
	movb $0, string2+14(%rip)

	movb $0, falsity(%rip)

	movl $0x40800000, floatTemp(%rip)

# print the float
	lea floatFmt(%rip), %rdi
	movss floatTemp(%rip), %xmm0
	cvtss2sd %xmm0, %xmm0
	mov $1, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# print the float
	lea floatFmt(%rip), %rdi
	movss x(%rip), %xmm0
	cvtss2sd %xmm0, %xmm0
	mov $1, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# Print the character
	lea charFmt(%rip), %rdi
	mov $106, %esi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# Print the character
	lea charFmt(%rip), %rdi
	movzbl a(%rip), %esi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# This is changing the variable stringTemp to value "hi"
	movb $'h', stringTemp+0(%rip)
	movb $'i', stringTemp+1(%rip)
	movb $0, stringTemp+2(%rip)

# Printing string
	lea stringFmt(%rip), %rdi
	lea stringTemp(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# Printing string
	lea stringFmt(%rip), %rdi
	lea string1(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# This is changing the variable stringTemp to value "true"
	movb $'t', stringTemp+0(%rip)
	movb $'r', stringTemp+1(%rip)
	movb $'u', stringTemp+2(%rip)
	movb $'e', stringTemp+3(%rip)
	movb $0, stringTemp+4(%rip)

# Printing string
	lea stringFmt(%rip), %rdi
	lea stringTemp(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# This is changing the variable stringTemp to value "false"
	movb $'f', stringTemp+0(%rip)
	movb $'a', stringTemp+1(%rip)
	movb $'l', stringTemp+2(%rip)
	movb $'s', stringTemp+3(%rip)
	movb $'e', stringTemp+4(%rip)
	movb $0, stringTemp+5(%rip)

# Printing string
	lea stringFmt(%rip), %rdi
	lea stringTemp(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

# print the float
	lea floatFmt(%rip), %rdi
	movss x(%rip), %xmm0
	cvtss2sd %xmm0, %xmm0
	mov $1, %eax
	call printf@PLT

# Printing string
	lea stringFmt(%rip), %rdi
	lea string1(%rip), %rsi
	xor %eax, %eax
	call printf@PLT

# make a new line
	lea newlineFmt(%rip), %rdi
	xor %eax, %eax
	call printf@PLT

	mov $20, %eax
	add $8, %rsp
	ret
