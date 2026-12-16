;++
;
; Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
; Secure Monitor Call (SMC) stub for PAS memory protection.
;
; SPDX-License-Identifier: BSD-2-Clause-Patent
;
;--

    TEXT

    EXPORT LimeSmcPasProtect

;++
; NTSTATUS LimeSmcPasProtect(ULONG PasId, ULONGLONG PhysAddr, ULONGLONG Size, ULONG Protect)
;   x0 = PasId, x1 = PhysAddr, x2 = Size, x3 = Protect
;   SMC #0 with function ID 0x82000101 (PAS_MEM_PROTECT)
;--
LimeSmcPasProtect PROC
    MOV     x4, #0x82000101
    SMC     #0
    RET
    ENDP

    END
