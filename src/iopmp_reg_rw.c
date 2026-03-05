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

int main(int argc, char* arg[]) {

	uint32_t enable_iopmp = 0x80000000;
	iopmp_write32(IOPMP_BASE_ADDR, RVIOPMP_HWCFG0_OFFSET, enable_iopmp);
	print_uart("\nIOPMP Enabled  \n\n");

	read_regs(RVIOPMP_HWCFG0_OFFSET);

	return 0;
}

