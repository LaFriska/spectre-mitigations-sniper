.globl	kernel

kernel:
	movl	$0, %edx
	movl	$0, %eax
	jmp	.L2
.L3:
	cltq
	movslq	(%rdi,%rax,4), %rax
	movl	(%rdi,%rax,4), %eax
	addl	$1, %edx
.L2:
	cmpl	%esi, %edx
	jl	.L3
	ret

