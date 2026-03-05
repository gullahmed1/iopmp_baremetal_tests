# ===============================================================
# RISC-V Startup and Trap Handler (Machine Mode)
# ===============================================================
# - Initializes the stack
# - Enables machine interrupts
# - Sets trap vector (mtvec)
# - Jumps to main()
# - Handles external interrupts with full register save/restore
# ===============================================================

    .section .init
    .globl _start

# ---------------------------------------------------------------
# Entry Point
# ---------------------------------------------------------------
_start:
    # Initialize stack pointer
    la      sp, _stack_top

    # Enable global interrupt bit (MIE) in mstatus
    li      t0, 0x8               # bit 3 = MIE
    csrs    mstatus, t0

    # Enable Machine External Interrupt (MEIE) in mie
    li      t0, 0x800             # bit 11 = MEIE
    csrs    mie, t0

    # Set trap vector (mtvec) to _trap_vector in vectored mode
    la      t0, _trap_vector
    ori     t0, t0, 1             # set MODE=Vectored (bit 0 = 1)
    csrw    mtvec, t0

    # Call C main()
    call    main
    j       _exit

  // Minimal low-level exit function.
  .global  _exit
_exit:
  sll  a0, a0, 1      # Set up exit code: shift a0 left by 1
  add  a0, a0, 1      # and set bit 0.
  sw   a0, tohost, t5 # Store bits [31:0] of a0 into variable tohost
  nop                 # Leave one cycle of slack before entering endless loop
1:
  j        1b;        # Wait indefinitely (until the env terminates the simulation)                                    


# ---------------------------------------------------------------
# Trap Handler
# ---------------------------------------------------------------
# The trap vector points here.
# ---------------------------------------------------------------

    .align 8
    .option norvc                 # disable compressed instructions

_trap_vector:
    # ---------------------------------------------------------------
    # Actually, it should contains interrupt vectors
    # But as currently, we are not expecting any exception and
    # interrupt other than Machine External Interrupt, NOPs are added
    # ---------------------------------------------------------------
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop

    # Jump to mahcine external interrupt handler
    j       MACHINE_EXT_INT_HANDLER

    .option rvc                   # re-enable compressed instructions

# ---------------------------------------------------------------
# MACHINE EXT INTERRUPT HANDLER
# ---------------------------------------------------------------
# Saves all caller/callee registers to stack
# Clears interrupt pending bit (mip.MEIP)
# Calls C handler (trap_handler)
# Restores all registers
# Returns via mret
# ---------------------------------------------------------------

MACHINE_EXT_INT_HANDLER:
    # ---- Save all registers on stack ----
    addi    sp, sp, -256

    sd      ra,   0(sp)
    sd      t0,   8(sp)
    sd      t1,  16(sp)
    sd      t2,  24(sp)
    sd      t3,  32(sp)
    sd      t4,  40(sp)
    sd      t5,  48(sp)
    sd      t6,  56(sp)
    sd      a0,  64(sp)
    sd      a1,  72(sp)
    sd      a2,  80(sp)
    sd      a3,  88(sp)
    sd      a4,  96(sp)
    sd      a5, 104(sp)
    sd      a6, 112(sp)
    sd      a7, 120(sp)

    sd      s0, 128(sp)
    sd      s1, 136(sp)
    sd      s2, 144(sp)
    sd      s3, 152(sp)
    sd      s4, 160(sp)
    sd      s5, 168(sp)
    sd      s6, 176(sp)
    sd      s7, 184(sp)
    sd      s8, 192(sp)
    sd      s9, 200(sp)
    sd      s10, 208(sp)
    sd      s11, 216(sp)

    sd      gp, 224(sp)
    sd      tp, 232(sp)

    # ---- Clear Machine External Interrupt Pending bit ----
    li      t0, 0x800             # bit 11 = MEIP
    csrc    mip, t0


    # ---- Restore all registers ----
    ld      ra,   0(sp)
    ld      t0,   8(sp)
    ld      t1,  16(sp)
    ld      t2,  24(sp)
    ld      t3,  32(sp)
    ld      t4,  40(sp)
    ld      t5,  48(sp)
    ld      t6,  56(sp)
    ld      a0,  64(sp)
    ld      a1,  72(sp)
    ld      a2,  80(sp)
    ld      a3,  88(sp)
    ld      a4,  96(sp)
    ld      a5, 104(sp)
    ld      a6, 112(sp)
    ld      a7, 120(sp)
    ld      s0, 128(sp)
    ld      s1, 136(sp)
    ld      s2, 144(sp)
    ld      s3, 152(sp)
    ld      s4, 160(sp)
    ld      s5, 168(sp)
    ld      s6, 176(sp)
    ld      s7, 184(sp)
    ld      s8, 192(sp)
    ld      s9, 200(sp)
    ld      s10, 208(sp)
    ld      s11, 216(sp)
    ld      gp, 224(sp)
    ld      tp, 232(sp)

    addi    sp, sp, 256

    # ---- Return from trap ----
    mret

.align 8
.globl _interrupt_count_addr
_interrupt_count_addr:
    .word 0

.section ".tohost","aw",@progbits
.align 6
.globl tohost
tohost: .dword 0
.align 6
.globl fromhost
fromhost: .dword 0

