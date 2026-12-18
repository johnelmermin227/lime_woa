/*
 * QupClockOnDxe.c — leave QUPv3 GENI clocks on for Windows + self-report
 * ======================================================================
 * The Qualcomm Windows SPI/I2C drivers assume the serial-engine clocks
 * are already running when they first touch the SE registers. On the
 * Surface Duo that is arranged by the PEP power driver; we have no PEP,
 * and the firmware only keeps the console-UART SE clocked. Touching an
 * unclocked GENI register hangs the CPU (CLOCK_WATCHDOG_TIMEOUT BSOD).
 *
 * This DXE driver enables the bengal QUPv3 wrapper + ALL SE clocks via
 * the stock ClockDxe's EFI_CLOCK_PROTOCOL and leaves them running.
 *
 * v3 self-report (no .NET/PowerShell needed to read it):
 *   * writes UEFI variable "QupClkStatus"
 *     (GUID 71C2A3B4-5D6E-4F70-9A1B-2C3D4E5F6071), and
 *   * writes the same text to \QUPCLK.TXT on every ESP it can find,
 *     at ReadyToBoot (when the FAT/ESP stack is guaranteed mounted).
 *   Read from Windows with:  mountvol S: /s & type S:\QUPCLK.TXT
 */
#include <Uefi.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/DebugLib.h>
#include <Library/PrintLib.h>
#include <Library/BaseLib.h>
#include <Protocol/SimpleFileSystem.h>
#include <Guid/EventGroup.h>

/* Minimal copy of Silicon/Qualcomm/QcomPkg/Include/Protocol/EFIClock.h
   so this driver does not depend on package include paths. */
#define EFI_CLOCK_PROTOCOL_GUID \
  { 0x241AFAE6, 0x885F, 0x4F6C, {0xA7, 0xEA, 0xC2, 0x8E, 0xAB, 0x79, 0xC3, 0xE5 } }

typedef struct _EFI_CLOCK_PROTOCOL EFI_CLOCK_PROTOCOL;

typedef EFI_STATUS (EFIAPI *EFI_CLOCK_GET_ID)(
  IN  EFI_CLOCK_PROTOCOL *This,
  IN  CONST CHAR8        *ClockName,
  OUT UINTN              *ClockId);

typedef EFI_STATUS (EFIAPI *EFI_CLOCK_ENABLE)(
  IN EFI_CLOCK_PROTOCOL *This,
  IN UINTN               ClockId);

struct _EFI_CLOCK_PROTOCOL {
  UINT64              Version;
  EFI_CLOCK_GET_ID    GetClockID;
  EFI_CLOCK_ENABLE    EnableClock;
  /* remaining members not used */
};

STATIC EFI_GUID mClockProtocolGuid = EFI_CLOCK_PROTOCOL_GUID;

/* Status marker, read back from Windows:
   GetFirmwareEnvironmentVariable("QupClkStatus", "{71C2A3B4-5D6E-4F70-9A1B-2C3D4E5F6071}") */
STATIC EFI_GUID mQupClkStatusGuid =
  { 0x71C2A3B4, 0x5D6E, 0x4F70, {0x9A, 0x1B, 0x2C, 0x3D, 0x4E, 0x5F, 0x60, 0x71} };

STATIC CONST CHAR8 *mClockNames[] = {
  "gcc_qupv3_wrap0_core_clk",
  "gcc_qupv3_wrap0_core_2x_clk",
  "gcc_qupv3_wrap_0_m_ahb_clk",
  "gcc_qupv3_wrap_0_s_ahb_clk",
  "gcc_qupv3_wrap0_s0_clk",
  "gcc_qupv3_wrap0_s1_clk",
  "gcc_qupv3_wrap0_s2_clk",   /* SE2 = touch SPI */
  "gcc_qupv3_wrap0_s3_clk",
  "gcc_qupv3_wrap0_s4_clk",
  "gcc_qupv3_wrap0_s5_clk",
};

STATIC CHAR8 mStatusBuf[64];

STATIC
VOID
QupClkReport (
  IN CONST CHAR8 *Summary
  )
{
  EFI_STATUS Status;
  UINTN      Size;

  Size = AsciiStrLen (Summary) + 1;

  Status = gRT->SetVariable (
                  L"QupClkStatus",
                  &mQupClkStatusGuid,
                  EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS |
                    EFI_VARIABLE_RUNTIME_ACCESS,
                  Size,
                  (VOID *)Summary
                  );
  if (EFI_ERROR (Status)) {
    /* NVRAM may be full/locked - fall back to a volatile variable. */
    Status = gRT->SetVariable (
                    L"QupClkStatus",
                    &mQupClkStatusGuid,
                    EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS,
                    Size,
                    (VOID *)Summary
                    );
  }

  DEBUG ((DEBUG_INFO, "QupClockOnDxe: report '%a' -> %r\n", Summary, Status));
}

/*
 * Write mStatusBuf to \QUPCLK.TXT on every volume that exposes an \EFI
 * directory (i.e. the ESP(s)). Called at ReadyToBoot so the FAT driver
 * is guaranteed to have mounted the volume by then.
 */
STATIC
VOID
QupClkWriteEspFiles (
  VOID
  )
{
  EFI_STATUS                        Status;
  EFI_HANDLE                        *Handles;
  UINTN                             Count;
  UINTN                             Index;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL   *Sfs;
  EFI_FILE_PROTOCOL                 *Root;
  EFI_FILE_PROTOCOL                 *Dir;
  EFI_FILE_PROTOCOL                 *File;
  UINTN                             Size;

  Handles = NULL;
  Count   = 0;
  Status  = gBS->LocateHandleBuffer (
                   ByProtocol,
                   &gEfiSimpleFileSystemProtocolGuid,
                   NULL,
                   &Count,
                   &Handles
                   );
  if (EFI_ERROR (Status) || Count == 0) {
    DEBUG ((DEBUG_WARN, "QupClockOnDxe: no filesystems yet (%r)\n", Status));
    return;
  }

  for (Index = 0; Index < Count; Index++) {
    Sfs  = NULL;
    Root = NULL;
    Status = gBS->HandleProtocol (
                    Handles[Index],
                    &gEfiSimpleFileSystemProtocolGuid,
                    (VOID **)&Sfs
                    );
    if (EFI_ERROR (Status)) {
      continue;
    }
    Status = Sfs->OpenVolume (Sfs, &Root);
    if (EFI_ERROR (Status)) {
      continue;
    }

    /* Only write to volumes that look like an ESP. */
    Dir = NULL;
    Status = Root->Open (Root, &Dir, L"\\EFI", EFI_FILE_MODE_READ, 0);
    if (EFI_ERROR (Status)) {
      Root->Close (Root);
      continue;
    }
    Dir->Close (Dir);

    File = NULL;
    Status = Root->Open (
                     Root,
                     &File,
                     L"\\QUPCLK.TXT",
                     EFI_FILE_MODE_CREATE | EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE,
                     0
                     );
    if (!EFI_ERROR (Status)) {
      Size = AsciiStrLen (mStatusBuf);
      File->Write (File, &Size, mStatusBuf);
      File->Flush (File);
      File->Close (File);
      DEBUG ((DEBUG_INFO, "QupClockOnDxe: wrote \\QUPCLK.TXT (%d bytes)\n",
        (UINT32)Size));
    }
    Root->Close (Root);
  }

  gBS->FreePool (Handles);
}

STATIC
VOID
EFIAPI
QupClkReadyToBoot (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  QupClkWriteEspFiles ();
}

EFI_STATUS
EFIAPI
QupClockOnDxeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS         Status;
  EFI_CLOCK_PROTOCOL *Clock;
  UINTN              ClockId;
  UINTN              Index;
  UINTN              Ok;
  UINTN              Total;
  EFI_EVENT          Event;

  Total = sizeof (mClockNames) / sizeof (mClockNames[0]);

  Status = gBS->LocateProtocol (&mClockProtocolGuid, NULL, (VOID **)&Clock);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "QupClockOnDxe: EFI_CLOCK_PROTOCOL not found (%r)\n", Status));
    AsciiSPrint (mStatusBuf, sizeof (mStatusBuf), "QUPCLKv3 NOPROTO 0x%lx", (UINT64)Status);
    QupClkReport (mStatusBuf);
  } else {
    Ok = 0;
    for (Index = 0; Index < Total; Index++) {
      Status = Clock->GetClockID (Clock, mClockNames[Index], &ClockId);
      if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_WARN, "QupClockOnDxe: GetClockID(%a) failed (%r)\n",
          mClockNames[Index], Status));
        continue;
      }
      Status = Clock->EnableClock (Clock, ClockId);
      DEBUG ((DEBUG_INFO, "QupClockOnDxe: enabled %a (id 0x%x) -> %r\n",
        mClockNames[Index], (UINT32)ClockId, Status));
      if (!EFI_ERROR (Status)) {
        Ok++;
      }
    }

    AsciiSPrint (mStatusBuf, sizeof (mStatusBuf), "QUPCLKv3 %u/%u", (UINT32)Ok, (UINT32)Total);
    QupClkReport (mStatusBuf);
  }

  /* Also try immediately (in case filesystems are already up), then
     definitively at ReadyToBoot. */
  QupClkWriteEspFiles ();

  Status = gBS->CreateEventEx (
                  EVT_SIGNAL_READY_TO_BOOT,
                  TPL_CALLBACK,
                  QupClkReadyToBoot,
                  NULL,
                  &gEfiEventReadyToBootGuid,
                  &Event
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "QupClockOnDxe: CreateEventEx failed (%r)\n", Status));
  }

  return EFI_SUCCESS;
}
