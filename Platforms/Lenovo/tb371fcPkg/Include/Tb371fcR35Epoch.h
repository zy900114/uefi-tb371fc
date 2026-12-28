// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef TB371FC_R35_EPOCH_H
#define TB371FC_R35_EPOCH_H
#include <Tb371fcEarlyLogRegion.h>

// Diagnostic epoch cross-check, never an owner or security-world capability.
// This is valid only before XNU replaces JLOG with the early-console header.
STATIC BOOLEAN Tb371fcR35CurrentSequence (OUT UINT32 *Sequence)
{
  CONST volatile TB371FC_EL_U8 *Current =
    (CONST volatile TB371FC_EL_U8 *)(UINTN)TB371FC_EL_BASE;
  UINT32 Value;
  if (Sequence == NULL) return FALSE;
  *Sequence = 0;
  if (!Tb371fcEarlyLogRegionValid ()) return FALSE;
  MemoryFence ();
  Value = Tb371fcEarlyLogGet32 (Current + 12);
  if (Value == 0 ||
      Tb371fcEarlyLogGet32 (Current) != TB371FC_EL_JLOG_MAGIC ||
      Tb371fcEarlyLogGet32 (Current + 8) != TB371FC_EL_JLOG_CAPACITY ||
      Tb371fcEarlyLogGet32 (Current + 4) > TB371FC_EL_JLOG_CAPACITY ||
      Tb371fcEarlyLogGet32 (Current + TB371FC_EL_OWNER_OFFSET) != TB371FC_EL_JOWN_MAGIC ||
      Tb371fcEarlyLogGet32 (Current + TB371FC_EL_OWNER_OFFSET + 4) != Value) return FALSE;
  MemoryFence ();
  if (Tb371fcEarlyLogGet32 (Current + 12) != Value) return FALSE;
  *Sequence = Value;
  return TRUE;
}
#endif
