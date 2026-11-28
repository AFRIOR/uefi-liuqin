/**
  Copyright (c) 2011-2017, ARM Limited. All rights reserved.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Library/PcdLib.h>
#include <Library/DebugLib.h>
#include <Library/PrePiLib.h>
#include <Library/DebugAgentLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/SerialPortLib.h>
#include <Library/PlatformSecLib.h>
#include <Library/PrePiHobListPointerLib.h>
#include <Library/CacheMaintenanceLib.h>
#include <Library/MemoryMapHelperLib.h>
#include <Library/TimerLib.h>
#include <Library/HobLib.h>

#include "Sec.h"

// First argument (x0) of the previous stage, saved by ModuleEntryPoint.S
extern UINT64  gSecEntryArg0;

// The library constructors ProcessLibraryConstructorList () runs for this module, in its generated order, called one by one so the screen
// shows which one a stall is in (an entry here that the generated list lacks fails to link, which is the check).
// Helper.S: clean and invalidate every data cache level by set/way (see there).
extern VOID SecCleanInvalidateDataCacheAll (VOID);

// liuqin: the frame-buffer debug port reads a handoff structure at the end of the
// framebuffer that this board's ABL does not provide, so calling this constructor
// faults and the firmware resets. Guarded so a board without that handoff can skip it.
#ifndef SILICIUM_SEC_NO_FB_DEBUG
extern RETURN_STATUS EFIAPI BaseDebugLibSerialPortConstructor (VOID);
#endif
extern RETURN_STATUS EFIAPI ExtractGuidedSectionLibConstructor (VOID);
extern RETURN_STATUS EFIAPI ArmMmuBaseLibConstructor (VOID);
extern RETURN_STATUS EFIAPI LzmaDecompressLibConstructor (VOID);

// Walks the HOB list with a bound, so a zero-length or runaway entry is reported instead of looping forever in the constructors and in
// the FV decompression that follow (both search the list).
STATIC
VOID
CheckHobList (VOID)
{
  EFI_PEI_HOB_POINTERS  Hob;
  UINTN                 Count = 0;

  Hob.Raw = GetHobList ();
  while (!END_OF_HOB_LIST (Hob)) {
    if (Hob.Header->HobLength < sizeof (EFI_HOB_GENERIC_HEADER) || Count >= 16384) {
      DEBUG ((EFI_D_ERROR, "SEC: HOB list broken at entry %u: type 0x%x length %u\n", (UINT32)Count, (UINT32)Hob.Header->HobType, (UINT32)Hob.Header->HobLength));
      return;
    }

    Count++;
    Hob.Raw = GET_NEXT_HOB (Hob);
  }

  DEBUG ((EFI_D_WARN, "SEC: HOB list ok, %u entries\n", (UINT32)Count));
}

#ifndef MDEPKG_NDEBUG
STATIC
VOID
ClearFrameBuffer (VOID)
{
  EFI_MEMORY_REGION_DESCRIPTOR FrameBufferRegion;

  // Locate "Display Reserved" Memory Region
  LocateMemoryRegionByName ("Display Reserved", &FrameBufferRegion);
  LocateMemoryRegionByName ("Display_Reserved", &FrameBufferRegion);

  // Clear Memory Region
  if (FrameBufferRegion.Address != 0 && FrameBufferRegion.Length != 0) {
    ZeroMem ((VOID *)FrameBufferRegion.Address, FrameBufferRegion.Length);
  }
}

STATIC
VOID
PrintFirmwareVersion (VOID)
{
  // Clear Frame Buffer
  ClearFrameBuffer ();

  // Print UEFI Version Message
  DEBUG ((EFI_D_WARN, "\n"));
  DEBUG ((EFI_D_WARN, "Project Silicium for %a %a\n",            FixedPcdGetPtr (PcdSmbiosSystemManufacturer), FixedPcdGetPtr (PcdSmbiosSystemModel)));
  DEBUG ((EFI_D_WARN, "Firmware Version %s Build at %a on %a\n", PcdGetPtr (PcdFirmwareVersionString), __TIME__, __DATE__));
  DEBUG ((EFI_D_WARN, "\n"));
}
#endif

STATIC
EFI_STATUS
InitializeMemory (VOID)
{
  EFI_STATUS                    Status;
  EFI_MEMORY_REGION_DESCRIPTOR  UefiMemoryRegion;
  EFI_HOB_HANDOFF_INFO_TABLE   *HobList;

  // Locate "DXE Heap" Memory Region
  LocateMemoryRegionByName ("DXE Heap", &UefiMemoryRegion);
  LocateMemoryRegionByName ("DXE_Heap", &UefiMemoryRegion);

  // Save UEFI Memory Details
  UINTN UefiMemoryBase = UefiMemoryRegion.Address;
  UINTN UefiMemorySize = UefiMemoryRegion.Length;

  // Verify UEFI Memory Base
  if (UefiMemoryBase == 0 && UefiMemorySize == 0) {
    DEBUG ((EFI_D_ERROR, "Failed to Locate \"DXE Heap\" Memory Region!\n"));
    return EFI_NOT_FOUND;
  }

  // Initialize HOB List
  HobList = HobConstructor ((VOID *)UefiMemoryBase, UefiMemorySize, (VOID *)UefiMemoryBase, (VOID *)(UefiMemoryBase + UefiMemorySize));
  PrePeiSetHobList (HobList);

  // Initialize MMU & Memory HOBs
  Status = MemoryPeim (UefiMemoryBase, UefiMemorySize);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Build Stack HOB
  BuildStackHob (FixedPcdGet64 (PcdCPUCoresStackBase), FixedPcdGet32 (PcdCPUCorePrimaryStackSize));

  return EFI_SUCCESS;
}

//
// liuqin bring-up: paint a colour band straight into the scan-out buffer so a
// photograph of the panel tells us how far SEC got. Row 1200 + 70*Index, 50 rows
// tall, full 1800 px width. No library calls: this must work before anything else.
//
//
// liuqin bring-up: busy-wait on the generic timer so a photograph of the panel can be
// taken between two markers. No library calls, no interrupts.
//
STATIC
VOID
SecHold (
  IN UINTN  Seconds
  )
{
  UINT64  Freq;
  UINT64  Start;
  UINT64  Now;
  UINT64  Ticks;

  __asm__ volatile ("mrs %0, cntfrq_el0" : "=r" (Freq));
  if (Freq == 0) {
    Freq = 19200000;
  }

  Ticks = Freq * Seconds;
  __asm__ volatile ("isb; mrs %0, cntpct_el0" : "=r" (Start));
  do {
    __asm__ volatile ("isb; mrs %0, cntpct_el0" : "=r" (Now));
  } while ((Now - Start) < Ticks);
}


//
// liuqin bring-up: a self-contained hex text console. SEC has no working debug port on
// this board, so progress and EFI_STATUS codes are drawn straight into the scan-out
// buffer with a 5x7 font. No library calls, no font files, no allocation.
//
STATIC CONST UINT8  mHexFont[16][7] = {
  { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E },  // 0
  { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E },  // 1
  { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F },  // 2
  { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E },  // 3
  { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 },  // 4
  { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E },  // 5
  { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E },  // 6
  { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },  // 7
  { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E },  // 8
  { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C },  // 9
  { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 },  // A
  { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E },  // B
  { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E },  // C
  { 0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C },  // D
  { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F },  // E
  { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 },  // F
};

#define LOG_SCALE   6
#define LOG_X0      40
#define LOG_Y0      2200
#define LOG_LINE    60

STATIC
VOID
SecLogHex (
  IN UINTN  Stage,
  IN UINT64 Value
  )
{
  volatile UINT32  *Fb;
  UINTN            X;
  UINTN            Y;
  UINTN            Row;
  UINTN            Col;
  UINTN            Digit;
  UINTN            Glyph;
  UINT8            Bits;
  UINT64           V;

  Fb  = (volatile UINT32 *)(UINTN)0xB8000000ULL;
  X   = LOG_X0;
  Row = LOG_Y0 + (LOG_LINE * (Stage % 8));

  // 每行先清一块底色，避免和上一次的痕迹混淆
  for (Y = Row; Y < Row + (7 * LOG_SCALE) + 4; Y++) {
    for (Col = X; Col < X + (11 * 6 * LOG_SCALE); Col++) {
      Fb[(Y * 1800) + Col] = 0xFF101010;
    }
  }

  // 两位 stage 号
  for (Digit = 0; Digit < 2; Digit++) {
    Glyph = (UINTN)((Stage >> (4 * (1 - Digit))) & 0xF);
    for (Y = 0; Y < 7; Y++) {
      Bits = mHexFont[Glyph][Y];
      for (Col = 0; Col < 5; Col++) {
        if ((Bits >> (4 - Col)) & 1) {
          for (UINTN Sy = 0; Sy < LOG_SCALE; Sy++) {
            for (UINTN Sx = 0; Sx < LOG_SCALE; Sx++) {
              Fb[(((Row + (Y * LOG_SCALE)) + Sy) * 1800) + X + (Col * LOG_SCALE) + Sx] = 0xFFFFFFFF;
            }
          }
        }
      }
    }
    X += 6 * LOG_SCALE;
  }

  X += 2 * LOG_SCALE;   // 间隔

  // 八位十六进制值
  for (Digit = 0; Digit < 8; Digit++) {
    V     = (Value >> (4 * (7 - Digit))) & 0xF;
    Glyph = (UINTN)V;
    for (Y = 0; Y < 7; Y++) {
      Bits = mHexFont[Glyph][Y];
      for (Col = 0; Col < 5; Col++) {
        if ((Bits >> (4 - Col)) & 1) {
          for (UINTN Sy = 0; Sy < LOG_SCALE; Sy++) {
            for (UINTN Sx = 0; Sx < LOG_SCALE; Sx++) {
              Fb[(((Row + (Y * LOG_SCALE)) + Sy) * 1800) + X + (Col * LOG_SCALE) + Sx] = 0xFFFFC000;
            }
          }
        }
      }
    }
    X += 6 * LOG_SCALE;
  }
}

STATIC
VOID
SecBand (
  IN UINTN   Index,
  IN UINT32  Color
  )
{
  volatile UINT32  *Fb;
  UINTN            X;
  UINTN            Y;
  UINTN            Y0;
  UINTN            X0;
  UINTN            X1;

  Fb = (volatile UINT32 *)(UINTN)0xB8000000ULL;
  // Index 0..19 画在左半屏（粗粒度里程碑），20..39 画在右半屏（SecEntry 内部步骤）。
  Y0 = 1200 + (70 * (Index % 20));
  X0 = (Index >= 20) ? 900 : 0;
  X1 = (Index >= 20) ? 1800 : 900;

  for (Y = Y0; Y < Y0 + 50; Y++) {
    for (X = X0; X < X1; X++) {
      Fb[(Y * 1800) + X] = Color;
    }
  }
}

#define BAND_GREEN   0xFF00FF00
#define BAND_YELLOW  0xFF00FFFF
#define BAND_BLUE    0xFF0000FF
#define BAND_MAGENTA 0xFFFF00FF
#define BAND_ORANGE  0xFFFFA500
#define BAND_WHITE   0xFFFFFFFF
#define BAND_RED     0xFFFF0000
#define BAND_CYAN    0xFFFFFF00

STATIC
VOID
SecMain (VOID)
{
  EFI_STATUS Status;

  SecBand (0, BAND_GREEN);
  SecLogHex (0, 0);
  SecHold (2);

  // Do Platform Specific Initialization
  PlatformInitialize ();
  SecBand (1, BAND_YELLOW);
  SecLogHex (1, 0);

#ifndef MDEPKG_NDEBUG
  // Initialize Serial Port
  Status = SerialPortInitialize ();
  SecBand (2, BAND_BLUE);
  SecLogHex (2, (UINT64)Status);
  if (EFI_ERROR (Status)) {
    //
    // liuqin: a debug console that cannot initialise must not take the firmware down.
    // The original code returned here, so the whole boot died silently whenever the
    // frame-buffer debug port was unavailable. Flag it and carry on.
    //
    SecBand (30, BAND_RED);
  SecLogHex (10, (UINT64)Status);
    SecHold (1);
  }

  // Print Firmware Version
  PrintFirmwareVersion ();

  // Initialize Debug Agent
  InitializeDebugAgent (DEBUG_AGENT_INIT_POSTMEM_SEC, NULL, NULL);
  SaveAndSetDebugTimerInterrupt (TRUE);
#endif

  // Initialize Memory
  Status = InitializeMemory ();
  SecBand (3, BAND_MAGENTA);
  SecLogHex (3, (UINT64)Status);
  if (EFI_ERROR (Status)) {
    return;
  }

  DEBUG ((EFI_D_WARN, "SEC: memory HOBs done\n"));

  // Build CPU HOB
  BuildCpuHob (ArmGetPhysicalAddressBits (), PcdGet8 (PcdPrePiCpuIoSize));

  // Set the Boot Mode
  SetBootMode (BOOT_WITH_DEFAULT_SETTINGS);

  // Initialize Platform HOBs
  Status = PlatformPeim ();
  SecBand (4, BAND_ORANGE);
  SecLogHex (4, (UINT64)Status);
  DEBUG ((EFI_D_WARN, "SEC: platform HOBs done (%r)\n", Status));
  if (EFI_ERROR (Status)) {
    return;
  }

  // Pass on what the previous stage handed over in x0 (a DT address for a
  // Linux-style boot loader), so a DXE driver can use it.
  {
    UINT64  EntryArg = gSecEntryArg0;

    BuildGuidDataHob (&gSiliciumEntryArgHobGuid, &EntryArg, sizeof (EntryArg));
  }

  CheckHobList ();
  SecBand (5, BAND_WHITE);
  SecLogHex (5, 0);

  // Run Library Cconstructors
  DEBUG ((EFI_D_WARN, "SEC: constructor debug\n"));
#ifndef SILICIUM_SEC_NO_FB_DEBUG
  BaseDebugLibSerialPortConstructor ();
#endif
  SecBand (6, BAND_RED);
  SecLogHex (6, 0);

  DEBUG ((EFI_D_WARN, "SEC: constructor guided-section\n"));
  ExtractGuidedSectionLibConstructor ();
  SecBand (7, BAND_CYAN);
  DEBUG ((EFI_D_WARN, "SEC: constructor mmu\n"));
  ArmMmuBaseLibConstructor ();
  SecBand (8, BAND_GREEN);
  DEBUG ((EFI_D_WARN, "SEC: constructor lzma\n"));
  LzmaDecompressLibConstructor ();
  SecBand (9, BAND_YELLOW);
  SecLogHex (7, 0);
  DEBUG ((EFI_D_WARN, "SEC: constructors done\n"));
  CheckHobList ();

  // Decompress all FVs
  Status = DecompressFirstFv ();
  SecBand (10, BAND_BLUE);
  SecLogHex (8, (UINT64)Status);
  DEBUG ((EFI_D_WARN, "SEC: FV decompressed (%r)\n", Status));
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Decompress FV! Status = %r\n", Status));
    /* liuqin: freeze so the panel shows FV decompression is the failure. */
    SecBand (32, BAND_RED);
  SecLogHex (11, (UINT64)Status);
    SecHold (600);
    return;
  }

  // Load DXE Core
  DEBUG ((EFI_D_WARN, "SEC: loading DXE core\n"));
  SecBand (11, BAND_MAGENTA);
  SecLogHex (9, 0);
  Status = LoadDxeCoreFromFv (NULL, 0);
  //
  // liuqin: a successful DXE core hand-off never returns. Reaching this point means the
  // load failed (or the core came back), so flag it and freeze with the status on screen.
  //
  SecBand (12, BAND_RED);
  SecLogHex (12, (UINT64)Status);
  SecHold (600);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "Failed to Load DXE Core! Status = %r\n", Status));
  }
}

VOID
SecEntry (VOID)
{
  SecBand (20, BAND_CYAN);   /* liuqin: first C code in the FD */
  SecHold (1);
  // The previous stage ran with its caches on. Clean and invalidate them before anything else: the UEFI writes its HOB tables and heap with
  // the MMU and caches off, and lines the previous stage left would hide those writes (or be written back over them) once the caches are on.
  SecCleanInvalidateDataCacheAll ();
  SecBand (21, BAND_YELLOW);
  SecHold (1);

  // Disable Data Cache
  ArmDisableDataCache ();
  SecBand (22, BAND_BLUE);
  SecHold (1);

  // Invalidate Instruction Cache
  ArmInvalidateInstructionCache ();
  SecBand (23, BAND_MAGENTA);
  SecHold (1);

  // Enable Instruction Cache
  ArmEnableInstructionCache ();
  SecBand (24, BAND_ORANGE);
  SecHold (1);

  // Write back and invalidate Stack & UEFI FD D-Cache. A plain invalidate would discard what the entry code just stored there
  // (live stack frames, gSecEntryArg0) if the previous stage left the data cache on.
  WriteBackInvalidateDataCacheRange ((VOID *)FixedPcdGet64 (PcdCPUCoresStackBase), FixedPcdGet32 (PcdCPUCorePrimaryStackSize));
  SecBand (25, BAND_WHITE);
  SecHold (1);
  WriteBackInvalidateDataCacheRange ((VOID *)FixedPcdGet64 (PcdFdBaseAddress),     FixedPcdGet32 (PcdFdSize));
  SecBand (26, BAND_RED);
  SecHold (1);

  // Verify Exception Vector Table
  ASSERT (((UINTN)SecVectorTable & ARM_VECTOR_TABLE_ALIGNMENT) == 0);

  // Enable new Exception Vector Table
  ArmWriteVBar ((UINTN)SecVectorTable);
  SecBand (27, BAND_GREEN);
  SecHold (1);

  // Enter Main SEC Function
  SecMain ();
}
