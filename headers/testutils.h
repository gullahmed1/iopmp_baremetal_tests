#include <stdint.h>
#include "uart.h"
#include "iopmp.h"
#include "dma.h"

uint32_t iopmp_read32(uintptr_t base, uint32_t off);
uint32_t iopmp_write32(uintptr_t base, uint32_t off, uint32_t val);
void read_err_info();
void read_regs(uint32_t off);
uint64_t iopmp_write64(uintptr_t base, uint32_t off, uint64_t val);
int compare_bufs(const volatile uint8_t *a, const volatile uint8_t *b, uint32_t n);
void hexdump_buf(const volatile uint8_t *buf, uint32_t n);
void compare_buffers(const volatile uint8_t *src_buf, const volatile uint8_t *dst_buf);
void update_iopmp_settings(const volatile uint8_t *src_phys, const volatile uint8_t *dst_phys);
void stall_all_md(const volatile uint8_t *src_phys, const volatile uint8_t *dst_phys);
void cfg_srcmd_table(uint32_t srcmd_index, uint32_t srcmd_data);
void cfg_mdcfg_table(uint32_t mdcfg_index, uint32_t mdcfg_data);
void cfg_entry_table(const volatile uint8_t *phys_addr, uint32_t entry_index, uint32_t entrycfg_data);
void wait_for_dma();