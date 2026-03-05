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
 * Source and destination buffers for DMA operations.  They must be aligned
 * on a 4KB boundary to satisfy potential hardware requirements.
 */
volatile uint8_t src_buf[BULK_SIZE] __attribute__((aligned(4096)));
volatile uint8_t dst_buf[BULK_SIZE] __attribute__((aligned(4096)));

/* Physical addresses of the above buffers used by the DMA engine. */
uintptr_t src_phys = (uintptr_t)src_buf;
uintptr_t dst_phys = (uintptr_t)dst_buf;

int main() {

    /* Fill source with a pattern and clear destination to a known value. */
    for (unsigned i = 0; i < BULK_SIZE; ++i) {
        src_buf[i] = (uint8_t)(i & 0xFF);
        dst_buf[i] = 0xEE;
    }

    /*
     * Initiate a DMA read transaction using a valid source and an invalid
     * destination address.  This routine is expected to demonstrate failure
     * behavior when IOPMP is disabled (so transactions should pass).
     */
    uint64_t wr_src_addr = (uint64_t)src_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart_addr((uint64_t)src_phys);
    print_uart("\nDMA Write Successful on src_addr \n");

    /* Destination deliberately set to an illegal address. */
    uint64_t wr_dst_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart("\nDMA Write Successful on dst_addr \n");

    /* Send read command; value 0x1UL denotes a READ. */
    uint32_t ctrl_reg_addr = 0x1UL;
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent READ transaction \n\n");

    /* Block until the DMA engine completes the operation. */
    wait_for_dma();

    /*
     * Now perform a write transaction in the opposite order so that the
     * invalid address is the source.
     */
    wr_src_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart("\nDMA Write Successful on src_addr \n");

    wr_dst_addr = (uint64_t)dst_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart_addr((uint64_t)dst_phys);
    print_uart("\nDMA Write Successful on dst_addr \n");

    /* Issue the write command (0x3UL = WRITE). */
    ctrl_reg_addr = 0x3UL;
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent WRITE transaction \n\n");

    wait_for_dma();

    /* Verify the transfer results; should match since IOPMP is disabled. */
    compare_buffers(src_buf,dst_buf);

    return 0;
}

