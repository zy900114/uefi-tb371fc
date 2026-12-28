// SPDX-License-Identifier: BSD-2-Clause-Patent
// Independent limited v5 observer reader. Never issues a PMIC write command.
#include "Tb371fcInput.h"

TB371FC_INPUT_U32 Tb371fcSpmiInitialize (const TB371FC_SPMI_BUS *B, TB371FC_SPMI_STATE *S) {
  TB371FC_INPUT_U32 I, Entry, Ppid, Owner, *Target;
  if (B == 0 || S == 0 || B->Read32 == 0 || B->Write32 == 0 || B->DelayUs == 0) { return Tb371fcSpmiBadBus; }
  S->Ready = 0; S->LastStatus = 0; S->LastAddress = 0;
  S->PonApid = TB371FC_SPMI_APID_COUNT; S->GpioApid = TB371FC_SPMI_APID_COUNT;
  S->Version = B->Read32 (B->Context, TB371FC_SPMI_CORE);
  if ((S->Version >> 28) != 5) { return Tb371fcSpmiVersion; }
  for (I = 0; I < TB371FC_SPMI_APID_COUNT; ++I) {
    Entry = B->Read32 (B->Context, TB371FC_SPMI_CORE + TB371FC_SPMI_MAP_OFFSET + I * 4);
    if (!Entry) { continue; }
    Ppid = (Entry >> 8) & 0xfff;
    if (Ppid == (TB371FC_PON_RT_STS >> 8)) { Target = &S->PonApid; }
    else if (Ppid == (TB371FC_GPIO6_RT_STS >> 8)) { Target = &S->GpioApid; }
    else { continue; }
    Owner = B->Read32 (B->Context, TB371FC_SPMI_CONFIG + TB371FC_SPMI_OWNER_OFFSET + I * 4) & 7;
    // Observer reads do not require write ownership. Prefer this EE's mapping;
    // if none exists use the first matching observer mapping, as v5 allows.
    if (*Target == TB371FC_SPMI_APID_COUNT || Owner == TB371FC_SPMI_EE) { *Target = I; }
  }
  if (S->PonApid == TB371FC_SPMI_APID_COUNT || S->GpioApid == TB371FC_SPMI_APID_COUNT) { return Tb371fcSpmiMapping; }
  S->Ready = 1;
  return Tb371fcSpmiOk;
}

TB371FC_INPUT_U32 Tb371fcSpmiReadByte (const TB371FC_SPMI_BUS *B, TB371FC_SPMI_STATE *S, TB371FC_INPUT_U32 Address, TB371FC_INPUT_U32 *Value) {
  TB371FC_INPUT_U32 Apid, Offset, Attempt, Status;
  if (B == 0 || S == 0 || Value == 0 || B->Read32 == 0 || B->Write32 == 0 || B->DelayUs == 0) { return Tb371fcSpmiBadBus; }
  *Value = 0;
  if (!S->Ready || (S->Version >> 28) != 5) { return Tb371fcSpmiVersion; }
  // TB371FC: SID0 PON registers and GPIO6 RT_STS are readable.  Keep this
  // allowlist bounded: callers cannot turn the observer into an arbitrary
  // SPMI write/read primitive.
  if ((Address & 0xf00) == 0x800) { Apid = S->PonApid; }
  else if (Address == TB371FC_GPIO6_RT_STS) { Apid = S->GpioApid; }
  else { return Tb371fcSpmiAddress; }
  if (Apid >= TB371FC_SPMI_APID_COUNT) { return Tb371fcSpmiMapping; }
  Offset = 0x10000 * TB371FC_SPMI_EE + 0x80 * Apid;
  if (Offset > TB371FC_SPMI_OBSERVER_SIZE - 0x20) { return Tb371fcSpmiMapping; }
  S->LastAddress = Address; S->LastStatus = 0;
  B->Write32 (B->Context, TB371FC_SPMI_OBSERVER + Offset, (1u << 27) | ((Address & 255) << 4));
  for (Attempt = 0; Attempt < TB371FC_SPMI_TIMEOUT_US; ++Attempt) {
    Status = B->Read32 (B->Context, TB371FC_SPMI_OBSERVER + Offset + 8);
    S->LastStatus = Status;
    if (Status & 1) {
      if (Status & 4) { return Tb371fcSpmiDenied; }
      if (Status & 10) { return Tb371fcSpmiFailure; }
      *Value = B->Read32 (B->Context, TB371FC_SPMI_OBSERVER + Offset + 0x18) & 255;
      return Tb371fcSpmiOk;
    }
    B->DelayUs (B->Context, 1);
  }
  return Tb371fcSpmiTimeout;
}
