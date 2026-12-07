.syntax unified
.thumb

.section .text.ivhs_cortex_m4_barrier,"ax",%progbits
.global ivhs_cortex_m4_barrier
.type ivhs_cortex_m4_barrier, %function
ivhs_cortex_m4_barrier:
    dsb sy
    isb
    bx lr
.size ivhs_cortex_m4_barrier, .-ivhs_cortex_m4_barrier
