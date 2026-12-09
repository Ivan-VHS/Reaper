.text
.globl ivhs_asm_add_gas
.type ivhs_asm_add_gas, @function
ivhs_asm_add_gas:
    leaq (%rdi, %rsi), %rax
    ret
.size ivhs_asm_add_gas, .-ivhs_asm_add_gas

.section .note.GNU-stack,"",@progbits
