
#include "testutils.h"

/*
 * Low-level helpers for 32-bit I/O to IOPMP/DMA registers.  These wrap
 * volatile pointer arithmetic to keep the test code readable.
 */
uint32_t iopmp_read32(uintptr_t base, uint32_t off)
{
    volatile uint32_t *p = (volatile uint32_t *)(base + off);
    return *p;
}

uint32_t iopmp_write32(uintptr_t base, uint32_t off, uint32_t val)
{
    volatile uint32_t *p = (volatile uint32_t *)(base + off);
    *p=val;
}

/*
 * Read and display the IOPMP error-info register.  Used by tests to
 * inspect the state after a transaction or fault.
 */
void read_err_info() {
    uint32_t err_info = iopmp_read32(IOPMP_BASE_ADDR,RVIOPMP_ERR_INFO_OFFSET);
    print_uart_addr((uint64_t)err_info);
    print_uart(" <----------- Error_Info Reg Content\n\n");
}

/*
 * Generic register dump for the IOPMP base with variable offset.  Handy
 * for quick debugging of arbitrary registers.
 */
void read_regs(uint32_t off) {
    uint32_t regs = iopmp_read32(IOPMP_BASE_ADDR,off);
    print_uart_addr((uint64_t)regs);
    print_uart(" <----------- Reg Content\n\n");
}

/*
 * Write a 64-bit value to an IOPMP/DMA register.  Required for DMA address
 * registers which are 64 bits wide.
 */
uint64_t iopmp_write64(uintptr_t base, uint32_t off, uint64_t val)
{
    volatile uint64_t *p = (volatile uint64_t *)(base + off);
    *p=val;
}

/*
 * Byte-by-byte comparison routine used by higher-level buffer checks.  It
 * returns the number of mismatched elements within the first `n` bytes.
 */
int compare_bufs(const volatile uint8_t *a, const volatile uint8_t *b, uint32_t n) {
    int mismatches = 0;
    for (uint32_t i = 0; i < n; ++i) {
        if (a[i] != b[i]) mismatches++;
    }
    return mismatches;
}

/*
 * Print a buffer's contents in hexadecimal form over serial/UART. Rows of 16
 * bytes are broken into separate lines to improve readability.
 */
void hexdump_buf(const volatile uint8_t *buf, uint32_t n) {
    const char *hex = "0123456789ABCDEF";
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t v = buf[i];
        write_serial(hex[v >> 4]);
        write_serial(hex[v & 0xF]);
        if ((i & 0xF) == 0xF) print_uart("\n");
        else print_uart(" ");
    }
    print_uart("\n");
}

/*
 * Poll the DMA CTRL register until it reads zero, indicating that the DMA
 * transaction has finished.  This is a blocking wait and prints a message
 * when the transfer completes.
 */
void wait_for_dma() {
	uint32_t rd_ctrl_reg;

    // keep reading until the value becomes 0
    do {
        rd_ctrl_reg = iopmp_read32(DMA_BASE_ADDR, DMA_CTRL);
    } while (rd_ctrl_reg != 0);

    // once it becomes zero, print
    print_uart_addr((uint64_t)rd_ctrl_reg);
    print_uart("\nDMA Transaction Completed Successfully\n");
}

/*
 * Perform a side-by-side comparison of two buffers for the first 8 bytes.
 * This prints a PASS/FAIL message and shows hex dumps of both buffers to
 * aid in debugging mismatches.
 */
void compare_buffers(const volatile uint8_t *src_buf, const volatile uint8_t *dst_buf) {
	print_uart("\nComparing buffers...\n");
	int mismatches = compare_bufs(src_buf, dst_buf, 8);
	if (mismatches == 0) {
		print_uart("PASS: buffers match\n");
		print_uart("Dumping first 8 bytes of dst_buf:\n");
		hexdump_buf(dst_buf, 8);
		print_uart("Dumping first 8 bytes of src_buf:\n");
		hexdump_buf(src_buf, 8);
	} else {
		print_uart("FAIL: mismatches = ");
		print_uart_addr(mismatches);
		print_uart("\n");
		print_uart("Dumping first 8 bytes of dst_buf:\n");
		hexdump_buf(dst_buf, 8);
		print_uart("Dumping first 8 bytes of src_buf:\n");
		hexdump_buf(src_buf, 8);
	}
}

void update_iopmp_settings(const volatile uint8_t *src_phys, const volatile uint8_t *dst_phys) {
    uint32_t srcmd_en = 0x2;		// rrid-2 is associated with MD-0
    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_SRCMD_EN(2), srcmd_en);
    print_uart("\nWrite Successful at SRCMD_EN Registers\n\n");

    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_SRCMD_R(2), srcmd_en);
    print_uart("\nWrite Successful at SRCMD_R Registers\n\n");

    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_SRCMD_W(2), srcmd_en);
    print_uart("\nWrite Successful at SRCMD_W Registers\n\n");

    uint32_t mdcfg_reg = 0x2;		// MD-0 is associated with Entry 0,1
    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_MDCFG(0), mdcfg_reg);
    print_uart("\nWrite Successful at MDCFG Registers\n\n");

    uint32_t entry_addr = (uint64_t)src_phys >> 2;		// Entry-0 address
    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_ENTRY_ADDR(0), entry_addr);
    print_uart("\nWrite Successful at ENTRY_ADDR-0 Registers\n\n");

    uint32_t entry_cfg = 0x19;		// Entry-0 read permissions
    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_ENTRY_CFG(0), entry_cfg);
    print_uart("\nWrite Successful at ENTRY_CFG-0 Registers\n\n");

    entry_addr = (uint64_t)dst_phys >> 2;		// Entry-1 address
    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_ENTRY_ADDR(1), entry_addr);
    print_uart("\nWrite Successful at ENTRY_ADDR-1 Registers\n\n");

    entry_cfg = 0x1B;		// Entry-1 write permissions
    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_ENTRY_CFG(1), entry_cfg);
    print_uart("\nWrite Successful at ENTRY_CFG-1 Registers\n\n");
}

/*
 * Write a single entry in the SRCMD table, including enable, read, and
 * write registers.  Simplifies higher-level setup code.
 */
void cfg_srcmd_table(uint32_t srcmd_index, uint32_t srcmd_data) {
    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_SRCMD_EN(srcmd_index), srcmd_data);
    print_uart("\nWrite Successful at SRCMD_EN Registers\n\n");

    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_SRCMD_R(srcmd_index), srcmd_data);
    print_uart("\nWrite Successful at SRCMD_R Registers\n\n");

    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_SRCMD_W(srcmd_index), srcmd_data);
    print_uart("\nWrite Successful at SRCMD_W Registers\n\n");
}

/*
 * Configure a single MDCFG register (memory domain configuration).
 */
void cfg_mdcfg_table(uint32_t mdcfg_index, uint32_t mdcfg_data) {
    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_MDCFG(mdcfg_index), mdcfg_data);
    print_uart("\nWrite Successful at MDCFG Registers\n\n");
}
/*
 * Create or update an entry in the IOPMP entry table.  The physical address
 * is right-shifted by 2 as required by the hardware encoding.
 */
void cfg_entry_table(const volatile uint8_t *phys_addr, uint32_t entry_index, uint32_t entrycfg_data) {
    uint32_t entry_addr = (uint64_t)phys_addr >> 2;		// Entry-0 address
    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_ENTRY_ADDR(entry_index), entry_addr);
    print_uart("\nWrite Successful at ENTRY_ADDR Registers\n\n");

    iopmp_write32(IOPMP_BASE_ADDR,RVIOPMP_ENTRY_CFG(entry_index), entrycfg_data);
    print_uart("\nWrite Successful at ENTRY_CFG Registers\n\n");
}

void stall_all_md(const volatile uint8_t *src_phys, const volatile uint8_t *dst_phys) {
    uint32_t mdstall = 0x1UL;
    iopmp_write32(IOPMP_BASE_ADDR, RVIOPMP_MDSTALL_OFFSET, mdstall);
    print_uart("\nStalled All MD's\n\n");

    uint32_t is_busy;
    // keep reading until the value becomes 0
    do {
        is_busy = iopmp_read32(DMA_BASE_ADDR, RVIOPMP_MDSTALL_OFFSET);
    } while ((is_busy & 0x1 ) != 0);

    print_uart("\nIs_busy is zero, update settings\n\n");

    update_iopmp_settings(src_phys, dst_phys);
    print_uart("\nSetting Updates Sucessful\n\n");

    mdstall = 0x0;
    iopmp_write32(IOPMP_BASE_ADDR, RVIOPMP_MDSTALL_OFFSET, mdstall);
    print_uart("\nResume all transactions\n\n");

}