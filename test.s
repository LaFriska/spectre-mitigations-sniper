	.file	"test.c"
	.text
	.section	.rodata.str1.1,"aMS",@progbits,1
.LC0:
	.string	"checksum: %d\n"
	.text
	.globl	main
	.type	main, @function
main:
.LFB39:
	.cfi_startproc
	endbr64
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	pushq	%rbx
	.cfi_def_cfa_offset 24
	.cfi_offset 3, -24
	leaq	-3997696(%rsp), %r11
	.cfi_def_cfa 11, 3997720
.LPSRL0:
	subq	$4096, %rsp
	orq	$0, (%rsp)
	cmpq	%r11, %rsp
	jne	.LPSRL0
	.cfi_def_cfa_register 7
	subq	$2328, %rsp
	.cfi_def_cfa_offset 4000048
	movq	%fs:40, %rax
	movq	%rax, 4000008(%rsp)
	xorl	%eax, %eax
	movl	$12345, %edi
	call	srand@PLT
	movl	$0, %ebx
.L2:
	call	rand@PLT
	movslq	%eax, %rdx
	imulq	$1125899907, %rdx, %rdx
	sarq	$49, %rdx
	movl	%eax, %ecx
	sarl	$31, %ecx
	subl	%ecx, %edx
	imull	$500000, %edx, %edx
	subl	%edx, %eax
	movl	%eax, (%rsp,%rbx)
	call	rand@PLT
	movslq	%eax, %rdx
	imulq	$1125899907, %rdx, %rdx
	sarq	$49, %rdx
	movl	%eax, %ecx
	sarl	$31, %ecx
	subl	%ecx, %edx
	imull	$500000, %edx, %edx
	subl	%edx, %eax
	movl	%eax, 2000000(%rsp,%rbx)
	addq	$4, %rbx
	cmpq	$2000000, %rbx
	jne	.L2
#APP
# 18 "test.c" 1
	mov $1, %rax
	xchg %bx, %bx

# 0 "" 2
#NO_APP
	movl	$500000, %ebx
	movl	$0, %ebp
.L3:
	call	rand@PLT
	movslq	%eax, %rdx
	imulq	$1125899907, %rdx, %rdx
	sarq	$49, %rdx
	movl	%eax, %ecx
	sarl	$31, %ecx
	subl	%ecx, %edx
	imull	$500000, %edx, %edx
	subl	%edx, %eax
	cltq
	movslq	(%rsp,%rax,4), %rax
	movl	%ebp, %edx
	addl	2000000(%rsp,%rax,4), %edx
	movl	%edx, %ebp
	subl	$1, %ebx
	jne	.L3
#APP
# 22 "test.c" 1
	mov $2, %rax
	xchg %bx, %bx

# 0 "" 2
#NO_APP
	leaq	.LC0(%rip), %rsi
	movl	$2, %edi
	movl	$0, %eax
	call	__printf_chk@PLT
	movq	4000008(%rsp), %rax
	subq	%fs:40, %rax
	jne	.L8
	movl	$0, %eax
	addq	$4000024, %rsp
	.cfi_remember_state
	.cfi_def_cfa_offset 24
	popq	%rbx
	.cfi_def_cfa_offset 16
	popq	%rbp
	.cfi_def_cfa_offset 8
	ret
.L8:
	.cfi_restore_state
	call	__stack_chk_fail@PLT
	.cfi_endproc
.LFE39:
	.size	main, .-main
	.ident	"GCC: (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0"
	.section	.note.GNU-stack,"",@progbits
	.section	.note.gnu.property,"a"
	.align 8
	.long	1f - 0f
	.long	4f - 1f
	.long	5
0:
	.string	"GNU"
1:
	.align 8
	.long	0xc0000002
	.long	3f - 2f
2:
	.long	0x3
3:
	.align 8
4:
