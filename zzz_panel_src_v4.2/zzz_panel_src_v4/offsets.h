#pragma once
#include <cstdint>

// ============================================================
// ZZZ Offsets Header (Auto-updatable by zzz_ai_v2)
// Build: PE_TS_0x6AF9C756 | Hash: 1b13bb30a36ae1565e86d9d4cd5c7888
// ============================================================
namespace Offsets {

    // ----------------------------------------------------------------
    // Verified from dump_enhanced.json (build PE_TS_0x6AB923E1 / v7.1)
    // ----------------------------------------------------------------
    constexpr uintptr_t RVA_App_GetTargetFrameRate    = 0x2086A7A0; // UnityEngine.Application::get_targetFrameRate
    constexpr uintptr_t RVA_App_SetTargetFrameRate    = 0x2086A7B0; // UnityEngine.Application::set_targetFrameRate
    constexpr uintptr_t RVA_Quality_SetVSyncCount     = 0x204C66A0; // UnityEngine.QualitySettings::set_vSyncCount
    constexpr uintptr_t RVA_Camera_GetFOV             = 0x203E7D20; // UnityEngine.Camera::get_fieldOfView
    constexpr uintptr_t RVA_Camera_SetFOV             = 0x203E7D30; // UnityEngine.Camera::set_fieldOfView
    constexpr uintptr_t RVA_Cinemachine_PushState     = 0x20EAF070; // CinemachineBrain::PushStateToUnityCamera (FOV + late lock)
    constexpr uintptr_t RVA_Camera_GetMain            = 0x203E92B0; // UnityEngine.Camera::get_main
    constexpr uintptr_t RVA_Component_GetTransform    = 0x1FF5E100; // UnityEngine.Component::get_transform
    constexpr uintptr_t RVA_Transform_GetPosition     = 0x202E7A30; // UnityEngine.Transform::get_position
    constexpr uintptr_t RVA_Transform_SetPosition     = 0x202E7A90; // UnityEngine.Transform::set_position
    constexpr uintptr_t RVA_Transform_GetForward      = 0x202E8270; // UnityEngine.Transform::get_forward
    constexpr uintptr_t RVA_Transform_GetRight        = 0x202E7EF0; // UnityEngine.Transform::get_right
    constexpr uintptr_t RVA_Chat_SkipStoryPlay        = 0x1B121540; // MoleMole.UIBaseChatPlayController::SkipStoryPlay
    constexpr uintptr_t RVA_ChatPlus_SkipStoryPlay    = 0x193DB420; // MoleMole.UIChatPlusPageController::SkipStoryPlay
    constexpr uintptr_t RVA_ChatPlus_Update           = 0x193DA020; // MoleMole.UIChatPlusPageController::Update
    constexpr uintptr_t RVA_MainCity_SkipStoryPlay    = 0x18643AA0; // MoleMole.UIMainCityChatPlayWidgetController::SkipStoryPlay
    constexpr uintptr_t RVA_MainCity_Update           = 0x186459F0; // MoleMole.UIMainCityChatPlayWidgetController::Update
    constexpr uintptr_t RVA_Buddy_GetSkillLevelByType = 0x13196C60; // MoleMole.InLevelBuddyDataItem::GetSkillLevelByType
    constexpr uintptr_t RVA_Avatar_SkinUnlock         = 0x13195420; // MoleMole.InLevelAvatarDataItem::InitAvatarSkinData
    constexpr uintptr_t RVA_Avatar_InitDataItem       = 0x131953D0; // MoleMole.InLevelAvatarDataItem::InitAvatarDataItem

    // ----------------------------------------------------------------
    // Populate via IDA Pro / zzz_ai_v2  (0x0 = safely skipped by SafeHook)
    // ----------------------------------------------------------------

    // --- Time / Physics ---
    // NOT USED: speedhack is implemented via QueryPerformanceCounter + GetTickCount64 hooks
    // (CE-style: multiply returned tick delta by game_speed each frame — no RVA needed)
    constexpr uintptr_t RVA_Time_SetTimeScale         = 0x0; // Not used — CE-style QPC/GTC64 speedhack instead

    // --- Combat (FGMEMAHOLPB Fighter architecture — verified via dump_enhanced.json + IDA Pro) ---
    // FGMEMAHOLPB::GNDDKFAPJOH(GKMDNEFCPIN hitInfo) — BeHit / TakeDamage
    //   +0xB0 = CampType (5 = TeamMember, 1 = TeamEvil), +0xDC = Vector3 pos
    constexpr uintptr_t RVA_OnBeingHit                = 0x1572E8D0; // FGMEMAHOLPB::IKAEHCJEGFG(GKMDNEFCPIN)
    constexpr uintptr_t RVA_TakeDamage                = 0x1572C580; // FGMEMAHOLPB::GNDDKFAPJOH(GKMDNEFCPIN)
    constexpr uintptr_t RVA_MultiHit                  = 0x1572C580; // Same hook: repeats oBeHit when CampType==1/6
    // CurEndurance (25) drain blocked in FGMEMAHOLPB/KBFJIEKNCHF::IKLEJJHOPEC
    constexpr uintptr_t RVA_SprintCooldown            = 0x15732730; // FGMEMAHOLPB::IKLEJJHOPEC (No Sprint/Dash CD)
    // FGMEMAHOLPB::IKLEJJHOPEC(BaseProperty, string, PropertyModifyFunction, double, double)
    //   BaseProperty: CurHP=0, CurSP=7, CurStun=11, CurEndurance=25, CurIndividualFever=59, CurRp=588
    //   PropertyModifyFunction: Add=1, Mul=2, Replace=3
    constexpr uintptr_t RVA_DamageMultiplier          = 0x15732730; // FGMEMAHOLPB::IKLEJJHOPEC (Property Modifier)
    constexpr uintptr_t RVA_PropMod_KBF               = 0x14AB8780; // KBFJIEKNCHF::IKLEJJHOPEC (Underlying prop modifier)
    constexpr uintptr_t RVA_SpecialEnergy             = 0x15732730; // CurSP (7) via IKLEJJHOPEC
    constexpr uintptr_t RVA_UltimateDecibel           = 0x15732730; // CurIndividualFever (59) via IKLEJJHOPEC
    constexpr uintptr_t RVA_AlwaysStun                = 0x15732730; // CurStun (11) via IKLEJJHOPEC
    constexpr uintptr_t RVA_InfiniteAssist            = 0x15732730; // CurRp (588) / CurEndurance (25) via IKLEJJHOPEC
    constexpr uintptr_t RVA_AirCombat_ParryHit        = 0x15EDF950; // HighLightAirCombatSubSystem::OnParryBeingHit
    constexpr uintptr_t RVA_AirCombat_ParryBtn        = 0x15EDECE0; // HighLightAirCombatSubSystem::OnParryAidBtnClicked
    // UIInLevelDamageTextContainerChildWindowController::FLEFCJCHHLH (spawns damage text + reads +0x37D/+0x380 + hitInfo+0xFC)
    constexpr uintptr_t RVA_ElementChanger            = 0x1A77A120; // UIInLevelDamageTextContainerChildWindowController::FLEFCJCHHLH
    constexpr uintptr_t RVA_AJHN_ApplyHit             = 0x151861F0; // AJHNCLKBPII::NONMCHCKNPL(Entity target, Entity source, DamageElementType, string)
    constexpr uintptr_t RVA_AJHN_ApplyHitAdv          = 0x15189A60; // AJHNCLKBPII::FHBCEDBPPBN(Entity target, Entity source, PJPPLJDJMCI, bool, bool, bool)
    constexpr uintptr_t RVA_LD_DecreaseHp             = 0x16E51F00; // LD_DecreaseHpNode::Invoke(Entity, PropModFn, float, float, bool, bool)
    constexpr uintptr_t RVA_LD_DecreaseSp             = 0x16E521E0; // LD_DecreaseSpNode::Invoke(Entity, PropModFn, float, float, bool)
    constexpr uintptr_t RVA_KBF_ModifyProp4           = 0x14AB4830; // KBFJIEKNCHF::HFCFILHCDLM(BaseProperty, string, PropertyModifyFunction, double)
    constexpr uintptr_t RVA_KBF_GetProp               = 0x14ABC7A0; // KBFJIEKNCHF::EONMOJMOLAE(BaseProperty, string) -> double
    constexpr uintptr_t RVA_Entity_GetCamp            = 0x12C5F380; // CJIJEOOILCE::LDNDFPNGOJC(Entity) -> CampType
    constexpr uintptr_t RVA_Entity_GetProps           = 0x1DCACBB0; // EDOAHBGKLCJ.LKLGLFPJJIF::HPEPKOHECNE(Entity) -> KBFJIEKNCHF*
    constexpr uintptr_t RVA_Element_VariantMap        = 0x1921ABF0; // BFNAJKJCFFJ::JNKLNAOCDHL(int, EVariantElement, DamageElementType)

    // --- Noclip / Fly ---
    constexpr uintptr_t RVA_Noclip_DetectCollisions   = 0x0; // Not used — uses GameObjectX::SetCollisionRecursively
    constexpr uintptr_t RVA_GetLocalAvatar            = 0x11845010; // LDGetLocalAvatarNode::GetLocalAvatar() -> Entity* (+0x40 = _rootTransform, +0x48 = _root)
    constexpr uintptr_t RVA_Fly_TeleportToPos         = 0x11829DB0; // GraphLogicUtil::TeleportToPos(Entity, Vector3, float, Action)
    constexpr uintptr_t RVA_Fly_SetCollision          = 0x205AEBE0; // Foundation.GameObjectX::SetCollisionRecursively(GameObject, bool)

    // --- Avatar / Character ---
    // InLevelAvatarDataItem::.ctor(int id, int level, int talent, Dict<Skill,byte>, bool, int, ShowWeapon, int passiveLv, int skinId, ...)
    constexpr uintptr_t RVA_Avatar_Level              = 0x13194F40; // InLevelAvatarDataItem::.ctor (Force Lv60 + Passive 6 + Talent 6)
    constexpr uintptr_t RVA_Avatar_Talent             = 0x13194F40; // Same ctor (R9D = talent)
    constexpr uintptr_t RVA_Avatar_SkillLevel         = 0x13196C60; // InLevelBuddyDataItem::GetSkillLevelByType (returns 12)

    // --- Enemy AI / Fighter Ticks ---
    constexpr uintptr_t RVA_DumbEnemies               = 0x1FDF4470; // BehaviorDesigner.Runtime.BehaviorManager::Update
    constexpr uintptr_t RVA_DumbEnemies_Fixed         = 0x1FDF47E0; // BehaviorDesigner.Runtime.BehaviorManager::FixedUpdate
    constexpr uintptr_t RVA_AI_SetActive              = 0x1182A300; // GraphLogicUtil::SetAIActive(Entity, bool, EPDGEEMFKLI)
    constexpr uintptr_t RVA_BattleRegion_Update       = 0x159FC1F0; // MoleMole.BattleRegionSubsystem::OnUpdate (per-frame battle tick)
    constexpr uintptr_t RVA_FreezeEnemies             = 0x157366D0; // FGMEMAHOLPB::LNIHDHOOLIO (set_Position)

    // --- World / Misc ---
    constexpr uintptr_t RVA_AutoDialogue              = 0x193DA020; // UIChatPlusPageController::Update (also MainCity @ 0x186459F0)
    constexpr uintptr_t RVA_Chat_GetCanAutoNext       = 0x1B1216B0; // UIBaseChatPlayController::GetCanAutoNext
    constexpr uintptr_t RVA_Chat_UpdateSkip           = 0x1B121660; // UIBaseChatPlayController::UpdateSkipState(node)
    constexpr uintptr_t RVA_Chat_StartSkip            = 0x1B1213F0; // UIBaseChatPlayController::StartSkipChat()
    constexpr uintptr_t RVA_Chat_OnNodeRun            = 0x1B1213A0; // UIBaseChatPlayController::OnNodeRun(node)
    constexpr uintptr_t RVA_TypeText_Skip             = 0x1B145C30; // TypeTextComponent::SkipTypeText()
    constexpr uintptr_t RVA_Galgame_SkipUI            = 0x1D39A420; // UIGalgamePageController::OnClickSkipUI()
    constexpr uintptr_t RVA_MainCity_StartSkip        = 0x18643470; // UIMainCityChatPlayWidgetController::StartSkipChat
    constexpr uintptr_t RVA_MainCity_ShowTrans        = 0x18647540; // UIMainCityChatPlayWidgetController::ShowTransition
    constexpr uintptr_t RVA_MainCity_GetOptBtn        = 0x186473C0; // UIMainCityChatPlayWidgetController::EELIADJCFCK(int)
    constexpr uintptr_t RVA_UIBtn_GetBase             = 0x12EFF520; // EBCLJGKEICM::EJEGPMMBOLC()
    constexpr uintptr_t RVA_UIBtn_Click               = 0x1C7E11C0; // FOKFPOHPJFF::EMAJJEHKOAC(UIButtonBase, bool)
    constexpr uintptr_t RVA_ChatPlus_StartSkip        = 0x193DB620; // UIChatPlusPageController::StartSkipChat
    constexpr uintptr_t RVA_CriVideo_Play             = 0x1950FA00; // CriWareVideoPlayer::Play (Cutscene skip)
    constexpr uintptr_t RVA_CriVideo_Stop             = 0x19510B00; // CriWareVideoPlayer::Stop
    constexpr uintptr_t RVA_CriVideo_Finish           = 0x1950F860; // CriWareVideoPlayer::Callback_PlayFinish
    constexpr uintptr_t RVA_MobVacuum                 = 0x157366D0; // FGMEMAHOLPB::LNIHDHOOLIO (set_Position)
    constexpr uintptr_t RVA_KillAura                  = 0x159FC1F0; // Uses BattleRegionSubsystem::OnUpdate + KBFJIEKNCHF (CurHP=0)
    constexpr uintptr_t RVA_InstantWin                = 0x151C7D40; // ExitDonjonUtils::EndBigSceneDungeon(bool success, Action, Action)
    constexpr uintptr_t RVA_Win_BossBeginEnd          = 0x13316990; // BossBattleSettlementSubsystem::BeginDungeonEnd(bool)
    constexpr uintptr_t RVA_Win_BossPrep              = 0x133172F0; // BossBattleSettlementSubsystem::PrepareBeforeSettle(FBGBMJOGMKH)
    constexpr uintptr_t RVA_Win_HadalPrep             = 0x15118A70; // HadalSettlementSubsystem::TryPrepareSettlement
    constexpr uintptr_t RVA_Win_HadalBeginEnd         = 0x15118EB0; // HadalSettlementSubsystem::BeginDungeonEnd(bool)
    constexpr uintptr_t RVA_Win_LDLevelEnd            = 0x1C2D5850; // LDLevelEndNode::Invoke
    constexpr uintptr_t RVA_RoleSelect_CollectUnowned = 0x1A1AE6C0; // UIRoleSelectPageContext::get_collectNotOwnedAvatars()
    constexpr uintptr_t RVA_RoleSelect_CanClick       = 0x1A2A4620; // UIRoleSelectPageController::CheckRoleBtnCanClick()

    // --- Real Combat Pipeline (OGBEGJDPEFG + KBFJIEKNCHF::FIHAPPLPPOA / HFCFILHCDLM) ---
    constexpr uintptr_t RVA_Combat_ResolveHit         = 0x0C98F990; // OGBEGJDPEFG::BIGIAFLOEOC(static: PJPPLJDJMCI, Entity target, GKMDNEFCPIN hitInfo, OGINGNBBIHJ, Entity attacker, ...)
    constexpr uintptr_t RVA_Combat_HitDirect          = 0x0C972CB0; // OGBEGJDPEFG::CCBJDJCEJAD(HJHDHIOGGAI, Entity)
    constexpr uintptr_t RVA_Combat_HitDirect2         = 0x11696CD0; // OGBEGJDPEFG::MAAAKJIDBIN(PJPPLJDJMCI, Entity)
    constexpr uintptr_t RVA_Combat_TryHit             = 0x0C968750; // OGBEGJDPEFG::FHMGDHLHHIB(PJPPLJDJMCI, Entity, bool, bool, bool)
    constexpr uintptr_t RVA_Combat_EntityTick         = 0x1413F3B0; // OGBEGJDPEFG.<>c::NJMDHEFLNJM(FHDIMDAKGBK) [per-frame live entity]
    constexpr uintptr_t RVA_Fighter_GetCamp           = 0x15732450; // FGMEMAHOLPB::GLICMBBGIEE() -> CampType
    constexpr uintptr_t RVA_KBF_PropModMain           = 0x14ABBD30; // KBFJIEKNCHF::FIHAPPLPPOA(BaseProperty, string, PropertyModifyFunction, double) [178 XREFs]
    constexpr uintptr_t RVA_KBF_PropModInner          = 0x14AB4A80; // KBFJIEKNCHF::HFCFILHCDLM(ECLBGHDMHCO, BaseProperty, string, PropertyModifyFunction, double)
    constexpr uintptr_t RVA_HitInfo_GetElem           = 0x145CA4F0; // GKMDNEFCPIN::MCPHBLNJKJH() -> DamageElementType
    constexpr uintptr_t RVA_HitInfo_GetSpecText       = 0x145F0130; // GKMDNEFCPIN::NMPFOLHLEEJ() -> SpecialDamageTextType
    constexpr uintptr_t RVA_Physics_MoveInst          = 0x13AE7700; // DFGPDHNCOOA::LFEFOKGGONN(float dt, NPMDJLIFFLE, CDPDIGIMILA, NGJAIKMBGIP)
    constexpr uintptr_t RVA_Physics_MoveStat          = 0x15FF83E0; // HEIBPCOLCEM::KIJOFENHPBD(float dt, NPMDJLIFFLE, CDPDIGIMILA, NGJAIKMBGIP)
    constexpr uintptr_t RVA_Entity_GetTimeScale       = 0x1E198510; // PPHFLDELMPF::KEIFOLELGLN(uint entityId) -> float
    constexpr uintptr_t RVA_Entity_GetID              = 0x1E41E370; // EcsEntity::get_entityID() -> uint
    constexpr uintptr_t RVA_Hack_SetInvincible        = 0x1510CE10; // HackControllableSubsystem::SetLocalAvatarInvincible(bool)
    constexpr uintptr_t RVA_Hack_ClearAlert           = 0x1510EC10; // HackControllableSubsystem::ClearMonsterAlertValueForInvincibleAvatar()
    constexpr uintptr_t RVA_Skin_AllowEquip           = 0x18D9AF90; // AKGLDEFIDDO::GLPGIFBEHHL(JFIPBFFKEPK) -> bool
    constexpr uintptr_t RVA_MonsterDB_EntryGetId      = 0x1D812D30; // PGLLFHGKHHF::MBILOJAMLHB() -> int
    constexpr uintptr_t RVA_MonsterDB_EntryGetName    = 0x1D8135D0; // PGLLFHGKHHF::OHDMOBOMHII() -> string
    constexpr uintptr_t RVA_Win_RequestDungeonEnd     = 0x151C86A0; // ExitDonjonUtils::RequestBigSceneDungeonEnd(bool, Action, Generic)
    constexpr uintptr_t RVA_MainCity_FinishChat       = 0x1A30FB70; // UIMainCityPageController::OnFinishChat()
    constexpr uintptr_t RVA_InLevel_FinishChat        = 0x1B2DDDE0; // UIInLevelMainPageController::OnFinishChat()
    constexpr uintptr_t RVA_Animator_SetSpeed         = 0x212EE240; // UnityEngine.Animator::set_speed(float)

    // --- Unlock All (Agents / Outfits) ---
    constexpr uintptr_t RVA_Agent_IsUnlocked          = 0x149FE530; // OGILPMBLOPO::AJLIMGMBDPO(OMAEGAOCBAK) -> true = LOCKED!
    constexpr uintptr_t RVA_Agent_IsTrial             = 0x149FC8B0; // OGILPMBLOPO::PGEINGDDCIH(OMAEGAOCBAK)
    constexpr uintptr_t RVA_Agent_CanUse              = 0x149FCD40; // OGILPMBLOPO::PHGDIMBJHGI(OMAEGAOCBAK, bool)
    constexpr uintptr_t RVA_Agent_Check1              = 0x149FC0E0; // OGILPMBLOPO::PLLDOPDELMM(OMAEGAOCBAK)
    constexpr uintptr_t RVA_Agent_Check2              = 0x149FC810; // OGILPMBLOPO::NLOLLAJLKGD(OMAEGAOCBAK)
    constexpr uintptr_t RVA_Agent_Check3              = 0x149FDA40; // OGILPMBLOPO::HJEONDPLLJD(OMAEGAOCBAK, int)
    constexpr uintptr_t RVA_Agent_GetLevel            = 0x17A252D0; // OMAEGAOCBAK::get_Level()
    constexpr uintptr_t RVA_Agent_GetStar             = 0x17A25310; // OMAEGAOCBAK::get_Star()
    constexpr uintptr_t RVA_Agent_GetSkillLv          = 0x17A27FB0; // OMAEGAOCBAK::KKOEAKKHDLE(EAvatarSkillType)
    constexpr uintptr_t RVA_Skin_IsSingle             = 0x114E8690; // BIKEIOMLFEL::PKGLCEAFOBO
    constexpr uintptr_t RVA_Skin_IsMulti              = 0x114E8530; // BIKEIOMLFEL::ANABBLGIGDN
    constexpr uintptr_t RVA_Skin_IsSkinGet            = 0x1BE11750; // UIActivityPinkRowWidgetController::IsSkinGet(int)
    constexpr uintptr_t RVA_Skin_IsOwned              = 0x1DED5D60; // PKPBBDALPCF::KNLKOBKHEEI(int skinID)
    constexpr uintptr_t RVA_Skin_IsOwnedObj           = 0x1DED5E80; // PKPBBDALPCF::KPMDFHLBJHJ(JFIPBFFKEPK)
    constexpr uintptr_t RVA_Skin_IsOwnedObj2          = 0x1DED3010; // PKPBBDALPCF::NADBKOPIJJI(JFIPBFFKEPK)
    constexpr uintptr_t RVA_Skin_SwitchTo             = 0x1B798310; // UIPlayerSkinSwitchWidgetController::SwitchToSkin(int skinID)
    constexpr uintptr_t RVA_Skin_OnClickSwitch        = 0x1B79B040; // UIPlayerSkinSwitchWidgetController::OnClickPreviewOrSwitchSkin()
    constexpr uintptr_t RVA_Skin_MgrIsOwned           = 0x1B8BFA60; // PFHAKLNCKDF::ABALIFBDANK(int skinId) -> bool
    constexpr uintptr_t RVA_Skin_MgrFilter            = 0x1B8BE150; // PFHAKLNCKDF::GFBAPJGPOJA(list, bool onlyOwned, bool onlyUnlocked)
    constexpr uintptr_t RVA_Skin_DataGetState         = 0x157603D0; // GBMDGBOCCGA::BJKKPIHLBKI(bool) -> HOCLIDLFNGK (1 = Owned)
    constexpr uintptr_t RVA_RoleSelect_InitList       = 0x149FBE40; // OGILPMBLOPO::OJJJGFLLELB(usage, sel, type, int, bool collectNotOwned)
    constexpr uintptr_t RVA_RoleSelect_MissionLock    = 0x1631B0F0; // MGEKLMJOFOC::IEKHADCMOHH(int avatarId) -> bool
    constexpr uintptr_t RVA_UID_TipsUpdate            = 0x1C028820; // UIFormalVersionTipsPopWindowController::Update()
    constexpr uintptr_t RVA_UID_TipsRefresh           = 0x1C029120; // UIFormalVersionTipsPopWindowController::CNKLEDENPBI()

    // --- Verified v14 Enums/XREFs: Sprint 2s CD, Full Element, Battle Win, UID ---
    constexpr uintptr_t RVA_Endurance_IsOut           = 0x19CFAC90; // IANICNCEMML::FDOFKCMFILK() -> bool (BuffGroupName::EnduranceOut)
    constexpr uintptr_t RVA_Endurance_GetCur          = 0x19CFA690; // IANICNCEMML::LLKOEAHDJMF() -> float
    constexpr uintptr_t RVA_Endurance_GetMax          = 0x19CFAAC0; // IANICNCEMML::EAIOHBFCHHA() -> float
    constexpr uintptr_t RVA_Endurance_Sprint          = 0x19CF98A0; // IANICNCEMML::OJMHJOPDOPO(PJPPLJDJMCI)
    constexpr uintptr_t RVA_Elem_FFP_Get              = 0x17EA3DD0; // LEOOINDNNDC::CBAGICKKNEA() -> FFPDONFPEEE
    constexpr uintptr_t RVA_Elem_Var1_Get             = 0x135F71F0; // LIHCPIBGFJD::PJKKBFHCFIJ() -> EVariantElement
    constexpr uintptr_t RVA_Elem_Var2_Get             = 0x12E688F0; // LMPCMNNFLHO::NFEAMFOMEOB() -> EVariantElement
    constexpr uintptr_t RVA_Elem_ApplyAttr            = 0x174135D0; // IBGFADKGGJE::KKMAAOOIAGI(Entity, DamageElementType, EVariantElement, float, int)
    constexpr uintptr_t RVA_Win_BattleEnd             = 0x13FF4CC0; // BDOOHAEFIKA::BEDOMMIBKKG(bool success)
    constexpr uintptr_t RVA_Win_BattleIsEnd           = 0x13FEE440; // BDOOHAEFIKA::LLBNHHLECFK()
    constexpr uintptr_t RVA_Win_LevelEndStatic        = 0x15F1A420; // LJNDAKGPLGB::ILDOKOBADNI(bool, bool, float, bool, Generic)
    constexpr uintptr_t RVA_UID_GetShown              = 0x1C029840; // UIFormalVersionTipsPopWindowController::GetShownUidText()
    constexpr uintptr_t RVA_UID_UpdateInfo            = 0x1C028270; // UIFormalVersionTipsPopWindowController::UpdateVersionInfo()

    // --- Database Enemy Transform (Daily Coffee removed) ---
    constexpr uintptr_t RVA_MonsterDB_GetAll          = 0x18F8C3E0; // DCBJJPCMBEN::HEOCKCBIPIM()
    constexpr uintptr_t RVA_MonsterDB_GetById         = 0x18F8C180; // DCBJJPCMBEN::KEPAGLBPLBM(int)
    constexpr uintptr_t RVA_Monster_Create            = 0x1B920670; // LDCreateMonsterNode::Invoke(int, string, CampType, MonsterIDType)
    constexpr uintptr_t RVA_Monster_CreateSync        = 0x13161AA0; // LDCreateMonsterSyncNode::CreateMonster(Flow, int, string, CampType, int, bool)
    constexpr uintptr_t RVA_Monster_WaveCreate        = 0x13D09190; // LDWaveMonster::CreateMonster
    constexpr uintptr_t RVA_Ability_Trigger           = 0x1C2DFF70; // LDTriggerEntityAbility::Invoke
    constexpr uintptr_t RVA_Hack_SwitchTo             = 0x15109C40; // HackControllableSubsystem::SwitchToControllable(Entity)
    constexpr uintptr_t RVA_Hack_OnUpdate             = 0x15108E00; // HackControllableSubsystem::OnUpdate()

    // --- UnityEngine / Dex Explorer RVAs ---
    constexpr uintptr_t RVA_Object_FindAll            = 0x202E3E30; // UnityEngine.Object::FindObjectsOfTypeAll(Type)
    constexpr uintptr_t RVA_Object_FindObjects        = 0x202E3D10; // UnityEngine.Object::FindObjectsOfType(Type)
    constexpr uintptr_t RVA_Object_GetName            = 0x202E2480; // UnityEngine.Object::get_name()
    constexpr uintptr_t RVA_Object_SetName            = 0x202DCD40; // UnityEngine.Object::set_name(string)
    constexpr uintptr_t RVA_Object_Instantiate        = 0x202E2CE0; // UnityEngine.Object::Instantiate(Object)
    constexpr uintptr_t RVA_Object_Destroy            = 0x202E3C40; // UnityEngine.Object::Destroy(Object)
    constexpr uintptr_t RVA_GO_GetTransform           = 0x203F55C0; // UnityEngine.GameObject::get_transform()
    constexpr uintptr_t RVA_GO_SetActive              = 0x203F5610; // UnityEngine.GameObject::SetActive(bool)
    constexpr uintptr_t RVA_GO_GetActiveSelf          = 0x203F5620; // UnityEngine.GameObject::get_activeSelf()
    constexpr uintptr_t RVA_GO_GetActiveHier          = 0x203F5630; // UnityEngine.GameObject::get_activeInHierarchy()
    constexpr uintptr_t RVA_GO_GetLayer               = 0x203F55D0; // UnityEngine.GameObject::get_layer()
    constexpr uintptr_t RVA_GO_SetLayer               = 0x203F55E0; // UnityEngine.GameObject::set_layer(int)
    constexpr uintptr_t RVA_GO_GetTag                 = 0x203F5680; // UnityEngine.GameObject::get_tag()
    constexpr uintptr_t RVA_GO_SetTag                 = 0x203F5690; // UnityEngine.GameObject::set_tag(string)
    constexpr uintptr_t RVA_GO_GetComponents          = 0x203F50F0; // UnityEngine.GameObject::GetComponents(Type)
    constexpr uintptr_t RVA_Transform_GetLocalPos     = 0x202E4AF0; // UnityEngine.Transform::get_localPosition()
    constexpr uintptr_t RVA_Transform_SetLocalPos     = 0x202E4BB0; // UnityEngine.Transform::set_localPosition(Vector3)
    constexpr uintptr_t RVA_Transform_GetEuler        = 0x202E7B70; // UnityEngine.Transform::get_eulerAngles()
    constexpr uintptr_t RVA_Transform_SetEuler        = 0x202E7CB0; // UnityEngine.Transform::set_eulerAngles(Vector3)
    constexpr uintptr_t RVA_Transform_GetLocalScale   = 0x202E84B0; // UnityEngine.Transform::get_localScale()
    constexpr uintptr_t RVA_Transform_SetLocalScale   = 0x202E8510; // UnityEngine.Transform::set_localScale(Vector3)
    constexpr uintptr_t RVA_Transform_GetParent       = 0x202E6450; // UnityEngine.Transform::get_parent()
    constexpr uintptr_t RVA_Transform_GetChildCount   = 0x202EA010; // UnityEngine.Transform::get_childCount()
    constexpr uintptr_t RVA_Transform_GetChild        = 0x202EA2B0; // UnityEngine.Transform::GetChild(int)
    constexpr uintptr_t RVA_Camera_WorldToScreen      = 0x203E8BC0; // UnityEngine.Camera::WorldToScreenPoint(Vector3)
    constexpr uintptr_t RVA_Behaviour_GetEnabled      = 0x1FD52290; // UnityEngine.Behaviour::get_enabled()
    constexpr uintptr_t RVA_Behaviour_SetEnabled      = 0x1FD522A0; // UnityEngine.Behaviour::set_enabled(bool)
    constexpr uintptr_t RVA_SceneMgr_GetCount         = 0x1FF6B740; // SceneManager::get_sceneCount()

    // --- Visuals ---
    constexpr uintptr_t RVA_UID_Getter                = 0x213C6AC0; // UnityEngine.UI.Text::set_text
    constexpr uintptr_t RVA_String_FastAlloc          = 0x1DE84000; // System.String::FastAllocateString

    // ================================================================
    // FUN TAB — Entity Transformer + Teleport to Quest
    // Find via IDA Pro: search MoleMole.EntityManager / MoleMole.SceneEntityModule
    //   then XREFs → GetEntityList, GetCount, GetByIndex, then entity->GetName()
    // ================================================================

    // --- Entity scanning ---
    // MoleMole.EntityManager singleton getter (search "EntityManager" in dump, find get_instance)
    constexpr uintptr_t RVA_EntityManager_GetInst     = 0x0; // EntityManager::get_Instance or Singleton

    // EntityManager::GetAllEntityList (returns List<BaseEntity> or similar)
    constexpr uintptr_t RVA_EntityManager_GetList     = 0x0; // GetAllEntityList / GetEntityList

    // EntityManager::GetEntityCount
    constexpr uintptr_t RVA_EntityManager_GetCount    = 0x0; // Count of live entities

    // BaseEntity / MonsterEntity name getter (entity->get_Name or entity->_configId)
    constexpr uintptr_t RVA_Entity_GetName            = 0x0; // e.g. MoleMole.BaseEntity::get_Name

    // BaseEntity Transform getter (entity->get_Transform)
    constexpr uintptr_t RVA_Entity_GetTransform       = 0x0; // MoleMole.BaseEntity::get_Transform

    // --- Entity type discriminator ---
    // MoleMole.MonsterEntity class check (IsInstance / GetType check via entity base vtable)
    constexpr uintptr_t RVA_MonsterEntity_GetType     = 0x0; // MonsterEntity type tag getter

    // --- Entity attack / ability trigger ---
    // MoleMole.BaseEntity::TriggerAction or ability trigger (search "TriggerAbility", "DoSkill")
    constexpr uintptr_t RVA_Entity_TriggerAbility     = 0x0; // TriggerAbility(abilityId, params)
    constexpr uintptr_t RVA_Entity_GetAbilityList     = 0x0; // GetAbilityList / ability name array

    // --- Avatar swap / transform ---
    // Switch player avatar model/data to match a target entity config
    // Found in dump: MoleMole.UIInLevelSwitchBtnPanelChildWindowController::SwitchAvatar
    // Verified: disassemble(GameAssembly.dll+0x176D4CD0) → typical IL2CPP managed method prologue
    constexpr uintptr_t RVA_AvatarSwitch              = 0x1C9C0150; // UIInLevelSwitchBtnPanelChildWindowController::SwitchAvatar (dump-verified)

    // --- Quest / teleport ---
    // MoleMole.UIUrbanMapTrackLineWidgetContext::GetTrackTargetWorldPositionInBigScene (returns Vector3)
    constexpr uintptr_t RVA_QuestMgr_GetActivePos     = 0x1A49E960; // GetTrackTargetWorldPositionInBigScene

    // MoleMole.QuestManager singleton getter
    constexpr uintptr_t RVA_QuestMgr_GetInst          = 0x0; // QuestManager::get_Instance


    // --- v4: dialogue auto-advance (UIGalgamePageController - story dialogue driver) ---
    // v4.2 CORRECTION (IDA lookup 2026-12-13): 0x17A253C0 is actually
    // OMAEGAOCBAK$$GetPropertyFinalValue — NOT a ctor. Hooking it with a ctor
    // signature corrupted avatar data. Zeroed until the real ctor is found.
    // [NEEDS DUMP CHECK] OMAEGAOCBAK$$.ctor — IDA lookup: "Not found".
    constexpr uintptr_t RVA_AvatarData_Ctor          = 0x0; // DISABLED — was GetPropertyFinalValue (wrong symbol)
    constexpr uintptr_t RVA_Galgame_Update           = 0x1D395270; // UIGalgamePageController::Update (instance capture)
    constexpr uintptr_t RVA_Galgame_TalkNext          = 0x1D399B60; // OnClickTalkUI(bool isAutoClick) - advance dialogue
    constexpr uintptr_t RVA_Galgame_ChatNextBtn       = 0x1D39A1C0; // OnClickChatNextBtn
    constexpr uintptr_t RVA_Galgame_NarratorNext      = 0x1D39A170; // OnClickNarratorNextBtn
    constexpr uintptr_t RVA_Galgame_AutoPlayToggle    = 0x1D399010; // OnClickChangeAutoPlayState - the AUTO button
    // v4.1: button-free dialogue drivers (auto-dialogues must work even
    // when the on-screen button doesn't exist / isn't clickable):
    constexpr uintptr_t RVA_Galgame_AutoPlayOutside   = 0x1D3997F0; // OnClickChangeAutoPlayStateFromOutside() — VERIFIED via IDA lookup 2026-12-13
    constexpr uintptr_t RVA_TypeText_Update           = 0x1B145520; // MoleMole.TypeTextComponent::Update (typewriter tick)
    constexpr uintptr_t RVA_TypeText_IsSkippable      = 0x1B145E50; // TypeTextComponent::IsSkippable() -> bool (dialogue lines only)

    // --- v4: possession (proper public API, dump-verified) ---
    constexpr uintptr_t RVA_Hack_SwitchManual        = 0x1510FF50; // SwitchToControllableManually(Entity, Action) — VERIFIED via IDA lookup 2026-12-13
    constexpr uintptr_t RVA_Hack_ExitManual          = 0x1510FFB0; // HackControllableSubsystem::ExitControllableManually(Action)

    // --- v4: outfit equip (client-side success path) ---
    // v4.2 CORRECTION (IDA lookup 2026-12-13): 0x189817B0 is NOT a function
    // entry ("Not a function") — the closure was likely inlined or moved.
    // [NEEDS DUMP CHECK] <OnClickPreviewOrSwitchSkin>b__0 closure RVA —
    // requires decompiling MoleMole_UIPlayerSkinSwitchWidgetController$$
    // OnClickPreviewOrSwitchSkin @ 0x19B79B040 (VERIFIED) to find the delegate.
    constexpr uintptr_t RVA_SkinRsp_Patch            = 0x0; // DISABLED — was not a function entry
    constexpr uintptr_t RVA_SkinCtrl_Refresh         = 0x1B799F30; // OnRefreshPlayerSkinSwitchTab (instance capture)

    // --- v4: DEX explorer (export-free reflection) ---
    constexpr uintptr_t RVA_Object_GetType           = 0x1F322D30; // System.Object::GetType() -> RuntimeType
    constexpr uintptr_t RVA_Resources_FindAll        = 0x2060C3C0; // UnityEngine.Resources::FindObjectsOfTypeAll(Type)
    constexpr uintptr_t RVA_Component_GetGameObject  = 0x1FF5E110; // UnityEngine.Component::get_gameObject()
    constexpr uintptr_t RVA_GO_GetComponentsWrap     = 0x203F50F0; // UnityEngine.GameObject::GetComponents(Type) wrapper
} // namespace Offsets
