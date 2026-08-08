	.file	"graphCollapse.c"
	.text
	.section	.rodata.str1.8,"aMS",@progbits,1
	.align 8
.LC1:
	.string	"usage: %s <log_2 of graph size>\n"
	.section	.rodata.str1.1,"aMS",@progbits,1
.LC2:
	.string	"too large"
.LC5:
	.string	"checksum: %d\n"
	.section	.text.startup,"ax",@progbits
	.p2align 4
	.globl	main
	.type	main, @function
main:
.LFB39:
	.cfi_startproc
	endbr64
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%fs:40, %rax
	movq	%rax, -8(%rbp)
	xorl	%eax, %eax
	cmpl	$1, %edi
	jle	.L32
	movq	8(%rsi), %rdi
	movl	$10, %edx
	xorl	%esi, %esi
	call	strtol@PLT
	movq	%rax, %rcx
	cmpl	$30, %eax
	jg	.L33
	movl	$1, %r9d
	sall	%cl, %r9d
	movq	%rsp, %rcx
	movslq	%r9d, %r8
	salq	$2, %r8
	leaq	15(%r8), %rax
	movq	%rax, %rdx
	andq	$-4096, %rax
	subq	%rax, %rcx
	andq	$-16, %rdx
	cmpq	%rcx, %rsp
	je	.L5
.L34:
	subq	$4096, %rsp
	orq	$0, 4088(%rsp)
	cmpq	%rcx, %rsp
	jne	.L34
.L5:
	andl	$4095, %edx
	subq	%rdx, %rsp
	testq	%rdx, %rdx
	jne	.L35
.L6:
	leal	-1(%r9), %r10d
	movq	%rsp, %rsi
	cmpl	$2, %r10d
	jbe	.L18
	movl	%r9d, %edx
	movdqa	.LC0(%rip), %xmm1
	movq	%rsi, %rax
	movdqa	.LC3(%rip), %xmm3
	shrl	$2, %edx
	movdqa	.LC4(%rip), %xmm2
	salq	$4, %rdx
	addq	%rsi, %rdx
	.p2align 4,,10
	.p2align 3
.L8:
	movdqa	%xmm1, %xmm0
	addq	$16, %rax
	paddd	%xmm3, %xmm1
	paddd	%xmm2, %xmm0
	movups	%xmm0, -16(%rax)
	cmpq	%rdx, %rax
	jne	.L8
	movl	%r9d, %eax
	andl	$-4, %eax
	testb	$3, %r9b
	je	.L9
.L7:
	movslq	%eax, %rdx
	leal	1(%rax), %ecx
	leaq	(%rsi,%rdx,4), %rdx
	movl	%ecx, (%rdx)
	cmpl	%ecx, %r9d
	jle	.L9
	leal	2(%rax), %ecx
	movl	%ecx, 4(%rdx)
	cmpl	%ecx, %r9d
	jle	.L9
	addl	$3, %eax
	movl	%eax, 8(%rdx)
.L9:
	movslq	%r10d, %rax
	movl	%r10d, (%rsi,%rax,4)
#APP
# 26 "graphCollapse.c" 1
	mov $1, %rax
	xchg %bx, %bx

# 0 "" 2
#NO_APP
	movq	%rsi, %rdi
	addq	%rsi, %r8
	movq	%rsi, %rcx
	.p2align 4,,10
	.p2align 3
.L10:
	movslq	(%rcx), %rax
	movq	%rax, %rdx
	movl	(%rsi,%rax,4), %eax
	cmpl	%eax, %edx
	je	.L13
	.p2align 4,,10
	.p2align 3
.L11:
	movl	%eax, (%rcx)
	cltq
	movq	%rax, %rdx
	movl	(%rsi,%rax,4), %eax
	cmpl	%edx, %eax
	jne	.L11
.L13:
	addq	$4, %rcx
	cmpq	%rcx, %r8
	jne	.L10
#APP
# 34 "graphCollapse.c" 1
	mov $2, %rax
	xchg %bx, %bx

# 0 "" 2
#NO_APP
	cmpl	$2, %r10d
	jbe	.L19
	movl	%r9d, %eax
	pxor	%xmm0, %xmm0
	shrl	$2, %eax
	salq	$4, %rax
	addq	%rsi, %rax
	.p2align 4,,10
	.p2align 3
.L15:
	movdqu	(%rdi), %xmm4
	addq	$16, %rdi
	paddd	%xmm4, %xmm0
	cmpq	%rax, %rdi
	jne	.L15
	movdqa	%xmm0, %xmm1
	movl	%r9d, %eax
	psrldq	$8, %xmm1
	andl	$-4, %eax
	paddd	%xmm1, %xmm0
	movdqa	%xmm0, %xmm1
	psrldq	$4, %xmm1
	paddd	%xmm1, %xmm0
	movd	%xmm0, %edx
	testb	$3, %r9b
	je	.L16
.L14:
	movslq	%eax, %rcx
	leaq	(%rsi,%rcx,4), %rcx
	leal	1(%rax), %esi
	addl	(%rcx), %edx
	cmpl	%r9d, %esi
	jge	.L16
	addl	$2, %eax
	addl	4(%rcx), %edx
	cmpl	%r9d, %eax
	jge	.L16
	addl	8(%rcx), %edx
.L16:
	xorl	%eax, %eax
	leaq	.LC5(%rip), %rsi
	movl	$2, %edi
	call	__printf_chk@PLT
	movq	-8(%rbp), %rax
	subq	%fs:40, %rax
	jne	.L36
	leave
	.cfi_remember_state
	.cfi_def_cfa 7, 8
	xorl	%eax, %eax
	ret
.L35:
	.cfi_restore_state
	orq	$0, -8(%rsp,%rdx)
	jmp	.L6
.L19:
	xorl	%eax, %eax
	xorl	%edx, %edx
	jmp	.L14
.L18:
	xorl	%eax, %eax
	jmp	.L7
.L32:
	movq	(%rsi), %rdx
	movl	$2, %edi
	leaq	.LC1(%rip), %rsi
	call	__printf_chk@PLT
	movl	$1, %edi
	call	exit@PLT
.L36:
	call	__stack_chk_fail@PLT
.L33:
	leaq	.LC2(%rip), %rdi
	call	puts@PLT
	movl	$1, %edi
	call	exit@PLT
	.cfi_endproc
.LFE39:
	.size	main, .-main
	.section	.rodata.cst16,"aM",@progbits,16
	.align 16
.LC0:
	.long	0
	.long	1
	.long	2
	.long	3
	.align 16
.LC3:
	.long	4
	.long	4
	.long	4
	.long	4
	.align 16
.LC4:
	.long	1
	.long	1
	.long	1
	.long	1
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
