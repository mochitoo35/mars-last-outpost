    .syntax unified
    .thumb
    .text
    .balign 2
    .global circuit_total_load_kw
    .thumb_func

circuit_total_load_kw:
    @ r0 = load table, r1 = circuit count, r2 = selection mask
    @ r4 holds the sum. Preserve it for the C caller.
    push    {r4}
    movs    r4, #0

    cmp     r1, #0
    beq     sum_done

sum_loop:
    @ Check the lowest bit of the selection mask.
    movs    r3, #1
    tst     r2, r3
    beq     next_circuit

    @ Add the current load if the circuit was selected.
    ldr     r3, [r0]
    adds    r4, r4, r3

next_circuit:
    @ Move to the next load and bring its selection bit down.
    adds    r0, r0, #4
    lsrs    r2, r2, #1
    subs    r1, r1, #1
    bne     sum_loop

sum_done:
    @ C reads the return value from r0.
    mov     r0, r4
    pop     {r4}
    bx      lr
