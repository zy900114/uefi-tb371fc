// SPDX-License-Identifier: BSD-2-Clause-Patent
#include <PiPei.h>
#include <Library/EarlyLogSecLib.h>
#include <Library/BaseLib.h>
#include <Library/HobLib.h>
#include <Tb371fcEarlyLogHob.h>
#include <Tb371fcEarlyLogRegion.h>

// This instance is linked into SEC only, never into serial/logger consumers.
STATIC TB371FC_EARLY_LOG_HOB mSnapshot;
STATIC BOOLEAN mValid;

VOID EFIAPI EarlyLogSecCapture (VOID)
{
  CONST volatile TB371FC_EL_U8 *Ram = (CONST volatile TB371FC_EL_U8 *)(UINTN)TB371FC_EL_BASE;
  UINTN Index;
  // SEC can run before constructors. Explicit initialization is mandatory.
  mValid = FALSE;
  ZeroMem (&mSnapshot, sizeof (mSnapshot));
  if (!Tb371fcEarlyLogRegionValid () ||
      Tb371fcEarlyLogHeaderValidate (Ram, TB371FC_EL_TOTAL_BYTES, NULL) != TB371FC_EL_OK) {
    return;
  }
  for (Index = 0; Index < TB371FC_EL_TOTAL_BYTES; Index++) {
    mSnapshot.Snapshot[Index] = Ram[Index];
  }
  MemoryFence ();
  if (Tb371fcEarlyLogHeaderValidate (mSnapshot.Snapshot, TB371FC_EL_TOTAL_BYTES, NULL) != TB371FC_EL_OK) {
    ZeroMem (&mSnapshot, sizeof (mSnapshot));
    return;
  }
  mSnapshot.Version = 1;
  mSnapshot.SnapshotBytes = TB371FC_EL_TOTAL_BYTES;
  mSnapshot.SnapshotCrc = Tb371fcEarlyLogCrc32 (mSnapshot.Snapshot, TB371FC_EL_TOTAL_BYTES);
  mSnapshot.Magic = TB371FC_EL_HOB_MAGIC;
  mValid = TRUE;
}

VOID EFIAPI EarlyLogSecPublish (VOID)
{
  if (!mValid) {
    return;
  }
  // Do not retry or publish duplicate HOBs, including on allocation failure.
  mValid = FALSE;
  BuildGuidDataHob (&gTb371fcEarlyLogSnapshotGuid, &mSnapshot, sizeof (mSnapshot));
  ZeroMem (&mSnapshot, sizeof (mSnapshot));
}
