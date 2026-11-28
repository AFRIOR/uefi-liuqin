// SPDX-License-Identifier: BSD-3-Clause
// liuqin: runtime logic taken from shengPkg (battle-tested on SM8550); only the
// descriptor array is this board's own data, generated from uefiplat.cfg.
// Reservations: ianchb/sm8550-mainline 42f3b40c702abbc37c3a04c95af008cd283aeaf3.
// UEFI allocations remain experimental QRD8550 layout candidates. See PORTING.md.
#include <Library/MemoryMapLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/FdtLib.h>
#include "LiuqinMemoryMap.h"

STATIC EFI_MEMORY_REGION_DESCRIPTOR gMemoryDescriptor[] = {
  // ---- vendor carveouts, in uefiplat.cfg order ----
  {"HYP", 0x80000000, 0x600000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"DT BLOB", 0x80600000, 0x40000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"XBL RAMDUMP", 0x80640000, 0x1C0000, AddMem, MEM_RES, UNCACHEABLE, Conv, UNCACHED_UNBUFFERED_XN},
  {"AOP", 0x80800000, 0xA0000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"SMEM", 0x80900000, 0x200000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"CUCP", 0x80B00000, 0x100000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"PIL Reserved", 0x85200000, 0x1C200000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Display Demura", 0xA1400000, 0x2B00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_THROUGH_XN},
  {"DBI Dump", 0xA6000000, 0xF00000, NoHob, MMAP_IO, INITIALIZED, Conv, UNCACHED_UNBUFFERED_XN},
  {"UEFI FD", 0xA7000000, 0x400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"UEFI FD Reserved", 0xA7400000, 0x200000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"CPU Vectors", 0xA7600000, 0x1000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"Info Blk", 0xA7601000, 0x1000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"MMU PageTables", 0xA7602000, 0x3000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Log Buffer", 0xA7605000, 0x8000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"UEFI Stack", 0xA760D000, 0x40000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"SEC Heap", 0xA764D000, 0x8C000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Sched Heap", 0xA76D9000, 0x400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"FV Region", 0xA7AD9000, 0x400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"UEFI RESV", 0xA7ED9000, 0x127000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Kernel", 0xA8000000, 0x10000000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"Display Reserved", 0xB8000000, 0x2B00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_THROUGH_XN},
  {"OEM VM", 0xBB000000, 0x5000000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"MTE Reserved", 0xC0000000, 0x20000000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"VM PIL", 0xE0000000, 0x5700000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"TZ STATS", 0xE8800000, 0x1000000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"TZApps Reserved", 0xEA000000, 0x7400000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"DXE Heap", 0xF8000000, 0x7C00000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"HYP Reserved", 0x830000000, 0x10000000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},

  // ---- free DRAM: the five banks minus the carveouts above ----
  {"DRAM gap 0x808A0000", 0x808A0000, 0x60000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0x80C00000", 0x80C00000, 0x4600000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0xA3F00000", 0xA3F00000, 0x2100000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0xA6F00000", 0xA6F00000, 0x100000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0xBAB00000", 0xBAB00000, 0x500000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0xE5700000", 0xE5700000, 0x3100000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0xE9800000", 0xE9800000, 0x800000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0xF1400000", 0xF1400000, 0x6C00000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0xFFC00000", 0xFFC00000, 0x400000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0x800000000", 0x800000000, 0x30000000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM gap 0x840000000", 0x840000000, 0x140000000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},

  // ---- register windows (MMAP_IO, NS_DEVICE) ----
  {"IMEM Base", 0x14680000, 0x2A000, NoHob, MMAP_IO, INITIALIZED, Conv, NS_DEVICE},
  {"IMEM Cookie Base", 0x146AA000, 0x16000, AddDev, MMAP_IO, INITIALIZED, Conv, NS_DEVICE},
  {"IPC_ROUTER_TOP", 0x400000, 0x100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"SECURITY CONTROL", 0x780000, 0x7000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"QUP", 0x800000, 0x300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"PRNG_CFG_PRNG", 0x10C0000, 0xC000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"CRYPTO0 CRYPTO", 0x1DC0000, 0x40000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"TCSR_TCSR_REGS", 0x1FC0000, 0x30000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"PERIPH_SS", 0x8800000, 0x100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"USB", 0xA600000, 0x200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"AOSS", 0xB000000, 0x4000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"TLMM", 0xF000000, 0x1000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"SMMU", 0x15000000, 0x200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"APSS_HM", 0x17000000, 0x2000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
};

#define SHENG_RANGE_LIMIT MAX_ARM_MEMORY_REGION_DESCRIPTOR_COUNT
#define SHENG_PAGE_MASK 0xfffULL

typedef struct { UINT64 Base; UINT64 End; } SHENG_RAM_RANGE;
STATIC EFI_MEMORY_REGION_DESCRIPTOR mPrepared[SHENG_RANGE_LIMIT];
STATIC UINTN mPreparedCount;

STATIC BOOLEAN
LiuqinEnabled (CONST VOID *Fdt, INT32 Node)
{
  INT32 Length;
  CONST CHAR8 *Status = FdtGetProp (Fdt, Node, "status", &Length);
  return Status == NULL ||
    (Length == 3 && CompareMem (Status, "ok", 3) == 0) ||
    (Length == 5 && CompareMem (Status, "okay", 5) == 0);
}

STATIC BOOLEAN
LiuqinRanges (CONST VOID *Fdt, INT32 Node, SHENG_RAM_RANGE *Ranges, UINTN *Count)
{
  INT32 Length;
  CONST UINT8 *Reg = FdtGetProp (Fdt, Node, "reg", &Length);
  if (Reg == NULL) { return TRUE; }
  if (Length < 0 || (Length % 16) != 0) { return FALSE; }
  for (INT32 At = 0; At < Length; At += 16) {
    UINT64 Base = Fdt64ToCpu (ReadUnaligned64 (Reg + At));
    UINT64 Size = Fdt64ToCpu (ReadUnaligned64 (Reg + At + 8));
    if (Size == 0) { continue; }
    if (Size > MAX_UINT64 - Base || *Count == SHENG_RANGE_LIMIT) { return FALSE; }
    Ranges[(*Count)++] = (SHENG_RAM_RANGE){Base, Base + Size};
  }
  return TRUE;
}

STATIC BOOLEAN
LiuqinTwoCells (CONST VOID *Fdt, INT32 Node, CONST CHAR8 *Name)
{
  INT32 Length;
  CONST VOID *Value = FdtGetProp (Fdt, Node, Name, &Length);
  return Value != NULL && Length == 4 && Fdt32ToCpu (ReadUnaligned32 (Value)) == 2;
}

STATIC BOOLEAN
LiuqinCut (SHENG_RAM_RANGE *Ranges, UINTN *Count, SHENG_RAM_RANGE Cut)
{
  SHENG_RAM_RANGE Out[SHENG_RANGE_LIMIT];
  UINTN Used = 0;
  for (UINTN I = 0; I < *Count; I++) {
    SHENG_RAM_RANGE R = Ranges[I];
    if (R.End <= Cut.Base || R.Base >= Cut.End) {
      if (Used == SHENG_RANGE_LIMIT) { return FALSE; }
      Out[Used++] = R;
    } else {
      if (R.Base < Cut.Base) {
        if (Used == SHENG_RANGE_LIMIT) { return FALSE; }
        Out[Used++] = (SHENG_RAM_RANGE){R.Base, Cut.Base};
      }
      if (R.End > Cut.End) {
        if (Used == SHENG_RANGE_LIMIT) { return FALSE; }
        Out[Used++] = (SHENG_RAM_RANGE){Cut.End, R.End};
      }
    }
  }
  CopyMem (Ranges, Out, Used * sizeof (*Out));
  *Count = Used;
  return TRUE;
}

STATIC BOOLEAN
LiuqinAppend (EFI_MEMORY_REGION_DESCRIPTOR Descriptor, UINT64 Base, UINT64 End, UINTN *Count)
{
  if (End <= Base) { return TRUE; }
  if ((Base | End) & SHENG_PAGE_MASK) { return FALSE; }
  if (*Count >= SHENG_RANGE_LIMIT - 1) { return FALSE; }
  Descriptor.Address = Base;
  Descriptor.Length = End - Base;
  mPrepared[(*Count)++] = Descriptor;
  return TRUE;
}

STATIC EFI_MEMORY_REGION_DESCRIPTOR
LiuqinFreeDescriptor (VOID)
{
  EFI_MEMORY_REGION_DESCRIPTOR Result = {
    "FDT RAM", 0, 0, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN
  };
  return Result;
}

STATIC BOOLEAN
LiuqinInitrd (CONST VOID *Fdt, SHENG_RAM_RANGE *Range)
{
  INT32 Chosen = FdtPathOffset (Fdt, "/chosen");
  INT32 StartLength, EndLength;
  if (Chosen < 0) { return FALSE; }
  CONST VOID *Start = FdtGetProp (Fdt, Chosen, "linux,initrd-start", &StartLength);
  CONST VOID *End = FdtGetProp (Fdt, Chosen, "linux,initrd-end", &EndLength);
  if (Start == NULL || End == NULL || (StartLength != 4 && StartLength != 8) ||
      (EndLength != 4 && EndLength != 8)) { return FALSE; }
  Range->Base = StartLength == 4 ? Fdt32ToCpu (ReadUnaligned32 (Start)) :
    Fdt64ToCpu (ReadUnaligned64 (Start));
  Range->End = EndLength == 4 ? Fdt32ToCpu (ReadUnaligned32 (End)) :
    Fdt64ToCpu (ReadUnaligned64 (End));
  return Range->Base < Range->End && Range->End <= MAX_UINT64 - SHENG_PAGE_MASK;
}


VOID
LiuqinPrepareMemoryMap (IN CONST VOID *Fdt)
{
  SHENG_RAM_RANGE Free[SHENG_RANGE_LIMIT];
  SHENG_RAM_RANGE Reserved[SHENG_RANGE_LIMIT];
  SHENG_RAM_RANGE Inputs[2];
  UINTN FreeCount = 0, ReservedCount = 0, Count = 0;
  INT32 Root, Memory, Res, Length, Mpss;
  CONST VOID *Value;
  BOOLEAN MpssDisabled;

  mPreparedCount = 0;
  if (Fdt == NULL || ((UINTN)Fdt & 3) || FdtCheckHeader (Fdt) != 0) { return; }
  Root = FdtPathOffset (Fdt, "/");
  Memory = FdtPathOffset (Fdt, "/memory");
  Res = FdtPathOffset (Fdt, "/reserved-memory");
  // These corrections are qualified against the 8 GiB liuqin layout only.
  if (Root < 0 || Memory < 0 || Res < 0 ||
      !LiuqinTwoCells (Fdt, Root, "#address-cells") || !LiuqinTwoCells (Fdt, Root, "#size-cells") ||
      !LiuqinTwoCells (Fdt, Res, "#address-cells") || !LiuqinTwoCells (Fdt, Res, "#size-cells")) { return; }
  Value = FdtGetProp (Fdt, Memory, "ddr_size", &Length);
  if (Value == NULL || Length != 4 || Fdt32ToCpu (ReadUnaligned32 (Value)) != 8 ||
      !LiuqinEnabled (Fdt, Memory) || !LiuqinRanges (Fdt, Memory, Free, &FreeCount) ||
      FreeCount == 0 || !LiuqinInitrd (Fdt, &Inputs[0])) { return; }
  BOOLEAN HasHighBank = FALSE;
  for (UINTN I = 0; I < FreeCount; I++) {
    UINT64 Base = Free[I].Base;
    UINT64 End = Free[I].End;
    if (!((Base >= 0x80000000ULL && End <= 0x100000000ULL) ||
          (Base >= 0x880000000ULL && End <= 0xa00000000ULL))) { return; }
    if (Base == 0x8c0000000ULL && End == 0xa00000000ULL) { HasHighBank = TRUE; }
    for (UINTN J = 0; J < I; J++) {
      if (Base < Free[J].End && End > Free[J].Base) { return; }
    }
  }
  if (!HasHighBank) { return; }
  for (INT32 Node = FdtFirstSubnode (Fdt, Res); Node >= 0; Node = FdtNextSubnode (Fdt, Node)) {
    if (LiuqinEnabled (Fdt, Node) && !LiuqinRanges (Fdt, Node, Reserved, &ReservedCount)) { return; }
  }
  // Preserve the FDT reservation block, including entries outside /reserved-memory.
  UINT32 Total = FdtTotalSize (Fdt);
  UINT32 Offset = Fdt32ToCpu (ReadUnaligned32 ((CONST UINT8 *)Fdt + 16));
  BOOLEAN Terminated = FALSE;
  if (Total < 40 || Total > SIZE_4MB || Offset < 40 || (Offset & 7)) { return; }
  while (Offset <= Total && Total - Offset >= 16) {
    UINT64 Base = Fdt64ToCpu (ReadUnaligned64 ((CONST UINT8 *)Fdt + Offset));
    UINT64 Size = Fdt64ToCpu (ReadUnaligned64 ((CONST UINT8 *)Fdt + Offset + 8));
    Offset += 16;
    if (Base == 0 && Size == 0) { Terminated = TRUE; break; }
    if (Size > MAX_UINT64 - Base || ReservedCount == SHENG_RANGE_LIMIT) { return; }
    Reserved[ReservedCount++] = (SHENG_RAM_RANGE){Base, Base + Size};
  }
  if (!Terminated) { return; }
  for (UINTN I = 0; I < ReservedCount; I++) {
    if (!LiuqinCut (Free, &FreeCount, Reserved[I])) { return; }
  }
  // Keep the ADSP's fixed DMA buffer and both ABL handoff inputs out of DXE allocations.
  if (!LiuqinCut (Free, &FreeCount, (SHENG_RAM_RANGE){0xd0000000, 0xd0010000}) ||
      (UINT64)(UINTN)Fdt > MAX_UINT64 - Total - SHENG_PAGE_MASK) { return; }
  Inputs[1] = (SHENG_RAM_RANGE){(UINT64)(UINTN)Fdt, (UINT64)(UINTN)Fdt + Total};
  for (UINTN I = 0; I < ARRAY_SIZE (Inputs); I++) {
    if (!((Inputs[I].Base >= 0x80000000ULL && Inputs[I].End <= 0x100000000ULL) ||
          (Inputs[I].Base >= 0x880000000ULL && Inputs[I].End <= 0xa00000000ULL))) { return; }
    Inputs[I].Base &= ~SHENG_PAGE_MASK;
    Inputs[I].End = (Inputs[I].End + SHENG_PAGE_MASK) & ~SHENG_PAGE_MASK;
    if (!LiuqinCut (Free, &FreeCount, Inputs[I])) { return; }
  }
  Mpss = FdtPathOffset (Fdt, "/reserved-memory/mpss_region@89800000");
  Value = Mpss < 0 ? NULL : FdtGetProp (Fdt, Mpss, "status", &Length);
  MpssDisabled = Value != NULL && Length == 9 && CompareMem (Value, "disabled", 9) == 0;

  for (UINTN I = 0; I < ARRAY_SIZE (gMemoryDescriptor); I++) {
    EFI_MEMORY_REGION_DESCRIPTOR D = gMemoryDescriptor[I];
    BOOLEAN Reclaim = AsciiStrCmp (D.Name, "NOMAP 811D0000") == 0 ||
      AsciiStrCmp (D.Name, "RSRV0 gap0") == 0 ||
      (D.Address == 0x81a40000 && AsciiStrCmp (D.Name, "XBL Ramdump") == 0) ||
      AsciiStrCmp (D.Name, "RSRV1") == 0 || AsciiStrCmp (D.Name, "PIL Reserved gap1") == 0 ||
      AsciiStrCmp (D.Name, "NOMAP FFE00000") == 0 ||
      (MpssDisabled && AsciiStrCmp (D.Name, "PIL Reserved gap0") == 0);
    // Existing free memory is also bounded by the live bank table. In particular,
    // the stale 0xe671d000 run must not include the inaccessible firmware gap.
    BOOLEAN ExistingFree = D.MemoryType == Conv && D.ResourceType == SYS_MEM;
    if (!Reclaim && !ExistingFree) {
      if (!LiuqinAppend (D, D.Address, D.Address + D.Length, &Count)) { return; }
      continue;
    }
    SHENG_RAM_RANGE Keep[SHENG_RANGE_LIMIT] = {{D.Address, D.Address + D.Length}};
    UINTN KeepCount = 1;
    for (UINTN J = 0; J < FreeCount; J++) {
      UINT64 Base = MAX (D.Address, Free[J].Base);
      UINT64 End = MIN (D.Address + D.Length, Free[J].End);
      Base = (Base + 0xfff) & ~0xfffULL;
      End &= ~0xfffULL;
      if (Base >= End) { continue; }
      EFI_MEMORY_REGION_DESCRIPTOR Available = ExistingFree ? D : LiuqinFreeDescriptor ();
      if (!LiuqinAppend (Available, Base, End, &Count) ||
          !LiuqinCut (Keep, &KeepCount, (SHENG_RAM_RANGE){Base, End})) { return; }
    }
    // Unproven parts stay reserved, including active firmware and peripheral ranges.
    for (UINTN J = 0; J < KeepCount; J++) {
      EFI_MEMORY_REGION_DESCRIPTOR Held = D;
      if (ExistingFree) {
        Held.ResourceType = MEM_RES;
        Held.MemoryType = Reserv;
        Held.HobOption = HobOnlyNoCacheSetting;
        // Boot inputs are explicitly mapped below.
        for (UINTN K = 0; K < ARRAY_SIZE (Inputs); K++) {
          if (Inputs[K].Base < Keep[J].End && Inputs[K].End > Keep[J].Base) {
            Held.HobOption = AddMem;
            break;
          }
        }
      }
      if (!LiuqinAppend (Held, Keep[J].Base, Keep[J].End, &Count)) { return; }
    }
  }
  // Map handoff inputs that lie in gaps in the original firmware map.
  for (UINTN I = 0; I < ARRAY_SIZE (Inputs); I++) {
    SHENG_RAM_RANGE Missing[SHENG_RANGE_LIMIT] = {Inputs[I]};
    UINTN MissingCount = 1;
    for (UINTN J = 0; J < Count; J++) {
      if (!LiuqinCut (Missing, &MissingCount, (SHENG_RAM_RANGE){mPrepared[J].Address,
          mPrepared[J].Address + mPrepared[J].Length})) { return; }
    }
    EFI_MEMORY_REGION_DESCRIPTOR Held = {
      "ABL input", 0, 0, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN
    };
    for (UINTN J = 0; J < MissingCount; J++) {
      if (!LiuqinAppend (Held, Missing[J].Base, Missing[J].End, &Count)) { return; }
    }
  }
  // Add bank fragments omitted by the static map, including the 30 MiB high run.
  for (UINTN I = 0; I < Count; I++) {
    if (!LiuqinCut (Free, &FreeCount, (SHENG_RAM_RANGE){mPrepared[I].Address,
        mPrepared[I].Address + mPrepared[I].Length})) { return; }
  }
  for (UINTN I = 0; I < FreeCount; I++) {
    UINT64 Base = (Free[I].Base + 0xfff) & ~0xfffULL;
    UINT64 End = Free[I].End & ~0xfffULL;
    if (!LiuqinAppend (LiuqinFreeDescriptor (), Base, End, &Count)) { return; }
  }
  mPreparedCount = Count;
}

VOID
GetMemoryMap (
  OUT EFI_MEMORY_REGION_DESCRIPTOR **MemoryDescriptor,
  OUT UINT8                         *MemoryDescriptorCount)
{
  // Pass Data
  *MemoryDescriptor      = mPreparedCount ? mPrepared : gMemoryDescriptor;
  *MemoryDescriptorCount = mPreparedCount ? (UINT8)mPreparedCount : ARRAY_SIZE (gMemoryDescriptor);
}
