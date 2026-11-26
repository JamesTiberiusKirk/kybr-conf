# kybr-conf

Everything keyboard-related: ZMK firmware per keyboard, a host-side client, and remaps.
Moved here from the old `corne-conf` repo on 2026-11-26 (history kept via `git subtree`, under `corne/`).
This file is the context handover from that session; the rest of its context is in this project's Claude memory (Fraedi plan link, Charybdis notes, BT 2M PHY fix, RGB indicators).

## Layout

- `corne/` — Corne (nice!nano v2 + nice!view, ZMK v0.3). Firmware only.
  - `config/` — `corne.keymap`, `corne.conf`, `west.yml` (west `self.path: config`).
  - `src/layer_ble_service.c`, `Kconfig`, `dts/` — custom BLE GATT service publishing the active layer (central only).
  - `build.sh` / `build` — Docker builds (`zmkfirmware/zmk-build-arm:stable`) → `firmware/corne_{left,right}.uf2`. `build` adds Studio over USB on the left.
  - `flash` — waits for the `NICENANO` drive (double-tap reset), identifies the half by serial (`.flash-sides`), copies the uf2.
  - `zmk/ zephyr/ modules/ build-out/ .west/ firmware/` — local west workspace, gitignored.
- `charybdis/` — not created yet (see below).
- `host/` — Go client (`cornd` daemon, `cornectl` CLI) reading the layer service over BlueZ. Root `go.mod`. Config: `~/.config/corned/config.yaml` (`device_name`). Still Corne-named; goal is to make it work with any keyboard. `make install` from the root.
- `remaps/` — planned: remaps for built-in keyboards (e.g. the laptop's).
- `.github/workflows/corne.yml` — ZMK `build-user-config` with `config_path: corne/config`, `build_matrix_path: corne/build.yaml`. Add one workflow per keyboard.

## Charybdis 4x6 (AliExpress, wireless, per-key RGB)

- Runs ZMK; BLE/USB name `XI-MK1_2`, USB `1d50:615e`.
- Firmware source: https://github.com/Vzhao-L/zmk-for-charybdis (fork of HeeTuic/zmk-for-charybdis). ZMK v0.3, `nice_nano_v2`, shield `charybdis_left/right`, PMW3610 driver from `DoctorWangWang/zmk-pmw3610-driver`. Already has `CONFIG_BT_CTLR_PHY_2M=n`.
- **Right half (trackball) is the central.** Only it does USB HID and ZMK Studio over USB (`/dev/ttyACM0`, group `uucp`). Left half over USB = charge only (0 interfaces).
- Studio locking is off (no `&studio_unlock` needed).
- Stock keymap: layer 0 base; purple left thumb = `&to 1` (toggle, not hold), on layer 1 it's `&to 0`.
  Layer 1: F = `BT_NXT`, **G = `BT_CLR`**, Z/X/C/V = RGB bri−/bri+/effect/toggle. Base has no `.` (it's on layer 1); `{` sits there.
  Layers 2–10 are empty. No `&bootloader` key (the Mouse layer with it is commented out) — use the reset button, or add Bootloader per half via Studio.
- LEDs: 29 left + 27 right (per-key), driven as underglow (`zmk,underglow`) — no per-key control without a module like zmk-rgb-matrix.
- Trackball knobs (build-time only): `PMW3610_CPI` (400), `SNIPE_CPI` (200), `SCROLL_TICK` (70), orientation 90 + invert X, 125 Hz SW polling, `scroll-layers = <1>`, `snipe-layers`/`automouse-layer` unused.
- Gotcha: if BT "connected" but nothing types, the active BT slot is a different one (keyboard keeps advertising). Cycle with layer 1 → F.
- Before first flash: back up `CURRENT.UF2` from each half's `NICENANO` drive.

## Planned / open

- Create `charybdis/` from the Vzhao repo; reuse `corne/build.sh` + `flash` patterns (uf2 names differ).
- Port the merged layout (Corne base/Lower/Raise + number row, F-keys on Lower, Pointer layer, Mode = Lower+Raise) — spec lives in the Fraedi "Keyboard Upgrade Plan" page (#legends).
- RGB status indicators (layer, BT slot) — needs zmk-rgb-matrix.
- Layer BLE service: copy per keyboard for now; maybe a shared ZMK module later.
