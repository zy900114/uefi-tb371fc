// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef TB371FC_DISPLAY_OWNERSHIP_H_
#define TB371FC_DISPLAY_OWNERSHIP_H_

#include <Uefi.h>

// Board-private, shared across independently linked SerialPortLib instances.
// SEC RamLogReset initializes this boot's state. Missing/invalid state fails
// closed: no framebuffer serial output and no successful graphics lease.
BOOLEAN EFIAPI Tb371fcSerialMayDraw (VOID);

// Claim immediately around the one configured UniXNU StartImage call. Token
// binds this boot sequence AND this acquisition; stale/double releases fail.
BOOLEAN EFIAPI Tb371fcDisplayClaim (OUT UINT64 *Token);
BOOLEAN EFIAPI Tb371fcDisplayRelease (IN UINT64 Token);

#endif
