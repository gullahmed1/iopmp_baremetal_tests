/***************************************************************************
// Copyright (c) 2026 by 10xEngineers.
// Licensed under the Apache License, Version 2.0, see LICENSE for details.
// SPDX-License-Identifier: Apache-2.0
//
// Author: Gull Ahmed (gull.ahmed@10xengineers.ai)
// Date: March 05, 2026
// Description:
***************************************************************************/

#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include "testutils.h"

/*
 * Buffers used for DMA transfers; static ensures they stay in the data
 * segment and the alignment is required by the hardware.
 */
static volatile uint8_t src_buf[BULK_SIZE] __attribute__((aligned(4096)));
static volatile uint8_t dst_buf[BULK_SIZE] __attribute__((aligned(4096)));

/* Physical addresses needed by the DMA engine. */
uintptr_t src_phys = (uintptr_t)src_buf;
uintptr_t dst_phys = (uintptr_t)dst_buf;

int main() {

    /* Initialize data pattern for testing and set dst to a known value. */
    for (unsigned i = 0; i < BULK_SIZE; ++i) {
        src_buf[i] = (uint8_t)(i & 0xFF);
        dst_buf[i] = 0xEE;
    }

    /*
     * Configure the IOPMP tables:
     * - Map source/memory domain ID (RRID) 2 to MD0.
     */
    cfg_srcmd_table(2,0x2);       // RRID = 2 is mapped with MD0

    /*
     * MD0 configuration: it contains two entries (entry 0 and entry 1).
     */
    cfg_mdcfg_table(0,2);       // MD0 has 0,1 Entry

    /*
     * Define individual entry permissions:
     * - Entry 0 covers source buffer with read permission (0x19).
     * - Entry 1 covers destination buffer with write permission (0x1B).
     */
    cfg_entry_table(src_buf,0,0x19);   // Entry0 grants read permissions
    cfg_entry_table(dst_buf,1,0x1B);   // Entry1 grants write permissions

    /* Enable the IOPMP hardware. */
    uint32_t enable_iopmp = 0x80000000;
    iopmp_write32(IOPMP_BASE_ADDR, RVIOPMP_HWCFG0_OFFSET, enable_iopmp);
    print_uart("\nIOPMP Enabled  \n\n");

    /*
     * Perform a DMA read transaction with valid source and purposely
     * invalid destination address.  The IOPMP permissions should block
     * or fault if misconfigured, but in this test we expect success.
     */
    uint64_t wr_src_addr = (uint64_t)src_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart_addr((uint64_t)src_phys);
    print_uart("\nDMA Write Successful on src_addr \n");

    uint64_t wr_dst_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart("\nDMA Write Successful on dst_addr \n");

    uint32_t ctrl_reg_addr = 0x1UL; /* READ command */
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent READ transaction \n\n");

    wait_for_dma();

    /*
     * Execute a WRITE transaction while swapping the invalid address to
     * the source. The dst is the actual buffer this time.
     */
    wr_src_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart("\nDMA Write Successful on src_addr \n");

    wr_dst_addr = (uint64_t)dst_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart_addr((uint64_t)dst_phys);
    print_uart("\nDMA Write Successful on dst_addr \n");

    ctrl_reg_addr = 0x3UL; /* WRITE command */
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent WRITE transaction \n\n");

    wait_for_dma();

    /* Validate transfer outcome by comparing the buffers. */
    compare_buffers(src_buf,dst_buf);

    /* Read any error info from IOPMP for diagnostics. */
    read_err_info();

    return 0;
}
