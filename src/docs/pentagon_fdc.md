# Pentagon custom disk loaders

UNREAL! boots through the regular TR-DOS ROM, then uses its own loader.
It calls ROM fragments at 3FE5h and 3F33h to access the WD1793 ports
rather than the sector-transfer routine intercepted by ZEsarUX.
The previous port stubs returned FFh on the Beta system register and no
sector data. The loader advanced without filling its buffer, then ran
invalid decompressed code. This also reproduces with legacy sound.
The 128K check and initial encrypted loader both complete correctly.

For Pentagon with a mounted TRD, the port path now supplies a small
read-only controller model: restore/seek/step, single-sector read,
read-address and immediate force interrupt. Sector data comes from the
mounted image, with active-low side selection. DRQ, busy and byte expiry
use emulated T-states (112 T per byte, 700000 T per revolution), so an
interrupt can produce Lost Data and the loader can retry. The clock is
maintained inside the existing Beta core wrapper; no audio, CPU pacing
or interrupt code changes are required. Other machines retain their
existing port behavior and the regular TR-DOS sector trap is retained.

This is a limited controller, not complete WD1793 emulation: writes and
track commands are unsupported, multi-sector commands currently transfer
one sector, read-address CRC bytes are placeholders, conditional force
interrupt conditions are not modeled, only drive A is available, and
in-flight controller state is not serialized in snapshots.

## Reproduction

Use an unmodified copy of UNREAL!.SCL, machine Pentagon and non-persistent
disk writes. Choose TR-DOS and type `LOAD "!UNREAL!"` (uppercase).
`RUN` starts the unrelated CONVER Commander named `boot` on this disk.
Before the change, the demo returns to ROM or executes invalid code while
loading. With the change, intro and subsequent streamed parts should run.
No changes to the SCL or demo program are necessary.

## Validation

`./tests/betadisk_fdc.sh` checks seeks, both sides, exact sector contents,
DRQ pacing, Lost Data, read-address, abort and rejection of writes under
AddressSanitizer and UndefinedBehaviorSanitizer.
