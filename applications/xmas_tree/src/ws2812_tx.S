/*
 * Cortex-M0, 48 MHz, GPIO BSRR. Calibrate edges on an oscilloscope.
 * r0 = &GPIOx->BSRR, r1 = set mask, r2 = reset mask,
 * r3 = GRB data pointer, stack[0] = length (AAPCS).
 */

.syntax unified
.cpu cortex-m0
.thumb

.section .text.ws2812_send_asm,"ax",%progbits
.global ws2812_send_asm
.type ws2812_send_asm,%function
.thumb_func
ws2812_send_asm:
    push {r4-r7, lr}
    ldr r4, [sp, #20]
    cmp r4, #0
    beq .Ldone

.Lnext_byte:
    ldrb r6, [r3]
    adds r3, #1
    movs r5, #8

.Lnext_bit:
    /* Raise DIN. */
    str r1, [r0]

    /* Target: approximately 0.35 us HIGH for a zero. */
    .rept 11
    nop
    .endr

    /* A zero resets DIN now; a one writes zero to BSRR. */
    lsrs r7, r6, #7
    subs r7, #1
    ands r7, r2
    str r7, [r0]

    /* Target: approximately 0.75 us HIGH for a one. */
    .rept 18
    nop
    .endr

    /* Unconditionally drive DIN low. */
    str r2, [r0]

    /* Complete approximately 1.25 us period. */
    .rept 15
    nop
    .endr

    lsls r6, r6, #1
    subs r5, #1
    bne .Lnext_bit

    subs r4, #1
    bne .Lnext_byte

.Ldone:
    pop {r4-r7, pc}
.size ws2812_send_asm, .-ws2812_send_asm
