# A850 profiling tools (Red Magic 12 Pro, 2026-12-14)

Used for the A850 profile and driver A/B tests. Run as root on the phone unless noted.

- `kgslprobe.c` — reads every KGSL property the kernel driver answers (chip id, GMEM size, UBWC mode, …). Build with the NDK/Termux clang for android30.
- `bench.sh OUT ROUNDS "cfg ..." [scenes]` — DriverLab speed scenes with the GPU clock held. It writes `min_clock_mhz`/`max_clock_mhz` in a 0.2 s loop, because the phone overrides `min/max_pwrlevel` within a fraction of a second. A config is `sys` (Qualcomm driver) or `<drv dir>[:ENV=VAL,...]`. `benchsum.py` (host) gives the median per scene and flags any scene where the clock was not held.
- `rec2.sh DRV LIST OUT` — one CTS case per process with a command-stream recording. The Qualcomm driver uses libdlrec. Turnip uses its own `FD_RD_DUMP=combine`, because libdlrec gives empty IBs for Turnip.
- `gpuhold.sh on MHZ | watch | off` — holds the GPU clock, or only logs it. `off` restores the phone's limits.
- `vpad.c` — virtual Xbox 360 pad through `/dev/uinput`. Reads button names from stdin. DroidDeck passes it to games; Bannerlator does not.
- `hzdrun.sh TAG MHZ|free [ENV=VAL ...]` (host) — one Horizon Zero Dawn built-in benchmark in DroidDeck. It sets the driver, the game environment and the game settings, drives the menus with vpad, saves the result screen, and checks for a wrong driver, an ended session, a missing menu or a missing result.
