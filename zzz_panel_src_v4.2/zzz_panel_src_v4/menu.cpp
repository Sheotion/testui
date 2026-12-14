#include "menu.h"
#include "theme.h"
#include "dexui.h"
#include "offsets.h"
#include "imgui.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>

MenuConfig g_cfg;
std::vector<EntityEntry> g_entities;

// ============================================================
// Element list (shared)
// ============================================================
static const char* ELEMENT_NAMES[] = {
    "Physical", "Fire", "Ice", "Electric", "Wind", "Ether",
    "Lumen", "FrostFire (Miyabi)", "Ether Auric Ink (Yixuan)",
    "Honed Edge (Shunguang)", "Sunbringer Fire", "ZhenZhen Assault"
};

// ============================================================
// HotkeyWidget — bind + hold/toggle selector (DEX-styled)
// ============================================================
static void HotkeyWidget(const char* label, HotkeyConfig& hk) {
    char key_name[48];
    DexUI::KeyName(hk.vk, key_name, sizeof(key_name));

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
    if (hk.waiting) {
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::Warn());
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.07f, 0.02f, 1.0f));
        if (ImGui::Button("[ press any key ]")) hk.waiting = true; // stays waiting
        ImGui::PopStyleColor(2);
    } else {
        ImGui::Button(key_name);
    }
    ImGui::PopStyleVar();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Click to bind — ESC clears the binding");
    ImGui::SameLine();

    if (hk.waiting) {
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) { hk.vk = 0; hk.waiting = false; }
        else {
            for (int vk = 0x08; vk <= 0xFE; ++vk) {
                if (vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON) continue;
                if (GetAsyncKeyState(vk) & 0x0001) { hk.vk = vk; hk.waiting = false; break; }
            }
        }
    }

    ImGui::TextDisabled("%s", label);
    ImGui::SameLine();
    bool hold = hk.hold_mode;
    if (ImGui::RadioButton("Hold##hkw", hold))  hk.hold_mode = true;
    ImGui::SameLine();
    if (ImGui::RadioButton("Toggle##hkw", !hold)) hk.hold_mode = false;
}

// ============================================================
// Config persistence — minimal JSON writer/parser (no deps)
// ============================================================
static const char* CONFIG_PATH = "zzz_menu_config.json";

// ---------- writer ----------
static void EscapeStr(const std::string& s, std::ostringstream& o) {
    o << '"';
    for (char c : s) {
        switch (c) {
            case '"':  o << "\\\""; break;
            case '\\': o << "\\\\"; break;
            case '\n': o << "\\n";  break;
            case '\r': o << "\\r";  break;
            case '\t': o << "\\t";  break;
            default:
                if ((unsigned char)c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o << b; }
                else o << c;
        }
    }
    o << '"';
}
static void B(const char* k, bool v, bool first, std::ostringstream& o)  { if (!first) o << ','; o << '"' << k << "\":" << (v ? "true" : "false"); }
static void I(const char* k, int v, bool first, std::ostringstream& o)   { if (!first) o << ','; o << '"' << k << "\":" << v; }
static void F(const char* k, float v, bool first, std::ostringstream& o) { if (!first) o << ','; o << '"' << k << "\":" << v; }
static void S(const char* k, const std::string& v, bool first, std::ostringstream& o) { if (!first) o << ','; o << '"' << k << "\":"; EscapeStr(v, o); }

static void H(const char* k, const HotkeyConfig& hk, bool first, std::ostringstream& o) {
    if (!first) o << ',';
    o << '"' << k << "\":{"; 
    o << "\"vk\":" << hk.vk << ",\"hold\":" << (hk.hold_mode ? "true" : "false");
    o << ",\"state\":" << (hk.state ? "true" : "false") << "}";
}

bool MenuConfig::Save(const char* path) const {
    if (!path) path = CONFIG_PATH;
    std::ostringstream o;
    o << '{';
    // basics
    B("show_menu", show_menu, true, o);
    // player
    B("god_mode", god_mode, false, o); B("invisible", invisible, false, o);
    B("auto_parry", auto_parry, false, o); B("auto_dodge", auto_dodge, false, o);
    B("unhittable", unhittable, false, o);
    B("multi_hit", multi_hit, false, o); I("multi_hit_count", multi_hit_count, false, o);
    B("no_sprint_cd", no_sprint_cd, false, o); B("infinite_assist", infinite_assist, false, o);
    B("player_speed_en", player_speed_en, false, o); F("player_speed", player_speed, false, o);
    B("element_changer", element_changer, false, o); I("selected_element", selected_element, false, o);
    B("noclip", noclip, false, o); F("noclip_speed", noclip_speed, false, o);
    B("noclip_use_alt", noclip_use_alt, false, o); F("noclip_alt_speed", noclip_alt_speed, false, o);
    B("force_lv60_passive6", force_lv60_passive6, false, o); B("force_talent6", force_talent6, false, o);
    B("force_skill_lv12", force_skill_lv12, false, o);
    B("unlock_all_agents", unlock_all_agents, false, o); B("unlock_all_skins", unlock_all_skins, false, o);
    B("dmg_mult_enabled", dmg_mult_enabled, false, o); F("dmg_multiplier", dmg_multiplier, false, o);
    B("one_shot_kill", one_shot_kill, false, o); B("instant_sp", instant_sp, false, o);
    B("instant_ult", instant_ult, false, o); B("always_stun", always_stun, false, o);
    // world
    B("game_speed_en", game_speed_en, false, o); F("game_speed", game_speed, false, o);
    B("dumb_enemies", dumb_enemies, false, o); B("freeze_enemies", freeze_enemies, false, o);
    B("enemies_fight_each_other", enemies_fight_each_other, false, o);
    B("auto_skip", auto_skip, false, o); B("skip_cutscenes", skip_cutscenes, false, o);
    B("skip_cosmic", skip_cosmic, false, o); B("auto_dialogues", auto_dialogues, false, o);
    B("mob_vacuum", mob_vacuum, false, o); F("mob_vacuum_iv", mob_vacuum_iv, false, o);
    F("mob_vacuum_dist", mob_vacuum_dist, false, o);
    B("kill_aura", kill_aura, false, o); F("kill_aura_range", kill_aura_range, false, o);
    // visuals
    B("fps_unlock", fps_unlock, false, o); I("target_fps", target_fps, false, o);
    B("uid_changer", uid_changer, false, o); S("custom_uid", custom_uid, false, o);
    B("fov_changer", fov_changer, false, o); F("target_fov", target_fov, false, o);
    // fun
    B("tpq_enabled", tpq_enabled, false, o);
    B("show_dex_explorer", show_dex_explorer, false, o);
    B("explorer_dock_right", explorer_dock_right, false, o); F("explorer_width", explorer_width, false, o);
    // settings
    B("save_on_exit", save_on_exit, false, o); S("config_note", config_note, false, o);
    // hotkeys
    H("hk_noclip", noclip_hotkey, false, o);
    H("hk_noclip_alt", noclip_alt_hk, false, o);
    H("hk_tpq", tpq_hotkey, false, o);
    H("hk_instant_win", instant_win_hk, false, o);
    H("hk_menu", menu_hk, false, o);
    o << '}';
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f << o.str();
    return true;
}

// ---------- parser (tiny recursive-descent JSON object scanner) ----------
namespace {
struct Json {
    const char* p = nullptr;
    void skip() { while (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r') ++p; }
    bool lit(const char* s) { size_t n = strlen(s); if (strncmp(p, s, n) == 0) { p += n; return true; } return false; }
    std::string str() { // expects at '"'
        std::string out;
        if (*p != '"') { // skip to next quote best-effort
            while (*p && *p != '"') ++p;
            if (!*p) return out;
        }
        ++p;
        while (*p && *p != '"') {
            if (*p == '\\' && p[1]) {
                switch (p[1]) {
                    case 'n': out += '\n'; break;  case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;  case '"': out += '"';  break;
                    case '\\': out += '\\'; break; case '/': out += '/';  break;
                    default: out += p[1];
                }
                p += 2;
            } else { out += *p++; }
        }
        if (*p == '"') ++p;
        return out;
    }
};
} // namespace

// apply key/value pair to config; returns true if consumed
static bool ApplyKV(MenuConfig& c, const std::string& k, const char*& vp) {
    Json j{vp};
    auto getB = [&]() { j.skip(); bool v = j.lit("true"); if (!v) j.lit("false"); return v; };
    auto getI = [&]() { j.skip(); return (int)strtol(j.p, (char**)&j.p, 10); };
    auto getF = [&]() { j.skip(); return strtof(j.p, (char**)&j.p); };
    auto getS = [&]() { j.skip(); return j.str(); };
    auto getH = [&](HotkeyConfig& hk) {
        j.skip(); ++j.p; // '{'
        while (*j.p && *j.p != '}') {
            j.skip();
            if (*j.p != '"') { ++j.p; continue; }
            ++j.p;
            std::string hk_key;
            while (*j.p && *j.p != '"') hk_key += *j.p++;
            ++j.p; j.skip(); ++j.p; // ':'
            if      (hk_key == "vk")    hk.vk        = getI();
            else if (hk_key == "hold") hk.hold_mode = getB();
            else if (hk_key == "state")hk.state     = getB();
            j.skip();
            if (*j.p == ',') ++j.p;
        }
        if (*j.p == '}') ++j.p;
    };

    if (k == "show_menu") c.show_menu = getB();
    else if (k == "god_mode") c.god_mode = getB();
    else if (k == "invisible") c.invisible = getB();
    else if (k == "auto_parry") c.auto_parry = getB();
    else if (k == "auto_dodge") c.auto_dodge = getB();
    else if (k == "unhittable") c.unhittable = getB();
    else if (k == "multi_hit") c.multi_hit = getB();
    else if (k == "multi_hit_count") c.multi_hit_count = getI();
    else if (k == "no_sprint_cd") c.no_sprint_cd = getB();
    else if (k == "infinite_assist") c.infinite_assist = getB();
    else if (k == "player_speed_en") c.player_speed_en = getB();
    else if (k == "player_speed") c.player_speed = getF();
    else if (k == "element_changer") c.element_changer = getB();
    else if (k == "selected_element") c.selected_element = getI();
    else if (k == "noclip") c.noclip = getB();
    else if (k == "noclip_speed") c.noclip_speed = getF();
    else if (k == "noclip_use_alt") c.noclip_use_alt = getB();
    else if (k == "noclip_alt_speed") c.noclip_alt_speed = getF();
    else if (k == "force_lv60_passive6") c.force_lv60_passive6 = getB();
    else if (k == "force_talent6") c.force_talent6 = getB();
    else if (k == "force_skill_lv12") c.force_skill_lv12 = getB();
    else if (k == "unlock_all_agents") c.unlock_all_agents = getB();
    else if (k == "unlock_all_skins") c.unlock_all_skins = getB();
    else if (k == "dmg_mult_enabled") c.dmg_mult_enabled = getB();
    else if (k == "dmg_multiplier") c.dmg_multiplier = getF();
    else if (k == "one_shot_kill") c.one_shot_kill = getB();
    else if (k == "instant_sp") c.instant_sp = getB();
    else if (k == "instant_ult") c.instant_ult = getB();
    else if (k == "always_stun") c.always_stun = getB();
    else if (k == "game_speed_en") c.game_speed_en = getB();
    else if (k == "game_speed") c.game_speed = getF();
    else if (k == "dumb_enemies") c.dumb_enemies = getB();
    else if (k == "freeze_enemies") c.freeze_enemies = getB();
    else if (k == "enemies_fight_each_other") c.enemies_fight_each_other = getB();
    else if (k == "auto_skip") c.auto_skip = getB();
    else if (k == "skip_cutscenes") c.skip_cutscenes = getB();
    else if (k == "skip_cosmic") c.skip_cosmic = getB();
    else if (k == "auto_dialogues") c.auto_dialogues = getB();
    else if (k == "mob_vacuum") c.mob_vacuum = getB();
    else if (k == "mob_vacuum_iv") c.mob_vacuum_iv = getF();
    else if (k == "mob_vacuum_dist") c.mob_vacuum_dist = getF();
    else if (k == "kill_aura") c.kill_aura = getB();
    else if (k == "kill_aura_range") c.kill_aura_range = getF();
    else if (k == "fps_unlock") c.fps_unlock = getB();
    else if (k == "target_fps") c.target_fps = getI();
    else if (k == "uid_changer") c.uid_changer = getB();
    else if (k == "custom_uid") { auto s = getS(); snprintf(c.custom_uid, sizeof(c.custom_uid), "%s", s.c_str()); }
    else if (k == "fov_changer") c.fov_changer = getB();
    else if (k == "target_fov") c.target_fov = getF();
    else if (k == "tpq_enabled") c.tpq_enabled = getB();
    else if (k == "show_dex_explorer") c.show_dex_explorer = getB();
    else if (k == "explorer_dock_right") c.explorer_dock_right = getB();
    else if (k == "explorer_width") c.explorer_width = getF();
    else if (k == "save_on_exit") c.save_on_exit = getB();
    else if (k == "config_note") { auto s = getS(); snprintf(c.config_note, sizeof(c.config_note), "%s", s.c_str()); }
    else if (k == "hk_noclip") getH(c.noclip_hotkey);
    else if (k == "hk_noclip_alt") getH(c.noclip_alt_hk);
    else if (k == "hk_tpq") getH(c.tpq_hotkey);
    else if (k == "hk_instant_win") getH(c.instant_win_hk);
    else if (k == "hk_menu") getH(c.menu_hk);
    else return false;
    vp = j.p;
    return true;
}

bool MenuConfig::Load(const char* path) {
    if (!path) path = CONFIG_PATH;
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::string txt((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    const char* p = txt.c_str();
    Json j{p};
    j.skip();
    if (*j.p != '{') return false;
    ++j.p;
    while (*j.p && *j.p != '}') {
        j.skip();
        if (*j.p != '"') { if (*j.p) ++j.p; continue; }
        ++j.p;
        std::string key;
        while (*j.p && *j.p != '"') key += *j.p++;
        ++j.p; j.skip(); ++j.p; // ':'
        ApplyKV(*this, key, j.p);
        j.skip();
        if (*j.p == ',') ++j.p;
    }
    return true;
}

// ============================================================
// (Menu open/close is handled in hooks.cpp PollHotkeys() — default
//  INSERT toggle. No duplicate handler here on purpose.)
// ============================================================

// ============================================================
// MAIN MENU WINDOW — Modern Dark Mode:
// Wide rectangular section rail with BIG pure-white vector icons
// (no dark inner boxes) + section names, smooth fade transitions,
// and animated toggle switches.
// ============================================================
static const char* SECTION_NAMES[] = {
    "Player",
    "World",
    "Visuals",
    "Fun",
    "Explorer",
    "Settings",
};
static const DexIcons::Type SECTION_ICONS[] = {
    DexIcons::Type::Player,
    DexIcons::Type::World,
    DexIcons::Type::Visuals,
    DexIcons::Type::Fun,
    DexIcons::Type::Hierarchy,
    DexIcons::Type::Settings,
};

void Menu::Render() {
    if (!g_cfg.show_menu) return;

    static int   section      = 0;
    static int   prevSection  = -1;
    static float contentAlpha = 1.0f;

    if (section != prevSection) {
        prevSection  = section;
        contentAlpha = 0.20f;
    }
    contentAlpha = DexUI::SmoothStep(contentAlpha, 1.0f, 16.0f);

    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowSize(ImVec2(980, 620), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(
        ImVec2(io.DisplaySize.x * 0.5f - 490.0f, io.DisplaySize.y * 0.5f - 310.0f),
        ImGuiCond_FirstUseEver
    );

    if (!ImGui::Begin("ZENLESS PANEL", &g_cfg.show_menu,
                      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar)) {
        ImGui::End();
        return;
    }

    float winH = ImGui::GetContentRegionAvail().y;

    // ---------- LEFT RECTANGULAR SECTION RAIL ----------
    section = DexUI::SectionRail(section, 6, SECTION_NAMES, SECTION_ICONS, "##rail", 196.0f, winH);

    ImGui::SameLine(0, 12);

    // ---------- CONTENT PANE (with smooth fade-in on tab switch) ----------
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, contentAlpha * ImGui::GetStyle().Alpha);
    ImGui::BeginChild("##content", ImVec2(0, winH), ImGuiChildFlags_Borders);

    switch (section) {
    // ========================================================
    case 0: DexUI::SectionHeader("Player", "Combat & Movement", DexIcons::Type::Player);
        ImGui::TextColored(Theme::Muted(), "Combat");
        ImGui::Separator();
        DexUI::ToggleSwitch("God Mode", &g_cfg.god_mode);      ImGui::SameLine(310);
        DexUI::ToggleSwitch("Invisible (AI ignores me)", &g_cfg.invisible);
        DexUI::ToggleSwitch("Auto Parry", &g_cfg.auto_parry);  ImGui::SameLine(310);
        DexUI::ToggleSwitch("Auto Dodge", &g_cfg.auto_dodge);
        DexUI::ToggleSwitch("Unhittable (attacks can't hit me)", &g_cfg.unhittable);
        ImGui::SameLine(); ImGui::TextDisabled("onhit block - separate from god mode");
        DexUI::ToggleSwitch("Multi Hit", &g_cfg.multi_hit);
        if (g_cfg.multi_hit) { ImGui::SameLine(310); ImGui::SetNextItemWidth(180); ImGui::SliderInt("Hits##mh", &g_cfg.multi_hit_count, 2, 20); }
        DexUI::ToggleSwitch("No Sprint Cooldown", &g_cfg.no_sprint_cd); ImGui::SameLine(310);
        DexUI::ToggleSwitch("Infinite Assist Points", &g_cfg.infinite_assist);

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Movement");
        ImGui::Separator();
        DexUI::ToggleSwitch("Speed Changer", &g_cfg.player_speed_en);
        if (g_cfg.player_speed_en) { ImGui::SameLine(310); ImGui::SetNextItemWidth(180); ImGui::SliderFloat("##pspd", &g_cfg.player_speed, 0.5f, 30.0f, "%.2fx"); }
        DexUI::ToggleSwitch("Element Changer", &g_cfg.element_changer);
        if (g_cfg.element_changer) { ImGui::SameLine(310); ImGui::SetNextItemWidth(240); ImGui::Combo("##el", &g_cfg.selected_element, ELEMENT_NAMES, IM_ARRAYSIZE(ELEMENT_NAMES)); }

        if (ImGui::CollapsingHeader("Noclip")) {
            DexUI::ToggleSwitch("Enable##nc", &g_cfg.noclip);
            ImGui::SetNextItemWidth(220); ImGui::SliderFloat("Speed##ncs", &g_cfg.noclip_speed, 1.0f, 80.0f, "%.1f m/s");
            HotkeyWidget("noclip hotkey", g_cfg.noclip_hotkey);
            DexUI::ToggleSwitch("Use Alt Speed##nas", &g_cfg.noclip_use_alt);
            if (g_cfg.noclip_use_alt) {
                ImGui::SetNextItemWidth(220); ImGui::SliderFloat("Alt##nca", &g_cfg.noclip_alt_speed, 1.0f, 150.0f, "%.1f m/s");
                HotkeyWidget("alt-speed hotkey", g_cfg.noclip_alt_hk);
            }
        }

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Character Modifier");
        ImGui::Separator();
        DexUI::ToggleSwitch("Force Lv.60 + Passive 6", &g_cfg.force_lv60_passive6); ImGui::SameLine(310);
        DexUI::ToggleSwitch("Force Talent 6", &g_cfg.force_talent6);
        DexUI::ToggleSwitch("Force Skill Lv.12", &g_cfg.force_skill_lv12);
        DexUI::ToggleSwitch("Unlock All Agents", &g_cfg.unlock_all_agents); ImGui::SameLine(310);
        DexUI::ToggleSwitch("Unlock All Outfits", &g_cfg.unlock_all_skins);
        if (g_cfg.unlock_all_skins) {
            ImGui::SetNextItemWidth(160);
            ImGui::InputInt("Wear Skin ID in battle##skin", &g_cfg.forced_skin_id, 0, 0);
            ImGui::SameLine();
            ImGui::TextDisabled("0 = keep equipped");
        }

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Attack Modifier Pack");
        ImGui::Separator();
        DexUI::ToggleSwitch("Damage Multiplier##dm", &g_cfg.dmg_mult_enabled);
        if (g_cfg.dmg_mult_enabled) { ImGui::SameLine(310); ImGui::SetNextItemWidth(180); ImGui::SliderFloat("##dmv", &g_cfg.dmg_multiplier, 1.0f, 100.0f, "%.1fx"); }
        DexUI::ToggleSwitch("One-Shot Kill (execute)", &g_cfg.one_shot_kill);
        DexUI::ToggleSwitch("Instant Special Energy", &g_cfg.instant_sp); ImGui::SameLine(310);
        DexUI::ToggleSwitch("Instant Ultimate", &g_cfg.instant_ult);
        DexUI::ToggleSwitch("Always Stun / Daze", &g_cfg.always_stun);
        break;

    // ========================================================
    case 1: DexUI::SectionHeader("World", "Simulation & Pacing", DexIcons::Type::World);
        ImGui::TextColored(Theme::Muted(), "Time");
        ImGui::Separator();
        DexUI::ToggleSwitch("Game Speed", &g_cfg.game_speed_en);
        if (g_cfg.game_speed_en) { ImGui::SameLine(310); ImGui::SetNextItemWidth(200); ImGui::SliderFloat("##gs", &g_cfg.game_speed, 0.05f, 10.0f, "%.2fx"); }
        DexUI::ToggleSwitch("FPS Unlock", &g_cfg.fps_unlock);
        if (g_cfg.fps_unlock) { ImGui::SameLine(310); ImGui::SetNextItemWidth(200); ImGui::SliderInt("##fps", &g_cfg.target_fps, 30, 360); }

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Enemies");
        ImGui::Separator();
        DexUI::ToggleSwitch("Dumb Enemies", &g_cfg.dumb_enemies); ImGui::SameLine(310);
        DexUI::ToggleSwitch("Enemies Fight Each Other", &g_cfg.enemies_fight_each_other);
        ImGui::TextDisabled("Freeze moved to FUN tab: \"Dump Enemies\" freezes + lists them.");
        DexUI::ToggleSwitch("Mob Vacuum", &g_cfg.mob_vacuum);
        if (g_cfg.mob_vacuum) {
            ImGui::SameLine(310);
            ImGui::SetNextItemWidth(140); ImGui::SliderFloat("Dist##vd", &g_cfg.mob_vacuum_dist, 2.0f, 30.0f, "%.1fm");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(120); ImGui::SliderFloat("Intv##vi", &g_cfg.mob_vacuum_iv, 0.05f, 5.0f, "%.2fs");
        }
        DexUI::ToggleSwitch("Kill Aura", &g_cfg.kill_aura);
        if (g_cfg.kill_aura) { ImGui::SameLine(310); ImGui::SetNextItemWidth(180); ImGui::SliderFloat("##ka", &g_cfg.kill_aura_range, 5.0f, 100.0f, "%.0fm"); }

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Dialogue / Scenes");
        ImGui::Separator();
        DexUI::ToggleSwitch("Auto Skip", &g_cfg.auto_skip);
        if (g_cfg.auto_skip) {
            ImGui::SameLine(310);
            DexUI::ToggleSwitch("Cutscenes##sc", &g_cfg.skip_cutscenes);
            ImGui::SameLine();
            DexUI::ToggleSwitch("Cosmic/Hollow##sco", &g_cfg.skip_cosmic);
        }
        DexUI::ToggleSwitch("Auto Dialogues", &g_cfg.auto_dialogues);

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Battle Outcome");
        ImGui::Separator();
        if (ImGui::Button("Instant Win", ImVec2(160, 0))) g_cfg.instant_win_trig = true;
        ImGui::SameLine();
        HotkeyWidget("instant-win hotkey", g_cfg.instant_win_hk);
        break;

    // ========================================================
    case 2: DexUI::SectionHeader("Visuals", "Camera & Identity", DexIcons::Type::Visuals);
        ImGui::TextColored(Theme::Muted(), "Camera");
        ImGui::Separator();
        DexUI::ToggleSwitch("FOV Changer", &g_cfg.fov_changer);
        if (g_cfg.fov_changer) { ImGui::SameLine(310); ImGui::SetNextItemWidth(220); ImGui::SliderFloat("##fov", &g_cfg.target_fov, 20.0f, 150.0f, "%.1f deg"); }

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Identity");
        ImGui::Separator();
        DexUI::ToggleSwitch("UID Changer", &g_cfg.uid_changer);
        if (g_cfg.uid_changer) { ImGui::SameLine(310); ImGui::SetNextItemWidth(220); ImGui::InputText("##uid", g_cfg.custom_uid, sizeof(g_cfg.custom_uid)); }

        break;

    // ========================================================
    case 3: DexUI::SectionHeader("Fun", "Entity Transformer & Teleport", DexIcons::Type::Fun);
        if (ImGui::CollapsingHeader("Enemy Dump - freeze / spawn / transform", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (g_cfg.fun_scan_in_progress) {
                ImGui::TextColored(Theme::Warn(), "Dumping enemies...");
            } else {
                if (ImGui::Button("Dump Enemies (freeze + list)", ImVec2(220, 0))) {
                    g_cfg.fun_scan_trigger = true;
                    g_cfg.fun_scan_in_progress = true;
                    g_cfg.freeze_enemies = true;   // freeze their position/movement AND attacks
                    g_entities.clear();
                    g_cfg.fun_selected_entity = 0;
                }
                ImGui::SameLine();
                if (ImGui::Button("Unfreeze", ImVec2(110, 0)))
                    g_cfg.freeze_enemies = false;
            }
            ImGui::SameLine();
            ImGui::Text("Found: %d%s", (int)g_entities.size(),
                        g_cfg.freeze_enemies ? " (frozen)" : "");

            if (!g_entities.empty()) {
                ImGui::Separator();
                ImGui::SetNextItemWidth(-1);
                ImGui::InputTextWithHint("##entfilter", "search by name or ID...", g_cfg.fun_search_filter, sizeof(g_cfg.fun_search_filter));
                std::string filterLower;
                for (char ch : std::string(g_cfg.fun_search_filter)) filterLower += (char)tolower((unsigned char)ch);
                std::vector<int> filteredIdx;
                std::vector<const char*> names;
                filteredIdx.reserve(g_entities.size());
                names.reserve(g_entities.size());
                for (int i = 0; i < (int)g_entities.size(); ++i) {
                    if (!filterLower.empty()) {
                        std::string nameLower;
                        for (char ch : g_entities[i].name) nameLower += (char)tolower((unsigned char)ch);
                        if (nameLower.find(filterLower) == std::string::npos) continue;
                    }
                    filteredIdx.push_back(i);
                    names.push_back(g_entities[i].name.c_str());
                }
                int listSel = 0;
                for (int k = 0; k < (int)filteredIdx.size(); ++k)
                    if (filteredIdx[k] == g_cfg.fun_selected_entity) { listSel = k; break; }
                ImGui::SetNextItemWidth(-1);
                if (ImGui::ListBox("##entlist", &listSel, names.data(), (int)names.size(), 8)) {
                    if (listSel >= 0 && listSel < (int)filteredIdx.size())
                        g_cfg.fun_selected_entity = filteredIdx[listSel];
                }
                if (!filteredIdx.empty() && (g_cfg.fun_selected_entity < 0 || g_cfg.fun_selected_entity >= (int)g_entities.size()))
                    g_cfg.fun_selected_entity = filteredIdx[0];

                auto& sel = g_entities[g_cfg.fun_selected_entity];
                ImGui::Text("Selected: %s | %s | 0x%llX", sel.name.c_str(), sel.type.c_str(), (unsigned long long)sel.address);
                if (ImGui::Button("Spawn", ImVec2(120, 0))) g_cfg.fun_spawn_only_trigger = true;
                ImGui::SameLine();
                if (ImGui::Button("Transform", ImVec2(120, 0))) g_cfg.fun_transform_trigger = true;
                ImGui::SameLine();
                DexUI::ToggleSwitch("Maintain##mtp", &g_cfg.fun_transform_active);

                if (!sel.attack_names.empty()) {
                    ImGui::Spacing(); ImGui::Text("Trigger Attack:");
                    std::vector<const char*> atk;
                    atk.reserve(sel.attack_names.size());
                    for (auto& a : sel.attack_names) atk.push_back(a.c_str());
                    ImGui::SetNextItemWidth(-1);
                    ImGui::ListBox("##atklist", &g_cfg.fun_selected_attack, atk.data(), (int)atk.size(), 4);
                    if (ImGui::Button("Trigger Selected Attack")) g_cfg.fun_trigger_attack = true;
                } else ImGui::TextDisabled("(no known attacks for this entity)");
            }
        }

        if (ImGui::CollapsingHeader("Teleport to Quest", ImGuiTreeNodeFlags_DefaultOpen)) {
            DexUI::ToggleSwitch("Enable##tpq", &g_cfg.tpq_enabled);
            HotkeyWidget("tpq hotkey", g_cfg.tpq_hotkey);
            ImGui::TextDisabled("Hold = continuous teleport while held. Toggle = press once.");
            if (ImGui::Button("Teleport Now", ImVec2(160, 0))) g_cfg.tpq_hotkey.state = !g_cfg.tpq_hotkey.state;
        }
        break;

    // ========================================================
    // ========================================================
    case 4: DexUI::SectionHeader("Explorer", "Unity Object Browser", DexIcons::Type::Hierarchy);
        DexUI::ToggleSwitch("Open DEX Explorer Window", &g_cfg.show_dex_explorer);
        DexUI::ToggleSwitch("Dock to right edge of screen", &g_cfg.explorer_dock_right);
        ImGui::SetNextItemWidth(220);
        ImGui::SliderFloat("Width##exw", &g_cfg.explorer_width, 360, 1000, "%.0f px");
        ImGui::SetNextItemWidth(220);
        ImGui::SliderFloat("Auto-refresh every##exr", &g_cfg.dex_auto_refresh, 0.0f, 30.0f, "%.1f s");
        ImGui::TextDisabled(
            "0 = manual refresh only (press the Refresh button in the explorer toolbar).\n"
            "The explorer reads class names, fields and offsets straight from the\n"
            "game's IL2CPP class pool - drop your PNG icons into the \"icons\" folder\n"
            "next to the DLL (player.png, camera.png, audio.png, ...).");
        break;

    // ========================================================
    case 5: DexUI::SectionHeader("Settings", "Panel & Hotkeys", DexIcons::Type::Settings);
        ImGui::TextColored(Theme::Muted(), "Panel");
        ImGui::Separator();
        ImGui::SetNextItemWidth(300);
        ImGui::InputText("Note (saved with config)", g_cfg.config_note, sizeof(g_cfg.config_note));
        DexUI::ToggleSwitch("Save config on exit", &g_cfg.save_on_exit);
        if (ImGui::Button("Save now", ImVec2(120, 0))) g_cfg.Save(nullptr);
        ImGui::SameLine();
        if (ImGui::Button("Reload", ImVec2(120, 0))) g_cfg.Load(nullptr);
        ImGui::SameLine();
        if (ImGui::Button("Reset hotkeys", ImVec2(120, 0))) {
            g_cfg.noclip_hotkey = {}; g_cfg.noclip_alt_hk = {};
            g_cfg.tpq_hotkey = {};   g_cfg.instant_win_hk = {};
            g_cfg.menu_hk = {};      g_cfg.menu_hk.vk = VK_INSERT;
        }

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Master menu hotkey");
        ImGui::Separator();
        HotkeyWidget("menu open/close", g_cfg.menu_hk);
        ImGui::TextDisabled("Default: INSERT (toggle). END unloads the DLL.");

        break;
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::End();
}
