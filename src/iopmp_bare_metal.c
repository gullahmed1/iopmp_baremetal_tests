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

static volatile uint8_t src_buf[BULK_SIZE] __attribute__((aligned(4096)));
static volatile uint8_t dst_buf[BULK_SIZE] __attribute__((aligned(4096)));
uintptr_t src_phys = (uintptr_t)src_buf;
uintptr_t dst_phys = (uintptr_t)dst_buf;

int main() {

    /*
     * Initial buffer population: source gets an ascending pattern, destination
     * is filled with a dummy value for later verification.
     */
    for (unsigned i = 0; i < BULK_SIZE; ++i) {
        src_buf[i] = (uint8_t)(i & 0xFF);
        dst_buf[i] = 0xEE;
    }

    /*
     * Perform a DMA sequence before enabling the IOPMP to establish
     * baseline behavior. The destination address is invalid (0x3) to
     * emulate a fault condition.
     */
    uint64_t wr_src_addr = (uint64_t)src_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart_addr((uint64_t)src_phys);
    print_uart("\nDMA Write Successful on src_addr \n");

    uint64_t wr_dst_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart("\nDMA Write Successful on dst_addr \n");

    uint32_t ctrl_reg_addr = 0x1UL; /* READ transaction command */
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent READ transaction \n\n");

    wait_for_dma();

    /*
     * Now reverse the order, invalid source, valid destination, and issue a
     * WRITE command to complete the pre-IOPMP test cycle.
     */
    wr_src_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart("\nDMA Write Successful on src_addr \n");

    wr_dst_addr = (uint64_t)dst_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart_addr((uint64_t)dst_phys);
    print_uart("\nDMA Write Successful on dst_addr \n");

    ctrl_reg_addr = 0x3UL; /* WRITE transaction command */
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent WRITE transaction \n\n");

    wait_for_dma();

    /* Check if destination contains the expected data (should match). */
    compare_buffers(src_buf,dst_buf);

    /*
     * Modify the buffers with a different pattern to differentiate the next
     * phase of the test.
     */
    for (unsigned i = 0; i < BULK_SIZE; ++i) {
        src_buf[i] = (uint8_t)((BULK_SIZE-1-i) & 0xFF);
        dst_buf[i] = 0xEE;
    }

    /* Enable IOPMP before repeating the DMA operations. */
    uint32_t enable_iopmp = 0x80000000;
    iopmp_write32(IOPMP_BASE_ADDR, RVIOPMP_HWCFG0_OFFSET, enable_iopmp);
    print_uart("\nIOPMP Enabled  \n\n");

    /* Re-run the same DMA read/write cycle while IOPMP is active. */
    wr_src_addr = (uint64_t)src_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart_addr((uint64_t)src_phys);
    print_uart("\nDMA Write Successful on src_addr \n");

    wr_dst_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart("\nDMA Write Successful on dst_addr \n");

    ctrl_reg_addr = 0x1UL;
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent READ transaction \n\n");

    wait_for_dma();

    wr_src_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart("\nDMA Write Successful on src_addr \n");

    wr_dst_addr = (uint64_t)dst_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart_addr((uint64_t)dst_phys);
    print_uart("\nDMA Write Successful on dst_addr \n");

    ctrl_reg_addr = 0x3UL;
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent WRITE transaction \n\n");

    wait_for_dma();

    /* Verify outcome after IOPMP-enabled operations. */
    compare_buffers(src_buf,dst_buf);

    /* Read error information captured by the IOPMP for diagnostics. */
    read_err_info();

    /* Clear the error-valid bit and show that it is reset. */
    uint32_t clr_err_info_v = 0x1UL;
    iopmp_write32(IOPMP_BASE_ADDR, RVIOPMP_ERR_INFO_OFFSET, clr_err_info_v);
    print_uart("\n Cleared Error_Info V bit\n\n");
    read_err_info();

    /*
     * Stall all memory domains to simulate a lockup and repeat the DMA
     * transfer once more.  This exercises the error handling further.
     */
    stall_all_md(src_buf,dst_buf);
    wr_src_addr = (uint64_t)src_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart_addr((uint64_t)src_phys);
    print_uart("\nDMA Write Successful on src_addr \n");

    wr_dst_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart("\nDMA Write Successful on dst_addr \n");

    ctrl_reg_addr = 0x1UL;
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent READ transaction \n\n");

    wait_for_dma();

    wr_src_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart("\nDMA Write Successful on src_addr \n");

    wr_dst_addr = (uint64_t)dst_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart_addr((uint64_t)dst_phys);
    print_uart("\nDMA Write Successful on dst_addr \n");

    ctrl_reg_addr = 0x3UL;
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent WRITE transaction \n\n");

    wait_for_dma();

    /* Final buffer comparison after stalling MDs. */
    compare_buffers(src_buf,dst_buf);

    return 0;
}
