# ZZZ Panel — v4.2 Change Log (2026-12-13)

Base: v4.1. This is a **drop-in replacement of the whole source folder** —
do NOT merge files into an older folder (that's what produced the WIC/C2712
build errors: a stale `icon_cache.h` without `#include <wincodec.h>` and an
older `dex_explorer.cpp` with `__try` in unwinding functions).

## Build-error fixes (the pasted compile log)

| Error | Root cause | Fix |
|---|---|---|
| `icon_cache.h(53): IWICImagingFactory undeclared` (×100) | your local `icon_cache.h` is the OLD copy without the WIC include block | use the v4.2 `icon_cache.h` (has `#include <wincodec.h>` + `#pragma comment(lib, "windowscodecs.lib")`; CMake already links `windowscodecs`) |
| `dex_explorer.cpp(77/344/432/525): C2712 cannot use __try` | old `dex_explorer.cpp` mixed `__try` with C++ objects needing unwinding | v4.2 keeps all SEH in POD-only helper functions; `BuildFakeComponentType` now uses a static buffer instead of `new[]` inside `__try` |

## WRONG OFFSETS CAUGHT (IDA verification, 2026-12-13)

Two v4.1 offsets were verified **wrong** via IDA `lookup_funcs` and are
disabled (zeroed in `offsets.h` — `SafeHook` skips them):

- `RVA_AvatarData_Ctor` 0x17A253C0 → actually `OMAEGAOCBAK$$GetPropertyFinalValue`.
  Hooking it as a ctor corrupted avatar data (item 3 regression source).
- `RVA_SkinRsp_Patch` 0x189817B0 → "Not a function" (closure was inlined/moved).

Verified CORRECT in the same pass:
- `0x1D3997F0` = `UIGalgamePageController$$OnClickChangeAutoPlayStateFromOutside`
- `0x1510FF50` = `HackControllableSubsystem$$SwitchToControllableManually`
- `0x202E7B70` = `UnityEngine_Transform$$get_eulerAngles`
- `0x1B79B040` = `UIPlayerSkinSwitchWidgetController$$OnClickPreviewOrSwitchSkin`

## Item fixes

- **18 UID Changer**: `ApplyCustomUidToView`/`RestoreOriginalUidView` now write
  through the object's **real vtable slot 0x350** (the verified path from the
  build where UID worked). The v4.1 attempt called the base
  `UnityEngine.UI.Text::set_text` RVA directly — on the derived text component
  the profile view actually uses, that call goes to the wrong function and the
  `__try` swallowed the fault, so the UID never updated. Restore-on-off now:
  write cached original back → call `UpdateVersionInfo` so the game re-renders
  the true UID → clear the cache (re-captured next time from
  `GetShownUidText`).
- **17a**: all three transform channels (Position/Rotation/Scale) are
  live-refreshed every game tick; the readback pauses while you are dragging
  (no more fight between the inspector and the game); after a write the
  transform is re-read so the inspector shows Unity's normalized euler angles.
- **17b**: `hkWndProc` feeds ImGui whenever the main panel **or** Dex Explorer
  is visible — Dex stays interactive with the main panel closed.
- **17c**: explicit `WantCaptureMouse`/`WantTextInput` message blocking —
  clicks inside menus/Dex no longer fall through into the game (the ImGui
  win32 handler returns 0 for button events, so the old gate never consumed
  them).
- **17d**: `UpdateCursorVisibility()` — cursor auto-shows + clip released
  whenever any of our windows is open (no Alt), restored when closed. Uses
  `GetCursorInfo` so the `ShowCursor` counter stays bounded.
- **17e + 17g (same root cause)**: `WalkChildren` linked
  `nodes.size()-1` even when `BuildNode` silently skipped a child (null
  transform), attaching the same node to 2–4 parents. Duplicate node IDs are
  exactly what triggers ImGui's "Programmer error: N visible items with
  conflicting ID" tooltip (the "error 2") and the 2–4x duplicated context
  menus. Fixed: link only when the last-built node IS the child
  (`nodes[idx].go == cgo`), GO-pointer dedupe set during rebuild, and a
  per-frame `lastDrawn` stamp so a node can never be submitted twice in one
  frame.
- **17f**: Ctrl-click toggles selection, Shift-click selects the visible
  range from the anchor, plain click selects one. Selection count shown.
- **8 Fly/Noclip (ESC clue)**: the ESC menu stops the drift because the game
  freezes the local avatar's per-entity tick. `hkGetEntityTimeScale` now
  returns 0 for the local avatar while noclip is on — same pause path, so
  gravity/motor/ground-snap stop fighting our transform writes.
- **9 Freeze/Dump**: "Freeze Enemies" toggle removed from the World tab.
  The Fun tab's **"Dump Enemies (freeze + list)"** button freezes movement
  AND attacks (behavior-tree update + entity timescale + fighter set_position)
  and lists everything; **Unfreeze** restores them.
- **3 Unlock Agents**: the corrupting ctor hook is disabled; unlocking now
  relies on the verified `OGILPMBLOPO` manager checks + role-select list
  patching only.

## Preserved (regression-checked)

Auto Dialogue drivers (TypeText skip, Galgame auto-advance/skip, ChatPlus /
MainCity StartSkipChat), God Mode (SetLocalAvatarInvincible), Unhittable
(onHit layer block — separate from god mode), Auto Parry/Dodge triggers,
Element Changer (hit-info field + variant map), Mob Vacuum, Kill Aura,
Instant Win, No Sprint Cooldown (endurance), Transform/Spawn
(SwitchToControllableManually), Teleport-to-Quest, FPS/FOV/Speed, multi-hit.

## Build

```
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Drop your PNG icons into `icons/` next to the DLL (player.png, camera.png, …).
