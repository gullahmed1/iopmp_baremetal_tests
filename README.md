# IOPMP Baremetal Tests

This repository contains a collection of bare‑metal tests targeting the
**IOPMP** (IO Physical Memory Protection) and **DMA** subsystems on the
CVA6 platform.  Each test exercises different combinations of IOPMP
configuration and DMA transfers to verify correct permission enforcement,
error reporting, and recovery behavior.

## Repository Structure

```
Makefile            # build/running helper targets
readme.md           # this document
src/                # C source files for various tests and utilities
headers/            # shared headers
startup/            # linker script and startup assembly
bin/                # disassembled output (generated)
log/                # log files from previous simulator runs
```

### Key Source Files

* `src/testutils.c` - utility functions for register access, buffer
  comparison, IOPMP configuration, and DMA polling.
* `src/dma_fail_iopmp_enable.c` - test that enables IOPMP but programs
  invalid DMA addresses to induce failures; reads and clears error info.
* `src/dma_pass_iopmp_disable.c` - similar to above but with IOPMP disabled
  to confirm transfers succeed.
* `src/dma_pass_iopmp_enable.c` - configures IOPMP entries and then performs
  DMA transfers expecting pass behavior.
* `src/iopmp_bare_metal.c` - a comprehensive demo that runs sequences both
  before and after enabling IOPMP, including MD stall/reset cases.
* `src/hello_world.c`, `src/iopmp_reg_rw.c` etc. - additional examples.

## Prerequisites

* GNU Make
* RISC‑V bare‑metal toolchain (e.g. `riscv64-unknown-elf-gcc`)
* CVA6 or compatible RISC‑V simulator/board

## Building

Use the `make` targets to compile individual tests.  For example:

```sh
# compile dma_pass_iopmp_disable test
make test TESTNAME=dma_pass_iopmp_disable
```

This produces an ELF and an object file under `bin/`.

## Running

Feed this ELF file to CVA6 to see the results.
```

The test will print status messages over UART; output is captured in
`log/` if run via the provided scripts.

## Adding New Tests

1. Create a new C source file in `src/`, following the patterns used by
   existing tests.
2. Modify `Makefile` to include the new test name if necessary.
3. Build as above to verify behavior.

## License

This code is provided under the [Apache License 2.0](LICENSE).

## Contact

Author: Gull Ahmed (`<gull.ahmed@10xengineers.ai>`)

---

Feel free to extend the tests or adapt them to your own
platform needs.
