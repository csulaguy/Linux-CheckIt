/* Linux i386 process entry; int 0x80; no libc.  main(argc, argv, envp) */
    .text
    .globl _start
    .type _start,@function
_start:
    xorl %ebp,%ebp
    popl %eax             /* argc */
    movl %esp,%ebx        /* argv */
    leal 4(%ebx,%eax,4),%ecx   /* envp = argv + argc + 1 */
    pushl %ecx
    pushl %ebx
    pushl %eax
    call main
    movl %eax,%ebx
    movl $1,%eax
    int $0x80
    .section .note.GNU-stack,"",@progbits
