# Upstream and Fork Survey

**Last surveyed:** 2026-12-28. Upstream is unchanged. The fork network doubled,
and for the first time other people have published hardware measurements and
their own effects. See
[Changes since the 2026-06-14 walk](#changes-since-the-2026-06-14-walk).

A note on dates: live GitHub data returned by this walk's tooling reflected
commit timestamps past this session's own stated "today." Rather than
reconcile or hide that, this doc records what GitHub actually reports,
timestamped precisely, and flags the discrepancy here once rather than
re-explaining it at every finding below.

This note tracks two things the per-fork deep-dives do not:

1. the upstream `polyend/FxPatchSDK` repo — whether this fork is behind it; and
2. the rest of the fork network — every fork of upstream other than the one with
   its own deep-dive.

The `sthompsonjr` fork has a dedicated deep-dive in
[`sthompsonjr-wdf.md`](sthompsonjr-wdf.md); this note does not repeat it.

## Wider context

The hardware itself shipped in February 2026 and won Best in Show at NAMM 2026,
so commercial interest is real even if the open-source SDK has not picked up
activity to match. The active community lives on
<https://backstage.polyend.com> — Polyend's own forum, where threads on
Playground prompts, feature requests (notably momentary footswitch / tap-tempo
mode, more LED colors, a desktop plugin), and pedalboard sharing run. Future
walks should glance at Backstage too — GitHub is no longer the centre of
gravity for Endless patch authoring.

## Upstream: `polyend/FxPatchSDK`

<https://github.com/polyend/FxPatchSDK> — the official SDK this repo is forked from.

**Status as of 2026-12-28: dormant, and this fork is fully caught up.** `master`
is still `708f08d` (2026-03-17), the only other ref is the closed PR #3, and
the issue list still holds just #1 and #4. Releases and Discussions were last
checked on 2026-06-14.

Upstream has exactly five commits, all from the initial release window:

| Commit | Message | Date |
| --- | --- | --- |
| `02f22ca` | Initial Beta version of the SDK | 2026-01-23 |
| `7df0cac` | Corrects agent buffer size calculation | 2026-03-17 |
| `284a60f` | Adds MIT License and updates README | 2026-03-17 |
| `1a93632` | Configures patch output name and extension | 2026-03-17 |
| `708f08d` | Refactors parameter enablement logic | 2026-03-17 |

`git log` on this repo's `master` shows all five as the root of our history, so this
fork's base contains 100% of upstream. There is no upstream change to merge. Upstream
has not committed since 2026-03-17 and publishes no tagged releases.

What the last upstream commit (`708f08d`) actually did is worth recording, because the
`sthompsonjr` deep-dive discusses an `isParamEnabled` divergence: upstream's
parameter-enablement model is the C ABI function
`patch_agent_is_param_enabled(env, idx, sourceId)` in
[`internal/PatchCppWrapper.cpp`](../../internal/PatchCppWrapper.cpp), where `sourceId`
distinguishes knob (`0`) from expression (`1`). The ABI already carries the per-source
concept; our wrapper just hard-codes the routing (expression → param 2). The
`sthompsonjr` fork's divergence is that it lifts that decision into a pure virtual on
the C++ `Patch` class — a C++ API change, not an ABI change. The shared C ABI is the
same in both repos.

**Open upstream issues worth knowing:**

- Issue #1 (opened 2026-02-20) — request to expose persistent storage. Confirms there
  is **no persistent-storage / preset-save facility** in the SDK. This is recorded as a
  known limitation in [`docs/endless-reference.md`](../endless-reference.md).
- Issue #4 (opened 2026-05-01) — request for "more complex code samples." This fork
  already has fourteen documented effects; contributing one or more upstream as worked
  examples would be a low-effort, high-goodwill move. See the closed PR #3 note
  below for why we are not pursuing this for now.

**Closed PR #3 — our own previous attempt.** PR #3 ("Claude/continue effects
patches e fz ux") was opened on this fork's behalf on 2026-04-16 and proposed
21 commits — SDK documentation, circuit analysis for the MXR Distortion+ and
DOD 250, and seven effect patches (chorus, distortions, wah, phaser, enhancer,
Big Muff, reverse delay) — substantially the body of work this repo now
contains. It was closed without merge on 2026-05-01 (the same day issue #4 was
opened asking for the same thing, ironically). The 2026-06-13 design review
explicitly decided **not to re-engage upstream**: this fork's mission is to be
a craft-and-best-practices reference for handcrafting Endless patches as a
counterpoint to the Polyend Playground AI-generation flow, and that mission is
served better by deepening the fork than by upstream lobbying. The PR remains
public on GitHub; the work itself lives on in this repo.

**Next walk:** re-check the commit list. If upstream moves, the first question is
whether it touched `source/Patch.h`, `internal/PatchABI.h`, or
`internal/PatchCppWrapper.cpp` — those are the ABI/API surface a patch depends on.

## Fork network

GitHub lists twelve forks of upstream as of 2026-12-28, including this one.

| Fork | Own work | Verdict |
| --- | --- | --- |
| [`sthompsonjr/Endless-FxPatchSDK`](https://github.com/sthompsonjr/Endless-FxPatchSDK) | 94 commits, no license, last 2026-07-11: unchanged since the last walk | See [`sthompsonjr-wdf.md`](sthompsonjr-wdf.md). |
| [`xavier-andrade/FxPatchSDK-NAMa2`](https://github.com/xavier-andrade/FxPatchSDK-NAMa2) | 20 commits, MIT, last 2026-11-30 | **New, most useful.** A neural amp model on the pedal, with probe patches and hardware readings. |
| [`adofito/FxPatchSDK-NAMa2`](https://github.com/adofito/FxPatchSDK-NAMa2) | the above plus 1 | Adds stereo variants (2026-12-08). |
| [`andybalham/FxPatchSDK`](https://github.com/andybalham/FxPatchSDK) | 2 commits, MIT | Unchanged since 2026-03-22. Source of our VST3 idea. |
| [`sandroidmusic/FxPatchSDK`](https://github.com/sandroidmusic/FxPatchSDK) | 1 commit, MIT | Adds a WASM `.endless` build target. |
| [`TapeLifeMuziq/FxPatchSDK`](https://github.com/TapeLifeMuziq/FxPatchSDK) | 1 commit, MIT | Footswitch bypass on the example bitcrusher. |
| `wdt9b6vnwk-comets/TestFxPatchSDK` | 1 commit | A GitHub Actions workflow that builds the `.endl`. |
| [`rveitch/FxPatchSDKReferenceFork`](https://github.com/rveitch/FxPatchSDKReferenceFork) | none | A snapshot of **this repo** as of 2026-08-23. |
| `johnnyclem`, `scarlton`, `srinitude` | none | Plain clones. |

Gone since earlier walks: `Everplay-Tech/FxPatchSDK` and
`Everplay-Tech/endless-surfer` were deleted, and `klausmobi32/FxPatchSDK` is an
empty repository that is no longer linked as a fork.

### Non-fork implementations

Not everyone referencing this SDK does so by forking it. Worth tracking
alongside the fork network:

- [`ceejbot/endless-rs`](https://github.com/ceejbot/endless-rs) — a Rust
  reimplementation of the SDK (MIT-licensed), targeting
  `thumbv7em-none-eabihf` with `#![no_std]`. It exposes a safe `Patch` trait
  plus a macro generating the ABI glue to produce `.endl` binaries, and
  includes a full Rust port of the official bitcrush example. Not a code
  source for this C++ repo (different language), but its documented hard
  constraints — no heap allocation, single-precision floats only, output in
  `(-1.0, 1.0)`, real-time deadlines must never be missed — are useful as
  **independent corroboration** of the same rules this repo already
  documents in [`endless-reference.md`](../endless-reference.md) §7/§8. Two
  people arriving at the same constraint list from different directions (a
  C++ reverse-engineering of the firmware ABI here, a from-scratch Rust
  binding there) is a reasonable signal those constraints are real, not
  over-cautious house rules.
- The Polyend GitHub org (<https://github.com/polyend>) now hosts three
  repos, not one: `FxPatchSDK` (unchanged, see above), `PresetSandbox` (a
  much older, unrelated sandbox for the Preset device, last touched
  2020-12-22 — pre-existing but not previously logged in this survey), and
  `tracker-lib` (active, 15 commits, last updated 2026-06-25 — a TypeScript
  library for reading/writing Polyend **Tracker** project files, i.e. scoped
  to the Tracker product line, not Endless; no FxPatchSDK relation found in
  its README). Neither is Endless-SDK-relevant; noted here so a future walk
  doesn't need to re-check the org's repo list from scratch.

## Changes since the 2026-06-14 walk

### Hardware readings from the NAM forks

`xavier-andrade` is the original; `adofito` forks its work. The readings are
tabulated in
[`cycle-budget.md`](../cycle-budget.md#third-party-hardware-readings). They
contradicted our ~30-cycle cache-miss estimate and our STM32-style name for the
memory controller, both now corrected. The reported model costs are 59 % CPU for
one A2-Lite model with float history and 40 % with half floats, so two models
do not fit. Their README also warns against downloading a `.endl` straight onto
the `ENDLESS` drive, because a partly written file gets loaded.

Setup steps, the engine's cost and what adopting it would take are in
[`nam-on-endless.md`](nam-on-endless.md).

### Other new projects (not forks)

| Project | What it is |
| --- | --- |
| [`rveitch/polyend-endless-effects`](https://github.com/rveitch/polyend-endless-effects) (MIT) | A Juno-style chorus with careful platform and validation notes. Its newest notes say the committed source does not compile. |
| [`mgabathuler/endless-fx-lab`](https://github.com/mgabathuler/endless-fx-lab) (MIT) | SDK submodule, build and validate tooling, offline WAV renderer, a reverb effect. |
| [`camilolandau/polyend-endless-effects`](https://github.com/camilolandau/polyend-endless-effects) (MIT) | Delay, preamp and tremolo effects. |
| [`matteliot/endlessNam`](https://github.com/matteliot/endlessNam) (MIT) | Neural amp modelling in Rust; not yet measured on hardware. |
| [`gghub1981/endless-librarian`](https://github.com/gghub1981/endless-librarian) (MIT) | macOS web app that manages plates and copies them to the pedal. |
| [`ceejbot/endless-rs`](https://github.com/ceejbot/endless-rs) (MIT) | Now v0.2.0. Fixes uninitialised-memory access after an ABI version mismatch; our C++ wrapper builds its patch on first use and was not changed. |

Ideas worth taking, none taken yet:

- **Validation:** vary the block size in host tests, note the pedal's global Mix
  setting with any capture, and keep a hardware checklist
  (`rveitch/polyend-endless-effects`, `docs/validation.md`).
- **A self-timing safety trip** for CPU-heavy experiments (NAM forks).
- **Offline WAV rendering** to hear a patch without a DAW (`endless-fx-lab`).

### Controls, reported second-hand

`rveitch/polyend-endless-effects` cites Polyend's Quick Start Guide 1.0: the
right footswitch is bypass; holding it while turning the knobs adjusts Input,
Output and Mix; and holding the left or right footswitch at power-on selects
mono or stereo input. **Not verified here:** the guide's host is outside this
session's allowed network. Confirm against the guide before moving this into
[`endless-reference.md`](../endless-reference.md), which currently says the
second footswitch is undocumented.

### `andybalham/FxPatchSDK`

Two own commits (2026-03-22): "Added Claude.md and effect examples" and "Added VST3
support." MIT-licensed (LICENSE.TXT present, copyright Polyend 2026). It is a
small, pedagogical fork — but the VST3 work is the single most useful idea found
anywhere in the fork network.

- **`vst/` — a JUCE VST3 wrapper.** A CMake project that pulls JUCE via FetchContent
  and wraps an effect in a `juce::AudioProcessor`, so the *same* patch DSP can be
  auditioned in a DAW (or a standalone app) before it is ever flashed to hardware.
  Our repo can syntax-check, ARM-build, and run a synthetic probe, but it has no way
  to *listen* to a patch without the pedal. A desktop wrapper closes that gap.
  This idea has been adopted and implemented in [`vst/`](../../vst); the design
  rationale is [`docs/vst-host-plan.md`](../vst-host-plan.md).
- **`source/effects/` — six classic effects** (Bitcrush, Saturation, Distortion,
  Delay, Flanger, Reverb) written as header-only `Patch` subclasses. They are
  textbook implementations (Freeverb, LFO-modulated delay, etc.) and not more
  advanced than this repo's fourteen effects; no porting need.
- **Its own `CLAUDE.md`** — a teaching-oriented SDK guide. Our `CLAUDE.md` is
  deliberately a terse pointer file instead; no change wanted.

Nothing else in `andybalham` needs adopting. The VST3 idea is the takeaway.

## Where this fork stands

This one (`edonahue`) remains the most documentation- and tooling-complete fork
seen: fourteen documented effects, validation scripts, circuit-to-DSP playbooks
and per-patch walkthroughs. `sthompsonjr` has the broader WDF/DSP library. The
NAM forks are ahead of us in one respect: they have measured the hardware and we
have not.

## References

- [`sthompsonjr-wdf.md`](sthompsonjr-wdf.md) — deep-dive on the `sthompsonjr` fork
- [`nam-on-endless.md`](nam-on-endless.md) — notes on the neural amp forks
- [`docs/vst-host-plan.md`](../vst-host-plan.md) — plan to adopt the VST3 audition idea
- [`docs/endless-reference.md`](../endless-reference.md) — SDK reference, incl. known limitations
- <https://github.com/polyend/FxPatchSDK> — upstream
- <https://github.com/polyend/FxPatchSDK/forks> — fork network
- <https://github.com/andybalham/FxPatchSDK> — the VST3-wrapper fork
