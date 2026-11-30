/** @file
  LiuqinConsoleDxe.c - minimal Simple Text Output/Input so BDS can run.

  liuqin has no GOP: the vendor DisplayDxe does not come up and there is no console at all.
  BdsDxe requires ConOut (and ConIn) to exist before it will run the boot manager, so without
  this the whole payload chain never starts.

  This driver installs a text console that renders straight into the ABL splash framebuffer
  at 0xB8000000 (1800x2880, 32 bpp, pitch 7200) with a built-in 5x7 font. The input half is a
  stub: nothing is ever returned, but the protocol exists so BDS proceeds.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Protocol/SimpleTextOut.h>
#include <Protocol/SimpleTextIn.h>

#define FB_BASE        0xB8000000ULL
#define FB_WIDTH       1800
#define FB_HEIGHT      2880
#define FB_PITCH       7200
#define CHAR_W         8      // 6 px glyph + 2 px gap, scaled 1
#define CHAR_H         10
#define SCALE          2
#define COLS           (FB_WIDTH / (CHAR_W * SCALE))
#define ROWS           (FB_HEIGHT / (CHAR_H * SCALE))
#define FG_COLOR       0xFFFFFFFF
#define BG_COLOR       0xFF000000

//
// 5x7 font for ASCII 0x20..0x5F (space through underscore). Each entry is 7 rows of 5 bits.
//
STATIC CONST UINT8  mFont[64][7] = {
  { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },  // ' '
  { 0x00, 0x00, 0x5F, 0x00, 0x00, 0x00, 0x00 },  // !
  { 0x00, 0x07, 0x00, 0x07, 0x00, 0x00, 0x00 },  // "
  { 0x14, 0x7F, 0x14, 0x7F, 0x14, 0x00, 0x00 },  // #
  { 0x24, 0x2A, 0x7F, 0x2A, 0x12, 0x00, 0x00 },  // $
  { 0x23, 0x13, 0x08, 0x64, 0x62, 0x00, 0x00 },  // %
  { 0x36, 0x49, 0x55, 0x22, 0x50, 0x00, 0x00 },  // &
  { 0x00, 0x05, 0x03, 0x00, 0x00, 0x00, 0x00 },  // '
  { 0x00, 0x1C, 0x22, 0x41, 0x00, 0x00, 0x00 },  // (
  { 0x00, 0x41, 0x22, 0x1C, 0x00, 0x00, 0x00 },  // )
  { 0x08, 0x2A, 0x1C, 0x2A, 0x08, 0x00, 0x00 },  // *
  { 0x08, 0x08, 0x3E, 0x08, 0x08, 0x00, 0x00 },  // +
  { 0x00, 0x50, 0x30, 0x00, 0x00, 0x00, 0x00 },  // ,
  { 0x08, 0x08, 0x08, 0x08, 0x08, 0x00, 0x00 },  // -
  { 0x00, 0x60, 0x60, 0x00, 0x00, 0x00, 0x00 },  // .
  { 0x20, 0x10, 0x08, 0x04, 0x02, 0x00, 0x00 },  // /
  { 0x3E, 0x51, 0x49, 0x45, 0x3E, 0x00, 0x00 },  // 0
  { 0x00, 0x42, 0x7F, 0x40, 0x00, 0x00, 0x00 },  // 1
  { 0x42, 0x61, 0x51, 0x49, 0x46, 0x00, 0x00 },  // 2
  { 0x21, 0x41, 0x45, 0x4B, 0x31, 0x00, 0x00 },  // 3
  { 0x18, 0x14, 0x12, 0x7F, 0x10, 0x00, 0x00 },  // 4
  { 0x27, 0x45, 0x45, 0x45, 0x39, 0x00, 0x00 },  // 5
  { 0x3C, 0x4A, 0x49, 0x49, 0x30, 0x00, 0x00 },  // 6
  { 0x01, 0x71, 0x09, 0x05, 0x03, 0x00, 0x00 },  // 7
  { 0x36, 0x49, 0x49, 0x49, 0x36, 0x00, 0x00 },  // 8
  { 0x06, 0x49, 0x49, 0x29, 0x1E, 0x00, 0x00 },  // 9
  { 0x00, 0x36, 0x36, 0x00, 0x00, 0x00, 0x00 },  // :
  { 0x00, 0x56, 0x36, 0x00, 0x00, 0x00, 0x00 },  // ;
  { 0x08, 0x14, 0x22, 0x41, 0x00, 0x00, 0x00 },  // <
  { 0x14, 0x14, 0x14, 0x14, 0x14, 0x00, 0x00 },  // =
  { 0x00, 0x41, 0x22, 0x14, 0x08, 0x00, 0x00 },  // >
  { 0x02, 0x01, 0x51, 0x09, 0x06, 0x00, 0x00 },  // ?
  { 0x32, 0x49, 0x79, 0x41, 0x3E, 0x00, 0x00 },  // @
  { 0x7E, 0x11, 0x11, 0x11, 0x7E, 0x00, 0x00 },  // A
  { 0x7F, 0x49, 0x49, 0x49, 0x36, 0x00, 0x00 },  // B
  { 0x3E, 0x41, 0x41, 0x41, 0x22, 0x00, 0x00 },  // C
  { 0x7F, 0x41, 0x41, 0x22, 0x1C, 0x00, 0x00 },  // D
  { 0x7F, 0x49, 0x49, 0x49, 0x41, 0x00, 0x00 },  // E
  { 0x7F, 0x09, 0x09, 0x09, 0x01, 0x00, 0x00 },  // F
  { 0x3E, 0x41, 0x49, 0x49, 0x7A, 0x00, 0x00 },  // G
  { 0x7F, 0x08, 0x08, 0x08, 0x7F, 0x00, 0x00 },  // H
  { 0x00, 0x41, 0x7F, 0x41, 0x00, 0x00, 0x00 },  // I
  { 0x20, 0x40, 0x41, 0x3F, 0x01, 0x00, 0x00 },  // J
  { 0x7F, 0x08, 0x14, 0x22, 0x41, 0x00, 0x00 },  // K
  { 0x7F, 0x40, 0x40, 0x40, 0x40, 0x00, 0x00 },  // L
  { 0x7F, 0x02, 0x0C, 0x02, 0x7F, 0x00, 0x00 },  // M
  { 0x7F, 0x04, 0x08, 0x10, 0x7F, 0x00, 0x00 },  // N
  { 0x3E, 0x41, 0x41, 0x41, 0x3E, 0x00, 0x00 },  // O
  { 0x7F, 0x09, 0x09, 0x09, 0x06, 0x00, 0x00 },  // P
  { 0x3E, 0x41, 0x51, 0x21, 0x5E, 0x00, 0x00 },  // Q
  { 0x7F, 0x09, 0x19, 0x29, 0x46, 0x00, 0x00 },  // R
  { 0x46, 0x49, 0x49, 0x49, 0x31, 0x00, 0x00 },  // S
  { 0x01, 0x01, 0x7F, 0x01, 0x01, 0x00, 0x00 },  // T
  { 0x3F, 0x40, 0x40, 0x40, 0x3F, 0x00, 0x00 },  // U
  { 0x1F, 0x20, 0x40, 0x20, 0x1F, 0x00, 0x00 },  // V
  { 0x7F, 0x20, 0x18, 0x20, 0x7F, 0x00, 0x00 },  // W
  { 0x63, 0x14, 0x08, 0x14, 0x63, 0x00, 0x00 },  // X
  { 0x03, 0x04, 0x78, 0x04, 0x03, 0x00, 0x00 },  // Y
  { 0x61, 0x51, 0x49, 0x45, 0x43, 0x00, 0x00 },  // Z
  { 0x00, 0x7F, 0x41, 0x41, 0x00, 0x00, 0x00 },  // [
  { 0x02, 0x04, 0x08, 0x10, 0x20, 0x00, 0x00 },  // backslash
  { 0x00, 0x41, 0x41, 0x7F, 0x00, 0x00, 0x00 },  // ]
  { 0x04, 0x02, 0x01, 0x02, 0x04, 0x00, 0x00 },  // ^
  { 0x40, 0x40, 0x40, 0x40, 0x40, 0x00, 0x00 },  // _
};

STATIC UINTN  mCursorX;
STATIC UINTN  mCursorY;

STATIC
VOID
FillRect (
  IN UINTN   X0,
  IN UINTN   Y0,
  IN UINTN   W,
  IN UINTN   H,
  IN UINT32  Color
  )
{
  volatile UINT32  *Fb;
  UINTN            X;
  UINTN            Y;

  Fb = (volatile UINT32 *)(UINTN)FB_BASE;
  for (Y = Y0; Y < Y0 + H && Y < FB_HEIGHT; Y++) {
    for (X = X0; X < X0 + W && X < FB_WIDTH; X++) {
      Fb[(Y * (FB_PITCH / 4)) + X] = Color;
    }
  }
}

STATIC
VOID
DrawChar (
  IN CHAR16  Ch
  )
{
  UINTN  Glyph;
  UINTN  Row;
  UINTN  Col;
  UINT8  Bits;
  UINTN  X0;
  UINTN  Y0;

  if (Ch == L'\n') {
    mCursorX = 0;
    mCursorY++;
    return;
  }
  if (Ch == L'\r') {
    mCursorX = 0;
    return;
  }

  Glyph = (Ch >= 0x20 && Ch <= 0x5F) ? (UINTN)(Ch - 0x20) : (UINTN)('?' - 0x20);
  X0    = mCursorX * CHAR_W * SCALE;
  Y0    = mCursorY * CHAR_H * SCALE;

  FillRect (X0, Y0, CHAR_W * SCALE, CHAR_H * SCALE, BG_COLOR);

  for (Row = 0; Row < 7; Row++) {
    Bits = mFont[Glyph][Row];
    for (Col = 0; Col < 5; Col++) {
      if ((Bits >> (4 - Col)) & 1) {
        FillRect (X0 + (Col * SCALE), Y0 + (Row * SCALE), SCALE, SCALE, FG_COLOR);
      }
    }
  }

  mCursorX++;
  if (mCursorX >= COLS) {
    mCursorX = 0;
    mCursorY++;
  }
}

STATIC
EFI_STATUS
EFIAPI
ConOutReset (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN BOOLEAN                          ExtendedVerification
  )
{
  mCursorX = 0;
  mCursorY = 0;
  FillRect (0, 0, FB_WIDTH, FB_HEIGHT, BG_COLOR);
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
ConOutOutputString (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN CHAR16                           *String
  )
{
  while (*String != 0) {
    DrawChar (*String);
    String++;
  }
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
ConOutTestString (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN CHAR16                           *String
  )
{
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
ConOutQueryMode (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN UINTN                            ModeNumber,
  OUT UINTN                           *Columns,
  OUT UINTN                           *Rows
  )
{
  if (ModeNumber != 0) {
    return EFI_UNSUPPORTED;
  }
  *Columns = COLS;
  *Rows    = ROWS;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
ConOutSetMode (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN UINTN                            ModeNumber
  )
{
  return (ModeNumber == 0) ? EFI_SUCCESS : EFI_UNSUPPORTED;
}

STATIC
EFI_STATUS
EFIAPI
ConOutSetAttribute (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN UINTN                            Attribute
  )
{
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
ConOutClearScreen (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This
  )
{
  return ConOutReset (This, FALSE);
}

STATIC
EFI_STATUS
EFIAPI
ConOutSetCursorPosition (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN UINTN                            Column,
  IN UINTN                            Row
  )
{
  if (Column >= COLS || Row >= ROWS) {
    return EFI_UNSUPPORTED;
  }
  mCursorX = Column;
  mCursorY = Row;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
ConOutEnableCursor (
  IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *This,
  IN BOOLEAN                          Visible
  )
{
  return EFI_SUCCESS;
}

STATIC EFI_SIMPLE_TEXT_OUTPUT_MODE  mConOutMode = {
  0,      // MaxMode
  0,      // Mode
  0,      // Attribute
  0,      // CursorColumn
  0,      // CursorRow
  FALSE   // CursorVisible
};

STATIC EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  mConOut = {
  ConOutReset,
  ConOutOutputString,
  ConOutTestString,
  ConOutQueryMode,
  ConOutSetMode,
  ConOutSetAttribute,
  ConOutClearScreen,
  ConOutSetCursorPosition,
  ConOutEnableCursor,
  &mConOutMode
};

//
// Input: nothing ever arrives, but the protocol has to exist for BDS.
//
STATIC
EFI_STATUS
EFIAPI
ConInReset (
  IN EFI_SIMPLE_TEXT_INPUT_PROTOCOL  *This,
  IN BOOLEAN                         ExtendedVerification
  )
{
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
ConInReadKeyStroke (
  IN EFI_SIMPLE_TEXT_INPUT_PROTOCOL  *This,
  OUT EFI_INPUT_KEY                  *Key
  )
{
  return EFI_NOT_READY;
}

STATIC EFI_SIMPLE_TEXT_INPUT_PROTOCOL  mConIn = {
  ConInReset,
  ConInReadKeyStroke,
  NULL
};

EFI_STATUS
EFIAPI
LiuqinConsoleEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  Handle = NULL;

  //
  // Draw before anything else: if this text never appears the driver did not run at all,
  // which is a different problem from the protocol install failing below.
  //
  ConOutReset (&mConOut, FALSE);
  ConOutOutputString (&mConOut, L"LIUQIN CONSOLE ENTERED\n");

  Status = gBS->CreateEvent (EVT_NOTIFY_WAIT, TPL_NOTIFY, (EFI_EVENT_NOTIFY)ConInReset, NULL, &mConIn.WaitForKey);
  if (EFI_ERROR (Status)) {
    mConIn.WaitForKey = NULL;
  }

  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gEfiSimpleTextOutProtocolGuid, &mConOut,
                  &gEfiSimpleTextInProtocolGuid,  &mConIn,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    ConOutOutputString (&mConOut, L"INSTALL FAILED\n");
    return Status;
  }

  gST->ConOut = &mConOut;
  gST->ConIn  = &mConIn;

  mConOutMode.CursorColumn = 0;
  mConOutMode.CursorRow    = 0;

  ConOutOutputString (&mConOut, L"LIUQIN UEFI CONSOLE READY\n");

  DEBUG ((DEBUG_INFO, "LiuqinConsole: installed\n"));
  return EFI_SUCCESS;
}
