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
 * Buffers used for DMA transfers.  The __attribute__((aligned(4096)))
 * ensures they are page-aligned as might be required by the IOPMP or
 * DMA hardware.
 */
volatile uint8_t src_buf[BULK_SIZE] __attribute__((aligned(4096)));
volatile uint8_t dst_buf[BULK_SIZE] __attribute__((aligned(4096)));

/*
 * Physical addresses of the source and destination buffers.  These are
 * computed once and then used when programming the DMA registers.
 */
uintptr_t src_phys = (uintptr_t)src_buf;
uintptr_t dst_phys = (uintptr_t)dst_buf;

int main() {

    /*
     * Initialize the source buffer with a known pattern and clear the
     * destination buffer with a sentinel value (0xEE) for later
     * comparison.
     */
    for (unsigned i = 0; i < BULK_SIZE; ++i) {
        src_buf[i] = (uint8_t)(i & 0xFF);
        dst_buf[i] = 0xEE;
    }

    /* Enable the IOPMP by setting the HWCFG0 register's enable bit. */
    uint32_t enable_iopmp = 0x80000000;
    iopmp_write32(IOPMP_BASE_ADDR, RVIOPMP_HWCFG0_OFFSET, enable_iopmp);
    print_uart("\nIOPMP Enabled  \n\n");

    /*
     * First DMA transaction: read from the source buffer.
     * Write the physical address of the source to the DMA_SRC_ADDR register.
     */
    uint64_t wr_src_addr = (uint64_t)src_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart_addr((uint64_t)src_phys);
    print_uart("\nDMA Write Successful on src_addr \n");

    /*
     * Intentionally program an invalid destination (0x3) to force a
     * failure/exception in the DMA engine while IOPMP is enabled.
     */
    uint64_t wr_dst_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart("\nDMA Write Successful on dst_addr \n");

    /*
     * Start a READ transaction by writing to the DMA control register.
     * The value 0x1UL denotes a read operation in this context.
     */
    uint32_t ctrl_reg_addr = 0x1UL;
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent READ transaction \n\n");

    /* Wait until the DMA engine signals completion/error. */
    wait_for_dma();

    /*
     * Now attempt a WRITE transaction but reverse the order:
     * - use an invalid source address to simulate a fault,
     * - then program the real destination address.
     */
    wr_src_addr = 0x3;
    iopmp_write64(DMA_BASE_ADDR, DMA_SRC_ADDR, wr_src_addr);
    print_uart("\nDMA Write Successful on src_addr \n");

    wr_dst_addr = (uint64_t)dst_phys;
    iopmp_write64(DMA_BASE_ADDR, DMA_DST_ADDR, wr_dst_addr);
    print_uart_addr((uint64_t)dst_phys);
    print_uart("\nDMA Write Successful on dst_addr \n");

    /* Issue write transaction command (0x3UL indicates WRITE). */
    ctrl_reg_addr = 0x3UL;
    iopmp_write32(DMA_BASE_ADDR, DMA_CTRL, ctrl_reg_addr);
    print_uart("\nDMA sent WRITE transaction \n\n");

    wait_for_dma();

    /*
     * After both transfers have been attempted, verify whether the
     * destination buffer matches the expected pattern (it shouldn't in
     * the failure case).
     */
    compare_buffers(src_buf,dst_buf);

    /*
     * Read and display any error information captured by the IOPMP.
     */
    read_err_info();

    /*
     * Clear the error valid bit in the IOPMP error info register so that
     * the next test starts with a clean state.
     */
    uint32_t clr_err_info_v = 0x1UL;
    iopmp_write32(IOPMP_BASE_ADDR, RVIOPMP_ERR_INFO_OFFSET, clr_err_info_v);
    print_uart("\n Cleared Error_Info V bit\n\n");

    /*
     * Read the error information again to confirm it has been cleared.
     */
    read_err_info();

    return 0;
}

