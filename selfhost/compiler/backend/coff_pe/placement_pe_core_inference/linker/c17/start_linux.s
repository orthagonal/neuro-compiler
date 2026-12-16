.text
.globl _start
.type _start,@function
_start:
    andq $-16, %rsp
    call nl_bootstrap_probe
    movl %eax, %edi
    movl $60, %eax
    syscall
.section .note.GNU-stack,"",@progbits
