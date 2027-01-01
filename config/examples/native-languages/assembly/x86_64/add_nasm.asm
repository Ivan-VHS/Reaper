default rel
section .text

global ivhs_asm_add_nasm
ivhs_asm_add_nasm:
    lea rax, [rdi + rsi]
    ret
