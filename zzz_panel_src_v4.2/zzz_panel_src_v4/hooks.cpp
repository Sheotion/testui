// hooks.cpp — ZZZ ImGui Mod Menu
// Speedhack: hooks QueryPerformanceCounter + GetTickCount64 (same method as CE speedhack)
// Fly/Noclip: writes player Transform::position each Present frame via RVA_Transform_SetPosition

#include "hooks.h"
#include "menu.h"
#include "theme.h"
#include "offsets.h"
#include "dex_explorer.h"
#include "icon_cache.h"
#include "MinHook.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <dxgi.h>
#include <windows.h>
#include <vector>
#include <string>
#include <cstring>
#include <cmath>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static uintptr_t g_gaBase = 0;

// ============================================================
// IL2CPP calling convention typedefs
// ============================================================
struct Vec3 { float x, y, z; }; // 12 bytes -> MSVC x64 returns via hidden RCX, passes by const Vec3* in RDX

using tSetIntFn        = void(__fastcall*)(int, void*);            // static int setter  (ECX=int,  RDX=mi)
using tSetFloatFn      = void(__fastcall*)(void*, float, void*);   // instance float setter (RCX=this, XMM1=float, R8=mi)
using tGetVec3RetFn    = Vec3(__fastcall*)(void*, void*);          // MSVC passes hidden Vec3* in RCX, this in RDX, mi in R8
using tSetVector3Fn    = void(__fastcall*)(void*, const Vec3*, void*); // Transform::set_position(this, const Vec3*, mi)
using tGetMainCamFn    = void*(__fastcall*)(void*);                // Camera::get_main(mi) -> Camera*
using tGetTransformFn  = void*(__fastcall*)(void*, void*);         // Component::get_transform(this, mi) -> Transform*
using tVoidMethodFn    = void(__fastcall*)(void*, void*);          // instance void()(this, mi)
using tVoidArg1Fn      = void(__fastcall*)(void*, void*, void*);   // instance void(arg1)(this, arg1, mi)
using tBoolMethodFn    = bool(__fastcall*)(void*, void*);          // instance bool()(this, mi)
using tBoolArg1Fn      = bool(__fastcall*)(void*, void*, void*);   // instance bool(arg1)(this, arg1, mi)
using tBoolArg1IntFn   = bool(__fastcall*)(int, void*);            // static bool(int)(arg1, mi)
using tBeHitFn         = void(__fastcall*)(void*, void*, void*);   // FGMEMAHOLPB::GNDDKFAPJOH / IKAEHCJEGFG
using tModifyPropFn    = double(__fastcall*)(void*, int, void*, int, double, double, void*); // IKLEJJHOPEC (5 args)
using tModifyProp4Fn   = double(__fastcall*)(void*, int, void*, int, double, void*);         // HFCFILHCDLM / FIHAPPLPPOA (4 args)
using tModifyProp5EclFn= double(__fastcall*)(void*, void*, int, void*, int, double, void*);  // HFCFILHCDLM(ECLBGHDMHCO, ...) (5 args)
using tGetPropFn       = double(__fastcall*)(void*, int, void*, void*);                      // KBFJIEKNCHF::EONMOJMOLAE
using tGetEntityCampFn = int(__fastcall*)(void*, void*);           // CJIJEOOILCE::LDNDFPNGOJC(Entity)
using tGetEntityPropsFn= void*(__fastcall*)(void*, void*);         // EDOAHBGKLCJ.LKLGLFPJJIF::HPEPKOHECNE(Entity)
using tBigiafloeocFn   = void(__fastcall*)(void*, void*, void*, void*, void*, void*, void*, void*, void*, uint32_t, bool, void*); // OGBEGJDPEFG::BIGIAFLOEOC (static)
using tTryHitFn        = void(__fastcall*)(void*, void*, void*, bool, bool, bool, void*);    // OGBEGJDPEFG::FHMGDHLHHIB
using tHitInfoIntFn    = int(__fastcall*)(void*, void*);           // GKMDNEFCPIN::MCPHBLNJKJH / NMPFOLHLEEJ
using tSkinOwnedFn     = bool(__fastcall*)(void*, int, void*);     // PKPBBDALPCF::KNLKOBKHEEI(int)
using tSkinOwnedObjFn  = bool(__fastcall*)(void*, void*, void*);   // PKPBBDALPCF::KPMDFHLBJHJ / NADBKOPIJJI(JFIPBFFKEPK)
using tAgentCanUseFn   = bool(__fastcall*)(void*, void*, bool, void*); // OGILPMBLOPO::PHGDIMBJHGI(OMAEGAOCBAK, bool)
using tAgentCheck3Fn   = bool(__fastcall*)(void*, void*, int, void*);  // OGILPMBLOPO::HJEONDPLLJD(OMAEGAOCBAK, int)
using tAgentIntFn      = int(__fastcall*)(void*, void*);               // OMAEGAOCBAK::get_Level / get_Star
using tAgentSkillFn    = int(__fastcall*)(void*, int, void*);          // OMAEGAOCBAK::KKOEAKKHDLE(EAvatarSkillType)
using tHitDirectFn     = void(__fastcall*)(void*, void*, void*);   // OGBEGJDPEFG::CCBJDJCEJAD / MAAAKJIDBIN (static: hitStruct, Entity target)
using tEntityTickFn    = void(__fastcall*)(void*, void*, void*);   // OGBEGJDPEFG.<>c::NJMDHEFLNJM(this, FHDIMDAKGBK)
using tFighterCampFn   = int(__fastcall*)(void*, void*);           // FGMEMAHOLPB::GLICMBBGIEE() -> CampType
using tPhysMoveInstFn  = void(__fastcall*)(void*, float, void*, void*, void*, void*); // DFGPDHNCOOA::LFEFOKGGONN
using tPhysMoveStatFn  = void(__fastcall*)(float, void*, void*, void*, void*);        // HEIBPCOLCEM::KIJOFENHPBD
using tDbGetIdFn       = int(__fastcall*)(void*, void*);           // PGLLFHGKHHF::MBILOJAMLHB()
using tDbGetNameFn     = void*(__fastcall*)(void*, void*);         // PGLLFHGKHHF::OHDMOBOMHII()
using tGetTimeScaleFn  = float(__fastcall*)(void*, uint32_t, void*); // PPHFLDELMPF::KEIFOLELGLN(uint)
using tSkinAllowFn     = bool(__fastcall*)(void*, void*, void*);   // AKGLDEFIDDO::GLPGIFBEHHL(JFIPBFFKEPK)
using tSetInvincFn     = void(__fastcall*)(void*, bool, void*);    // HackControllableSubsystem::SetLocalAvatarInvincible(bool)
using tAjhnHitFn       = void(__fastcall*)(void*, void*, void*, int, void*, void*); // AJHNCLKBPII::NONMCHCKNPL
using tAjhnHitAdvFn    = void(__fastcall*)(void*, void*, void*, void*, bool, bool, bool, void*); // FHBCEDBPPBN
using tDecreaseHpFn    = bool(__fastcall*)(void*, void*, int, float, float, bool, bool, void*);   // LD_DecreaseHpNode
using tDecreaseSpFn    = bool(__fastcall*)(void*, void*, int, float, float, bool, void*);         // LD_DecreaseSpNode
using tVariantMapFn    = int(__fastcall*)(int, int, int, void*);   // BFNAJKJCFFJ::JNKLNAOCDHL
using tTeleportPosFn   = void(__fastcall*)(void*, const Vec3*, float, void*, void*); // GraphLogicUtil::TeleportToPos
using tSetCollisionFn  = void(__fastcall*)(void*, bool, void*);    // GameObjectX::SetCollisionRecursively
using tSetAIActiveFn   = void(__fastcall*)(void*, bool, int, void*); // GraphLogicUtil::SetAIActive
using tBossBeginEndFn  = bool(__fastcall*)(void*, bool, void*);    // BossBattleSettlementSubsystem::BeginDungeonEnd
using tHadalPrepFn     = bool(__fastcall*)(void*, int, bool, int, void*, int, void*); // HadalSettlementSubsystem
using tLevelEndInvFn   = bool(__fastcall*)(void*, bool, int, bool, float, bool, void*); // LDLevelEndNode::Invoke
using tDmgSpawnFn      = void(__fastcall*)(void*, double, const Vec3*, void*, void*, void*, bool, void*); // FLEFCJCHHLH
using tPushCamStateFn  = void(__fastcall*)(void*, void*, void*);   // CinemachineBrain::PushStateToUnityCamera
using tShowTransFn     = void(__fastcall*)(void*, void*, void*, void*); // UIMainCityChatPlayWidgetController::ShowTransition
using tGetOptBtnFn     = void*(__fastcall*)(void*, int, void*);    // UIMainCityChatPlayWidgetController::EELIADJCFCK
using tBtnClickFn      = void(__fastcall*)(void*, void*, bool, void*); // FOKFPOHPJFF::EMAJJEHKOAC
using tEndDungeonFn    = void(__fastcall*)(bool, void*, void*, void*); // ExitDonjonUtils::EndBigSceneDungeon
using tGetArrayFn      = void*(__fastcall*)(void*, void*);         // DCBJJPCMBEN::HEOCKCBIPIM()
using tGetByIdFn       = void*(__fastcall*)(void*, int, void*);    // DCBJJPCMBEN::KEPAGLBPLBM(int)
using tCreateMonsterFn = void*(__fastcall*)(void*, int, void*, int, int, void*); // LDCreateMonsterNode::Invoke
using tCreateSyncFn    = void*(__fastcall*)(void*, void*, int, void*, int, int, bool, void*); // LDCreateMonsterSyncNode::CreateMonster
using tSwitchCtrlFn    = void(__fastcall*)(void*, void*, void*);   // HackControllableSubsystem::SwitchToControllable
using tCafeDrinkFn     = void(__fastcall*)(void*, int, bool, void*); // DCFKGGOMDOA::IPPFLNDBDPC
using tAvatarCtorFn    = void(__fastcall*)(void*, int, int, int, void*, bool, int, int, int, int, int, bool, void*, void*);
using tGetSkillLvFn    = int(__fastcall*)(void*, int, void*);
using tGetLocalAvFn    = void*(__fastcall*)(void*);                // LDGetLocalAvatarNode::GetLocalAvatar(mi) -> Entity*
using tSetTextFn       = void(__fastcall*)(void*, void*, void*);   // UnityEngine.UI.Text::set_text(this, Il2CppString*, mi)
using tFastAllocStrFn  = void*(__fastcall*)(int, void*);           // System.String::FastAllocateString(len, mi)
using tSkinMgrFilterFn = void*(__fastcall*)(void*, void*, bool, bool, void*); // PFHAKLNCKDF::GFBAPJGPOJA
using tEndurSprintFn   = void(__fastcall*)(void*, void*, void*);   // IANICNCEMML::OJMHJOPDOPO
using tEndurFloatFn    = float(__fastcall*)(void*, void*);         // IANICNCEMML::LLKOEAHDJMF / EAIOHBFCHHA
using tElemIntFn       = int(__fastcall*)(void*, void*);           // LEOOINDNNDC / LIHCPIBGFJD / LMPCMNNFLHO
using tElemApplyFn     = void(__fastcall*)(void*, void*, int, int, float, int, void*); // IBGFADKGGJE::KKMAAOOIAGI
using tLevelEndStatFn  = void*(__fastcall*)(bool, bool, float, bool, void*, void*); // LJNDAKGPLGB::ILDOKOBADNI
using tUidGetShownFn   = void*(__fastcall*)(void*, void*);         // UIFormalVersionTipsPopWindowController::GetShownUidText
using tSkinStateFn     = int(__fastcall*)(void*, bool, void*);     // GBMDGBOCCGA::BJKKPIHLBKI(bool) -> HOCLIDLFNGK
using tRoleInitListFn  = void(__fastcall*)(void*, int, void*, int, int, bool, void*); // OGILPMBLOPO::OJJJGFLLELB
using tMissionLockFn   = bool(__fastcall*)(int, void*);            // MGEKLMJOFOC::IEKHADCMOHH(int) (static!)

static tSetIntFn       oSetTargetFPS       = nullptr;
static tSetIntFn       oSetVSync           = nullptr;
static tSetFloatFn     oSetFOV             = nullptr;
static tPushCamStateFn oPushCamState       = nullptr;
static tVoidMethodFn   oChatPlusUpdate     = nullptr;
static tVoidMethodFn   oMainCityUpdate     = nullptr;
static tVoidArg1Fn     oChatUpdateSkip     = nullptr;
static tVoidArg1Fn     oChatOnNodeRun      = nullptr;
static tBoolMethodFn   oGetCanAutoNext     = nullptr;
static tShowTransFn    oShowTrans          = nullptr;
static tBeHitFn        oOnBeingHit         = nullptr;
static tBeHitFn        oBeHit              = nullptr;
static tAjhnHitFn      oAjhnApplyHit       = nullptr;
static tAjhnHitAdvFn   oAjhnApplyHitAdv    = nullptr;
static tDecreaseHpFn   oDecreaseHpNode     = nullptr;
static tDecreaseSpFn   oDecreaseSpNode     = nullptr;
static tModifyPropFn   oModifyProp         = nullptr;
static tModifyPropFn   oPropModKBF         = nullptr;
static tModifyProp4Fn  oKbfModProp4        = nullptr;
static tModifyProp4Fn  oKbfPropModMain     = nullptr;
static tModifyProp5EclFn oKbfPropModInner  = nullptr;
static tBigiafloeocFn  oCombatResolveHit   = nullptr;
static tTryHitFn       oCombatTryHit       = nullptr;
static tHitInfoIntFn   oHitInfoGetElem     = nullptr;
static tHitInfoIntFn   oHitInfoGetSpecText = nullptr;
static tSkinOwnedFn    oSkinIsOwned        = nullptr;
static tSkinOwnedObjFn oSkinIsOwnedObj     = nullptr;
static tSkinOwnedObjFn oSkinIsOwnedObj2    = nullptr;
static tVoidMethodFn   oSkinOnClickSwitch  = nullptr;
static void(__fastcall* oSkinSwitchTo)(void*, int, void*) = nullptr;
static tAgentCanUseFn  oAgentCanUse        = nullptr;
static tBoolArg1Fn     oAgentCheck1        = nullptr;
static tBoolArg1Fn     oAgentCheck2        = nullptr;
static tAgentCheck3Fn  oAgentCheck3        = nullptr;
static tAgentIntFn     oAgentGetLevel      = nullptr;
static tAgentIntFn     oAgentGetStar       = nullptr;
static tAgentSkillFn   oAgentGetSkillLv    = nullptr;
static tHitDirectFn    oCombatHitDirect    = nullptr;
static tHitDirectFn    oCombatHitDirect2   = nullptr;
static tEntityTickFn   oCombatEntityTick   = nullptr;
static tPhysMoveInstFn oPhysMoveInst       = nullptr;
static tPhysMoveStatFn oPhysMoveStat       = nullptr;
static tVoidMethodFn   oMainCityFinishChat = nullptr;
static tVoidMethodFn   oInLevelFinishChat  = nullptr;
static tSetTextFn      oSetTmpText         = nullptr;
static tGetTimeScaleFn oGetEntityTimeScale = nullptr;
static tSetVector3Fn   oTransformSetPos    = nullptr;
static tSkinAllowFn    oSkinAllowEquip     = nullptr;
static tVariantMapFn   oVariantMap         = nullptr;
static tSetAIActiveFn  oSetAIActive        = nullptr;
static tVoidMethodFn   oBattleRegionUpdate = nullptr;
static tSetVector3Fn   oFighterSetPos      = nullptr;
static tGetVec3RetFn   oGetTrackTargetPos  = nullptr;
static tSetTextFn      oSetText            = nullptr;
static tDmgSpawnFn     oDmgTextSpawn       = nullptr;
static tAvatarCtorFn   oAvatarCtor         = nullptr;
static void(__fastcall* oAvatarDataCtor)(void*, unsigned long long, int, void*, int, void*) = nullptr;
static tGetSkillLvFn   oBuddyGetSkill      = nullptr;
static tVoidMethodFn   oBehaviorUpdate     = nullptr;
static tVoidMethodFn   oBehaviorFixedUpdate= nullptr;
static tVoidMethodFn   oCriVideoPlay       = nullptr;
static tBoolArg1Fn     oAgentIsUnlocked    = nullptr;
static tBoolArg1Fn     oAgentIsTrial       = nullptr;
static tBoolMethodFn   oSkinIsSingle       = nullptr;
static tBoolMethodFn   oSkinIsMulti        = nullptr;
static tBoolArg1IntFn  oSkinIsSkinGet      = nullptr;
static tGetArrayFn     oMonsterDBGetAll    = nullptr;
static tGetByIdFn      oMonsterDBGetById   = nullptr;
static tCreateSyncFn   oCreateMonsterSync  = nullptr;
static tVoidMethodFn   oHackOnUpdate       = nullptr;
static tVoidMethodFn   oAirParryHit        = nullptr;
static tBossBeginEndFn oBossBeginEnd       = nullptr;
static tGetByIdFn      oBossPrep           = nullptr; // BossBattleSettlementSubsystem::PrepareBeforeSettle(self, int resultType) -> bool
static tHadalPrepFn    oHadalPrep          = nullptr;
static tLevelEndInvFn  oLevelEndInv        = nullptr;
static tBoolMethodFn   oRoleCollectUnowned = nullptr;
static tBoolMethodFn   oRoleCanClick       = nullptr;
static tSkinOwnedFn    oSkinMgrIsOwned     = nullptr;
static tSkinMgrFilterFn oSkinMgrFilter     = nullptr;
static tBoolMethodFn   oEndurIsOut         = nullptr;
static tEndurFloatFn   oEndurGetCur        = nullptr;
static tEndurSprintFn  oEndurSprint        = nullptr;
static tElemIntFn      oElemFfpGet         = nullptr;
static tElemIntFn      oElemVar1Get        = nullptr;
static tElemIntFn      oElemVar2Get        = nullptr;
static tElemApplyFn    oElemApplyAttr      = nullptr;
static tBossBeginEndFn oBattleEnd          = nullptr;
static tBoolMethodFn   oBattleIsEnd        = nullptr;
static tUidGetShownFn  oUidGetShown        = nullptr;
static tVoidMethodFn   oUidUpdateInfo      = nullptr;
static tSkinStateFn    oSkinDataGetState   = nullptr;
static tRoleInitListFn oRoleInitList       = nullptr;
static tMissionLockFn  oRoleMissionLock    = nullptr;
static tVoidMethodFn   oUidTipsUpdate      = nullptr;
static tVoidMethodFn   oUidTipsRefresh     = nullptr;
static tVoidMethodFn   oGalgameUpdate      = nullptr;   // (self, mi)
static tVoidMethodFn   oTypeTextUpdate     = nullptr;   // TypeTextComponent::Update (self, mi)
static tVoidArg1Fn     oSkinRspPatch       = nullptr;   // (closure, rsp, mi)
static tVoidArg1Fn     oSkinCtrlRefresh    = nullptr;   // (self, EventArgs, mi)

static void* g_playerFighter   = nullptr; // Active FGMEMAHOLPB* (CampType == 5/2/4)
static void* g_playerProps     = nullptr; // Active KBFJIEKNCHF* of player (EntityType == 1 ONLY)
static void* g_localAvatarEnt  = nullptr; // Active local avatar Entity*
static uint32_t g_localAvatarId= 0;       // EntityID of local avatar
static void* g_monsterDB       = nullptr; // Captured DCBJJPCMBEN*
static void* g_hackSys         = nullptr; // Captured HackControllableSubsystem*
static void* g_airCombatSys    = nullptr; // Captured HighLightAirCombatSubSystem*
static void* g_bossSettleSys   = nullptr; // Captured BossBattleSettlementSubsystem*
static void* g_hadalSettleSys  = nullptr; // Captured HadalSettlementSubsystem*
static void* g_battleCtrl      = nullptr; // Captured BDOOHAEFIKA* (Battle/Level controller)
static void* g_levelEndNode    = nullptr; // Captured LDLevelEndNode*
static void* g_createSyncNode  = nullptr; // Captured LDCreateMonsterSyncNode*
static ULONGLONG g_lastBattleTick = 0;
static bool  g_inBattle        = false;
static Vec3  g_questPos        = { 0.f, 0.f, 0.f };
static bool  g_hasQuestPos     = false;

struct TrackedFighter {
    void*     ptr      = nullptr;
    void*     props    = nullptr;
    int       camp     = 0;
    ULONGLONG lastSeen = 0;
    ULONGLONG lastKill = 0;
};
static std::vector<TrackedFighter> g_trackedFighters;

struct TrackedEntity {
    void*     ent        = nullptr;
    void*     props      = nullptr;
    int       camp       = 0;
    int       entType    = 0;
    ULONGLONG lastSeen   = 0;
    ULONGLONG lastKill   = 0;
    bool      aiDisabled = false;
};
static std::vector<TrackedEntity> g_trackedEntities;

static bool IsPlayerCamp(int camp) { return camp == 5 || camp == 2 || camp == 4; }
static bool IsEnemyCamp(int camp)  { return camp == 1 || camp == 6; }

static int SafeGetFighterCamp(void* fighter) {
    if (!fighter) return 0;
    if (g_gaBase && Offsets::RVA_Fighter_GetCamp)
        return ((tFighterCampFn)(g_gaBase + Offsets::RVA_Fighter_GetCamp))(fighter, nullptr);
    return *(int*)((uintptr_t)fighter + 0xB0);
}

static int SafeGetEntityType(void* ent) {
    if (!ent) return 0;
    return *(int*)((uintptr_t)ent + 0x50); // EntityType: Avatar=1, Monster=2
}

static int SafeGetEntityCamp(void* ent) {
    if (!ent || !g_gaBase || !Offsets::RVA_Entity_GetCamp) return 0;
    return ((tGetEntityCampFn)(g_gaBase + Offsets::RVA_Entity_GetCamp))(ent, nullptr);
}

static void* SafeGetEntityProps(void* ent) {
    if (!ent || !g_gaBase || !Offsets::RVA_Entity_GetProps) return nullptr;
    return ((tGetEntityPropsFn)(g_gaBase + Offsets::RVA_Entity_GetProps))(ent, nullptr);
}

static uint32_t SafeGetEntityId(void* ent) {
    if (!ent) return 0;
    if (g_gaBase && Offsets::RVA_Entity_GetID)
        return ((uint32_t(__fastcall*)(void*, void*))(g_gaBase + Offsets::RVA_Entity_GetID))(ent, nullptr);
    return *(uint32_t*)((uintptr_t)ent + 0x14);
}

static void* SafeGetLocalAvatar() {
    if (!g_gaBase || !Offsets::RVA_GetLocalAvatar) return g_localAvatarEnt;
    void* av = ((tGetLocalAvFn)(g_gaBase + Offsets::RVA_GetLocalAvatar))(nullptr);
    if (av) {
        g_localAvatarEnt = av;
        g_localAvatarId  = SafeGetEntityId(av);
        void* p = SafeGetEntityProps(av);
        if (p) g_playerProps = p;
    }
    return av ? av : g_localAvatarEnt;
}

// STRICT local player only (never allies, never enemies!)
static bool IsPlayerEntity(void* ent) {
    if (!ent) return false;
    void* me = SafeGetLocalAvatar();
    return (me != nullptr && ent == me);
}

static bool IsEnemyEntity(void* ent) {
    if (!ent) return false;
    void* me = SafeGetLocalAvatar();
    if (me != nullptr && ent == me) return false;
    int et = SafeGetEntityType(ent);
    if (et == 1 /*Avatar*/ || et == 20 /*Buddy*/) return false;
    if (et == 2 /*Monster*/ || et == 4 /*Robot*/) return true;
    int camp = SafeGetEntityCamp(ent);
    return (camp == 1 || camp == 6);
}

static void TrackEntity(void* ent) {
    if (!ent) return;
    int et = SafeGetEntityType(ent);
    if (et != 1 && et != 2 && et != 20 && et != 4) return;
    int camp = (et == 1) ? 2 : SafeGetEntityCamp(ent);
    if (et == 2 && camp == 2) camp = 1; // Monster cannot be TeamGood fallback
    void* props = SafeGetEntityProps(ent);
    if (et == 1 /*Avatar*/) {
        g_localAvatarEnt = ent;
        g_localAvatarId  = SafeGetEntityId(ent);
        if (props) g_playerProps = props;
    }
    ULONGLONG now = GetTickCount64();
    for (auto& te : g_trackedEntities) {
        if (te.ent == ent) {
            te.camp = camp;
            te.entType = et;
            if (props) te.props = props;
            te.lastSeen = now;
            return;
        }
    }
    if (g_trackedEntities.size() < 256)
        g_trackedEntities.push_back({ ent, props, camp, et, now, 0, false });
}

static void TrackFighter(void* self, int camp) {
    if (!self) return;
    void* props = *(void**)((uintptr_t)self + 0x50);
    if (camp == 5 /*TeamMember*/ || camp == 4 /*TeamKind*/) {
        g_playerFighter = self;
        if (props) g_playerProps = props;
    }
    ULONGLONG now = GetTickCount64();
    for (auto& tf : g_trackedFighters) {
        if (tf.ptr == self) {
            tf.camp = camp;
            tf.props = props;
            tf.lastSeen = now;
            return;
        }
    }
    if (g_trackedFighters.size() < 256)
        g_trackedFighters.push_back({ self, props, camp, now, 0 });
}

static bool IsPlayerPropsPtr(void* propsPtr) {
    if (!propsPtr) return false;
    void* me = SafeGetLocalAvatar();
    void* myProps = me ? SafeGetEntityProps(me) : g_playerProps;
    return (myProps != nullptr && propsPtr == myProps);
}

static std::string ReadIl2CppString(void* strObj) {
    if (!strObj) return "";
    int len = *(int*)((uintptr_t)strObj + 0x10);
    if (len <= 0 || len >= 256) return "";
    wchar_t wbuf[256] = {};
    memcpy(wbuf, (void*)((uintptr_t)strObj + 0x14), (size_t)len * sizeof(wchar_t));
    char cbuf[512] = {};
    WideCharToMultiByte(CP_UTF8, 0, wbuf, len, cbuf, sizeof(cbuf) - 1, nullptr, nullptr);
    return std::string(cbuf);
}

// ============================================================
// SPEEDHACK — CE-style: hook Windows timing functions
// Unity reads QueryPerformanceCounter + GetTickCount64 every frame
// to compute deltaTime / timeScale. We multiply the returned value
// by g_cfg.game_speed (1.0 = normal, 2.0 = 2x, 0.5 = slow).
// ============================================================
using tQPC        = BOOL  (WINAPI*)(LARGE_INTEGER*);
using tGTC64      = ULONGLONG(WINAPI*)();

static tQPC    oQPC   = nullptr;
static tGTC64  oGTC64 = nullptr;

// Base references captured on first hook call so we can compute delta
static LONGLONG  g_qpcBase  = 0;   // raw QPC value at hook install
static ULONGLONG g_gtcBase  = 0;   // raw GTC64 value at hook install
static LONGLONG  g_qpcFake  = 0;   // accumulated fake QPC
static ULONGLONG g_gtcFake  = 0;   // accumulated fake GTC64
static LONGLONG  g_qpcPrev  = 0;
static ULONGLONG g_gtcPrev  = 0;

static BOOL WINAPI hkQPC(LARGE_INTEGER* out) {
    BOOL r = oQPC(out);
    if (r && out) {
        LONGLONG real = out->QuadPart;
        if (g_qpcPrev == 0) { g_qpcPrev = real; g_qpcFake = real; }
        LONGLONG delta = real - g_qpcPrev;
        g_qpcPrev = real;
        // Apply speed multiplier to the delta
        double spd = g_cfg.game_speed_en ? (double)g_cfg.game_speed : 1.0;
        g_qpcFake += (LONGLONG)((double)delta * spd);
        out->QuadPart = g_qpcFake;
    }
    return r;
}

static ULONGLONG WINAPI hkGTC64() {
    ULONGLONG real = oGTC64();
    if (g_gtcPrev == 0) { g_gtcPrev = real; g_gtcFake = real; }
    ULONGLONG delta = real - g_gtcPrev;
    g_gtcPrev = real;
    double spd = g_cfg.game_speed_en ? (double)g_cfg.game_speed : 1.0;
    g_gtcFake += (ULONGLONG)((double)delta * spd);
    return g_gtcFake;
}

// ============================================================
// Hotkey polling helpers
// ============================================================
struct HkEdge { bool prev = false; };
static HkEdge hk_edges[256];

// declared early: PollHotkeys needs it; defined/used by the Present section
static bool g_imguiInit = false;

static void PollHotkeys() {
    auto edge = [](int vk) -> bool {
        if (vk == 0) return false;
        bool cur  = (GetAsyncKeyState(vk) & 0x8000) != 0;
        bool prev = hk_edges[vk & 0xFF].prev;
        hk_edges[vk & 0xFF].prev = cur;
        return cur && !prev;
    };

    // While typing in any text field (UID box, search, rename) skip
    // feature hotkeys so they don't misfire — the menu toggle stays.
    bool typing = false;
    if (g_imguiInit) typing = ImGui::GetIO().WantTextInput;

    // --- Noclip/Fly hotkey ---
    {
        auto& hk = g_cfg.noclip_hotkey;
        if (hk.vk != 0 && !typing) {
            if (hk.hold_mode)
                g_cfg.noclip = (GetAsyncKeyState(hk.vk) & 0x8000) != 0;
            else if (edge(hk.vk))
                g_cfg.noclip = !g_cfg.noclip;
        }
    }

    // --- Noclip alt-speed hotkey ---
    {
        auto& hk = g_cfg.noclip_alt_hk;
        if (hk.vk != 0 && !typing) {
            if (hk.hold_mode)
                g_cfg.noclip_use_alt = (GetAsyncKeyState(hk.vk) & 0x8000) != 0;
            else if (edge(hk.vk))
                g_cfg.noclip_use_alt = !g_cfg.noclip_use_alt;
        }
    }

    // --- Teleport to Quest ---
    {
        auto& hk = g_cfg.tpq_hotkey;
        if (hk.vk != 0 && g_cfg.tpq_enabled && !typing) {
            if (hk.hold_mode)
                hk.state = (GetAsyncKeyState(hk.vk) & 0x8000) != 0;
            else if (edge(hk.vk))
                hk.state = !hk.state;
        }
    }

    // --- Master menu open/close (default INSERT, toggle) ---
    {
        auto& hk = g_cfg.menu_hk;
        int vk = hk.vk ? hk.vk : VK_INSERT;
        if (edge(vk)) g_cfg.show_menu = !g_cfg.show_menu;
    }

    // --- Instant Win hotkey (edge → one-shot trigger) ---
    {
        auto& hk = g_cfg.instant_win_hk;
        if (hk.vk != 0 && !typing && edge(hk.vk)) g_cfg.instant_win_trig = true;
    }
}

// ============================================================
// FLY / NOCLIP
// Writes player Transform position directly each frame.
// Keys: W/S = forward/back, A/D = strafe, Space = up, Ctrl = down
// ============================================================

// Cache: last known player transform pointer (populated when player transform is resolved)
static void* g_playerTransform = nullptr;
static void* g_playerRootGO    = nullptr;

// Reads Camera.main.transform.forward & right for true camera-relative flight
static void GetCameraBasis(Vec3& outFwd, Vec3& outRight) {
    outFwd   = { 0.f, 0.f, 1.f };
    outRight = { 1.f, 0.f, 0.f };
    if (!g_gaBase || Offsets::RVA_Camera_GetMain == 0 || Offsets::RVA_Component_GetTransform == 0)
        return;

    auto fnGetMain = (tGetMainCamFn)(g_gaBase + Offsets::RVA_Camera_GetMain);
    void* cam = fnGetMain(nullptr);
    if (!cam) return;

    auto fnGetTf = (tGetTransformFn)(g_gaBase + Offsets::RVA_Component_GetTransform);
    void* camTf = fnGetTf(cam, nullptr);
    if (!camTf) return;

    if (Offsets::RVA_Transform_GetForward)
        outFwd = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetForward))(camTf, nullptr);
    if (Offsets::RVA_Transform_GetRight)
        outRight = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetRight))(camTf, nullptr);
}

static void UpdatePlayerTransform() {
    if (!g_gaBase || Offsets::RVA_GetLocalAvatar == 0) return;
    void* avatarEntity = ((tGetLocalAvFn)(g_gaBase + Offsets::RVA_GetLocalAvatar))(nullptr);
    if (avatarEntity) {
        g_localAvatarEnt = avatarEntity;
        void* tf = *(void**)((uintptr_t)avatarEntity + 0x40); // Entity._rootTransform
        void* go = *(void**)((uintptr_t)avatarEntity + 0x48); // Entity._root
        if (tf) g_playerTransform = tf;
        if (go) g_playerRootGO = go;
        void* props = SafeGetEntityProps(avatarEntity);
        if (props) g_playerProps = props;
    }
}

static bool s_flyWasActive = false;
static bool s_flyHasPos    = false;
static Vec3 s_flyPos       = { 0.f, 0.f, 0.f };
static ULONGLONG s_flyLastStepTick = 0;
static thread_local bool t_inOurFlyWrite = false;

static void __fastcall hkTransformSetPos(void* tf, const Vec3* pos, void* mi) {
    // Prevent the game/physics from pulling the player back down while Fly/Noclip is active
    if (g_cfg.noclip && tf == g_playerTransform && !t_inOurFlyWrite && s_flyHasPos) {
        return;
    }
    oTransformSetPos(tf, pos, mi);
}

static float __fastcall hkGetEntityTimeScale(void* self, uint32_t entityId, void* mi) {
    // v4.2 (item 8 — ESC-menu clue): when the game menu is open the game
    // freezes the local avatar's tick (per-entity timescale 0) — that is
    // exactly why the character stops being pulled down while ESC is held.
    // While flying we engage the game's OWN pause path for the local avatar:
    // gravity / motor / ground-snap ticks stop running, and only OUR
    // transform write moves the character. Camera keeps working (it ticks
    // on its own), matching the ESC behavior the user observed.
    if (g_cfg.noclip && g_localAvatarId != 0 && entityId == g_localAvatarId)
        return 0.0f;
    if (g_cfg.player_speed_en && g_localAvatarId != 0 && entityId == g_localAvatarId) {
        return g_cfg.player_speed;
    }
    if (g_cfg.freeze_enemies && entityId != 0 && entityId != g_localAvatarId) {
        for (const auto& te : g_trackedEntities) {
            if (te.ent && te.entType == 2 /*Monster*/ && SafeGetEntityId(te.ent) == entityId)
                return 0.0f;
        }
    }
    return oGetEntityTimeScale(self, entityId, mi);
}

static void UpdateFlyPosition(void* targetTf) {
    if (!g_gaBase || !targetTf ||
        Offsets::RVA_Transform_GetPosition == 0 || Offsets::RVA_Transform_SetPosition == 0)
        return;

    auto fnGet = (tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition);
    auto fnSet = oTransformSetPos ? oTransformSetPos : (tSetVector3Fn)(g_gaBase + Offsets::RVA_Transform_SetPosition);

    if (!s_flyWasActive || !s_flyHasPos) {
        s_flyPos          = fnGet(targetTf, nullptr);
        s_flyHasPos       = true;
        s_flyWasActive    = true;
        s_flyLastStepTick = GetTickCount64();
    }

    ULONGLONG now = GetTickCount64();
    if (now - s_flyLastStepTick >= 8) {
        float dt = (float)(now - s_flyLastStepTick) / 1000.0f;
        if (dt > 0.05f) dt = 0.016f;
        s_flyLastStepTick = now;

        float speed = g_cfg.noclip_use_alt ? g_cfg.noclip_alt_speed : g_cfg.noclip_speed;
        float step  = speed * dt;

        Vec3 fwd{}, right{};
        GetCameraBasis(fwd, right);

        bool kW    = (GetAsyncKeyState('W') & 0x8000) != 0;
        bool kS    = (GetAsyncKeyState('S') & 0x8000) != 0;
        bool kA    = (GetAsyncKeyState('A') & 0x8000) != 0;
        bool kD    = (GetAsyncKeyState('D') & 0x8000) != 0;
        bool kUp   = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        bool kDown = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0 ||
                     (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0 ||
                     (GetAsyncKeyState('C') & 0x8000) != 0;

        if (kW)    { s_flyPos.x += fwd.x * step;   s_flyPos.y += fwd.y * step;   s_flyPos.z += fwd.z * step; }
        if (kS)    { s_flyPos.x -= fwd.x * step;   s_flyPos.y -= fwd.y * step;   s_flyPos.z -= fwd.z * step; }
        if (kD)    { s_flyPos.x += right.x * step; s_flyPos.z += right.z * step; }
        if (kA)    { s_flyPos.x -= right.x * step; s_flyPos.z -= right.z * step; }
        if (kUp)   { s_flyPos.y += step; }
        if (kDown) { s_flyPos.y -= step; }
    }

    t_inOurFlyWrite = true;
    fnSet(targetTf, &s_flyPos, nullptr);
    t_inOurFlyWrite = false;
    if (g_playerFighter && oFighterSetPos) {
        oFighterSetPos(g_playerFighter, &s_flyPos, nullptr);
    }
}

static void ApplyFly() {
    if (!g_gaBase) return;
    UpdatePlayerTransform();

    if (!g_cfg.noclip) {
        s_flyWasActive = false;
        s_flyHasPos    = false;
        return;
    }
    if (!g_playerTransform) return;
    UpdateFlyPosition(g_playerTransform);
}

// Does this physics-move state belong to the LOCAL player?
// The state embeds an EntityHandle (fields: cachedEntity, entityId —
// alignment varies), so we scan the 32-byte handle region for either
// the avatar Entity pointer or its entity id.
static bool IsPlayerPhysicsState(void* ngj) {
    if (!ngj) return false;
    void* me = SafeGetLocalAvatar();
    uint32_t myId = g_localAvatarId;
    if (!me && myId == 0) return false;
    uintptr_t base = (uintptr_t)ngj + 0x40;
    __try {
        // Entity pointer scan (8-byte aligned)
        for (uintptr_t off = 0; off <= 0x28; off += 8) {
            void* p = *(void**)(base + off);
            if (me && p == me) return true;
        }
        // Entity id scan (4-byte)
        if (myId != 0) {
            for (uintptr_t off = 0; off <= 0x2C; off += 4) {
                if (*(uint32_t*)(base + off) == myId) return true;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return false;
}

static bool HandleNgjPhysics(void* ngj, float& dt) {
    if (!ngj) return false;
    if (!IsPlayerPhysicsState(ngj)) return false;

    if (g_cfg.noclip) {
        // Zero gravity + velocity so nothing pulls the player down;
        // our own transform write then owns the position completely.
        __try {
            *(float*)((uintptr_t)ngj + 0xC8) = 0.0f;         // gravityMultiplier = 0
            *(Vec3*)((uintptr_t)ngj + 0xB8)  = { 0.f, 0.f, 0.f }; // velocity = 0
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
        void* tf = *(void**)((uintptr_t)ngj + 0x58);         // Transform KEILLPAHEPC
        if (tf) g_playerTransform = tf;
        if (tf) UpdateFlyPosition(tf);
        dt = 0.0f;
        return true;
    }
    if (g_cfg.player_speed_en) {
        dt *= g_cfg.player_speed;
    }
    return false;
}

static void __fastcall hkPhysMoveInst(void* self, float dt, void* lak, void* gmg, void* ngj, void* mi) {
    HandleNgjPhysics(ngj, dt);
    oPhysMoveInst(self, dt, lak, gmg, ngj, mi);
}

static void __fastcall hkPhysMoveStat(float dt, void* lak, void* gmg, void* ngj, void* mi) {
    HandleNgjPhysics(ngj, dt);
    oPhysMoveStat(dt, lak, gmg, ngj, mi);
}

static void ApplyPlayerSpeed() {
    static Vec3  s_prevPos  = { 0.f, 0.f, 0.f };
    static bool  s_hasPrev  = false;
    static void* s_prevTf   = nullptr;

    if (!g_gaBase || !g_cfg.player_speed_en || g_cfg.noclip ||
        Offsets::RVA_Transform_GetPosition == 0 || Offsets::RVA_Transform_SetPosition == 0) {
        s_hasPrev = false;
        return;
    }
    UpdatePlayerTransform();
    if (!g_playerTransform) { s_hasPrev = false; return; }

    auto fnGet = (tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition);
    auto fnSet = (tSetVector3Fn)(g_gaBase + Offsets::RVA_Transform_SetPosition);
    Vec3 cur = fnGet(g_playerTransform, nullptr);

    if (!s_hasPrev || s_prevTf != g_playerTransform) {
        s_prevPos = cur;
        s_prevTf  = g_playerTransform;
        s_hasPrev = true;
        return;
    }

    float dx = cur.x - s_prevPos.x;
    float dz = cur.z - s_prevPos.z;
    float distSq = dx * dx + dz * dz;
    // Amplify only genuine walking/sprinting deltas (ignore teleports/switches)
    float maxDeltaSq = (g_cfg.player_speed > 5.0f) ? 25.0f : 2.25f;
    if (distSq > 0.00001f && distSq < maxDeltaSq) {
        float extra = g_cfg.player_speed - 1.0f;
        cur.x += dx * extra;
        cur.z += dz * extra;
        fnSet(g_playerTransform, &cur, nullptr);
    }
    s_prevPos = cur;
}

// ============================================================
// Teleport-to-Quest
// ============================================================
static Vec3 __fastcall hkGetTrackTargetPos(void* self, void* mi) {
    Vec3 pos = oGetTrackTargetPos(self, mi);
    if (pos.x != 0.f || pos.y != 0.f || pos.z != 0.f) {
        g_questPos = pos;
        g_hasQuestPos = true;
    }
    return pos;
}

static void ApplyTeleportToQuest() {
    if (!g_cfg.tpq_enabled || !g_hasQuestPos) return;
    if (!g_cfg.tpq_hotkey.IsActive()) return;
    if (!g_gaBase || Offsets::RVA_Transform_SetPosition == 0) return;
    UpdatePlayerTransform();
    if (!g_playerTransform) return;
    ((tSetVector3Fn)(g_gaBase + Offsets::RVA_Transform_SetPosition))(g_playerTransform, &g_questPos, nullptr);
    if (!g_cfg.tpq_hotkey.hold_mode) g_cfg.tpq_hotkey.state = false;
}

// ============================================================
// Database Enemy Query, Spawn, Transform & Control (Fun tab)
// ============================================================
static void* MakeIl2CppString(const char* ascii) {
    if (!g_gaBase || !Offsets::RVA_String_FastAlloc || !ascii) return nullptr;
    int len = (int)strlen(ascii);
    void* s = ((tFastAllocStrFn)(g_gaBase + Offsets::RVA_String_FastAlloc))(len, nullptr);
    if (s) {
        wchar_t* dst = (wchar_t*)((uintptr_t)s + 0x14);
        for (int i = 0; i < len; ++i) dst[i] = (wchar_t)(unsigned char)ascii[i];
    }
    return s;
}

static void QueryMonsterDB() {
    g_cfg.fun_scan_trigger     = false;
    g_cfg.fun_scan_in_progress = false;
    g_entities.clear();

    if (!g_monsterDB || !oMonsterDBGetAll) {
        // FALLBACK: live tracked monsters (works mid-battle even when the
        // config DB was never queried). Transform works on any live entity.
        int live = 0;
        for (const auto& te : g_trackedEntities) {
            if (!te.ent || te.entType != 2 /*Monster*/) continue;
            EntityEntry e;
            e.monster_id = (int)(SafeGetEntityId(te.ent) & 0x7FFFFFFF);
            e.name       = "Live:Monster_" + std::to_string(e.monster_id);
            e.address    = (uintptr_t)te.ent;
            e.type       = "Enemy(live)";
            e.attack_names = {
                "Basic Attack [Key 1]", "Heavy / Dash [Key 2]", "Special Skill [Key 3]",
                "Ultimate / Burst [Key 4]", "Return to Player [Key 5]"
            };
            g_entities.push_back(e);
            ++live;
        }
        if (live == 0) {
            EntityEntry dummy;
            dummy.name    = "[No DB yet and no live monsters - enter combat, or open the in-game Enemy Index once, then press Query again]";
            dummy.type    = "N/A";
            dummy.address = 0;
            g_entities.push_back(dummy);
        }
        return;
    }

    void* arr = oMonsterDBGetAll(g_monsterDB, nullptr);
    if (!arr) return;
    int count = *(int*)((uintptr_t)arr + 0x18);
    if (count <= 0 || count > 5000) return;

    auto fnGetId   = (Offsets::RVA_MonsterDB_EntryGetId && g_gaBase)   ? (tDbGetIdFn)(g_gaBase + Offsets::RVA_MonsterDB_EntryGetId)     : nullptr;
    auto fnGetName = (Offsets::RVA_MonsterDB_EntryGetName && g_gaBase) ? (tDbGetNameFn)(g_gaBase + Offsets::RVA_MonsterDB_EntryGetName) : nullptr;

    for (int i = 0; i < count; ++i) {
        void* cfg = *(void**)((uintptr_t)arr + 0x20 + (size_t)i * sizeof(void*));
        if (!cfg) continue;
        std::string nm = fnGetName ? ReadIl2CppString(fnGetName(cfg, nullptr)) : "";
        if (nm.empty()) nm = ReadIl2CppString(*(void**)((uintptr_t)cfg + 0x20));
        if (nm.empty()) nm = ReadIl2CppString(*(void**)((uintptr_t)cfg + 0x1A0));
        if (nm.empty()) {
            char buf[64];
            snprintf(buf, sizeof(buf), "Enemy_%d", i);
            nm = buf;
        }
        int mId = fnGetId ? fnGetId(cfg, nullptr) : *(int*)((uintptr_t)cfg + 0x100);
        if (mId <= 0 || mId > 99999999) mId = i + 1;

        EntityEntry e;
        e.monster_id = mId;
        char label[160];
        snprintf(label, sizeof(label), "[%d] %s", mId, nm.c_str());
        e.name    = label;
        e.address = (uintptr_t)cfg;
        e.type    = "Enemy";
        e.attack_names = {
            "Basic Attack [Key 1]", "Heavy / Dash [Key 2]", "Special Skill [Key 3]",
            "Ultimate / Burst [Key 4]", "Return to Player [Key 5]"
        };
        g_entities.push_back(e);
    }
}

static void* g_controlledMonsterEntity = nullptr;

static void SpawnSelectedEnemy(bool possess) {
    g_cfg.fun_transform_trigger  = false;
    g_cfg.fun_spawn_only_trigger = false;
    // Guard against city / non-battle states so we never crash outside combat
    if (!g_inBattle || !g_createSyncNode || !g_playerTransform) return;
    if (possess && !g_hackSys) return;
    if (g_entities.empty() || g_cfg.fun_selected_entity < 0 ||
        g_cfg.fun_selected_entity >= (int)g_entities.size())
        return;

    auto& sel = g_entities[g_cfg.fun_selected_entity];
    if (!sel.address || sel.monster_id <= 0 || !g_gaBase) return;

    void* spawned = nullptr;
    if (oCreateMonsterSync && g_createSyncNode) {
        int camp = possess ? 5 /*TeamMember*/ : 1 /*TeamEvil*/;
        spawned = oCreateMonsterSync(g_createSyncNode, nullptr, sel.monster_id, nullptr, camp, 0, false, nullptr);
    }
    if (spawned) {
        if (g_playerTransform && Offsets::RVA_Transform_GetPosition && Offsets::RVA_Fly_TeleportToPos) {
            Vec3 pPos = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition))(g_playerTransform, nullptr);
            ((tTeleportPosFn)(g_gaBase + Offsets::RVA_Fly_TeleportToPos))(spawned, &pPos, 0.0f, nullptr, nullptr);
        }
        if (possess && g_hackSys && Offsets::RVA_Hack_SwitchManual) {
            g_controlledMonsterEntity = spawned;
            // v4: SwitchToControllableManually — the game's own public
            // possess API (camera + input + UI transition handled).
            ((tSwitchCtrlFn)(g_gaBase + Offsets::RVA_Hack_SwitchManual))(g_hackSys, spawned, nullptr);
            g_cfg.fun_transform_active = true;
        } else if (possess && g_hackSys && Offsets::RVA_Hack_SwitchTo) {
            g_controlledMonsterEntity = spawned;
            ((tSwitchCtrlFn)(g_gaBase + Offsets::RVA_Hack_SwitchTo))(g_hackSys, spawned, nullptr);
            g_cfg.fun_transform_active = true;
        }
    }
}

static void DoEntityAction() {
    g_cfg.fun_trigger_attack = false;
    if (g_cfg.fun_selected_attack == 4 && g_hackSys) {
        // v4: ExitControllableManually — the clean way back to the avatar.
        if (Offsets::RVA_Hack_ExitManual) {
            ((void(__fastcall*)(void*, void*))(g_gaBase + Offsets::RVA_Hack_ExitManual))(g_hackSys, nullptr);
        } else if (Offsets::RVA_GetLocalAvatar && Offsets::RVA_Hack_SwitchTo) {
            void* av = ((tGetLocalAvFn)(g_gaBase + Offsets::RVA_GetLocalAvatar))(nullptr);
            if (av) ((tSwitchCtrlFn)(g_gaBase + Offsets::RVA_Hack_SwitchTo))(g_hackSys, av, nullptr);
        }
        g_cfg.fun_transform_active = false;
        return;
    }
    // Trigger mapped input key for the controlled enemy attack
    const WORD keys[4] = { VK_LBUTTON, VK_RBUTTON, 'E', 'Q' };
    if (g_cfg.fun_selected_attack >= 0 && g_cfg.fun_selected_attack < 4) {
        WORD vk = keys[g_cfg.fun_selected_attack];
        if (vk == VK_LBUTTON) {
            mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
            mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
        } else if (vk == VK_RBUTTON) {
            mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, 0);
            mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, 0);
        } else {
            keybd_event((BYTE)vk, 0, 0, 0);
            keybd_event((BYTE)vk, 0, KEYEVENTF_KEYUP, 0);
        }
    }
}

// ============================================================
// GameAssembly IL2CPP hooks — FPS + VSync + FOV + AutoSkip
// ============================================================
static void __fastcall hkSetTargetFPS(int fps, void* mi) {
    if (g_cfg.fps_unlock) fps = g_cfg.target_fps;
    oSetTargetFPS(fps, mi);
}
static void __fastcall hkSetVSync(int count, void* mi) {
    if (g_cfg.fps_unlock) count = 0;
    oSetVSync(count, mi);
}
static void __fastcall hkSetFOV(void* cam, float fov, void* mi) {
    if (g_cfg.fov_changer) fov = g_cfg.target_fov;
    oSetFOV(cam, fov, mi);
}
static void __fastcall hkPushCamState(void* self, void* state, void* mi) {
    if (g_cfg.fov_changer && state) {
        *(float*)state = g_cfg.target_fov; // CameraState.m_Lens.FieldOfView @ +0x00
    }
    ApplyFly();
    ApplyPlayerSpeed();
    UpdatePlayerTransform();
    DexExplorer::SetPlayerRootGO(g_playerRootGO);
    DexExplorer::OnMainThreadTick(g_gaBase, g_playerTransform);
    oPushCamState(self, state, mi);
}

static void __fastcall hkChatPlusUpdate(void* self, void* mi) {
    oChatPlusUpdate(self, mi);
    if (g_cfg.auto_skip && g_gaBase) {
        static ULONGLONG lastSkip = 0;
        ULONGLONG now = GetTickCount64();
        if (now - lastSkip >= 150) {
            lastSkip = now;
            if (Offsets::RVA_ChatPlus_StartSkip)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_ChatPlus_StartSkip))(self, nullptr);
            if (Offsets::RVA_ChatPlus_SkipStoryPlay)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_ChatPlus_SkipStoryPlay))(self, nullptr);
        }
    }
}
static void __fastcall hkMainCityUpdate(void* self, void* mi) {
    oMainCityUpdate(self, mi);
    if (g_cfg.auto_skip && g_gaBase) {
        static ULONGLONG lastSkip = 0;
        ULONGLONG now = GetTickCount64();
        if (now - lastSkip >= 150) {
            lastSkip = now;
            if (Offsets::RVA_MainCity_StartSkip)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_MainCity_StartSkip))(self, nullptr);
            if (Offsets::RVA_MainCity_SkipStoryPlay)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_MainCity_SkipStoryPlay))(self, nullptr);
        }
    }
}
static void __fastcall hkChatUpdateSkip(void* self, void* node, void* mi) {
    if (self && (g_cfg.auto_dialogues || g_cfg.auto_skip)) {
        *(bool*)((uintptr_t)self + 0x388) = true; // UIBaseChatPlayController.Auto
        if (g_cfg.auto_skip && g_gaBase && Offsets::RVA_Chat_StartSkip)
            ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Chat_StartSkip))(self, nullptr);
    }
    oChatUpdateSkip(self, node, mi);
}
static void __fastcall hkChatOnNodeRun(void* self, void* node, void* mi) {
    if (self && (g_cfg.auto_dialogues || g_cfg.auto_skip)) {
        *(bool*)((uintptr_t)self + 0x388) = true;
    }
    oChatOnNodeRun(self, node, mi);
}
static bool __fastcall hkGetCanAutoNext(void* self, void* mi) {
    if (g_cfg.auto_dialogues || g_cfg.auto_skip) return true;
    return oGetCanAutoNext(self, mi);
}
static void __fastcall hkShowTrans(void* self, void* node, void* transList, void* mi) {
    oShowTrans(self, node, transList, mi);
    if (!g_cfg.auto_dialogues || !self || !transList || !g_gaBase) return;
    // List<MainCityChatTransitionDisplayItem>: _items @ +0x10, _size @ +0x18
    void* items = *(void**)((uintptr_t)transList + 0x10);
    int   count = *(int*)((uintptr_t)transList + 0x18);
    if (!items || count <= 0 || count > 16) return;
    // Stop auto-selecting if any option has an indicator iconId != 0 (combat / quest / etc.)
    for (int i = 0; i < count; ++i) {
        void* item = *(void**)((uintptr_t)items + 0x20 + (size_t)i * sizeof(void*));
        if (item && *(int*)((uintptr_t)item + 0x1C) != 0) {
            return;
        }
    }
    if (Offsets::RVA_MainCity_GetOptBtn && Offsets::RVA_UIBtn_GetBase) {
        void* optCtrl = ((tGetOptBtnFn)(g_gaBase + Offsets::RVA_MainCity_GetOptBtn))(self, 0, nullptr);
        if (optCtrl) {
            void* btnWrap = *(void**)((uintptr_t)optCtrl + 0x30);
            if (btnWrap) {
                void* uiBtn = ((tGetTransformFn)(g_gaBase + Offsets::RVA_UIBtn_GetBase))(btnWrap, nullptr);
                if (uiBtn && *(void***)uiBtn) {
                    // Invoke UIButtonBase virtual click handler at vtable +0x2B0 (verified in FOKFPOHPJFF::EMAJJEHKOAC)
                    auto fnClick = (void(__fastcall*)(void*, void*))((*(void***)uiBtn)[0x2B0 / sizeof(void*)]);
                    if (fnClick) fnClick(uiBtn, nullptr);
                }
            }
        }
    }
}

// --- Element Mapping (All 12 elements from DamageElementType / FFPDONFPEEE / EVariantElement) ---
static void MapSelectedElement(int idx, int& outDmgElem, int& outSpecialText, int& outVariantElem) {
    // DamageElementType: Physics=200, Fire=201, Ice=202, Elec=203, Wind=204, Ether=205, Lumen=300
    // SpecialDamageTextType: None=0, Frostburn=13, EtherYixuan=16, StrikeShunguang=19, Lumen=24, FireSunbringer=30
    // EVariantElement: Default=0, FrostFire=1, EtherAuricInk=2, ForceStrike=3, ZhenZhenAssault=4, SunbringerFire=5
    static const int dmgElems[12]    = { 200, 201, 202, 203, 204, 205, 300, 202, 205, 200, 201, 200 };
    static const int specialTexts[12]= {   0,   0,   0,   0,   0,   0,  24,  13,  16,  19,  30,   0 };
    static const int varElems[12]    = {   0,   0,   0,   0,   0,   0,   0,   1,   2,   3,   5,   4 };
    if (idx < 0 || idx >= 12) idx = 0;
    outDmgElem     = dmgElems[idx];
    outSpecialText = specialTexts[idx];
    outVariantElem = varElems[idx];
}

static int MapFfpElement(int idx) {
    // FFPDONFPEEE: None=0, Physics=1, Fire=2, Ice=3, Elec=4, Wind=5, Ether=6, FrostFire=7, EtherAuricInk=8, ZhenZhenAssault=9, Lumen=10, SunbringerFire=11
    static const int ffpElems[12] = { 1, 2, 3, 4, 5, 6, 10, 7, 8, 1, 11, 9 };
    if (idx < 0 || idx >= 12) idx = 0;
    return ffpElems[idx];
}

static void TriggerAutoParryOrDodge(bool parry) {
    static ULONGLONG lastTrig = 0;
    ULONGLONG now = GetTickCount64();
    if (now - lastTrig < 150) return;
    lastTrig = now;
    if (parry) {
        if (g_airCombatSys && g_gaBase && Offsets::RVA_AirCombat_ParryBtn)
            ((tVoidMethodFn)(g_gaBase + Offsets::RVA_AirCombat_ParryBtn))(g_airCombatSys, nullptr);
        keybd_event(VK_SPACE, 0, 0, 0);
        keybd_event(VK_SPACE, 0, KEYEVENTF_KEYUP, 0);
    } else {
        keybd_event(VK_LSHIFT, 0, 0, 0);
        keybd_event(VK_LSHIFT, 0, KEYEVENTF_KEYUP, 0);
    }
}

static thread_local bool t_inMultiHit = false;
static void* g_lastPlayerHitInfo = nullptr;

static bool IsPlayerHitInfo(void* hitInfo) {
    if (!hitInfo) return false;
    if (hitInfo == g_lastPlayerHitInfo) return true;
    int attackerType = *(int*)((uintptr_t)hitInfo + 0x114); // EntityType HNDMNEAGIDF
    return attackerType == 1 /*Avatar*/ || attackerType == 20 /*Buddy*/;
}

// --- Real Combat: OGBEGJDPEFG::BIGIAFLOEOC (static, 11 args) ---
// GOD MODE v4: we NO LONGER swallow hits in the combat pipeline (that
// blocked outgoing damage too and made enemies unhittable). The player
// is protected per-frame via HackControllableSubsystem::SetLocalAvatar
//Invincible(true) — the game's own flag, local avatar only. Enemies
// always remain fully hittable.
// UNHITTABLE (separate toggle): swallows a hit ONLY when its TARGET is
// the local player — the attack whiffs (no damage/stagger/hitstop).
// Hits where the player is the ATTACKER have target != player, so they
// pass through and enemies stay hittable.
static void __fastcall hkCombatResolveHit(void* hitCtrl, void* target, void* hitInfo, void* skillCtx,
                                          void* attacker, void* attr1, void* fhd, void* obl,
                                          void* attr2, uint32_t hashVal, bool flag, void* mi) {
    if (target)   TrackEntity(target);
    if (attacker) TrackEntity(attacker);

    if (g_cfg.unhittable && IsPlayerEntity(target))
        return;                                   // OnHit block: enemy attack never lands on me

    // auto parry/dodge: trigger the move, but let the hit continue so
    // game logic stays consistent (parry itself negates on success).
    if (IsPlayerEntity(target)) {
        if (g_cfg.auto_parry) TriggerAutoParryOrDodge(true);
        else if (g_cfg.auto_dodge) TriggerAutoParryOrDodge(false);
    }

    if (hitInfo && IsPlayerEntity(attacker) && g_cfg.element_changer) {
        g_lastPlayerHitInfo = hitInfo;
        int dmgElem = 200, specText = 0, varEl = 0;
        MapSelectedElement(g_cfg.selected_element, dmgElem, specText, varEl);
        *(int*)((uintptr_t)hitInfo + 0xE0) = dmgElem;
        if (specText != 0) {
            *(bool*)((uintptr_t)hitInfo + 0x202) = true;
            *(int*)((uintptr_t)hitInfo + 0xFC)   = specText;
        }
    }

    oCombatResolveHit(hitCtrl, target, hitInfo, skillCtx, attacker, attr1, fhd, obl, attr2, hashVal, flag, mi);

    if (!t_inMultiHit && g_cfg.multi_hit && IsEnemyEntity(target)) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i) {
            oCombatResolveHit(hitCtrl, target, hitInfo, skillCtx, attacker, attr1, fhd, obl, attr2, hashVal, flag, mi);
        }
        t_inMultiHit = false;
    }
}

static void __fastcall hkCombatTryHit(void* self, void* hitCtrl, void* target, bool b1, bool b2, bool b3, void* mi) {
    if (target) TrackEntity(target);
    if (IsPlayerEntity(target)) {
        if (g_cfg.auto_parry) TriggerAutoParryOrDodge(true);
        else if (g_cfg.auto_dodge) TriggerAutoParryOrDodge(false);
        // god mode: no return — invincible flag protects the player;
        // the hit proceeds so enemies stay hittable.
    }
    oCombatTryHit(self, hitCtrl, target, b1, b2, b3, mi);
}

static void __fastcall hkCombatHitDirect(void* hitStruct, void* target, void* mi) {
    if (target) TrackEntity(target);
    if (IsPlayerEntity(target)) {
        if (g_cfg.auto_parry) TriggerAutoParryOrDodge(true);
        else if (g_cfg.auto_dodge) TriggerAutoParryOrDodge(false);
    }
    oCombatHitDirect(hitStruct, target, mi);
    if (!t_inMultiHit && g_cfg.multi_hit && IsEnemyEntity(target)) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i)
            oCombatHitDirect(hitStruct, target, mi);
        t_inMultiHit = false;
    }
}

static void __fastcall hkCombatHitDirect2(void* hitStruct, void* target, void* mi) {
    if (target) TrackEntity(target);
    if (IsPlayerEntity(target)) {
        if (g_cfg.auto_parry) TriggerAutoParryOrDodge(true);
        else if (g_cfg.auto_dodge) TriggerAutoParryOrDodge(false);
    }
    oCombatHitDirect2(hitStruct, target, mi);
    if (!t_inMultiHit && g_cfg.multi_hit && IsEnemyEntity(target)) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i)
            oCombatHitDirect2(hitStruct, target, mi);
        t_inMultiHit = false;
    }
}

static void __fastcall hkCombatEntityTick(void* self, void* fhd, void* mi) {
    oCombatEntityTick(self, fhd, mi);
    if (!fhd) return;
    g_inBattle = true;
    g_lastBattleTick = GetTickCount64();
    void* ent = *(void**)((uintptr_t)fhd + 0x38); // Verified @ 0x1413F3D9
    if (!ent) return;
    TrackEntity(ent);

    if (IsPlayerEntity(ent)) {
        void* pTf = *(void**)((uintptr_t)ent + 0x40);
        if (pTf) g_playerTransform = pTf;
        return;
    }

    if (IsEnemyEntity(ent)) {
        // Enemies Fight Each Other: assign alternating enemy camps (TeamEvil=1, TeamNeutral=3, TeamEvil_2=6)
        static const int fightCamps[3] = { 1, 3, 6 };
        if (g_cfg.enemies_fight_each_other) {
            int desiredCamp = fightCamps[((uintptr_t)ent >> 4) % 3];
            *(int*)((uintptr_t)fhd + 0x158) = desiredCamp;
        } else {
            int curCamp = *(int*)((uintptr_t)fhd + 0x158);
            if (curCamp == 3 || curCamp == 6) *(int*)((uintptr_t)fhd + 0x158) = 1;
        }
        void* props = SafeGetEntityProps(ent);
        if (g_cfg.always_stun && props && oKbfPropModMain && g_gaBase && Offsets::RVA_KBF_GetProp) {
            double maxStun = ((tGetPropFn)(g_gaBase + Offsets::RVA_KBF_GetProp))(props, 12 /*MaxStun*/, nullptr, nullptr);
            if (maxStun > 0.0)
                oKbfPropModMain(props, 11 /*CurStun*/, nullptr, 3 /*Replace*/, maxStun, nullptr);
        }
        if (g_cfg.dumb_enemies && oSetAIActive)
            oSetAIActive(ent, false, 0, nullptr);
        if (g_cfg.freeze_enemies) {
            void* mTf = *(void**)((uintptr_t)ent + 0x40);
            if (mTf && g_gaBase && Offsets::RVA_Transform_GetPosition && Offsets::RVA_Transform_SetPosition) {
                static void* s_frozenEnt[64] = {};
                static Vec3  s_frozenPos[64] = {};
                int slot = -1;
                for (int i = 0; i < 64; ++i) {
                    if (s_frozenEnt[i] == ent) { slot = i; break; }
                    if (s_frozenEnt[i] == nullptr && slot == -1) slot = i;
                }
                if (slot >= 0) {
                    if (s_frozenEnt[slot] != ent) {
                        s_frozenEnt[slot] = ent;
                        s_frozenPos[slot] = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition))(mTf, nullptr);
                    }
                    ((tSetVector3Fn)(g_gaBase + Offsets::RVA_Transform_SetPosition))(mTf, &s_frozenPos[slot], nullptr);
                }
            }
        }
    }
}

// --- Combat: AJHNCLKBPII::NONMCHCKNPL & FHBCEDBPPBN & LD_DecreaseHpNode ---
static void __fastcall hkAjhnApplyHit(void* self, void* target, void* source, int elemType, void* strObj, void* mi) {
    if (target) TrackEntity(target);
    if (source) TrackEntity(source);

    if (g_cfg.unhittable && IsPlayerEntity(target))
        return;                                   // AJHN hit layer: block hits aimed at me

    if (IsPlayerEntity(target)) {
        if (g_cfg.auto_parry) TriggerAutoParryOrDodge(true);
        else if (g_cfg.auto_dodge) TriggerAutoParryOrDodge(false);
        // god mode: hit proceeds; invincible flag absorbs the damage.
    }

    if (g_cfg.element_changer && IsEnemyEntity(target)) {
        int dmgElem = 200, spec = 0, varEl = 0;
        MapSelectedElement(g_cfg.selected_element, dmgElem, spec, varEl);
        elemType = dmgElem;
    }

    oAjhnApplyHit(self, target, source, elemType, strObj, mi);

    if (!t_inMultiHit && g_cfg.multi_hit && IsEnemyEntity(target)) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i) {
            oAjhnApplyHit(self, target, source, elemType, strObj, mi);
        }
        t_inMultiHit = false;
    }
}

static void __fastcall hkAjhnApplyHitAdv(void* self, void* target, void* source, void* hitData,
                                         bool b1, bool b2, bool b3, void* mi) {
    if (target) TrackEntity(target);
    if (source) TrackEntity(source);

    if (g_cfg.unhittable && IsPlayerEntity(target))
        return;                                   // AJHN adv layer: block hits aimed at me

    if (IsPlayerEntity(target)) {
        if (g_cfg.auto_parry) TriggerAutoParryOrDodge(true);
        else if (g_cfg.auto_dodge) TriggerAutoParryOrDodge(false);
    }

    oAjhnApplyHitAdv(self, target, source, hitData, b1, b2, b3, mi);

    if (!t_inMultiHit && g_cfg.multi_hit && IsEnemyEntity(target)) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i) {
            oAjhnApplyHitAdv(self, target, source, hitData, b1, b2, b3, mi);
        }
        t_inMultiHit = false;
    }
}

static bool __fastcall hkDecreaseHpNode(void* self, void* entity, int propModFn, float amount,
                                        float pct, bool ignoreInvinc, bool ignoreLifeLock, void* mi) {
    if (entity) TrackEntity(entity);
    // Scripted/boss HP drain on the local player only — safe to block:
    // the node is per-entity, so enemies are never affected.
    if (IsPlayerEntity(entity) && (g_cfg.god_mode || g_cfg.auto_dodge))
        return false;
    return oDecreaseHpNode(self, entity, propModFn, amount, pct, ignoreInvinc, ignoreLifeLock, mi);
}

static bool __fastcall hkDecreaseSpNode(void* self, void* entity, int propModFn, float amount,
                                        float pct, bool ignoreRatio, void* mi) {
    if (entity) TrackEntity(entity);
    if (g_cfg.instant_sp && IsPlayerEntity(entity))
        return false;
    return oDecreaseSpNode(self, entity, propModFn, amount, pct, ignoreRatio, mi);
}

// --- Combat: OnBeingHit + BeHit (FGMEMAHOLPB backup) ---
// v4: no god-mode returns — the invincible flag protects the player and
// every hit flows normally so enemies stay hittable.
// UNHITTABLE: the OLD "onhit" behavior — the player-side fighter gets NO
// hit processing at all (no stagger, no knockback, no hit-flash, no death
// flow), while every other fighter is untouched.
static void __fastcall hkOnBeingHit(void* self, void* hitInfo, void* mi) {
    if (!self) { oOnBeingHit(self, hitInfo, mi); return; }
    void* props = *(void**)((uintptr_t)self + 0x50);
    if (g_cfg.unhittable && IsPlayerPropsPtr(props))
        return;                                   // onhit block: attack whiffs through me
    if (IsPlayerPropsPtr(props)) {
        if (g_cfg.auto_parry) TriggerAutoParryOrDodge(true);
        else if (g_cfg.auto_dodge) TriggerAutoParryOrDodge(false);
    }
    oOnBeingHit(self, hitInfo, mi);
}

static void __fastcall hkBeHit(void* self, void* hitInfo, void* mi) {
    if (!self) { oBeHit(self, hitInfo, mi); return; }
    void* props = *(void**)((uintptr_t)self + 0x50);
    bool isMe = IsPlayerPropsPtr(props);
    if (g_cfg.unhittable && isMe)
        return;                                   // onhit block: attack whiffs through me
    if (isMe) {
        if (g_cfg.auto_parry) TriggerAutoParryOrDodge(true);
        else if (g_cfg.auto_dodge) TriggerAutoParryOrDodge(false);
    }
    oBeHit(self, hitInfo, mi);
    int camp = SafeGetFighterCamp(self);
    if (!isMe && IsEnemyCamp(camp) && !t_inMultiHit && g_cfg.multi_hit) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i) {
            oBeHit(self, hitInfo, mi);
        }
        t_inMultiHit = false;
    }
}

// --- Combat: Property Modifier (FGMEMAHOLPB::IKLEJJHOPEC & KBFJIEKNCHF variants) ---
// v4: god mode is handled by SetLocalAvatarInvincible — prop hooks only
// shape values (sprint/SP/ult/multiplier). Never early-return.
// Player detection is multi-signal: props match OR player camp (5/4/2)
// OR fighter known as the local player's fighter.
static bool IsPlayerSideFighter(void* self, int camp) {
    if (!self) return false;
    if (self == g_playerFighter) return true;
    void* props = *(void**)((uintptr_t)self + 0x50);
    if (props && props == g_playerProps) return true;
    if (g_playerProps && props && SafeGetEntityProps(g_localAvatarEnt) == props) return true;
    return IsPlayerCamp(camp);
}

static void ApplyPropModRules(bool isPlayer, int prop, int modFunc, double& val1) {
    if (isPlayer) {
        if (g_cfg.no_sprint_cd && (prop == 25 || prop == 569) && modFunc == 1 && val1 < 0.0)
            val1 = 0.0;   // block endurance drain (sprint/dash/run cost)
        if (g_cfg.instant_sp && prop == 7 && modFunc == 1) {
            if (val1 < 0.0) val1 = 0.0;
            else if (val1 > 0.0) val1 = 120.0;
        }
        if (g_cfg.instant_ult && prop == 59 && modFunc == 1) {
            if (val1 < 0.0) val1 = 0.0;
            else if (val1 > 0.0) val1 = 3000.0;
        }
        if (g_cfg.infinite_assist && (prop == 588 || prop == 25) && modFunc == 1 && val1 < 0.0)
            val1 = 0.0;
    } else {
        if (g_cfg.dmg_mult_enabled && prop == 0 && modFunc == 1 && val1 < 0.0)
            val1 *= (double)g_cfg.dmg_multiplier;
        if (g_cfg.always_stun && prop == 11 && modFunc == 1 && val1 > 0.0)
            val1 = 100000.0;
    }
}

static double __fastcall hkModifyProp(void* self, int prop, void* nameStr, int modFunc,
                                      double val1, double val2, void* mi) {
    if (self) {
        int camp = *(int*)((uintptr_t)self + 0xB0);
        TrackFighter(self, camp);
        bool isPlayer = IsPlayerSideFighter(self, camp);
        ApplyPropModRules(isPlayer, prop, modFunc, val1);
    }
    return oModifyProp(self, prop, nameStr, modFunc, val1, val2, mi);
}

static double __fastcall hkPropModKBF(void* self, int prop, void* nameStr, int modFunc,
                                      double val1, double val2, void* mi) {
    if (self) ApplyPropModRules(IsPlayerSideFighter(self, 5), prop, modFunc, val1);
    return oPropModKBF(self, prop, nameStr, modFunc, val1, val2, mi);
}

static double __fastcall hkKbfModProp4(void* self, int prop, void* nameStr, int modFunc, double val1, void* mi) {
    if (self) ApplyPropModRules(IsPlayerPropsPtr(self), prop, modFunc, val1);
    return oKbfModProp4(self, prop, nameStr, modFunc, val1, mi);
}

static double __fastcall hkKbfPropModMain(void* self, int prop, void* nameStr, int modFunc, double val1, void* mi) {
    if (self) {
        bool isPlayer = IsPlayerPropsPtr(self);
        ApplyPropModRules(isPlayer, prop, modFunc, val1);

        if (!isPlayer && prop == 0 /*CurHP*/ && modFunc == 1 /*Add*/ && val1 < 0.0) {
            if (g_cfg.one_shot_kill) {
                val1 = -99999999.0;
            } else if (!t_inMultiHit && g_cfg.multi_hit && g_cfg.multi_hit_count > 1) {
                t_inMultiHit = true;
                int extra = g_cfg.multi_hit_count - 1;
                for (int i = 0; i < extra && i < 20; ++i)
                    oKbfPropModMain(self, prop, nameStr, modFunc, val1, mi);
                t_inMultiHit = false;
            }
        }
    }
    return oKbfPropModMain(self, prop, nameStr, modFunc, val1, mi);
}

static double __fastcall hkKbfPropModInner(void* self, void* ecl, int prop, void* nameStr, int modFunc, double val1, void* mi) {
    if (self) ApplyPropModRules(IsPlayerPropsPtr(self), prop, modFunc, val1);
    return oKbfPropModInner(self, ecl, prop, nameStr, modFunc, val1, mi);
}

// --- Enemy AI Gate (GraphLogicUtil::SetAIActive) ---
static void __fastcall hkSetAIActive(void* entity, bool active, int flag, void* mi) {
    if (entity) TrackEntity(entity);
    if (g_cfg.dumb_enemies && active && IsEnemyEntity(entity)) {
        active = false;
    }
    oSetAIActive(entity, active, flag, mi);
}

// --- Per-frame Battle Tick (BattleRegionSubsystem::OnUpdate) + SetPos ---
static void __fastcall hkBattleRegionUpdate(void* self, void* mi) {
    oBattleRegionUpdate(self, mi);

    // The battle-region subsystem drives combat state — remember it so
    // Instant Win can end the battle even before any settlement call.
    if (!g_battleCtrl) g_battleCtrl = self;

    // Keep local avatar & props resolved
    UpdatePlayerTransform();

    // Auto-reset battle state when outside combat so battle-only hooks stay safe in city/overworld
    if (g_inBattle && (GetTickCount64() - g_lastBattleTick > 1500)) {
        g_inBattle = false;
        g_trackedEntities.clear();
        g_trackedFighters.clear();
        g_playerFighter = nullptr;
        g_playerProps   = nullptr;
    }

    // Instant Win (guarded by g_inBattle)
    if (g_cfg.instant_win_trig) {
        g_cfg.instant_win_trig = false;
        if (g_inBattle) {
            if (g_battleCtrl && oBattleEnd)
                oBattleEnd(g_battleCtrl, true, nullptr);
            if (g_gaBase && Offsets::RVA_Win_LevelEndStatic)
                ((tLevelEndStatFn)(g_gaBase + Offsets::RVA_Win_LevelEndStatic))(true, true, 0.0f, false, nullptr, nullptr);
            if (g_hadalSettleSys && g_gaBase && Offsets::RVA_Win_HadalBeginEnd)
                ((tBossBeginEndFn)(g_gaBase + Offsets::RVA_Win_HadalBeginEnd))(g_hadalSettleSys, true, nullptr);
            if (g_bossSettleSys && oBossBeginEnd)
                oBossBeginEnd(g_bossSettleSys, true, nullptr);
            if (g_gaBase && Offsets::RVA_Win_RequestDungeonEnd)
                ((tEndDungeonFn)(g_gaBase + Offsets::RVA_Win_RequestDungeonEnd))(true, nullptr, nullptr, nullptr);
            if (g_levelEndNode && oLevelEndInv)
                oLevelEndInv(g_levelEndNode, true, 0, false, 0.0f, false, nullptr);
            if (g_gaBase && Offsets::RVA_InstantWin)
                ((tEndDungeonFn)(g_gaBase + Offsets::RVA_InstantWin))(true, nullptr, nullptr, nullptr);
        }
    }

    if (!g_inBattle) return;

    // Per-frame top-ups on active player KBFJIEKNCHF
    if (g_playerProps && oKbfPropModMain) {
        if (g_cfg.instant_sp)
            oKbfPropModMain(g_playerProps, 7 /*CurSP*/, nullptr, 3 /*Replace*/, 120.0, nullptr);
        if (g_cfg.instant_ult)
            oKbfPropModMain(g_playerProps, 59 /*CurIndividualFever*/, nullptr, 3 /*Replace*/, 3000.0, nullptr);
        if (g_cfg.infinite_assist)
            oKbfPropModMain(g_playerProps, 588 /*CurRp*/, nullptr, 3 /*Replace*/, 6.0, nullptr);
        if (g_cfg.no_sprint_cd) {
            oKbfPropModMain(g_playerProps, 25  /*CurEndurance*/, nullptr, 3 /*Replace*/, 100.0, nullptr);
            oKbfPropModMain(g_playerProps, 569 /*Endurance_Battle*/, nullptr, 3 /*Replace*/, 100.0, nullptr);
        }
        if (g_cfg.element_changer) {
            int dmgElem = 200, spec = 0, varEl = 0;
            MapSelectedElement(g_cfg.selected_element, dmgElem, spec, varEl);
            oKbfPropModMain(g_playerProps, 48  /*AddedElementAccumulationRatio*/, nullptr, 3, 2.0, nullptr);
            oKbfPropModMain(g_playerProps, 578 /*AddedElementAccumulationRatio_Battle*/, nullptr, 3, 2.0, nullptr);
            // Boost matching elemental damage ratio (Physics=51, Fire=52, Ice=53, Elec=54, Ether=55, Wind=67)
            int elemProp = 51;
            if (dmgElem == 201) elemProp = 52;
            else if (dmgElem == 202) elemProp = 53;
            else if (dmgElem == 203) elemProp = 54;
            else if (dmgElem == 205) elemProp = 55;
            else if (dmgElem == 204) elemProp = 67;
            oKbfPropModMain(g_playerProps, elemProp, nullptr, 3, 1.5, nullptr);
            // Anomaly side: make the SELECTED element build up & proc hard
            // (attack effects + attribute detection read these).
            oKbfPropModMain(g_playerProps, 50 /*ElementAbnormalPower*/, nullptr, 3, 500.0, nullptr);
        }
    }

    if (g_hackSys && g_gaBase) {
        static bool s_wasInvinc = false;
        // GOD MODE (v4): the game's own invincible flag — local avatar ONLY.
        // Enemies keep full combat behaviour and stay hittable.
        bool wantInvinc = (g_cfg.invisible || g_cfg.god_mode || g_cfg.auto_dodge);
        if (wantInvinc) {
            s_wasInvinc = true;
            if (Offsets::RVA_Hack_SetInvincible)
                ((tSetInvincFn)(g_gaBase + Offsets::RVA_Hack_SetInvincible))(g_hackSys, true, nullptr);
            if (g_cfg.invisible && Offsets::RVA_Hack_ClearAlert)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Hack_ClearAlert))(g_hackSys, nullptr);
        } else if (s_wasInvinc) {
            s_wasInvinc = false;
            if (Offsets::RVA_Hack_SetInvincible)
                ((tSetInvincFn)(g_gaBase + Offsets::RVA_Hack_SetInvincible))(g_hackSys, false, nullptr);
        }
    }

    ULONGLONG now = GetTickCount64();
    Vec3 pPos = { 0.f, 0.f, 0.f };
    bool hasPPos = false;
    if (g_playerTransform && g_gaBase && Offsets::RVA_Transform_GetPosition) {
        pPos = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition))(g_playerTransform, nullptr);
        hasPPos = true;
    } else if (g_playerFighter) {
        pPos = *(Vec3*)((uintptr_t)g_playerFighter + 0xDC);
        hasPPos = true;
    }

    Vec3 vacTargetPos = pPos;
    if (hasPPos && g_cfg.mob_vacuum) {
        Vec3 fwd{}, right{};
        GetCameraBasis(fwd, right);
        float lenXZ = sqrtf(fwd.x * fwd.x + fwd.z * fwd.z);
        if (lenXZ > 0.001f) {
            vacTargetPos.x += (fwd.x / lenXZ) * g_cfg.mob_vacuum_dist;
            vacTargetPos.z += (fwd.z / lenXZ) * g_cfg.mob_vacuum_dist;
        }
    }

    static ULONGLONG lastVac = 0;
    bool doVac = hasPPos && g_cfg.mob_vacuum && (now - lastVac >= (ULONGLONG)(g_cfg.mob_vacuum_iv * 1000.0f));
    if (doVac) lastVac = now;

    // Entity-level loop (Dumb Enemies, Kill Aura using MaxHP, Fixed-distance Mob Vacuum)
    for (auto& te : g_trackedEntities) {
        if (now - te.lastSeen > 8000 || !te.ent || !IsEnemyEntity(te.ent)) continue;
        if (g_cfg.dumb_enemies && !te.aiDisabled && oSetAIActive) {
            te.aiDisabled = true;
            oSetAIActive(te.ent, false, 0, nullptr);
        } else if (!g_cfg.dumb_enemies && te.aiDisabled && oSetAIActive) {
            te.aiDisabled = false;
            oSetAIActive(te.ent, true, 0, nullptr);
        }
        if (g_cfg.kill_aura && hasPPos && te.props && oKbfPropModMain && (now - te.lastKill >= 250)) {
            void* mTf = *(void**)((uintptr_t)te.ent + 0x40);
            if (mTf && g_gaBase && Offsets::RVA_Transform_GetPosition) {
                Vec3 mPos = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition))(mTf, nullptr);
                float dx = mPos.x - pPos.x, dy = mPos.y - pPos.y, dz = mPos.z - pPos.z;
                if (dx * dx + dy * dy + dz * dz <= g_cfg.kill_aura_range * g_cfg.kill_aura_range) {
                    te.lastKill = now;
                    double maxHp = 9999999.0;
                    if (Offsets::RVA_KBF_GetProp)
                        maxHp = ((tGetPropFn)(g_gaBase + Offsets::RVA_KBF_GetProp))(te.props, 1 /*MaxHP*/, nullptr, nullptr);
                    if (maxHp <= 0.0) maxHp = 9999999.0;
                    oKbfPropModMain(te.props, 0 /*CurHP*/, nullptr, 1 /*Add*/, -maxHp, nullptr);
                    oKbfPropModMain(te.props, 0 /*CurHP*/, nullptr, 3 /*Replace*/, 0.0, nullptr);
                }
            }
        }
        if (doVac) {
            void* mTf = *(void**)((uintptr_t)te.ent + 0x40);
            if (mTf && g_gaBase && Offsets::RVA_Transform_SetPosition)
                ((tSetVector3Fn)(g_gaBase + Offsets::RVA_Transform_SetPosition))(mTf, &vacTargetPos, nullptr);
            if (g_gaBase && Offsets::RVA_Fly_TeleportToPos)
                ((tTeleportPosFn)(g_gaBase + Offsets::RVA_Fly_TeleportToPos))(te.ent, &vacTargetPos, 0.0f, nullptr, nullptr);
        }
    }

    // Fighter-level fallback loop
    if (!g_playerFighter) return;
    for (auto& tf : g_trackedFighters) {
        if (now - tf.lastSeen > 5000 || !IsEnemyCamp(tf.camp) || !tf.ptr) continue;
        if (g_cfg.kill_aura && oModifyProp && (now - tf.lastKill >= 250)) {
            Vec3 mPos = *(Vec3*)((uintptr_t)tf.ptr + 0xDC);
            float dx = mPos.x - pPos.x, dy = mPos.y - pPos.y, dz = mPos.z - pPos.z;
            float range = g_cfg.kill_aura_range;
            if (dx * dx + dy * dy + dz * dz <= range * range) {
                tf.lastKill = now;
                oModifyProp(tf.ptr, 0 /*CurHP*/, nullptr, 1 /*Add*/, -9999999.0, 0.0, nullptr);
            }
        }
        if (doVac && oFighterSetPos) {
            oFighterSetPos(tf.ptr, &pPos, nullptr);
        }
    }
}

static void __fastcall hkFighterSetPos(void* self, const Vec3* pos, void* mi) {
    if (self && pos) {
        int camp = *(int*)((uintptr_t)self + 0xB0);
        TrackFighter(self, camp);
        if (IsEnemyCamp(camp)) {
            if (g_cfg.freeze_enemies) return;                    // frozen enemies stay put
            if (g_cfg.mob_vacuum && g_playerFighter) {           // vacuum pulls them in
                Vec3 pPos = *(Vec3*)((uintptr_t)g_playerFighter + 0xDC);
                oFighterSetPos(self, &pPos, mi);
                return;
            }
        } else if (g_cfg.noclip && self == g_playerFighter && !t_inOurFlyWrite) {
            // FLY FIX: the fighter logic itself re-asserts position (ground
            // snap / gravity pull). Block it while flying — only OUR write
            // may move the player.
            return;
        }
    }
    oFighterSetPos(self, pos, mi);
}

// ============================================================
// UID v4 — remember the ORIGINAL uid text; when the toggle turns off
// we write it back to the profile view so the panel truly reverts.
// ============================================================
static std::string g_uidOriginal;
static bool        g_uidHadOriginal = false;
static bool        g_uidWasOn       = false;

static void RememberOriginalUid(const wchar_t* ws, int len) {
    if (g_uidHadOriginal || len <= 0 || len > 64) return;
    char buf[192] = {};
    WideCharToMultiByte(CP_UTF8, 0, ws, len, buf, sizeof(buf) - 1, nullptr, nullptr);
    std::string s(buf);
    if (s.find("UID") != std::string::npos) {
        g_uidOriginal = s;
        g_uidHadOriginal = true;
    }
}

static void* g_lastUidCtrl = nullptr;

// SEH-safe pointer read (POD-only → C2712-safe)
static bool SafeReadPtr(void* base, uintptr_t off, void** out) {
    if (!base) return false;
    __try {
        *out = *(void**)((uintptr_t)base + off);
        return *out != nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// C2712-safe raw write via the object's REAL vtable (works for both
// UI.Text and TMP_Text — verified slot 0x350, from the build where the
// UID changer worked; direct base-class RVA calls broke it because the
// profile view uses a derived text component).
static void TryWriteUidTextViaVtable(void* uidTxt, void* strObj) {
    if (!uidTxt || !strObj) return;
    __try {
        void** vt = *(void***)uidTxt;
        if (!vt) return;
        auto fnSetTxt = (void(__fastcall*)(void*, void*, void*))(vt[0x350 / sizeof(void*)]);
        if (fnSetTxt) fnSetTxt(uidTxt, strObj, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

// Build an Il2Cpp string from UTF-8 (raw POD helper, C2712-safe)
static void* TryMakeIl2CppStringRaw(const char* s, int len) {
    if (!g_gaBase || !Offsets::RVA_String_FastAlloc || !s || len <= 0) return nullptr;
    __try {
        void* out = ((tFastAllocStrFn)(g_gaBase + Offsets::RVA_String_FastAlloc))(len, nullptr);
        if (out) {
            wchar_t* dst = (wchar_t*)((uintptr_t)out + 0x14);
            for (int i = 0; i < len; ++i) dst[i] = (wchar_t)(unsigned char)s[i];
        }
        return out;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

static void RestoreOriginalUidView() {
    if (!g_uidHadOriginal || !g_lastUidCtrl) return;
    void* view = nullptr;
    if (!SafeReadPtr(g_lastUidCtrl, 0x318, &view) || !view) return;
    void* uidTxt = nullptr;
    if (!SafeReadPtr(view, 0x70, &uidTxt) || !uidTxt) return;
    void* s = TryMakeIl2CppStringRaw(g_uidOriginal.c_str(), (int)g_uidOriginal.size());
    if (s) TryWriteUidTextViaVtable(uidTxt, s);
    // Let the game re-render the TRUE uid through its own update path
    // (the hook is neutral when the toggle is off, so the real value
    // flows through and gets re-captured for the next cycle).
    if (oUidUpdateInfo) {
        __try { oUidUpdateInfo(g_lastUidCtrl, nullptr); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    } else if (oUidTipsRefresh) {
        __try { oUidTipsRefresh(g_lastUidCtrl, nullptr); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    g_uidHadOriginal = false;
    g_uidOriginal.clear();
}

// --- UID Changer (UnityEngine.UI.Text::set_text) ---
static void __fastcall hkSetTmpText(void* self, void* strObj, void* mi) {
    if (g_cfg.uid_changer && strObj && g_gaBase && Offsets::RVA_String_FastAlloc) {
        int len = *(int*)((uintptr_t)strObj + 0x10);
        if (len >= 4 && len < 64) {
            const wchar_t* ws = (const wchar_t*)((uintptr_t)strObj + 0x14);
            std::wstring s(ws, len);
            if (s.find(L"UID") != std::wstring::npos) {
                std::wstring newUid(g_cfg.custom_uid, g_cfg.custom_uid + strlen(g_cfg.custom_uid));
                std::wstring replaced = L"UID: " + newUid;
                void* newStr = ((tFastAllocStrFn)(g_gaBase + Offsets::RVA_String_FastAlloc))((int)replaced.size(), nullptr);
                if (newStr) {
                    memcpy((void*)((uintptr_t)newStr + 0x14), replaced.c_str(), replaced.size() * sizeof(wchar_t));
                    oSetTmpText(self, newStr, mi);
                    return;
                }
            }
        }
    }
    oSetTmpText(self, strObj, mi);
}

static void __fastcall hkSetText(void* self, void* strObj, void* mi) {
    if (!g_cfg.uid_changer && strObj) {
        int len = *(int*)((uintptr_t)strObj + 0x10);
        if (len >= 4 && len < 64)
            RememberOriginalUid((const wchar_t*)((uintptr_t)strObj + 0x14), len);
    }
    if (g_cfg.uid_changer && strObj && g_gaBase && Offsets::RVA_String_FastAlloc) {
        int len = *(int*)((uintptr_t)strObj + 0x10);
        if (len >= 4 && len < 64) {
            const wchar_t* ws = (const wchar_t*)((uintptr_t)strObj + 0x14);
            std::wstring s(ws, len);
            if (s.find(L"UID") != std::wstring::npos) {
                std::wstring newUid(g_cfg.custom_uid, g_cfg.custom_uid + strlen(g_cfg.custom_uid));
                std::wstring replaced = L"UID: " + newUid;
                void* newStr = ((tFastAllocStrFn)(g_gaBase + Offsets::RVA_String_FastAlloc))((int)replaced.size(), nullptr);
                if (newStr) {
                    memcpy((void*)((uintptr_t)newStr + 0x14), replaced.c_str(), replaced.size() * sizeof(wchar_t));
                    oSetText(self, newStr, mi);
                    return;
                }
            }
        }
    }
    oSetText(self, strObj, mi);
}

static void* MakeCustomUidIl2CppString(bool withPrefix) {
    if (!g_gaBase || !Offsets::RVA_String_FastAlloc) return nullptr;
    std::wstring newUid(g_cfg.custom_uid, g_cfg.custom_uid + strlen(g_cfg.custom_uid));
    std::wstring full = withPrefix ? (L"UID: " + newUid) : newUid;
    void* newStr = ((tFastAllocStrFn)(g_gaBase + Offsets::RVA_String_FastAlloc))((int)full.size(), nullptr);
    if (newStr) memcpy((void*)((uintptr_t)newStr + 0x14), full.c_str(), full.size() * sizeof(wchar_t));
    return newStr;
}

static void* __fastcall hkUidGetShown(void* self, void* mi) {
    if (g_cfg.uid_changer) {
        if (void* s = MakeCustomUidIl2CppString(true)) return s;
    }
    void* orig = oUidGetShown(self, mi);
    // Capture the game's true UID text whenever we're neutral — this is
    // the most reliable "original" source for the restore-on-off.
    if (!g_cfg.uid_changer && orig && !g_uidHadOriginal) {
        int len = 0;
        __try {
            len = *(int*)((uintptr_t)orig + 0x10);
            if (len > 0 && len < 64) {
                const wchar_t* ws = (const wchar_t*)((uintptr_t)orig + 0x14);
                RememberOriginalUid(ws, len);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    return orig;
}

static void ApplyCustomUidToView(void* ctrl) {
    if (!g_cfg.uid_changer || !ctrl) return;
    void* view = nullptr;
    if (!SafeReadPtr(ctrl, 0x318, &view) || !view) return;
    void* uidTxt = nullptr;
    if (!SafeReadPtr(view, 0x70, &uidTxt) || !uidTxt) return;
    if (void* s = MakeCustomUidIl2CppString(true))
        TryWriteUidTextViaVtable(uidTxt, s);   // verified virtual slot 0x350
}

static void __fastcall hkUidUpdateInfo(void* self, void* mi) {
    oUidUpdateInfo(self, mi);
    ApplyCustomUidToView(self);
}

static void __fastcall hkUidTipsRefresh(void* self, void* mi) {
    oUidTipsRefresh(self, mi);
    ApplyCustomUidToView(self);
}

static void __fastcall hkUidTipsUpdate(void* self, void* mi) {
    oUidTipsUpdate(self, mi);
    if (self) g_lastUidCtrl = self;
    // Revert to the ORIGINAL uid the moment the toggle turns off.
    if (g_uidWasOn && !g_cfg.uid_changer) {
        g_uidWasOn = false;
        RestoreOriginalUidView();
    } else if (g_cfg.uid_changer) {
        g_uidWasOn = true;
    }
    static ULONGLONG lastUidTick = 0;
    ULONGLONG now = GetTickCount64();
    if (now - lastUidTick >= 250) {
        lastUidTick = now;
        if (g_cfg.uid_changer) ApplyCustomUidToView(self);
    }
}

// ============================================================
// AUTO DIALOGUES v4.1 — three independent drivers, NONE of which
// need the on-screen buttons to exist:
//   1) TypeTextComponent::Update hook: call the game's own
//      SkipTypeText() so the current line completes instantly.
//      Gated by IsSkippable() so fixed UI labels are untouched.
//   2) Every 350ms: OnClickTalkUI(true) — the game's INTERNAL
//      auto-advance entry (isAutoClick=true is exactly what the
//      game's own AUTO mode passes; not a button simulation).
//   3) Once per dialogue session: OnClickChangeAutoPlayStateFrom
//      Outside() — the public "turn AUTO on from outside the UI"
//      API (the plain OnClickChangeAutoPlayState is a TOGGLE and
//      can flip the player's own setting the wrong way).
// Works in story (galgame), main-city chat and commission chat.
// ============================================================
static void* g_galgameCtrl    = nullptr;
static void* g_galgameSession = nullptr;   // controller instance of the CURRENT dialogue session
static bool  g_galAutoToggled = false;     // AUTO already enabled for this session?

static void __fastcall hkTypeTextUpdate(void* self, void* mi) {
    oTypeTextUpdate(self, mi);
    if (!self || !g_gaBase) return;
    if (!g_cfg.auto_dialogues && !g_cfg.auto_skip) return;
    // Dialogue lines are "skippable"; other typewriter texts are not.
    bool skippable = true;
    if (Offsets::RVA_TypeText_IsSkippable)
        skippable = ((tBoolMethodFn)(g_gaBase + Offsets::RVA_TypeText_IsSkippable))(self, nullptr);
    if (skippable && Offsets::RVA_TypeText_Skip)
        ((tVoidMethodFn)(g_gaBase + Offsets::RVA_TypeText_Skip))(self, nullptr); // instant line, no button needed
}

static void __fastcall hkGalgameUpdate(void* self, void* mi) {
    oGalgameUpdate(self, mi);
    if (!self) return;
    g_galgameCtrl = self;
    if (self != g_galgameSession) {          // a NEW dialogue session started
        g_galgameSession = self;
        g_galAutoToggled = false;
    }
    if (!g_cfg.auto_dialogues && !g_cfg.auto_skip) return;

    static ULONGLONG lastNext = 0;
    static ULONGLONG lastSkip = 0;
    ULONGLONG now = GetTickCount64();

    if (g_cfg.auto_dialogues) {
        // Turn the game's AUTO mode on once per dialogue session — through
        // the external entry point so no button has to exist on screen.
        if (!g_galAutoToggled) {
            if (Offsets::RVA_Galgame_AutoPlayOutside)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Galgame_AutoPlayOutside))(self, nullptr);
            else if (Offsets::RVA_Galgame_AutoPlayToggle)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Galgame_AutoPlayToggle))(self, nullptr);
            g_galAutoToggled = true;
        }
        // And tap the game's internal auto-advance so even un-autoable
        // (narrator / choice-free) lines keep moving.
        if (now - lastNext >= 350) {
            lastNext = now;
            if (Offsets::RVA_Galgame_TalkNext)
                ((void(__fastcall*)(void*, bool, void*))(g_gaBase + Offsets::RVA_Galgame_TalkNext))(self, true, nullptr);
            else if (Offsets::RVA_Galgame_ChatNextBtn)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Galgame_ChatNextBtn))(self, nullptr);
            else if (Offsets::RVA_Galgame_NarratorNext)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Galgame_NarratorNext))(self, nullptr);
        }
    }
    if (g_cfg.auto_skip && now - lastSkip >= 900) {
        // Trigger the game's own SKIP option (direct call, button-free)
        lastSkip = now;
        if (Offsets::RVA_Galgame_SkipUI)
            ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Galgame_SkipUI))(self, nullptr);
    }
}

// ============================================================
// OUTFITS v4 — make the game's own equip flow succeed client-side.
// UIPlayerSkinSwitchWidgetController sends an equip request and applies
// the skin only when the server rsp says ok. We patch the rsp callback
// (zero the retcode) so the game applies whatever skin you picked,
// and we remember the skin id to force it in battle via the avatar ctor.
// ============================================================
static void* g_skinSwitchCtrl = nullptr;
static int  g_lastEquipSkinId = 0;

// rsp retcode patch DISABLED in v4.2: 0x189817B0 verified as NOT a
// function entry (IDA, 2026-12-13). Zeroed in offsets.h — SafeHook skips.
static void __fastcall hkSkinRspPatch(void* closure, void* rsp, void* mi) {
    if (oSkinRspPatch) oSkinRspPatch(closure, rsp, mi);
}

// capture the controller instance (tab refresh fires while the page is open)
static void __fastcall hkSkinCtrlRefresh(void* self, void* args, void* mi) {
    if (self) g_skinSwitchCtrl = self;
    oSkinCtrlRefresh(self, args, mi);
}

// Locally apply a skin id: drive the controller's public SwitchToSkin.
static void ApplySkinLocally(int skinId) {
    if (skinId <= 0 || !g_skinSwitchCtrl || !g_gaBase || !Offsets::RVA_Skin_SwitchTo) return;
    __try {
        ((void(__fastcall*)(void*, int, void*))(g_gaBase + Offsets::RVA_Skin_SwitchTo))(g_skinSwitchCtrl, skinId, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

// --- Sprint / Dash 2s Cooldown Removal (IANICNCEMML) ---
static bool __fastcall hkEndurIsOut(void* self, void* mi) {
    if (g_cfg.no_sprint_cd) return false;
    return oEndurIsOut(self, mi);
}
static float __fastcall hkEndurGetCur(void* self, void* mi) {
    if (g_cfg.no_sprint_cd && self && g_gaBase && Offsets::RVA_Endurance_GetMax)
        return ((tEndurFloatFn)(g_gaBase + Offsets::RVA_Endurance_GetMax))(self, nullptr);
    return oEndurGetCur(self, mi);
}
static void __fastcall hkEndurSprint(void* self, void* param, void* mi) {
    if (g_cfg.no_sprint_cd && self)
        *(int*)((uintptr_t)self + 0x78) = 1; // LIHHLECBDBO::EnduranceFull (clears EnduranceOutCD=5 / Recover=6)
    oEndurSprint(self, param, mi);
}

// --- Element Changer (UIInLevelDamageTextContainerChildWindowController::FLEFCJCHHLH & VariantMap) ---
static void __fastcall hkDmgTextSpawn(void* self, double dmg, const Vec3* worldPos, void* attackee,
                                      void* hitInfo, void* attacker, bool isSpecial, void* mi) {
    if (self) {
        *(bool*)((uintptr_t)self + 0x37D) = g_cfg.element_changer;
        if (g_cfg.element_changer) {
            int dmgElem = 200, specText = 0, varElem = 0;
            MapSelectedElement(g_cfg.selected_element, dmgElem, specText, varElem);
            *(int*)((uintptr_t)self + 0x380) = dmgElem;
            if (hitInfo) {
                *(int*)((uintptr_t)hitInfo + 0xE0) = dmgElem;
                if (specText != 0) {
                    *(bool*)((uintptr_t)hitInfo + 0x202) = true;
                    *(int*)((uintptr_t)hitInfo + 0xFC)   = specText;
                    *(int*)((uintptr_t)hitInfo + 0x214)  = specText;
                }
            }
        }
    }
    oDmgTextSpawn(self, dmg, worldPos, attackee, hitInfo, attacker, isSpecial, mi);
}

static int __fastcall hkVariantMap(int eeab, int varElem, int dmgElem, void* mi) {
    if (g_cfg.element_changer) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        dmgElem = de;
        varElem = ve;
    }
    return oVariantMap(eeab, varElem, dmgElem, mi);
}

static int __fastcall hkHitInfoGetElem(void* self, void* mi) {
    if (g_cfg.element_changer && IsPlayerHitInfo(self)) {
        int dmgElem = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, dmgElem, sp, ve);
        return dmgElem;
    }
    return oHitInfoGetElem(self, mi);
}

static int __fastcall hkHitInfoGetSpecText(void* self, void* mi) {
    if (g_cfg.element_changer && IsPlayerHitInfo(self)) {
        int dmgElem = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, dmgElem, sp, ve);
        if (sp != 0) return sp;
    }
    return oHitInfoGetSpecText(self, mi);
}
static int __fastcall hkElemFfpGet(void* self, void* mi) {
    if (g_cfg.element_changer) return MapFfpElement(g_cfg.selected_element);
    return oElemFfpGet(self, mi);
}
static int __fastcall hkElemVar1Get(void* self, void* mi) {
    if (g_cfg.element_changer) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        return ve;
    }
    return oElemVar1Get(self, mi);
}
static int __fastcall hkElemVar2Get(void* self, void* mi) {
    if (g_cfg.element_changer) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        return ve;
    }
    return oElemVar2Get(self, mi);
}
static void __fastcall hkElemApplyAttr(void* self, void* ent, int dmgElem, int varElem, float val, int idx, void* mi) {
    if (g_cfg.element_changer && (!ent || !IsEnemyEntity(ent))) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        dmgElem = de;
        varElem = ve;
    }
    oElemApplyAttr(self, ent, dmgElem, varElem, val, idx, mi);
}

// --- Unlock All Agents & Outfits / Skins ---
static bool __fastcall hkAgentIsUnlocked(void* self, void* avatarData, void* mi) {
    if (g_cfg.unlock_all_agents) return false; // AJLIMGMBDPO returns true when LOCKED!
    return oAgentIsUnlocked(self, avatarData, mi);
}
static bool __fastcall hkAgentIsTrial(void* self, void* avatarData, void* mi) {
    if (g_cfg.unlock_all_agents) return false;
    return oAgentIsTrial(self, avatarData, mi);
}
static bool __fastcall hkAgentCanUse(void* self, void* avatarData, bool b, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oAgentCanUse(self, avatarData, b, mi);
}
static bool __fastcall hkAgentCheck1(void* self, void* avatarData, void* mi) {
    if (g_cfg.unlock_all_agents) return false; // PLLDOPDELMM: true blocks unlock
    return oAgentCheck1(self, avatarData, mi);
}
static bool __fastcall hkAgentCheck2(void* self, void* avatarData, void* mi) {
    if (g_cfg.unlock_all_agents) return false; // NLOLLAJLKGD: true blocks unlock
    return oAgentCheck2(self, avatarData, mi);
}
static bool __fastcall hkAgentCheck3(void* self, void* avatarData, int idx, void* mi) {
    if (g_cfg.unlock_all_agents) return true; // HJEONDPLLJD: true = owned
    return oAgentCheck3(self, avatarData, idx, mi);
}
static int __fastcall hkAgentGetLevel(void* self, void* mi) {
    if (g_cfg.force_lv60_passive6) return 60;
    return oAgentGetLevel(self, mi);
}
static int __fastcall hkAgentGetStar(void* self, void* mi) {
    if (g_cfg.force_talent6) return 6;
    return oAgentGetStar(self, mi);
}
static int __fastcall hkAgentGetSkillLv(void* self, int skillType, void* mi) {
    if (g_cfg.force_skill_lv12) return 12;
    return oAgentGetSkillLv(self, skillType, mi);
}
static bool __fastcall hkSkinIsSkinGet(int itemId, void* mi) {
    if (g_cfg.unlock_all_skins) return true;
    return oSkinIsSkinGet(itemId, mi);
}
static bool __fastcall hkSkinIsOwned(void* self, int skinId, void* mi) {
    if (g_cfg.unlock_all_skins) return true;
    return oSkinIsOwned(self, skinId, mi);
}
static bool __fastcall hkSkinIsOwnedObj2(void* self, void* skinObj, void* mi) {
    if (g_cfg.unlock_all_skins) return true;
    return oSkinIsOwnedObj2(self, skinObj, mi);
}
static bool __fastcall hkSkinAllowEquip(void* self, void* skinObj, void* mi) {
    if (g_cfg.unlock_all_skins) return true;
    return oSkinAllowEquip(self, skinObj, mi);
}
static void __fastcall hkSkinSwitchTo(void* self, int skinId, void* mi) {
    if (skinId > 0) g_lastEquipSkinId = skinId;
    oSkinSwitchTo(self, skinId, mi);
}
static void __fastcall hkSkinOnClickSwitch(void* self, void* mi) {
    oSkinOnClickSwitch(self, mi);
    // Fallback: after the (patched) equip click, re-apply the picked skin
    // locally so the wardrobe preview and battle avatar both wear it.
    if (g_cfg.unlock_all_skins && g_lastEquipSkinId > 0)
        ApplySkinLocally(g_lastEquipSkinId);
}
static bool __fastcall hkRoleCollectUnowned(void* self, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oRoleCollectUnowned(self, mi);
}
static bool __fastcall hkRoleCanClick(void* self, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oRoleCanClick(self, mi);
}
static bool __fastcall hkSkinMgrIsOwned(void* self, int skinId, void* mi) {
    if (g_cfg.unlock_all_skins) return true;
    return oSkinMgrIsOwned(self, skinId, mi);
}
static void* __fastcall hkSkinMgrFilter(void* self, void* list, bool onlyOwned, bool onlyUnlocked, void* mi) {
    // Keep onlyOwned (bl) untouched so MMHJIIFEANG doesn't early-return null; clear LBOANAEPDEH (sil) to include unowned skins
    if (g_cfg.unlock_all_skins) { onlyUnlocked = false; }
    return oSkinMgrFilter(self, list, onlyOwned, onlyUnlocked, mi);
}
static int __fastcall hkSkinDataGetState(void* self, bool b, void* mi) {
    if (g_cfg.unlock_all_skins) return 1; // HOCLIDLFNGK::PAJFIBDFCFJ (Owned)
    return oSkinDataGetState(self, b, mi);
}
static void __fastcall hkRoleInitList(void* self, int usage, void* selections, int selectType, int maxCount, bool collectNotOwned, void* mi) {
    if (g_cfg.unlock_all_agents) collectNotOwned = true;
    oRoleInitList(self, usage, selections, selectType, maxCount, collectNotOwned, mi);
}
static bool __fastcall hkRoleMissionLock(int avatarId, void* mi) {
    if (g_cfg.unlock_all_agents) return false;
    return oRoleMissionLock(avatarId, mi);
}
static bool __fastcall hkBattleEnd(void* self, bool success, void* mi) {
    if (self) g_battleCtrl = self;
    return oBattleEnd(self, success, mi);
}
static bool __fastcall hkBattleIsEnd(void* self, void* mi) {
    if (self) g_battleCtrl = self;
    return oBattleIsEnd(self, mi);
}

// --- Singleton / DB capture hooks ---
static void* __fastcall hkMonsterDBGetAll(void* self, void* mi) {
    if (self) g_monsterDB = self;
    return oMonsterDBGetAll(self, mi);
}
static void* __fastcall hkMonsterDBGetById(void* self, int id, void* mi) {
    if (self) g_monsterDB = self;
    return oMonsterDBGetById(self, id, mi);
}
static void* __fastcall hkCreateMonsterSync(void* self, void* flow, int monsterId, void* spawnName,
                                             int camp, int aiCfgId, bool isAddInteract, void* mi) {
    if (self) g_createSyncNode = self;
    return oCreateMonsterSync(self, flow, monsterId, spawnName, camp, aiCfgId, isAddInteract, mi);
}
static void __fastcall hkHackOnUpdate(void* self, void* mi) {
    if (self) g_hackSys = self;
    oHackOnUpdate(self, mi);
}
static void __fastcall hkAirParryHit(void* self, void* mi) {
    if (self) g_airCombatSys = self;
    oAirParryHit(self, mi);
}
static bool __fastcall hkBossBeginEnd(void* self, bool success, void* mi) {
    if (self) g_bossSettleSys = self;
    return oBossBeginEnd(self, success, mi);
}
static void* __fastcall hkBossPrep(void* self, int resultType, void* mi) {
    if (self) g_bossSettleSys = self;
    return oBossPrep(self, resultType, mi);
}
static bool __fastcall hkHadalPrep(void* self, int reason, bool success, int perfType, void* data, int battleId, void* mi) {
    if (self) g_hadalSettleSys = self;
    return oHadalPrep(self, reason, success, perfType, data, battleId, mi);
}
static bool __fastcall hkLevelEndInv(void* self, bool success, int perfType, bool enableDelay,
                                     float delayTime, bool onlyServer, void* mi) {
    if (self) g_levelEndNode = self;
    return oLevelEndInv(self, success, perfType, enableDelay, delayTime, onlyServer, mi);
}

// --- Character Modifier ---
static void __fastcall hkAvatarCtor(void* self, int avatarId, int level, int talent, void* skillDict,
                                    bool isBattle, int inRobotId, int showWeaponType, int passiveSkillLevel,
                                    int avatarSkinId, int awakeID, bool awakeEnable, void* initDynamicAccs, void* mi) {
    if (g_cfg.force_lv60_passive6) { level = 60; passiveSkillLevel = 6; }
    if (g_cfg.force_talent6)       { talent = 6; }
    // WEAR ANY OUTFIT: force the selected skin on the battle avatar.
    if (g_cfg.unlock_all_skins && g_cfg.forced_skin_id > 0)
        avatarSkinId = g_cfg.forced_skin_id;
    oAvatarCtor(self, avatarId, level, talent, skillDict, isBattle, inRobotId,
                showWeaponType, passiveSkillLevel, avatarSkinId, awakeID, awakeEnable, initDynamicAccs, mi);
}

static int __fastcall hkBuddyGetSkill(void* self, int type, void* mi) {
    if (g_cfg.force_skill_lv12) return 12;
    return oBuddyGetSkill(self, type, mi);
}

// --- Unlock Agents v4.2: OMAEGAOCBAK flag-stamping DISABLED ---
// The v4.1 offset 0x17A253C0 was verified (IDA, 2026-12-13) to be
// OMAEGAOCBAK::GetPropertyFinalValue, NOT a ctor — the stamping hook
// corrupted avatar property reads. Agent unlocking now relies solely on
// the OGILPMBLOPO manager checks + role-select list patching (verified).
static void __fastcall hkAvatarDataCtor(void* self, unsigned long long id, int level, void* data, int star, void* mi) {
    // intentionally disabled — RVA zeroed in offsets.h, SafeHook skips it.
    if (oAvatarDataCtor) oAvatarDataCtor(self, id, level, data, star, mi);
}

// --- Enemy AI (BehaviorDesigner.Runtime.BehaviorManager) ---
static void __fastcall hkBehaviorUpdate(void* self, void* mi) {
    if (g_cfg.dumb_enemies || g_cfg.freeze_enemies) return;
    oBehaviorUpdate(self, mi);
}
static void __fastcall hkBehaviorFixedUpdate(void* self, void* mi) {
    if (g_cfg.dumb_enemies || g_cfg.freeze_enemies) return;
    oBehaviorFixedUpdate(self, mi);
}

// --- Cutscene Skip (CriWareVideoPlayer::Play) ---
static void __fastcall hkCriVideoPlay(void* self, void* mi) {
    if (g_cfg.auto_skip && g_cfg.skip_cutscenes && self && g_gaBase) {
        if (Offsets::RVA_CriVideo_Stop)
            ((tVoidMethodFn)(g_gaBase + Offsets::RVA_CriVideo_Stop))(self, nullptr);
        if (Offsets::RVA_CriVideo_Finish)
            ((tVoidMethodFn)(g_gaBase + Offsets::RVA_CriVideo_Finish))(self, nullptr);
        return;
    }
    oCriVideoPlay(self, mi);
}

// Apply FPS/VSync/FOV immediately when menu settings change or are active
static void ApplyLiveSettings() {
    static bool prev_fps_en = false;
    static int  prev_fps    = -1;
    if (g_cfg.fps_unlock != prev_fps_en || (g_cfg.fps_unlock && g_cfg.target_fps != prev_fps)) {
        prev_fps_en = g_cfg.fps_unlock;
        prev_fps    = g_cfg.target_fps;
        if (oSetTargetFPS) oSetTargetFPS(g_cfg.fps_unlock ? g_cfg.target_fps : 60, nullptr);
        if (oSetVSync)     oSetVSync(g_cfg.fps_unlock ? 0 : 1, nullptr);
    }

    if (g_cfg.fov_changer && oSetFOV && g_gaBase && Offsets::RVA_Camera_GetMain) {
        void* cam = ((tGetMainCamFn)(g_gaBase + Offsets::RVA_Camera_GetMain))(nullptr);
        if (cam) oSetFOV(cam, g_cfg.target_fov, nullptr);
    }
}

// ============================================================
// DX11 Present hook + WndProc subclass
// ============================================================
using tPresent = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
static tPresent             oPresent    = nullptr;
static ID3D11Device*        g_device    = nullptr;
static ID3D11DeviceContext* g_ctx       = nullptr;
static ID3D11RenderTargetView* g_rtv    = nullptr;
static HWND                 g_hwnd      = nullptr;
static WNDPROC              oWndProc    = nullptr;

static LRESULT CALLBACK hkWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    // NOTE: menu open/close is handled ONLY in PollHotkeys() (single edge
    // detector). The old WM_KEYUP INSERT handler double-toggled the menu
    // (close-then-open / open-then-close) and is intentionally GONE.

    // 17b: Dex Explorer stays fully interactive even when the main panel
    // is closed — feed ImGui whenever ANY of our windows is visible.
    bool uiVisible = g_imguiInit && (g_cfg.show_menu || g_cfg.show_dex_explorer);
    if (uiVisible && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp))
        return 1;

    // 17c: block click-through. ImGui's win32 handler returns 0 for most
    // mouse button events, so consuming them requires an explicit
    // WantCaptureMouse check — otherwise clicks land in the game UNDER the
    // menu. Same for keyboard while typing in our text fields.
    if (uiVisible) {
        ImGuiIO& io = ImGui::GetIO();
        bool isMouse = (msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST) ||
                       (msg >= WM_NCMOUSEMOVE && msg <= WM_NCMBUTTONDBLCLK) ||
                       (msg == WM_MOUSEWHEEL) || (msg == WM_MOUSEHWHEEL);
        bool isKey = (msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_CHAR ||
                      msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP || msg == WM_SYSCHAR ||
                      msg == WM_IME_CHAR || msg == WM_IME_COMPOSITION);
        if (isMouse && io.WantCaptureMouse)   return 1;
        if (isKey && (io.WantTextInput || io.WantCaptureKeyboard)) return 1;
    }
    return CallWindowProcW(oWndProc, hwnd, msg, wp, lp);
}

// 17d: auto show/unlock the mouse cursor whenever ANY of our windows is
// open (no Alt needed), and restore the game's hidden/locked cursor when
// they're all closed. Uses GetCursorInfo so ShowCursor is only called
// when the visibility state actually differs (bounded, no runaway count).
static void UpdateCursorVisibility() {
    bool uiVisible = g_cfg.show_menu || g_cfg.show_dex_explorer;
    static bool s_lastUiVisible = false;

    CURSORINFO ci;
    ci.cbSize = sizeof(CURSORINFO);
    bool shown = GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING) != 0;

    if (uiVisible) {
        ClipCursor(nullptr);                    // release the game's cursor lock
        if (!shown) ShowCursor(TRUE);           // reveal (game hid it)
    } else if (s_lastUiVisible && shown) {
        ShowCursor(FALSE);                      // hand the cursor back to the game
    }
    s_lastUiVisible = uiVisible;
}

static HRESULT __stdcall hkPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
    // ---- One-time ImGui init from real swap chain ----
    if (!g_imguiInit) {
        if (SUCCEEDED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_device))) {
            g_device->GetImmediateContext(&g_ctx);
            DXGI_SWAP_CHAIN_DESC sd{};
            sc->GetDesc(&sd);
            g_hwnd = sd.OutputWindow;

            ID3D11Texture2D* bb = nullptr;
            sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
            if (bb) { g_device->CreateRenderTargetView(bb, nullptr, &g_rtv); bb->Release(); }

            oWndProc = (WNDPROC)SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)hkWndProc);

            ImGui::CreateContext();
            Theme::Apply();                    // DEX-style theme
            ImGui::GetIO().IniFilename = nullptr;  // no imgui.ini spam
            ImGui_ImplWin32_Init(g_hwnd);
            ImGui_ImplDX11_Init(g_device, g_ctx);
            IconCache::InitDevice(g_device);   // user PNG icons from icons/ folder
            g_cfg.Load(nullptr);               // restore saved config (hotkeys, toggles)
            g_imguiInit = true;
        }
    }

    if (g_imguiInit) {
        PollHotkeys();
        UpdateCursorVisibility();   // 17d: cursor auto-show while UI is open

        // Deferred triggers
        if (g_cfg.fun_scan_trigger)       QueryMonsterDB();
        if (g_cfg.fun_spawn_only_trigger) SpawnSelectedEnemy(false);
        if (g_cfg.fun_transform_trigger)  SpawnSelectedEnemy(true);
        if (g_cfg.fun_trigger_attack)     DoEntityAction();

        ApplyLiveSettings();
        ApplyTeleportToQuest();

        // Render menu + Dex Explorer & 3D Gizmo overlay
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        DexExplorer::RenderGizmoOverlay();
        Menu::Render();
        if (g_cfg.show_dex_explorer) {
            DexExplorer::Render();
        }
        ImGui::Render();
        g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }

    return oPresent(sc, sync, flags);
}

// ============================================================
// SafeHook — skips RVA == 0 silently
// ============================================================
static void SafeHook(uintptr_t rva, void* detour, void** orig) {
    if (rva == 0 || !g_gaBase) return;
    void* target = (void*)(g_gaBase + rva);
    if (MH_CreateHook(target, detour, orig) == MH_OK)
        MH_EnableHook(target);
}

// Hook any absolute function address (for WinAPI hooks in ntdll / kernel32)
static void SafeHookAbs(void* target, void* detour, void** orig) {
    if (!target) return;
    if (MH_CreateHook(target, detour, orig) == MH_OK)
        MH_EnableHook(target);
}

// ============================================================
// Init / Shutdown
// ============================================================
bool Hooks::Init() {
    g_gaBase = (uintptr_t)GetModuleHandleW(L"GameAssembly.dll");
    if (!g_gaBase || MH_Initialize() != MH_OK) return false;

    // --- IL2CPP GameAssembly hooks (0x0 RVAs auto-skipped) ---
    SafeHook(Offsets::RVA_Transform_SetPosition,  (void*)hkTransformSetPos,   (void**)&oTransformSetPos);
    SafeHook(Offsets::RVA_Entity_GetTimeScale,    (void*)hkGetEntityTimeScale,(void**)&oGetEntityTimeScale);
    SafeHook(Offsets::RVA_App_SetTargetFrameRate, (void*)hkSetTargetFPS,      (void**)&oSetTargetFPS);
    SafeHook(Offsets::RVA_Quality_SetVSyncCount,  (void*)hkSetVSync,          (void**)&oSetVSync);
    SafeHook(Offsets::RVA_Camera_SetFOV,          (void*)hkSetFOV,            (void**)&oSetFOV);
    SafeHook(Offsets::RVA_Cinemachine_PushState,  (void*)hkPushCamState,      (void**)&oPushCamState);
    SafeHook(Offsets::RVA_ChatPlus_Update,        (void*)hkChatPlusUpdate,    (void**)&oChatPlusUpdate);
    SafeHook(Offsets::RVA_MainCity_Update,        (void*)hkMainCityUpdate,    (void**)&oMainCityUpdate);
    SafeHook(Offsets::RVA_Chat_UpdateSkip,        (void*)hkChatUpdateSkip,    (void**)&oChatUpdateSkip);
    SafeHook(Offsets::RVA_Chat_OnNodeRun,         (void*)hkChatOnNodeRun,     (void**)&oChatOnNodeRun);
    SafeHook(Offsets::RVA_Chat_GetCanAutoNext,    (void*)hkGetCanAutoNext,    (void**)&oGetCanAutoNext);
    SafeHook(Offsets::RVA_MainCity_ShowTrans,     (void*)hkShowTrans,         (void**)&oShowTrans);
    SafeHook(Offsets::RVA_Combat_ResolveHit,      (void*)hkCombatResolveHit,  (void**)&oCombatResolveHit);
    // NOTE: FHMGDHLHHIB / CCBJDJCEJAD / MAAAKJIDBIN take the attacker/hitbox Entity, NOT target — do NOT hook for godmode/dodge!
    SafeHook(Offsets::RVA_Combat_EntityTick,      (void*)hkCombatEntityTick,  (void**)&oCombatEntityTick);
    SafeHook(Offsets::RVA_Physics_MoveInst,       (void*)hkPhysMoveInst,      (void**)&oPhysMoveInst);
    SafeHook(Offsets::RVA_Physics_MoveStat,       (void*)hkPhysMoveStat,      (void**)&oPhysMoveStat);
    SafeHook(Offsets::RVA_AJHN_ApplyHit,          (void*)hkAjhnApplyHit,      (void**)&oAjhnApplyHit);
    SafeHook(Offsets::RVA_AJHN_ApplyHitAdv,       (void*)hkAjhnApplyHitAdv,   (void**)&oAjhnApplyHitAdv);
    SafeHook(Offsets::RVA_LD_DecreaseHp,          (void*)hkDecreaseHpNode,    (void**)&oDecreaseHpNode);
    SafeHook(Offsets::RVA_LD_DecreaseSp,          (void*)hkDecreaseSpNode,    (void**)&oDecreaseSpNode);
    SafeHook(Offsets::RVA_OnBeingHit,             (void*)hkOnBeingHit,        (void**)&oOnBeingHit);
    SafeHook(Offsets::RVA_TakeDamage,             (void*)hkBeHit,             (void**)&oBeHit);
    SafeHook(Offsets::RVA_DamageMultiplier,       (void*)hkModifyProp,        (void**)&oModifyProp);
    SafeHook(Offsets::RVA_PropMod_KBF,            (void*)hkPropModKBF,        (void**)&oPropModKBF);
    SafeHook(Offsets::RVA_KBF_ModifyProp4,        (void*)hkKbfModProp4,       (void**)&oKbfModProp4);
    SafeHook(Offsets::RVA_KBF_PropModMain,        (void*)hkKbfPropModMain,    (void**)&oKbfPropModMain);
    SafeHook(Offsets::RVA_KBF_PropModInner,       (void*)hkKbfPropModInner,   (void**)&oKbfPropModInner);
    SafeHook(Offsets::RVA_HitInfo_GetElem,        (void*)hkHitInfoGetElem,    (void**)&oHitInfoGetElem);
    SafeHook(Offsets::RVA_HitInfo_GetSpecText,    (void*)hkHitInfoGetSpecText,(void**)&oHitInfoGetSpecText);
    SafeHook(Offsets::RVA_AI_SetActive,           (void*)hkSetAIActive,       (void**)&oSetAIActive);
    SafeHook(Offsets::RVA_BattleRegion_Update,    (void*)hkBattleRegionUpdate,(void**)&oBattleRegionUpdate);
    SafeHook(Offsets::RVA_MobVacuum,              (void*)hkFighterSetPos,     (void**)&oFighterSetPos);
    SafeHook(Offsets::RVA_QuestMgr_GetActivePos,  (void*)hkGetTrackTargetPos, (void**)&oGetTrackTargetPos);
    SafeHook(Offsets::RVA_UID_Getter,             (void*)hkSetText,           (void**)&oSetText);
    SafeHook(Offsets::RVA_ElementChanger,         (void*)hkDmgTextSpawn,      (void**)&oDmgTextSpawn);
    SafeHook(Offsets::RVA_Element_VariantMap,     (void*)hkVariantMap,        (void**)&oVariantMap);
    SafeHook(Offsets::RVA_Avatar_Level,           (void*)hkAvatarCtor,        (void**)&oAvatarCtor);
    SafeHook(Offsets::RVA_AvatarData_Ctor,        (void*)hkAvatarDataCtor,    (void**)&oAvatarDataCtor);
    SafeHook(Offsets::RVA_Avatar_SkillLevel,      (void*)hkBuddyGetSkill,     (void**)&oBuddyGetSkill);
    SafeHook(Offsets::RVA_DumbEnemies,            (void*)hkBehaviorUpdate,    (void**)&oBehaviorUpdate);
    SafeHook(Offsets::RVA_DumbEnemies_Fixed,      (void*)hkBehaviorFixedUpdate,(void**)&oBehaviorFixedUpdate);
    SafeHook(Offsets::RVA_CriVideo_Play,          (void*)hkCriVideoPlay,      (void**)&oCriVideoPlay);
    SafeHook(Offsets::RVA_Agent_IsUnlocked,       (void*)hkAgentIsUnlocked,   (void**)&oAgentIsUnlocked);
    SafeHook(Offsets::RVA_Agent_IsTrial,          (void*)hkAgentIsTrial,      (void**)&oAgentIsTrial);
    SafeHook(Offsets::RVA_Agent_CanUse,           (void*)hkAgentCanUse,       (void**)&oAgentCanUse);
    SafeHook(Offsets::RVA_Agent_Check1,           (void*)hkAgentCheck1,       (void**)&oAgentCheck1);
    SafeHook(Offsets::RVA_Agent_Check2,           (void*)hkAgentCheck2,       (void**)&oAgentCheck2);
    SafeHook(Offsets::RVA_Agent_Check3,           (void*)hkAgentCheck3,       (void**)&oAgentCheck3);
    SafeHook(Offsets::RVA_Agent_GetLevel,         (void*)hkAgentGetLevel,     (void**)&oAgentGetLevel);
    SafeHook(Offsets::RVA_Agent_GetStar,          (void*)hkAgentGetStar,      (void**)&oAgentGetStar);
    SafeHook(Offsets::RVA_Agent_GetSkillLv,       (void*)hkAgentGetSkillLv,   (void**)&oAgentGetSkillLv);
    SafeHook(Offsets::RVA_Skin_IsSkinGet,         (void*)hkSkinIsSkinGet,     (void**)&oSkinIsSkinGet);
    SafeHook(Offsets::RVA_Skin_IsOwned,           (void*)hkSkinIsOwned,       (void**)&oSkinIsOwned);
    SafeHook(Offsets::RVA_Skin_IsOwnedObj2,       (void*)hkSkinIsOwnedObj2,   (void**)&oSkinIsOwnedObj2);
    SafeHook(Offsets::RVA_Skin_AllowEquip,        (void*)hkSkinAllowEquip,    (void**)&oSkinAllowEquip);
    SafeHook(Offsets::RVA_Skin_OnClickSwitch,     (void*)hkSkinOnClickSwitch, (void**)&oSkinOnClickSwitch);
    SafeHook(Offsets::RVA_Skin_SwitchTo,          (void*)hkSkinSwitchTo,      (void**)&oSkinSwitchTo);
    SafeHook(Offsets::RVA_MonsterDB_GetAll,       (void*)hkMonsterDBGetAll,   (void**)&oMonsterDBGetAll);
    SafeHook(Offsets::RVA_MonsterDB_GetById,      (void*)hkMonsterDBGetById,  (void**)&oMonsterDBGetById);
    SafeHook(Offsets::RVA_Monster_CreateSync,     (void*)hkCreateMonsterSync, (void**)&oCreateMonsterSync);
    SafeHook(Offsets::RVA_Hack_OnUpdate,          (void*)hkHackOnUpdate,      (void**)&oHackOnUpdate);
    SafeHook(Offsets::RVA_AirCombat_ParryHit,     (void*)hkAirParryHit,       (void**)&oAirParryHit);
    SafeHook(Offsets::RVA_Win_BossBeginEnd,       (void*)hkBossBeginEnd,      (void**)&oBossBeginEnd);
    SafeHook(Offsets::RVA_Win_BossPrep,           (void*)hkBossPrep,          (void**)&oBossPrep);
    SafeHook(Offsets::RVA_Win_HadalPrep,          (void*)hkHadalPrep,         (void**)&oHadalPrep);
    SafeHook(Offsets::RVA_Win_LDLevelEnd,         (void*)hkLevelEndInv,       (void**)&oLevelEndInv);
    SafeHook(Offsets::RVA_RoleSelect_CollectUnowned,(void*)hkRoleCollectUnowned,(void**)&oRoleCollectUnowned);
    SafeHook(Offsets::RVA_RoleSelect_CanClick,    (void*)hkRoleCanClick,      (void**)&oRoleCanClick);
    SafeHook(Offsets::RVA_Skin_MgrIsOwned,        (void*)hkSkinMgrIsOwned,    (void**)&oSkinMgrIsOwned);
    SafeHook(Offsets::RVA_Skin_MgrFilter,         (void*)hkSkinMgrFilter,     (void**)&oSkinMgrFilter);
    SafeHook(Offsets::RVA_Endurance_IsOut,        (void*)hkEndurIsOut,        (void**)&oEndurIsOut);
    SafeHook(Offsets::RVA_Endurance_GetCur,       (void*)hkEndurGetCur,       (void**)&oEndurGetCur);
    SafeHook(Offsets::RVA_Endurance_Sprint,       (void*)hkEndurSprint,       (void**)&oEndurSprint);
    SafeHook(Offsets::RVA_Elem_FFP_Get,           (void*)hkElemFfpGet,        (void**)&oElemFfpGet);
    SafeHook(Offsets::RVA_Elem_Var1_Get,          (void*)hkElemVar1Get,       (void**)&oElemVar1Get);
    SafeHook(Offsets::RVA_Elem_Var2_Get,          (void*)hkElemVar2Get,       (void**)&oElemVar2Get);
    SafeHook(Offsets::RVA_Elem_ApplyAttr,         (void*)hkElemApplyAttr,     (void**)&oElemApplyAttr);
    SafeHook(Offsets::RVA_Win_BattleEnd,          (void*)hkBattleEnd,         (void**)&oBattleEnd);
    SafeHook(Offsets::RVA_Win_BattleIsEnd,        (void*)hkBattleIsEnd,       (void**)&oBattleIsEnd);
    SafeHook(Offsets::RVA_UID_GetShown,           (void*)hkUidGetShown,       (void**)&oUidGetShown);
    SafeHook(Offsets::RVA_UID_UpdateInfo,         (void*)hkUidUpdateInfo,     (void**)&oUidUpdateInfo);
    SafeHook(Offsets::RVA_UID_TipsUpdate,         (void*)hkUidTipsUpdate,     (void**)&oUidTipsUpdate);
    SafeHook(Offsets::RVA_UID_TipsRefresh,        (void*)hkUidTipsRefresh,    (void**)&oUidTipsRefresh);
    SafeHook(Offsets::RVA_Skin_DataGetState,      (void*)hkSkinDataGetState,  (void**)&oSkinDataGetState);
    SafeHook(Offsets::RVA_RoleSelect_InitList,    (void*)hkRoleInitList,      (void**)&oRoleInitList);
    SafeHook(Offsets::RVA_RoleSelect_MissionLock, (void*)hkRoleMissionLock,   (void**)&oRoleMissionLock);

    // DEX Explorer (export-free reflection) + dialogue + skin hooks
    DexExplorer::Init(g_gaBase);
    SafeHook(Offsets::RVA_Galgame_Update,        (void*)hkGalgameUpdate,    (void**)&oGalgameUpdate);
    SafeHook(Offsets::RVA_TypeText_Update,       (void*)hkTypeTextUpdate,   (void**)&oTypeTextUpdate);
    SafeHook(Offsets::RVA_SkinRsp_Patch,         (void*)hkSkinRspPatch,     (void**)&oSkinRspPatch);
    SafeHook(Offsets::RVA_SkinCtrl_Refresh,      (void*)hkSkinCtrlRefresh,  (void**)&oSkinCtrlRefresh);
    // RVA_Time_SetTimeScale = 0x0 (zeroed — using CE-style speedhack instead, see QPC/GTC64 hooks)

    // --- CE-style Speedhack: hook Windows timing APIs ---
    // Unity reads these every frame to advance its internal timer.
    // Multiplying the delta by game_speed gives identical result to CE speedhack.
    {
        HMODULE hKernel = GetModuleHandleW(L"kernel32.dll");
        HMODULE hNt     = GetModuleHandleW(L"ntdll.dll");
        // QueryPerformanceCounter is forwarded through ntdll on modern Windows
        void* pQPC   = GetProcAddress(hKernel, "QueryPerformanceCounter");
        if (!pQPC && hNt)
            pQPC = GetProcAddress(hNt, "NtQueryPerformanceCounter");
        void* pGTC64 = GetProcAddress(hKernel, "GetTickCount64");

        SafeHookAbs(pQPC,   (void*)hkQPC,   (void**)&oQPC);
        SafeHookAbs(pGTC64, (void*)hkGTC64, (void**)&oGTC64);
    }

    // --- DX11 Present hook via dummy swapchain vtable ---
    WNDCLASSEXW wc{ sizeof(wc), CS_CLASSDC, DefWindowProcW, 0, 0,
                    GetModuleHandleW(nullptr), nullptr, nullptr, nullptr,
                    nullptr, L"ZZZDummyWnd", nullptr };
    RegisterClassExW(&wc);
    HWND tmp = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW,
                               0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount                      = 1;
    sd.BufferDesc.Width                 = 100;  // non-zero required
    sd.BufferDesc.Height                = 100;
    sd.BufferDesc.Format                = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage                      = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow                     = tmp;
    sd.SampleDesc.Count                 = 1;
    sd.Windowed                         = TRUE;

    IDXGISwapChain* sc  = nullptr;
    ID3D11Device*   dev = nullptr;

    // Try HARDWARE first, fall back to WARP so vtable grab always succeeds
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, nullptr);
    if (FAILED(hr))
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
            nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, nullptr);

    if (SUCCEEDED(hr) && sc && dev) {
        void** vtable = *(void***)sc;
        MH_CreateHook(vtable[8], (void*)hkPresent, (void**)&oPresent);
        MH_EnableHook(vtable[8]);
        sc->Release();
        dev->Release();
    }

    DestroyWindow(tmp);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return true;
}

void Hooks::Shutdown() {
    // Persist panel config (hotkeys, toggles, scripts) before teardown
    if (g_cfg.save_on_exit) g_cfg.Save(nullptr);

    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();
    if (oWndProc && g_hwnd)
        SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)oWndProc);
    if (g_imguiInit) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    if (g_rtv)    g_rtv->Release();
    if (g_ctx)    g_ctx->Release();
    if (g_device) g_device->Release();
}
