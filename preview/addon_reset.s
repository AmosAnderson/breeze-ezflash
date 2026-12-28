@ Minimal game. Count boots in EWRAM, set the BIOS selector, and enable
@ VBlank. The add-on must intercept L+R+Start before chaining to gameirq.
.section .text,"ax"
.arm
    b entry
    .space 188
entry:
    mov r0,#0x1f
    msr cpsr_c,r0
    ldr r0,=0x02010000
    ldr r4,[r0]
    add r4,r4,#1
    str r4,[r0]
    ldr r1,=0x06000000
    str r4,[r1]
    cmp r4,#2
    bhs stop
    ldr r2,=0x03007ffa
    mov r1,#BOOT_FLAG
    strb r1,[r2]
    ldr r2,=0x03007ffc
    adr r1,gameirq
    str r1,[r2]
    mov r0,#0x04000000
    mov r2,#1
    str r2,[r0,#0x200]
    str r2,[r0,#0x208]
    mov r2,#8
    strh r2,[r0,#4]
stop:
    b stop
gameirq:
    mov r0,#0x04000000
    mov r1,#0x10000
    orr r1,r1,#1
    str r1,[r0,#0x200]
    mov r0,#0x06000000
    ldr r1,[r0,#4]
    add r1,r1,#1
    str r1,[r0,#4]
    bx lr
    .ltorg
