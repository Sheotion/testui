# ZENLESS PANEL v4 — ZZZ mod menu (C++ / ImGui / DX11)

Self-contained DLL source. No external dependencies to clone —
ImGui 1.93 and MinHook 1.3.3 are bundled in `needing/`.

```
┌──────────────┬──────────────────────────────┐   ┌─────────────────────┐
│ PLAYER       │  content pane …              │   │  DEX EXPLORER       │
│ WORLD        │                              │   │  (own window: icon  │
│ VISUALS      │                              │   │  toolbar + Refresh, │
│ FUN          │                              │   │  filter box,        │
│ EXPLORER     │                              │   │  hierarchy tree,    │
│ SETTINGS     │                              │   │  property grid)     │
└──────────────┴──────────────────────────────┘   └─────────────────────┘
   main panel (rect rail: icon + name)              NOT part of the panel
```

## v4 changes (this build)

1. **DEX Explorer rewritten** — no longer depends on `il2cpp_*` exports
   (ZZZ strips them — that's why v3 detected nothing). It now reads class
   names, fields, types and offsets straight from the game's custom
   Il2CppClass pool (layout from the v11 runtime dump) and builds the
   scene tree from the local avatar root + `Resources.FindObjectsOfTypeAll`.
   Roblox-Dex-style UI: icon toolbar with a real **Refresh** button,
   filter box, tree with per-node icons + active checkboxes, two-column
   properties grid, component field editing, 3D gizmo, teleport/clone/
   destroy/rename, auto-refresh.
2. **PNG icons** — drop PNGs into `icons/` next to the DLL (see
   `icons/README.txt` for names). Vector icons are the fallback.
3. **Menu open/close fixed** — the INSERT key was handled twice
   (WndProc + hotkey poll) causing close-then-open flapping. Single
   edge-detector now; feature hotkeys pause while you type in a field.
4. **Scripts section removed** (replaced by the Explorer section).
5. **God mode / auto dodge** — now uses the game's own
   `SetLocalAvatarInvincible` (local avatar ONLY). The combat pipeline is
   never blocked, so enemies stay fully hittable. Scripted HP drains on
   the player are still blocked per-entity.
6. **Auto dialogues (v4.1)** — button-free by design: (a) hooks
   `TypeTextComponent::Update` and calls the game's own `SkipTypeText()`
   (gated by `IsSkippable`) so every dialogue line completes instantly;
   (b) once per dialogue session calls
   `OnClickChangeAutoPlayStateFromOutside()` — the game's public "set
   AUTO from outside the UI" entry; (c) every 350ms taps
   `OnClickTalkUI(true)` — the game's INTERNAL auto-advance (the same
   call the AUTO mode itself makes). Auto Skip still calls
   `OnClickSkipUI`/`StartSkipChat` directly. None of these need the
   on-screen buttons to exist.
6b. **Unhittable (v4.1, new toggle)** — the OLD "onhit" behavior, kept
   SEPARATE from god mode: hits whose target is the local player are
   swallowed in the whole pipeline (`OGBEGJDPEFG::BIGIAFLOEOC`,
   `AJHNCLKBPII::NONMCHCKNPL`/`FHBCEDBPPBN`, `FGMEMAHOLPB::
   IKAEHCJEGFG`/`GNDDKFAPJOH`) — attacks whiff (no damage, stagger,
   knockback or hit-flash). Hits on enemies pass through untouched.
   God mode (invincible flag) remains its own toggle.
7. **Unlock outfits** — the equip response callback is patched to
   retcode 0 so the game applies the skin client-side; `SwitchToSkin` is
   captured/applied locally, and "Wear Skin ID in battle" forces the skin
   through the `InLevelAvatarDataItem` ctor hook.
8. **No sprint cooldown** — blocks endurance drain (props 25 & 569) for
   the whole player camp + keeps the endurance state machine at
   `EnduranceFull`.
9. **Speed changer** — the physics-move state embeds an EntityHandle
   (not a plain pointer); the player state is now found by scanning the
   handle region, and dt multiplication + transform amplification both
   engage. Fly gravity zeroing also goes through this fixed path.
10. **Fly / noclip** — gravity + velocity zeroed through the fixed
    EntityHandle match, and the fighter's own `set_Position` re-assert
    (ground snap) is blocked while flying.
11. **Freeze enemies** — position pin + entity timescale 0 + AI off +
    behavior trees stopped (full stop).
12. **Mob vacuum / kill aura** — tracked entities + per-interval teleport
    & HP drain (MaxHP-scaled); the monster list also falls back to live
    battle entities when the DB was never queried.
13. **Transform to enemy** — uses the game's public
    `SwitchToControllableManually` / `ExitControllableManually` (proper
    camera + input + UI transition), fallback to the old call.
14. **Element changer** — damage-type, special text, variant element,
    FFP getter, variant getters, apply-attr + hitInfo writes (all sides),
    plus per-frame element property forcing (accumulation ratio,
    matching damage ratio, anomaly power).
15. **UID changer** — the original UID is remembered and written back to
    the profile view the moment you turn the toggle off.

## Sections & features

- **Player** — God Mode, Invisible, Auto Parry, Auto Dodge, Multi Hit
  (+count), No Sprint CD, Infinite Assist, Speed, Element Changer (12
  elements), Noclip (speed + alt speed + hotkeys), Character Modifier
  (Lv60/T6/S12/Unlock Agents/Unlock Outfits + Wear Skin ID), Attack Pack
  (Dmg Mult, One-Shot, Instant SP, Instant Ult, Always Stun).
- **World** — Game Speed, Dumb/Freeze Enemies, Enemies Fight Each Other,
  Mob Vacuum (dist+interval), Kill Aura (range), Auto Skip (Cutscenes/
  Cosmic), Auto Dialogues (game AUTO + next-line), Instant Win (button +
  hotkey).
- **Visuals** — FPS Unlock/Target, UID Changer, FOV Changer.
- **Fun** — Monster DB query (with live-entity fallback) / spawn /
  transform (manual possess API) + trigger attack; Teleport to Quest.
- **Explorer** — open/dock/width/auto-refresh controls for the DEX
  Explorer window.
- **Settings** — panel config, save/reload, master hotkey (INSERT toggle,
  END unloads the DLL).

## Build

CMake + MSVC (VS 2022, x64):

```
cmake -B build -A x64
cmake --build build --config Release
```

Output: `build/Release/zzz_panel.dll` (static CRT /MT).

Place the DLL next to the game, inject it, INSERT toggles the menu,
END unloads. `icons/` must sit next to the DLL for PNG icons
(see `icons/README.txt`).

Config saved to `zzz_menu_config.json` (game cwd) on unload, loaded on init.

## Offset sources

All RVAs in `offsets.h` are dump-verified against build
`PE_TS_0x6AF9C756` (GameAssembly hash 1b13bb30…). New v4 RVAs were
resolved from the token→RVA map (500k methods) of the v11 runtime dump:

| Feature | Method | RVA |
|---|---|---|
| Auto dialogue | UIGalgamePageController::Update | 0x1D395270 |
| Dialogue next | OnClickTalkUI(bool) | 0x1D399B60 |
| AUTO toggle | OnClickChangeAutoPlayState | 0x1D399010 |
| AUTO from outside (v4.1) | OnClickChangeAutoPlayStateFromOutside | 0x1D3997F0 |
| Typewriter tick (v4.1) | TypeTextComponent::Update | 0x1B145520 |
| Typewriter gate (v4.1) | TypeTextComponent::IsSkippable | 0x1B145E50 |
| Typewriter skip | TypeTextComponent::SkipTypeText | 0x1B145C30 |
| SKIP button | OnClickSkipUI | 0x1D39A420 |
| Possess | SwitchToControllableManually | 0x1510FF50 |
| Exit possess | ExitControllableManually | 0x1510FFB0 |
| Skin rsp patch | <OnClickPreviewOrSwitchSkin>b__0(rsp) | 0x189817B0 |
| Skin ctrl capture | OnRefreshPlayerSkinSwitchTab | 0x1B799F30 |
| DEX type | System.Object::GetType | 0x1F322D30 |
| DEX find-all | Resources::FindObjectsOfTypeAll | 0x2060C3C0 |
| DEX components | GameObject::GetComponents(Type) | 0x203F50F0 |
| DEX go | Component::get_gameObject | 0x1FF5E110 |

If the game updates (PE timestamp changes), re-derive offsets from a new
dump — the class-layout constants (field name/type/offset decryptors in
`dex_explorer.cpp`) are metadata-level and shift with the build.
