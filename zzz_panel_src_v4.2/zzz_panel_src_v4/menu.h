#pragma once
#include <windows.h>
#include <string>
#include <vector>

// ============================================================
// HotkeyConfig — Bindable hotkey with hold-to-enable vs press-to-toggle
// ============================================================
struct HotkeyConfig {
    int  vk        = 0;          // Virtual key code, 0 = unbound
    bool hold_mode = true;       // true = active only while key held, false = press toggles
    bool state     = false;      // Current logical on/off (used in toggle mode)
    bool waiting   = false;      // true while in bind-capture mode

    // Poll this every frame from the Present hook
    // Returns true if the feature should be ACTIVE this frame
    bool IsActive() const {
        if (vk == 0) return false;
        bool held = (GetAsyncKeyState(vk) & 0x8000) != 0;
        if (hold_mode) return held;
        return state;
    }
    // Call every frame; flips `state` on the key-down edge in toggle mode
    void PollEdge() {
        if (vk == 0 || hold_mode) return;
        bool pressed = (GetAsyncKeyState(vk) & 0x0001) != 0;
        if (pressed) state = !state;
    }
};

// ============================================================
// EntityEntry — one live scene entity detected during scan
// ============================================================
struct EntityEntry {
    int         monster_id = 0;
    std::string name;
    uintptr_t   address = 0;
    std::string type;                       // "Enemy" / "Boss" / "NPC"
    std::vector<std::string> attack_names;  // Detected attack/skill keys on spawned entity
};

// ============================================================
// MenuConfig — Full mod-menu state (one instance, persisted as JSON)
// ============================================================
struct MenuConfig {
    bool show_menu = true;

    // ======== PLAYER ========
    bool god_mode       = false;
    bool invisible      = false;
    bool auto_parry     = false;
    bool auto_dodge     = false;
    bool unhittable     = false;   // OnHit-level block: attacks aimed at ME never land
                                   // (whiff, no stagger/knockback). NOT the invincible
                                   // flag — enemies stay fully hittable.
    bool multi_hit      = false;
    int  multi_hit_count= 3;
    bool no_sprint_cd   = false;
    bool infinite_assist= false;

    bool  player_speed_en   = false;
    float player_speed      = 1.5f;

    bool element_changer    = false;
    int  selected_element   = 0;    // 0..11

    // Noclip
    bool  noclip            = false;
    float noclip_speed      = 12.0f;
    bool  noclip_use_alt    = false;
    float noclip_alt_speed  = 30.0f;
    HotkeyConfig noclip_hotkey;
    HotkeyConfig noclip_alt_hk;

    // Character Modifier
    bool force_lv60_passive6= false;
    bool force_talent6      = false;
    bool force_skill_lv12   = false;
    bool unlock_all_agents  = false;
    bool unlock_all_skins   = false;

    // Attack Modifier Pack
    bool  dmg_mult_enabled  = false;
    float dmg_multiplier    = 5.0f;
    bool  one_shot_kill     = false;
    bool  instant_sp        = false;
    bool  instant_ult       = false;
    bool  always_stun       = false;

    // ======== WORLD ========
    bool  game_speed_en     = false;
    float game_speed        = 1.5f;
    bool  dumb_enemies      = false;
    bool  freeze_enemies    = false;
    bool  enemies_fight_each_other = false;

    bool  auto_skip         = false;
    bool  skip_cutscenes    = true;
    bool  skip_cosmic       = true;
    bool  auto_dialogues    = false;

    bool  mob_vacuum        = false;
    float mob_vacuum_iv     = 0.5f;
    float mob_vacuum_dist   = 10.0f;
    bool  kill_aura         = false;
    float kill_aura_range   = 25.0f;
    HotkeyConfig instant_win_hk;      // fire-and-forget button/hotkey
    bool  instant_win_trig  = false;

    // ======== VISUALS ========
    bool fps_unlock         = true;
    int  target_fps         = 144;
    bool uid_changer        = false;
    char custom_uid[32]     = "1000000001";
    bool fov_changer        = false;
    float target_fov        = 75.0f;

    // ======== FUN ========
    bool  fun_scan_trigger       = false;
    bool  fun_scan_in_progress   = false;
    char  fun_search_filter[64]  = "";
    int   fun_selected_entity    = 0;
    bool  fun_spawn_only_trigger = false;
    bool  fun_transform_trigger  = false;
    int   fun_selected_attack    = 0;
    bool  fun_trigger_attack     = false;
    bool  fun_transform_active   = false;

    bool  tpq_enabled           = false;
    HotkeyConfig tpq_hotkey;

    // ======== SETTINGS ========
    bool  save_on_exit     = true;
    char  config_note[64]  = "";
    HotkeyConfig menu_hk;            // master menu toggle hotkey (default INSERT, toggle)

    // ======== DEX EXPLORER (own window) ========
    bool  show_dex_explorer     = false;
    bool  explorer_dock_right   = true;   // pin to right edge of screen
    float explorer_width        = 430.0f;
    float dex_auto_refresh      = 5.0f;   // seconds; 0 = manual refresh only

    // ======== OUTFITS (battle skin override) ========
    int   forced_skin_id  = 0;            // 0 = off; worn in battle via InLevelAvatarDataItem ctor hook

    // Serialize to/from JSON file (best-effort; missing fields keep defaults)
    bool Save(const char* path) const;
    bool Load(const char* path);
};

extern MenuConfig g_cfg;

// Global live entity list (populated by hooks.cpp scan)
extern std::vector<EntityEntry> g_entities;

namespace Menu {
    void Render();               // main menu window (left rail + content)

}
