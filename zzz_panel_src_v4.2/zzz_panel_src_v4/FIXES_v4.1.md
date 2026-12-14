# v4.1 Fix Pack — compile errors + Unhittable + button-free Auto Dialogues

Applies on top of `zzz_panel_src_v4`. If your local copy has your own UI
edits, apply the per-file patches below (all of them are small and
localized); otherwise just drop the full v4.1 files in.

---

## A) Build errors (all three error classes from your log)

### A1. icon_cache.h — WIC identifiers undeclared (C2065 x40)
Cause: the header used WIC (`IWICImagingFactory`, `CLSID_WICImagingFactory`,
`WICDecodeMetadataCacheOnLoad`, `IWICBitmapDecoder`, `IWICBitmapFrameDecode`,
`IWICBitmapSource`, `GUID_WICPixelFormat32bppRGBA`, `WICConvertBitmapSource`)
but never included the header that declares them.

Fix — in `icon_cache.h`, right after `#include <windows.h>` add:

```cpp
#include <wincodec.h>   // WIC PNG loader (all IWIC* / GUID_WIC* symbols)

#ifdef _MSC_VER
#pragma comment(lib, "windowscodecs.lib") // already also linked in CMakeLists
#endif
```

### A2. C2712 "Cannot use __try in functions that require object unwinding"
MSVC cannot mix SEH (`__try/__except`) with C++ locals that have
destructors (`std::string`, `std::vector`, `std::lock_guard`, ...) in the
SAME function. Rule used everywhere in v4.1: the `__try` block moves into
a small helper that only touches PODs/raw pointers; the object-holding
caller stays outside SEH.

Fixed sites (your exact error lines):

| File:line (v4) | Function | Fix |
|---|---|---|
| dex_explorer.cpp:77  | `ReadCStr` | new POD helper `ReadCStrRaw(p, out, maxLen)` does the guarded copy; `std::string` built outside |
| dex_explorer.cpp:344 | `RebuildSceneTree` | new helper `TryFindAllGOs()` (POD struct `{arr, faulted}`) wraps `GetType`+`FindObjectsOfTypeAll`; the `push_back` loop is outside SEH |
| dex_explorer.cpp:432 | `InspectSelectedObject` | `TryGetComponents()` + `TryGetBehaviourEnabled()` helpers |
| dex_explorer.cpp:525 | `OnMainThreadTick` | `TryMakeIl2CppStr()` (used by SetName+SetTag) + `TryInstantiateGO()` |
| hooks.cpp:1591       | `RestoreOriginalUidView` | `TryWriteUidTextRaw()` helper; `std::wstring` stays in the caller |

All of these already exist in the v4.1 files — copy them or port the same
pattern.

---

## B) UNHITTABLE — your clarification implemented

You said: unhittable = "preventing attacks from hitting me, something
about onhit", and that it is NOT the invincible thing. So it is now its
own toggle, separate from God Mode:

- New config: `unhittable` (menu.h) — "Unhittable (attacks can't hit me)"
  in the Player/Combat tab, saved/loaded like the rest.
- God Mode stays what it was: the game's `SetLocalAvatarInvincible` flag
  + scripted HP-drain block. Unhittable does NOT touch that flag.

Where hits are blocked (5 gates — restore of the old "onhit" behavior,
but strictly target-gated so enemies stay hittable):

```cpp
// hkCombatResolveHit  (OGBEGJDPEFG::BIGIAFLOEOC — hit RESOLUTION layer)
if (g_cfg.unhittable && IsPlayerEntity(target)) return;

// hkAjhnApplyHit / hkAjhnApplyHitAdv  (AJHNCLKBPII layers)
if (g_cfg.unhittable && IsPlayerEntity(target)) return;

// hkOnBeingHit / hkBeHit  (FGMEMAHOLPB::IKAEHCJEGFG / GNDDKFAPJOH —
// the exact function your old menu blocked)
if (g_cfg.unhittable && IsPlayerPropsPtr(props)) return;   // or isMe
```

Because the gate is on the VICTIM (target == local player), hits where
YOU are the attacker still resolve normally — enemies take damage,
stagger, knockback. This is why the old "both sides can't hit" bug can't
come back: your own hits have `target != player`.

---

## C) AUTO DIALOGUES — trigger the skip directly, no button needed

You said: "should trigger the skip even if the button didn't exist".
v4 called button handlers and toggled AUTO once per process (and a plain
TOGGLE can flip your own setting the wrong way). v4.1 drives the game's
internal routines directly — three independent drivers:

1. **Instant text (the "skip" itself)** — new hook on
   `TypeTextComponent::Update` (0x1B145520). When Auto Dialogues (or Auto
   Skip) is on and the component says `IsSkippable()` (0x1B145E50) — i.e.
   it's a dialogue line, not a fixed UI label — we call the game's own
   `TypeTextComponent::SkipTypeText()` (0x1B145C30). The current line
   completes instantly even if no skip button exists on screen.
2. **AUTO on, once per dialogue session** — now uses
   `OnClickChangeAutoPlayStateFromOutside()` (0x1D3997F0), the game's
   public "set auto-play from outside the UI" entry (no button required).
   Session is detected by controller instance change, so every new
   conversation re-enables it (the v4 static flag never reset — one
   reason it "did nothing" after the first dialogue).
3. **Internal auto-advance taps** — every 350 ms we call
   `OnClickTalkUI(true)`. `isAutoClick=true` is exactly what the game's
   own AUTO mode passes internally, so this is the game's own next-line
   routine, not a click simulation.

Auto Skip (the other toggle) still calls `OnClickSkipUI` /
`StartSkipChat` / `SkipStoryPlay` directly every 150-900 ms.

New offsets in offsets.h:

```cpp
constexpr uintptr_t RVA_Galgame_AutoPlayOutside   = 0x1D3997F0; // OnClickChangeAutoPlayStateFromOutside()
constexpr uintptr_t RVA_TypeText_Update           = 0x1B145520; // TypeTextComponent::Update
constexpr uintptr_t RVA_TypeText_IsSkippable      = 0x1B145E50; // TypeTextComponent::IsSkippable
```

New hook installation in `Hooks::Init()`:

```cpp
SafeHook(Offsets::RVA_TypeText_Update, (void*)hkTypeTextUpdate, (void**)&oTypeTextUpdate);
```

---

## Files changed (v4 -> v4.1)

| File | Change |
|---|---|
| icon_cache.h | + `#include <wincodec.h>` (+ pragma comment lib) |
| dex_explorer.cpp | 5 C2712 helpers: `ReadCStrRaw`, `TryFindAllGOs`, `TryGetComponents`, `TryGetBehaviourEnabled`, `TryInstantiateGO`, `TryMakeIl2CppStr`; all `__try` blocks in object-holding functions replaced by calls to them |
| hooks.cpp | C2712 fix (`TryWriteUidTextRaw`); 5 unhittable gates; `hkTypeTextUpdate` + rewritten `hkGalgameUpdate` (session-tracked AUTO + FromOutside); new hook install |
| offsets.h | +3 RVAs (AutoPlayOutside, TypeText_Update, TypeText_IsSkippable) |
| menu.h / menu.cpp | + `unhittable` toggle (Player/Combat), config save/load |
| README.md | feature notes + RVA table updated |
| stubcheck/wincodec.h | stub for the Linux syntax check only (not shipped) |

Nothing else moved — all other v4 features are untouched, so your local
UI tweaks (if any) stay compatible.
