// SPDX-License-Identifier: BSD-2-Clause-Patent
// TB371FC PM8150 keys. Portable observer/filter logic derived from uefi-cas,
// a491522d8f5fecd57be706df1e42e8bd3ca79b20. No cas reserved RAM is used.
#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Protocol/DevicePath.h>
#include <Protocol/EFIResetReason.h>
#include <Protocol/SimpleTextIn.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PrintLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include "Tb371fcInput.h"

#define QUEUE_SIZE 16
STATIC EFI_SIMPLE_TEXT_INPUT_PROTOCOL mInput;
STATIC EFI_EVENT mPollEvent, mExitEvent;
STATIC EFI_INPUT_KEY mQueue[QUEUE_SIZE];
STATIC UINTN mHead, mCount;
STATIC TB371FC_KEY_STATE mKeys;
STATIC TB371FC_SPMI_STATE mSpmi;
STATIC UINT32 mFailures, mLogs;
STATIC BOOLEAN mStopped;
STATIC EFI_RESETREASON_PROTOCOL mResetReason;
STATIC struct { VENDOR_DEVICE_PATH Vendor; EFI_DEVICE_PATH_PROTOCOL End; } mPath = {
  {{HARDWARE_DEVICE_PATH, HW_VENDOR_DP, {sizeof (VENDOR_DEVICE_PATH), 0}},
   {0x846513b2,0x4287,0x4055,{0xa6,0x8f,0xa8,0x8e,0x86,0x07,0xc6,0x25}}},
  {END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, {4, 0}}
};
STATIC TB371FC_INPUT_U32 Read32 (VOID *Context, TB371FC_INPUT_U64 Address) { return MmioRead32 ((UINTN)Address); }
STATIC VOID Write32 (VOID *Context, TB371FC_INPUT_U64 Address, TB371FC_INPUT_U32 Value) {
  MmioWrite32 ((UINTN)Address, Value); MemoryFence ();
}
STATIC VOID DelayUs (VOID *Context, TB371FC_INPUT_U32 Us) { MicroSecondDelay (Us); }
STATIC TB371FC_SPMI_BUS mBus = { Read32, Write32, DelayUs, NULL };

STATIC EFI_STATUS
EFIAPI
ResetReasonGet (
  IN EFI_RESETREASON_PROTOCOL *This,
  IN OUT UINT32 *ResetReason,
  IN OUT CHAR16 *ResetReasonString OPTIONAL,
  IN OUT UINT32 *ResetReasonStrLen OPTIONAL
  )
{
  UINT32 Subtype;
  UINT32 Pon;
  UINT32 Warm1;
  UINT32 Warm2;
  UINT32 Poff;
  UINT32 Off;
  UINT32 Fault;
  UINT32 S3;
  UINT32 Soft;
  UINT32 Result;
  UINT32 Required;
  UINT32 Length;
  CHAR16 Text[160];
  UINT32 *Values[] = { &Subtype, &Pon, &Warm1, &Warm2, &Poff, &Off, &Fault, &S3, &Soft };
  UINT32 Addresses[ARRAY_SIZE (Values)];
  UINTN I;

  if (ResetReason == NULL || (ResetReasonString == NULL && ResetReasonStrLen == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  Result = Tb371fcSpmiReadByte (&mBus, &mSpmi, TB371FC_PON_PERPH_SUBTYPE, &Subtype);
  if (Result != Tb371fcSpmiOk) {
    return EFI_DEVICE_ERROR;
  }
  if ((Subtype & 0x0f) == 0x04 || (Subtype & 0x0f) == 0x05) {
    Addresses[0] = TB371FC_PON_PERPH_SUBTYPE;
    Addresses[1] = TB371FC_PON_REASON1_GEN2;
    Addresses[2] = TB371FC_PON_WARM_RESET_REASON1_GEN2;
    Addresses[4] = TB371FC_POFF_REASON1_GEN2;
  } else {
    Addresses[0] = TB371FC_PON_PERPH_SUBTYPE;
    Addresses[1] = TB371FC_PON_REASON1_GEN1;
    Addresses[2] = TB371FC_PON_WARM_RESET_REASON1_GEN1;
    Addresses[4] = TB371FC_POFF_REASON1_GEN1;
  }
  Addresses[3] = TB371FC_PON_WARM_RESET_REASON2;
  Addresses[5] = TB371FC_PON_OFF_REASON;
  Addresses[6] = TB371FC_PON_FAULT_REASON1;
  Addresses[7] = TB371FC_PON_S3_RESET_REASON;
  Addresses[8] = TB371FC_PON_SOFT_RB_SPARE;
  for (I = 1; I < ARRAY_SIZE (Values); ++I) {
    Result = Tb371fcSpmiReadByte (&mBus, &mSpmi, Addresses[I], Values[I]);
    if (Result != Tb371fcSpmiOk) {
      return EFI_DEVICE_ERROR;
    }
  }

  // Preserve all four primary reason bytes in the protocol's UINT32 value;
  // the extended registers remain available in the text and serial log.
  *ResetReason = Pon | (Warm1 << 8) | (Warm2 << 16) | (Poff << 24);
  UnicodeSPrint (
    Text,
    sizeof (Text),
    L"sub=0x%02x pon=0x%02x warm1=0x%02x warm2=0x%02x poff=0x%02x off=0x%02x fault=0x%02x s3=0x%02x soft=0x%02x",
    Subtype, Pon, Warm1, Warm2, Poff, Off, Fault, S3, Soft
    );
  // Qualcomm's protocol uses a CHAR16 count (the caller passes the array
  // element count, not a byte size).
  Required = (UINT32)(StrLen (Text) + 1);
  if (ResetReasonStrLen != NULL) {
    Length = *ResetReasonStrLen;
    *ResetReasonStrLen = Required;
    if (ResetReasonString == NULL || Length < Required) {
      return EFI_BUFFER_TOO_SMALL;
    }
    CopyMem (ResetReasonString, Text, Required * sizeof (CHAR16));
  }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS
EFIAPI
ResetReasonClear (
  IN EFI_RESETREASON_PROTOCOL *This
  )
{
  // This diagnostic provider is intentionally read-only.  Clearing PON
  // history would destroy the evidence needed to classify the reset.
  return EFI_UNSUPPORTED;
}

STATIC UINT32 Sample (UINT32 *Raw) {
  UINT32 Pon, Gpio, Result;
  *Raw = MAX_UINT32;
  Result = Tb371fcSpmiReadByte (&mBus, &mSpmi, TB371FC_PON_RT_STS, &Pon);
  if (Result == Tb371fcSpmiOk) { Result = Tb371fcSpmiReadByte (&mBus, &mSpmi, TB371FC_GPIO6_RT_STS, &Gpio); }
  if (Result == Tb371fcSpmiOk) { *Raw = Tb371fcKeySample (Pon, Gpio); }
  return Result;
}
STATIC VOID Push (UINT32 Event) {
  EFI_INPUT_KEY Key = {0, 0};
  if (Event == Tb371fcKeyFlush) { mHead = 0; mCount = 0; return; }
  if (Event == Tb371fcKeyUp) { Key.ScanCode = SCAN_UP; }
  else if (Event == Tb371fcKeyDown) { Key.ScanCode = SCAN_DOWN; }
  else if (Event == Tb371fcKeyEscape) { Key.ScanCode = SCAN_ESC; }
  else if (Event == Tb371fcKeyEnter) { Key.UnicodeChar = L'\r'; }
  else { return; }
  if (mCount == QUEUE_SIZE) { return; }
  mQueue[(mHead + mCount) % QUEUE_SIZE] = Key; ++mCount;
  gBS->SignalEvent (mInput.WaitForKey);
}
STATIC VOID EFIAPI Poll (EFI_EVENT Event, VOID *Context) {
  UINT32 Raw, Result;
  UINT64 Now;
  if (mStopped) { return; }
  Now = GetTimeInNanoSecond (GetPerformanceCounter ()) / 1000000;
  Result = Sample (&Raw);
  if (Result != Tb371fcSpmiOk) {
    if (++mFailures == 1 && mLogs++ < 8) {
      DEBUG ((DEBUG_ERROR, "TB371FC V9 key read failed: %u status=%x\n", Result, mSpmi.LastStatus));
    }
    if (mFailures == 5) { gBS->SetTimer (mPollEvent, TimerPeriodic, 1000000); }
  } else if (mFailures) {
    mFailures = 0; gBS->SetTimer (mPollEvent, TimerPeriodic, TB371FC_KEY_POLL_100NS);
  }
  // Failed samples flush the queue and require a clean release before rearming.
  Push (Tb371fcKeysUpdate (&mKeys, Raw, Now));
}
STATIC EFI_STATUS EFIAPI Reset (EFI_SIMPLE_TEXT_INPUT_PROTOCOL *This, BOOLEAN ExtendedVerification) {
  EFI_TPL Tpl;
  if (This != &mInput) { return EFI_INVALID_PARAMETER; }
  Tpl = gBS->RaiseTPL (TPL_NOTIFY);
  mHead = 0; mCount = 0; ZeroMem (&mKeys, sizeof (mKeys));
  gBS->RestoreTPL (Tpl);
  return EFI_SUCCESS;
}
STATIC EFI_STATUS EFIAPI ReadKey (EFI_SIMPLE_TEXT_INPUT_PROTOCOL *This, EFI_INPUT_KEY *Key) {
  EFI_TPL Tpl;
  if (This != &mInput || Key == NULL) { return EFI_INVALID_PARAMETER; }
  Tpl = gBS->RaiseTPL (TPL_NOTIFY);
  if (!mCount) { gBS->RestoreTPL (Tpl); return mFailures ? EFI_DEVICE_ERROR : EFI_NOT_READY; }
  *Key = mQueue[mHead]; mHead = (mHead + 1) % QUEUE_SIZE; --mCount;
  gBS->RestoreTPL (Tpl);
  return EFI_SUCCESS;
}
STATIC VOID EFIAPI Wait (EFI_EVENT Event, VOID *Context) {
  if (mCount) { gBS->SignalEvent (Event); }
}
STATIC VOID EFIAPI Stop (EFI_EVENT Event, VOID *Context) {
  mStopped = TRUE;
  if (mPollEvent != NULL) { gBS->SetTimer (mPollEvent, TimerCancel, 0); }
}
EFI_STATUS EFIAPI Tb371fcKeysInitialize (EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
  EFI_HANDLE Handle = NULL;
  EFI_STATUS Status;
  UINT32 Result, Raw;
  Result = Tb371fcSpmiInitialize (&mBus, &mSpmi);
  DEBUG ((DEBUG_ERROR, "TB371FC V9 SPMI=%08x init=%u PON=%u GPIO6=%u\n", mSpmi.Version, Result, mSpmi.PonApid, mSpmi.GpioApid));
  if (Result != Tb371fcSpmiOk) { return EFI_UNSUPPORTED; }
  if (Sample (&Raw) != Tb371fcSpmiOk) { return EFI_DEVICE_ERROR; }
  mResetReason.Revision = EFI_RESETREASON_PROTOCOL_REVISION;
  mResetReason.GetResetReason = ResetReasonGet;
  mResetReason.ClearResetReason = ResetReasonClear;
  Tb371fcKeysUpdate (&mKeys, Raw, GetTimeInNanoSecond (GetPerformanceCounter ()) / 1000000);
  mInput.Reset = Reset; mInput.ReadKeyStroke = ReadKey;
  Status = gBS->CreateEvent (EVT_NOTIFY_WAIT, TPL_NOTIFY, Wait, NULL, &mInput.WaitForKey);
  if (EFI_ERROR (Status)) { return Status; }
  Status = gBS->CreateEvent (EVT_TIMER | EVT_NOTIFY_SIGNAL, TPL_NOTIFY, Poll, NULL, &mPollEvent);
  if (EFI_ERROR (Status)) { goto Failure; }
  Status = gBS->CreateEventEx (EVT_NOTIFY_SIGNAL, TPL_NOTIFY, Stop, NULL, &gEfiEventExitBootServicesGuid, &mExitEvent);
  if (EFI_ERROR (Status)) { goto Failure; }
  Status = gBS->SetTimer (mPollEvent, TimerPeriodic, TB371FC_KEY_POLL_100NS);
  if (EFI_ERROR (Status)) { goto Failure; }
  Status = gBS->InstallMultipleProtocolInterfaces (
             &Handle,
             &gEfiDevicePathProtocolGuid, &mPath,
             &gEfiSimpleTextInProtocolGuid, &mInput,
             &gEfiResetReasonProtocolGuid, &mResetReason,
             NULL
             );
  if (!EFI_ERROR (Status)) { return EFI_SUCCESS; }
Failure:
  if (mExitEvent != NULL) { gBS->CloseEvent (mExitEvent); }
  if (mPollEvent != NULL) { gBS->CloseEvent (mPollEvent); }
  gBS->CloseEvent (mInput.WaitForKey);
  return Status;
}
