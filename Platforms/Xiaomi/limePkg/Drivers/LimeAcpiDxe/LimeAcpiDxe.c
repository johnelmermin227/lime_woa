/** @file
  Installs custom Xiaomi Redmi 9T (lime, SM6115) ACPI SSDT tables stored in the
  dedicated LimeAcpiTables FREEFORM FFS section without modifying the upstream
  Silicium-ACPI submodule.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>
#include <IndustryStandard/Acpi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Protocol/AcpiTable.h>
#include <Protocol/FirmwareVolume2.h>

// Matches FILE FREEFORM = 6B4C8E21-9A3F-4D17-B285-C910E4F76115 in lime.fdf
STATIC CONST EFI_GUID  mLimeAcpiTablesFileGuid = {
  0x6B4C8E21, 0x9A3F, 0x4D17, { 0xB2, 0x85, 0xC9, 0x10, 0xE4, 0xF7, 0x61, 0x15 }
};

// Optional NVRAM toggle ("LimeDisableGpu", UINT8 != 0) to skip installing LIMEGPU0
// and stay on the UEFI GOP / Microsoft Basic Display Driver framebuffer.
STATIC CONST CHAR8  mGpuOemTableId[8] = { 'L', 'I', 'M', 'E', 'G', 'P', 'U', '0' };

STATIC
BOOLEAN
IsGpuAcpiDisabled (
  VOID
  )
{
  UINT8       Value;
  UINTN       DataSize;
  EFI_STATUS  Status;

  Value    = 0;
  DataSize = sizeof (Value);
  Status   = gRT->GetVariable (
                    L"LimeDisableGpu",
                    (EFI_GUID *)&mLimeAcpiTablesFileGuid,
                    NULL,
                    &DataSize,
                    &Value
                    );
  if (!EFI_ERROR (Status) && (DataSize >= sizeof (Value)) && (Value != 0)) {
    return TRUE;
  }

  return FALSE;
}

STATIC
EFI_STATUS
LocateLimeAcpiFv (
  OUT EFI_FIRMWARE_VOLUME2_PROTOCOL  **FoundFv
  )
{
  EFI_STATUS                     Status;
  EFI_HANDLE                     *Handles;
  UINTN                          HandleCount;
  UINTN                          Index;
  EFI_FIRMWARE_VOLUME2_PROTOCOL  *Fv;
  EFI_FV_FILETYPE                FileType;
  EFI_FV_FILE_ATTRIBUTES         Attributes;
  UINTN                          Size;
  UINT32                         AuthStatus;

  *FoundFv    = NULL;
  Handles     = NULL;
  HandleCount = 0;

  Status = gBS->LocateHandleBuffer (
                  ByProtocol,
                  &gEfiFirmwareVolume2ProtocolGuid,
                  NULL,
                  &HandleCount,
                  &Handles
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  for (Index = 0; Index < HandleCount; Index++) {
    Status = gBS->HandleProtocol (
                    Handles[Index],
                    &gEfiFirmwareVolume2ProtocolGuid,
                    (VOID **)&Fv
                    );
    if (EFI_ERROR (Status)) {
      continue;
    }

    Size   = 0;
    Status = Fv->ReadFile (
                   Fv,
                   &mLimeAcpiTablesFileGuid,
                   NULL,
                   &Size,
                   &FileType,
                   &Attributes,
                   &AuthStatus
                   );
    if (!EFI_ERROR (Status)) {
      *FoundFv = Fv;
      break;
    }
  }

  gBS->FreePool (Handles);
  return (*FoundFv != NULL) ? EFI_SUCCESS : EFI_NOT_FOUND;
}

EFI_STATUS
EFIAPI
LimeAcpiDxeInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                     Status;
  EFI_ACPI_TABLE_PROTOCOL        *AcpiTable;
  EFI_FIRMWARE_VOLUME2_PROTOCOL  *Fv;
  BOOLEAN                        SkipGpu;
  UINTN                          Instance;
  UINTN                          Installed;

  Status = gBS->LocateProtocol (&gEfiAcpiTableProtocolGuid, NULL, (VOID **)&AcpiTable);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "LimeAcpiDxe: Failed to locate AcpiTableProtocol: %r\n", Status));
    return Status;
  }

  Status = LocateLimeAcpiFv (&Fv);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "LimeAcpiDxe: No LimeAcpiTables FFS found (%r); custom SSDTs will not be installed.\n", Status));
    return Status;
  }

  SkipGpu   = IsGpuAcpiDisabled ();
  Installed = 0;

  for (Instance = 0; ; Instance++) {
    EFI_ACPI_DESCRIPTION_HEADER  *Table;
    UINTN                        Size;
    UINT32                       AuthStatus;
    UINTN                        TableKey;

    Table      = NULL;
    Size       = 0;
    AuthStatus = 0;

    Status = Fv->ReadSection (
                   Fv,
                   &mLimeAcpiTablesFileGuid,
                   EFI_SECTION_RAW,
                   Instance,
                   (VOID **)&Table,
                   &Size,
                   &AuthStatus
                   );
    if (EFI_ERROR (Status)) {
      break;
    }

    if ((Table != NULL) && (Size >= sizeof (EFI_ACPI_DESCRIPTION_HEADER)) && (Table->Length <= Size)) {
      if (SkipGpu && (CompareMem (&Table->OemTableId, mGpuOemTableId, sizeof (mGpuOemTableId)) == 0)) {
        DEBUG ((DEBUG_WARN, "LimeAcpiDxe: Skipping LIMEGPU0 (LimeDisableGpu is set).\n"));
      } else {
        Table->Checksum = 0;
        Table->Checksum = CalculateCheckSum8 ((UINT8 *)Table, Table->Length);

        TableKey = 0;
        Status   = AcpiTable->InstallAcpiTable (AcpiTable, Table, Table->Length, &TableKey);
        if (EFI_ERROR (Status)) {
          DEBUG ((
            DEBUG_ERROR,
            "LimeAcpiDxe: InstallAcpiTable failed for instance %u (sig 0x%08x): %r\n",
            (UINT32)Instance,
            Table->Signature,
            Status
            ));
        } else {
          DEBUG ((
            DEBUG_INFO,
            "LimeAcpiDxe: Installed ACPI instance %u (%u bytes, key %u).\n",
            (UINT32)Instance,
            Table->Length,
            (UINT32)TableKey
            ));
          Installed++;
        }
      }
    } else {
      DEBUG ((DEBUG_WARN, "LimeAcpiDxe: Ignoring malformed raw section %u (size %u).\n", (UINT32)Instance, (UINT32)Size));
    }

    if (Table != NULL) {
      gBS->FreePool (Table);
    }
  }

  DEBUG ((DEBUG_INFO, "LimeAcpiDxe: Installed %u custom SSDT table(s).\n", (UINT32)Installed));
  if (Installed == 0) {
    DEBUG ((DEBUG_ERROR, "LimeAcpiDxe: No custom SSDT tables were installed.\n"));
    return EFI_NOT_FOUND;
  }

  return EFI_SUCCESS;
}
