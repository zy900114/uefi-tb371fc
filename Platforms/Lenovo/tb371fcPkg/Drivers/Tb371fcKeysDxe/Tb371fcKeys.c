// SPDX-License-Identifier: BSD-2-Clause-Patent
// Debounced single-key events. Power confirms on release and never repeats.
#include "Tb371fcInput.h"

TB371FC_INPUT_U32 Tb371fcKeySample (TB371FC_INPUT_U32 Pon, TB371FC_INPUT_U32 Gpio) {
  return ((Pon & 1) ? Tb371fcRawPower : 0) | ((Pon & 2) ? Tb371fcRawDown : 0) | ((Gpio & 1) ? 0 : Tb371fcRawUp);
}

TB371FC_INPUT_U32 Tb371fcKeysUpdate (TB371FC_KEY_STATE *S, TB371FC_INPUT_U32 Raw, TB371FC_INPUT_U64 Now) {
  TB371FC_INPUT_U32 Old;
  if (S == 0) { return Tb371fcKeyFlush; }
  if (Raw > 7) { S->Initialized = 0; S->Armed = 0; return Tb371fcKeyFlush; }
  if (!S->Initialized || Now < S->LastNow) {
    S->Initialized = 1; S->Armed = 0; S->Raw = Raw; S->Stable = Raw;
    S->PowerLong = 0; S->Repeating = 0;
    S->LastNow = Now; S->RawSince = Now; S->PressSince = Now; S->RepeatSince = Now;
    return Tb371fcKeyNone;
  }
  S->LastNow = Now;
  if (Raw && (Raw & (Raw - 1))) {
    S->Armed = 0; S->Raw = Raw; S->Stable = Raw; S->RawSince = Now;
    return Tb371fcKeyFlush;
  }
  if (Raw != S->Raw) { S->Raw = Raw; S->RawSince = Now; return Tb371fcKeyNone; }
  if (Now - S->RawSince < TB371FC_KEY_DEBOUNCE_MS) { return Tb371fcKeyNone; }
  if (!S->Armed) {
    if (Raw == 0) { S->Armed = 1; S->Stable = 0; }
    return Tb371fcKeyNone;
  }
  if (Raw != S->Stable) {
    Old = S->Stable; S->Stable = Raw; S->PressSince = Now; S->RepeatSince = Now; S->Repeating = 0;
    if (Raw == Tb371fcRawPower) { S->PowerLong = 0; return Tb371fcKeyNone; }
    if (Raw == Tb371fcRawUp) { return Tb371fcKeyUp; }
    if (Raw == Tb371fcRawDown) { return Tb371fcKeyDown; }
    if (Old == Tb371fcRawPower && !S->PowerLong) { return Tb371fcKeyEnter; }
    return Tb371fcKeyNone;
  }
  if (Raw == Tb371fcRawPower && !S->PowerLong && Now - S->PressSince >= TB371FC_KEY_POWER_LONG_MS) {
    S->PowerLong = 1; return Tb371fcKeyEscape;
  }
  if ((Raw == Tb371fcRawUp || Raw == Tb371fcRawDown) &&
      Now - S->RepeatSince >= (S->Repeating ? TB371FC_KEY_REPEAT_MS : TB371FC_KEY_REPEAT_DELAY_MS)) {
    S->Repeating = 1; S->RepeatSince = Now;
    return Raw == Tb371fcRawUp ? Tb371fcKeyUp : Tb371fcKeyDown;
  }
  return Tb371fcKeyNone;
}
