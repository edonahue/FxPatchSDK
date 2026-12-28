# Neural Amp Modeler on the Endless

**Read on:** 2026-12-28, from
[`xavier-andrade/FxPatchSDK-NAMa2`](https://github.com/xavier-andrade/FxPatchSDK-NAMa2)
at `e9d5126` (the original) and
[`adofito/FxPatchSDK-NAMa2`](https://github.com/adofito/FxPatchSDK-NAMa2) branch
`stereo-output-and-stereo-fx` at `f8bdf05` (stereo variants). Both MIT.

**Nothing here was built, run or heard by this repo.** Behaviour and figures are
as their authors report them, from reading their source and docs.

## What it is

A patch that runs [NAM](https://www.neuralampmodeler.com/) amp captures on the
pedal. Up to eight captures are compiled into one `.endl`, and the footswitch
steps through them. The pedal cannot load `.nam` files itself, so changing the
set means making a new patch.

## Getting your own captures onto the pedal

1. **Get captures that will work.** They must contain an **A2-Lite** model.
   TONE3000 downloads in A2 format do. Older A1 captures do not. There is no
   cabinet simulation, so pick "amp + cab" or "full rig" captures.
2. **Build the patch**, one of two ways:
   - Browser:
     [the online tool](https://xavier-andrade.github.io/FxPatchSDK-NAMa2/).
     Choose files, order them, download. The author says files are not uploaded.
     In the committed page source, the only `fetch` is for the blank template;
     the deployed site was not checked.
   - Command line, from a clone of their repo, with the ARM toolchain, `make`
     and Python 3:
     `TOOLCHAIN=/usr/bin/arm-none-eabi- examples/nam_a2/build.sh clean.nam driven.nam`
3. **Copy it to the pedal.** Save the `.endl` to the computer first, then copy
   it to the `ENDLESS` drive. Downloading straight onto the drive can load a
   partial file.

Before the first try:

- Turn each knob once. The firmware reports a knob only when it moves, so until
  then the patch assumes centre.
- Captures carry their own licences. A built patch contains them, so share it
  only if every one allows redistribution.

### Controls (original, mono)

| Control | Function |
| --- | --- |
| Left | Input gain, -20 to +20 dB |
| Middle | Tilt EQ around 700 Hz |
| Right | Output level, -30 to +10 dB |
| Footswitch | Next capture (about 140 ms of silence) |
| LED | Capture number as colour and blink count; solid red means the overload trip fired |

The expression pedal does nothing: their wrapper enables only the knobs.

The original reads and writes the left channel only. `adofito` adds two
variants, both reported played on a pedal: the same amp copied to both outputs,
and one capture followed by a stereo stage (wide, chorus, room).

## How it fits in the CPU budget

A2-Lite is a small WaveNet: 23 dilated layers, 1,871 weights, about 1,728
multiply-accumulates per sample. The limit is memory, not arithmetic, because
the model's history does not fit the 32 KB data cache.

| Their measurement | CPU |
| --- | --- |
| Plain loop, float history | over 85 % (trips) |
| Shipped default: float history, tiled kernel, prefetch | 59 % |
| Half-float history | 40 % (error -78 dB or lower) |
| Two models (extrapolated) | about 92 %, will not run |

These percentages are against 15,000 cycles per sample (720 MHz), which they
read from the clock registers. The `sthompsonjr` fork states 528 MHz. If that
were right, the same cycle counts would be a much heavier load (59 % would be
about 80 %). See
[`cycle-budget.md`](../cycle-budget.md#third-party-hardware-readings).

## Techniques worth knowing, NAM or not

- **LED as a profiler.** `Diagnostic.cpp` times the audio call with the cycle
  counter and reads the load out on the LED. This would let us fill in our empty
  cycle table with no debug probe.
- **Overload trip.** Time each block and switch the heavy path off above 85 %,
  because an overloaded patch locks the pedal.
- **Flush denormals to zero** (FPSCR bit 24) for the duration of the call.
- **Patch a prebuilt binary.** Data that users change sits in a table with a
  magic string, so a web page can fill it in without a compiler.
- **Prefetch and register tiling** for work whose data does not fit the cache.

## If we wanted it in this fork

Three levels, smallest first:

1. **Just use it.** Make patches with their tool. No change here.
2. **Borrow the measurement method.** Write our own LED profiler and use it on
   our effects. It answers the clock question too, if checked against a timer of
   known rate. This is the most useful step for the rest of the repo.
3. **Vendor the NAM patch.** MIT allows it with the copyright notices kept. It
   would need:
   - a build that takes several sources (the generated capture table must be its
     own translation unit; our `PATCH_IMPL_SRC` names one file),
   - host checks that cope with ARM inline assembly and raw register access
     (not tried),
   - a decision to add an effect despite the catalog freeze in `CLAUDE.md`.

## Open questions

- Does it load and run on your pedal and firmware? Their readings come from one
  unit, firmware version not recorded.
- A cabinet impulse response is not implemented; their estimate is about 10 %
  CPU for 512 taps, unmeasured.
