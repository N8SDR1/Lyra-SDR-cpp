# PureSignal workarounds — tracking list

Every place where Lyra works around WDSP 2.11 PureSignal (PS 3.0) instead
of using it as shipped. Each entry says what was changed, why, where it
lives, and **what would let us remove it**. When an upstream WDSP release
fixes something, check this list first.

Code markers: search the source for `PS-WORKAROUND` to find every spot.

Last upstream check: **2026-12-06** — TAPR/OpenHPSDR-wdsp has had no
release since 2.11 (2026-10-15). deskHPSDR's own 2.11 copy carries the
same deadlock setter as W1.

## Lyra commits on this work (branch `feature/wdsp-2.10`)

| Tag | Commit | Version | Contents |
|---|---|---|---|
| ps-beta-1 | 80fe2b5 | 0.25.49.1 | Live FB, 100 ms check, `[PS]` diagnostic log |
| ps-beta-2 | bf4c145 | 0.25.49.2 | External sampler feedback, key-up guard, correction log |
| ps-beta-3 | 757b89c | 0.25.49.3 | BPF bypass during PS (MkII/Saturn), feedback input picker |
| ps-beta-4 | 53562d7 | 0.25.49.4 | WDSP deadlock setter (0.02), first key-down att fix, engine detection |
| ps-beta-5 | d1923ad | 0.25.49.5 | Correction hold setting (0.04 default), over-drive warning, this list |
| ps-beta-6 | d447e23 | 0.25.49.6 | Voice auto-att: step only after a calibration attempt, engine FB, 128–181 (W4 scope) |
| v0.25.50 | (release tag) | 0.25.50 | Betas 1–6 released as is. Also 1132799: P2 key-edge fade + key-up drain (not a PS workaround; stays) |

The classic-engine experiment is on branch `feature/ps-classic`
(uncommitted, bench only). It is not in any release.

## Workarounds

### W1 — Modified WDSP: deadlock threshold setter
- **What:** `_native/wdsp.dll` is built from TAPR 2.11 plus
  `third_party/wdsp-patches/0001-ps-deadlock-min-frac-setter.patch`, which
  turns `DEADLOCK_MIN_FRAC` (0.06) into a per-channel value with an
  exported `SetPSDeadlockMinFrac()`. Default inside the engine stays 0.06.
- **Why:** with heavy correction (over-drive or low feedback) the stock
  0.06 makes PS reset every few seconds; the correction drops out and the
  PEP meter bounces. Bench: Brick3, 40 m, full drive — fixed at 0.02.
- **Upstream position:** NR0V declined a setter (TAPR issue #1). He
  considers 0.06 the over-drive limit and wants the console to warn the
  operator (that is W3).
- **Where:** `third_party/wdsp-patches/`, `NOTICE.md`, `_native/wdsp.dll`.
  Build script: `scratch/_wdsp211_lyra_dll.bat` (source in
  `_backups/wdsp-2.11-lyra/`).
- **Remove when:** a WDSP release exports its own control for this, or
  changes the behaviour so that 0.06 no longer causes drop-outs on
  P2 radios. Then rebuild `_native/wdsp.dll` from stock source, delete
  the patch, revert the NOTICE.md paragraph.

### W2 — Correction hold setting
- **What:** Settings → Hardware → Transmit → *PureSignal correction hold*:
  Normal (0.06, engine standard) / Lenient (0.04, default) / Most lenient
  (0.02). Stored in `ps/holdThreshold`. Pushed on PS arm and every
  key-down. Beta 4 used a fixed 0.02.
- **Where:** `PsFsm::setHoldThreshold`, `applyHoldThreshold` in
  `src/ps/PsFsm.cpp`; combo in `src/settingsdialog.cpp`.
- **Remove when:** W1 is removed (no setter → no setting), or replaced by
  whatever control upstream provides.

### W3 — Over-drive warning
- **What:** when the engine sets `GetPSInfo` info[6] bit 1 (stopped
  correcting at the hold threshold), the PS panel shows OVER-DRIVE for
  5 s and the log records it. Tick box in Settings, default on
  (`ps/overdriveWarning`). Not shown with the classic engine.
- **Why:** this is the operator warning NR0V intended for that flag.
- **Where:** `PsFsm::tickOverdrive`, `HL2Stream::psOverdriven`,
  `src/qml/PsPanel.qml` (`overChip`).
- **Remove when:** never needed for removal — it follows the engine's
  own flag. Revisit only if upstream changes the meaning of info[6].

### W4 — Live feedback level (Lyra's own FB)
- **What:** Lyra computes FB from the DDC0/DDC1 peak ratio every 100 ms
  and uses it for the auto-attenuator instead of the engine's info[4],
  with a 0.5 s key-up guard, a 1.5× SetPk ceiling and two-reading
  confirmation before a step.
- **Why:** the engine only updates info[4] after a successful
  calibration, so it freezes after a drive or pad change and the
  auto-attenuator never reacts.
- **Scope (since 2026-12-06, after beta 5):** used for pad steps **only
  during a two-tone test**. In voice the live FB swings syllable to
  syllable; stepping on it reset PureSignal every second or two so it
  never calibrated (Ext1 + VK amp log, 40 m), and on pauses it fell back
  to engine FB 0 and dropped the pad to 0 dB. Voice now follows the
  reference behaviour: judge the pad only when the engine's calibration
  attempt counter (info[5]) advances, using engine FB (info[4]), window
  128–181. The live FB is still shown on the panel.
- **Where:** `PsFsm::updateLiveFb`, `PsFsm::tickAutoAtt` (betas 1–2),
  `PsFsm::setTwoToneActive` (fed from `HL2Stream::setTwoToneEnabled`).
- **Remove when:** the engine reports a live feedback level (or updates
  info[4] on every collection).

### W5 — First key-down attenuator wait
- **What:** the auto-attenuator does nothing for the first ~0.5 s after
  key-down.
- **Why:** before the first calibration the engine reports FB 0, which
  the auto-attenuator took as "too low" and dropped the pad to 0 dB.
- **Where:** `PsFsm::tickAutoAtt` (`moxTicks_ <= 5`).
- **Remove when:** W4 is removed and the engine's FB is valid from
  key-down; otherwise keep (harmless).

### W6 — Engine detection (classic vs PS 3.0)
- **What:** `ps_engine_classic()` checks for the `psccF` export; picks the
  `GetPSDisp` argument layout and adjusts diagnostics.
- **Why:** both engines report version 211; the export is the only
  reliable difference. Needed for the classic-engine bench DLL.
- **Where:** `src/wire/wdspcalls.cpp/.h`, `src/ps/PsFsm.cpp`.
- **Remove when:** the classic-engine option is dropped for good.

## Not workarounds (kept deliberately)

- **Reset is pushed through the engine** (`PsFsm::beginClear`,
  `PsCalcThread::pumpReset`). `pscc()` acts on a reset only while runcal is 1
  and samples arrive, so Lyra keeps runcal on and feeds silent blocks until
  state 0. Used for Reset, Off, arming and a TX band change. On HL2 a
  half-finished calculation waits for the next key-down, then clears in about
  45 ms. Never write runcal 0 before the reset has been taken.

- **BPF bypass during PS on Orion MkII/Saturn boards** (beta 3) — matches
  Thetis "BPF ByPass on PS". Permanent behaviour.
- **PS feedback input choice** (betas 2–3) — operator feature, as in
  Thetis/deskHPSDR. Permanent.
- **`[PS]` diagnostic log** — tooling; keep.

## Watching upstream

- **TAPR issue #10** (open): `PS_NF_MAG_PREFILT_YMAX` 1.8 discards all
  low-level points on radios that need more than 1.8× correction (ANAN
  G2E report); PS never calibrates. **Not applied in Lyra.** If a tester's
  PS never engages (cal count stays 0, info[1] fit failures), compare
  with that report before patching.
- **TAPR issue #8** (open): CloseChannel use-after-free with a live flush
  thread. Not PS-specific; check if Lyra ever closes channels while
  flushing.
