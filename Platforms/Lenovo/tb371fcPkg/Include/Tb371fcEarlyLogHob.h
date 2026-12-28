// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef TB371FC_EARLY_LOG_HOB_H
#define TB371FC_EARLY_LOG_HOB_H
#include <Uefi.h>
#include <Tb371fcEarlyLog.h>
extern EFI_GUID gTb371fcEarlyLogSnapshotGuid;
#define TB371FC_EL_HOB_MAGIC SIGNATURE_32('J','X','S','1')
typedef struct {
  UINT32 Magic;
  UINT32 Version;
  UINT32 SnapshotBytes;
  UINT32 SnapshotCrc;
  UINT8 Snapshot[TB371FC_EL_TOTAL_BYTES];
} TB371FC_EARLY_LOG_HOB;
STATIC_ASSERT (sizeof (TB371FC_EARLY_LOG_HOB) == 30864, "Snapshot HOB layout changed");
STATIC_ASSERT (sizeof (TB371FC_EARLY_LOG_HOB) + 24 < 0xFFF8, "Snapshot exceeds HOB UINT16 size");
#endif
