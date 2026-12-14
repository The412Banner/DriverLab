# Matrix-unit (MALU) mapping tools

These are the helpers used on a REDMAGIC 12 Pro (Adreno 850) to work out how the Qualcomm driver drives the
A850 matrix unit, so that Turnip could do the same. They read DriverLab recordings (`.rd` files made with
Record on and the system driver) and turn the shaders inside them into readable assembly, with the
instructions Mesa does not know yet marked as `no match`.

| File | What it does |
|---|---|
| `cmprobe.c` | Prints what a driver offers for `VK_KHR_cooperative_matrix` (tile sizes, number types, stages). Run as is for the system driver, or with `libdlvkshim.so` and `DRIVERLAB_VK_DRIVER=...` for a Turnip `.so`. |
| `rec.sh` | Runs a list of CTS cases one process per case on the system driver with `libdlrec.so`, one `.rd.gz` per case plus a result line. |
| `rdfix.py` | Copies an `.rd` with the chip ID replaced (A840), for Mesa decoders that do not know the A850 yet. |
| `dis.c` | Mesa's ir3 disassembler with no error limit (cffdump stops after a few unknown instructions). Build it against a Mesa build tree (`libir3decode.a`, `libisaspec.a`, `libmesa_util.a`). |
| `ana.sh` | For every `.rd.gz` in a folder: chip fix, `cffdump` decode (`dec.txt`) and every distinct shader disassembled (`shaders.txt`). |
| `emu.py` | Runs the address maths of a recorded shader for the 64 lanes of one subgroup and prints which words each load and store touches: this is how the lane layout of the A, B and C matrices was read. |
| `mm16.comp`, `mmtest.c` | A one-subgroup 64 x 16 x 16 fp16 multiply-add with chosen input patterns, printed next to the CPU answer. |

Findings (encodings, lane layout, the KGSL flag) are written up in the Banners-Turnip branch that adds the
matrix unit to Turnip.
