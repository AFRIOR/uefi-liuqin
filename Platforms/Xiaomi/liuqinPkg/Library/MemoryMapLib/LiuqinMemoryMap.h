// SPDX-License-Identifier: BSD-3-Clause
#ifndef LIUQIN_MEMORY_MAP_H
#define LIUQIN_MEMORY_MAP_H

// SEC calls this before constructing the MMU tables and resource HOBs.
VOID LiuqinPrepareMemoryMap (IN CONST VOID *Fdt);

#endif
