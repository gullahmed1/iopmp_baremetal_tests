# ============================================
# Makefile for Bare-metal IOPMP Test
# ============================================

# Configuration
CROSS_COMPILE ?= /work/toolchain/bin/riscv-none-elf-
LINKER        := startup/link.ld

# Tools
CC      := $(CROSS_COMPILE)gcc
OBJDUMP := $(CROSS_COMPILE)objdump

OBJCOPY := /work/toolchain/bin/riscv-none-elf-objcopy

# Directories
INCLUDE_DIRS := 				\
    -I$(PWD)/headers/

SRC_COMMON := 							\
    startup/start.S 					\
    startup/uart.c						\
	src/testutils.c

# Test Definitions
TESTS := 						\
	iopmp_reg_rw				\
	dma_pass_iopmp_disable 		\
	dma_fail_iopmp_enable		 \
	dma_pass_iopmp_enable		\
	iopmp_bare_metal
TESTNAME ?= iopmp_bare_metal

ELF     := bin/$(TESTNAME).elf
OBJ     := bin/$(TESTNAME).o

# Select Test Source
ifeq ($(TESTNAME),iopmp_reg_rw)
TEST_SRC := src/iopmp_reg_rw.c
else ifeq ($(TESTNAME),dma_pass_iopmp_disable)
TEST_SRC := src/dma_pass_iopmp_disable.c
else ifeq ($(TESTNAME),dma_fail_iopmp_enable)
TEST_SRC := src/dma_fail_iopmp_enable.c
else ifeq ($(TESTNAME),iopmp_bare_metal)
TEST_SRC := src/iopmp_bare_metal.c
else ifeq ($(TESTNAME),dma_pass_iopmp_enable)
TEST_SRC := src/dma_pass_iopmp_enable.c
else
TEST_SRC := src/iopmp_bare_metal.c
endif

SRC := $(SRC_COMMON) $(TEST_SRC)

# Compilation Flags
CFLAGS  := -march=rv64gc -mabi=lp64 -mcmodel=medany -nostdlib $(INCLUDE_DIRS)
LDFLAGS := -T $(LINKER)


# Targets
test: $(TESTNAME).elf disasm obj

$(TESTNAME).elf: $(SRC) $(LINKER)
	@mkdir -p bin
	@echo "Building target for TESTNAME = $(TESTNAME)"
	$(CC) $(DEFINE) $(CFLAGS) $(LDFLAGS) -o bin/$@ $(SRC)
	@echo "Build complete: bin/$@"

disasm: $(TESTNAME).elf
	$(OBJDUMP) -D bin/$(TESTNAME).elf > bin/$(TESTNAME).disasm
	@echo "Disassembly saved to bin/$(TESTNAME).disasm"

obj:
	$(OBJCOPY) -O elf64-littleriscv $(ELF) $(OBJ)
	@echo "Obj is ready to use"

# Run All Tests
run_all:
	@for test in $(TESTS); do \
		echo "\n============================================"; \
		echo "Running test: $$test"; \
		echo "============================================"; \
		$(MAKE) clean >/dev/null; \
		$(MAKE) TESTNAME=$$test test >/dev/null; \
	done

clean:
	rm -rf bin/*.elf bin/*.disasm bin/*.o log/*.iss
	@echo "Clean complete."

.PHONY: all clean run disasm run_all
