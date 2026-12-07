.text
.globl reaper_native_find_byte_x86_64
.type reaper_native_find_byte_x86_64,@function
reaper_native_find_byte_x86_64:
    testq %rdi, %rdi
    je .Lnone_reaper
    testq %rsi, %rsi
    je .Lnone_reaper
    movq %rdi, %r8
    movq %rsi, %rcx
    movzbl %dl, %eax
    repne scasb
    jne .Lnone_reaper
    leaq -1(%rdi), %rax
    subq %r8, %rax
    ret
.Lnone_reaper:
    movq $-1, %rax
    ret
.size reaper_native_find_byte_x86_64, .-reaper_native_find_byte_x86_64
.section .note.GNU-stack,"",@progbits
