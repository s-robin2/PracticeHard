#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>
#include <d3d9.h>
#include <shlwapi.h>
#include <SokuLib.hpp>

namespace {

// CMenuPractice vtable and row-sync helper in th123.exe v1.10a
constexpr DWORD kAddrVtblPracticeMenu = 0x00859680;
constexpr DWORD kAddrFnPracticeSyncRow = 0x0044A3A0;
// Active KeymapManager* used by CMenuPractice::onProcess (0x0044A4E3)
constexpr DWORD kAddrActiveKeymapMgrPtr = 0x0089A394;
// KeymapManager::SetInputs call site (0x0040A45D -> 0x0040A1A0)
constexpr DWORD kAddrCallKeymapSetInputs = 0x0040A45D;
// P1 / P2 KeymapManager* globals
constexpr DWORD kAddrP1KeymapMgrPtr = 0x008989A0;
constexpr DWORD kAddrP2KeymapMgrPtr = 0x0089918C;
// CBattleManager::onProcess P1/P2 CharacterManager::readInputs call sites (0x00482245 / 0x0048224D -> 0x0046D5D0)
constexpr DWORD kAddrCallP1ReadInputs = 0x00482245;
constexpr DWORD kAddrCallP2ReadInputs = 0x0048224D;
// CharacterManager::checkGuard (0x00469F70) call sites:
// - 0x0047C5A9: primary guard decision inside BattleManager::handleGuard (0x0047C590) for BOTH melee and projectiles
// - 0x0047C0C7 / 0x0047C167: secondary air-guard (ret == 5) re-checks inside applyGuardSpiritDamage (0x0047BF90)
//   called after 0x0047C5A9 whenever frameData->spiritDamage != 0 (0x0047C0C7 = projectile, 0x0047C167 = melee)
constexpr DWORD kAddrCallCheckGuardProj1 = 0x0047C0C7;
constexpr DWORD kAddrCallCheckGuardProj2 = 0x0047C167;
constexpr DWORD kAddrCallCheckGuardMelee = 0x0047C5A9;
// CharacterManager::updateAirTech call site (0x00463D4A -> 0x00463890)
constexpr DWORD kAddrCallUpdateAirTech = 0x00463D4A;
// CharacterManager post-action-update / command-dispatch call site in 0x0046DEC0 (0x0046DFAE -> 0x00463CE0)
constexpr DWORD kAddrCallCharPostUpdate = 0x0046DFAE;
// PracticeSettings::updateBattle call site (0x00479684 -> 0x0042A310)
constexpr DWORD kAddrCallPracticeUpdate = 0x00479684;
// CharacterManager card consumption / gauge drain functions (for Infinite Cards)
constexpr DWORD kAddrFnConsumeCards = 0x00469C70;      // 7-byte prologue, ret 0Ch
constexpr DWORD kAddrFnDrainCardGauge = 0x004691F0;    // 10-byte prologue, ret 4
constexpr DWORD kAddrFnTriggerSpellCutin = 0x0046EC50; // CharacterManager::stand (+0x3EC) cut-in trigger
constexpr DWORD kAddrFnShowCardBanner = 0x004366E0;    // InfoManager card name banner display
constexpr DWORD kAddrFnSyncSkillLevels = 0x00468B50;   // CharacterManager skillLevelB (+0x6C4) -> skillLevelA (+0x6A4) sync
constexpr DWORD kAddrInfoMgrPtr = 0x008985E8;          // InfoManager* global
// Sanae Omikuji Bomb fortune RNG call site (0x007537CF -> 0x004099F0 Rand(100))
constexpr DWORD kAddrCallSanaeOmikujiRand = 0x007537CF;
// Yukari Pillow (214C ground / air) release portal spawn call sites (-> 0x0046EB30)
constexpr DWORD kAddrCallYukariPillowGround = 0x005D4EF6;
constexpr DWORD kAddrCallYukariPillowAir = 0x005D51D3;
// CharacterManager guard-reversal / Border Escape / system card / input history helpers in th123.exe v1.10a
constexpr DWORD kAddrFnClearCmdBuf = 0x0046D950;       // void __thiscall (CharacterManager*)
constexpr DWORD kAddrFnClearButtonBuf = 0x0046CAC0;    // void __thiscall (CharacterManager*)
constexpr DWORD kAddrFnPushInputHistory = 0x0042CF90;  // void __thiscall (void *deque, const unsigned short *mask)
constexpr DWORD kAddrFnBreakSpiritOrb = 0x00463A00;    // void __thiscall (CharacterManager*, int count)
constexpr DWORD kAddrFnConsumeSpirit = 0x0047A9E0;     // void __thiscall (CharacterManager*, int cost, int regenDelay)
constexpr DWORD kAddrFnSpawnEffect = 0x00438CE0;       // void __thiscall (CharacterManager*, int id, float x, float y, int dir, int layer)
constexpr DWORD kAddrFnCameraSnap = 0x00429560;        // void __thiscall (Camera*, float *p1x, float *p1y, float *p2x, float *p2y)
constexpr DWORD kAddrCameraObj = 0x00898600;           // Camera global object
// Raw DirectInput state in th123.exe v1.10a (used by KeymapManager::SetInputs 0x0040A1A0)
constexpr DWORD kAddrInputDeviceMgr = 0x008A0198;
constexpr DWORD kAddrKeyStateArray = 0x008A01B8;  // BYTE[256], bit 0x80 = pressed
constexpr DWORD kAddrFnGetJoyState = 0x0040DC60;  // const BYTE* (__thiscall *)(void*, int joyIdx)
// IDirect3DDevice9::DrawPrimitiveUP vtable slot (0x14C / 4)
constexpr size_t kVtblIdxDrawPrimitiveUP = 83;

// Shift-JIS (CP932) encoded strings for th123's internal GDI text renderer
// Page 1 title: Guard / Wakeup / Gauge
constexpr const char kPage1TitleShiftJIS[] = "\x83\x4B\x81\x5B\x83\x68\x81\x45\x8B\x4E\x82\xAB\x8F\xE3\x82\xAA\x82\xE8\x81\x45\x83\x51\x81\x5B\x83\x57";
// Page 4 title: BE/SysCard | Page 5 title: Reversal | Page 6 title: Macro | Page 7 title: Settings | Page 8 title: Key Config
constexpr const char kBeSysCardTitleShiftJIS[] = "\x89\xF1\x94\xF0\x8C\x8B\x8A\x45\x81\x45\x83\x56\x83\x58\x83\x65\x83\x80\x83\x4A\x81\x5B\x83\x68";
constexpr const char kReversalTitleShiftJIS[]  = "\x83\x8A\x83\x6F\x81\x5B\x83\x54\x83\x8B";
constexpr const char kMacroTitleShiftJIS[]     = "\x83\x7D\x83\x4E\x83\x8D";
constexpr const char kSettingsTitleShiftJIS[]  = "\x90\xDD\x92\xE8";
constexpr const char kKeyConfigTitleShiftJIS[] = "\x83\x4C\x81\x5B\x83\x52\x83\x93\x83\x74\x83\x42\x83\x4F";
// Reversal menu labels & options
constexpr const char kGuardReversalDelayShiftJIS[] = "\x83\x4B\x81\x5B\x83\x68\x92\x86\x83\x66\x83\x42\x83\x8C\x83\x43";
constexpr const char kAfterGuardDelayShiftJIS[]    = "\x83\x4B\x81\x5B\x83\x68\x8C\xE3\x83\x66\x83\x42\x83\x8C\x83\x43";
constexpr const char kDelayShiftJIS[]              = "\x83\x66\x83\x42\x83\x8C\x83\x43";
constexpr const char kTriggerGuardCountShiftJIS[]  = "\x94\xAD\x93\xAE\x83\x4B\x81\x5B\x83\x68\x89\xF1\x90\x94";
constexpr const char kTriggerGuardProbShiftJIS[]   = "\x94\xAD\x93\xAE\x8A\x6D\x97\xA6";
constexpr const char kActionOverwriteShiftJIS[]   = "\x8D\x73\x93\xAE\x8F\xE3\x8F\x91\x82\xAB";
constexpr const char kMacroOptionShiftJIS[]       = "\x83\x7D\x83\x4E\x83\x8D";
constexpr const char kRandomMacroOptionShiftJIS[] = "\x83\x89\x83\x93\x83\x5F\x83\x80\x83\x7D\x83\x4E\x83\x8D";
constexpr const char kMacroRefFolder1PShiftJIS[]       = "\x31\x50\x83\x7D\x83\x4E\x83\x8D\x8E\x51\x8F\xC6\x83\x74\x83\x48\x83\x8B\x83\x5F";
constexpr const char kMacroRefFolder2PShiftJIS[]       = "\x32\x50\x83\x7D\x83\x4E\x83\x8D\x8E\x51\x8F\xC6\x83\x74\x83\x48\x83\x8B\x83\x5F";
constexpr const char kRandomMacroRefFolder1PShiftJIS[] = "\x31\x50\x83\x89\x83\x93\x83\x5F\x83\x80\x83\x7D\x83\x4E\x83\x8D\x8E\x51\x8F\xC6\x83\x74\x83\x48\x83\x8B\x83\x5F";
constexpr const char kRandomMacroRefFolder2PShiftJIS[] = "\x32\x50\x83\x89\x83\x93\x83\x5F\x83\x80\x83\x7D\x83\x4E\x83\x8D\x8E\x51\x8F\xC6\x83\x74\x83\x48\x83\x8B\x83\x5F";
constexpr const char kActiveMacro1PShiftJIS[]          = "\x31\x50\x8E\x67\x97\x70\x83\x7D\x83\x4E\x83\x8D";
constexpr const char kActiveMacro2PShiftJIS[]          = "\x32\x50\x8E\x67\x97\x70\x83\x7D\x83\x4E\x83\x8D";
constexpr const char kMacroFolder1PCharShiftJIS[] = "\x31\x50\x83\x4C\x83\x83\x83\x89";
constexpr const char kMacroFolder2PCharShiftJIS[] = "\x32\x50\x83\x4C\x83\x83\x83\x89";
constexpr const char kWhileGuardingShiftJIS[]     = "\x83\x4B\x81\x5B\x83\x68\x92\x86";
constexpr const char kWhileAirGuardingShiftJIS[]  = "\x8B\xF3\x92\x86\x83\x4B\x81\x5B\x83\x68\x92\x86";
constexpr const char kYoigoshiZeniShiftJIS[]      = "\x8F\xAA\x89\x7A\x82\xB5\x82\xCC\x91\x4B";
constexpr const char kYoigoshiZeniOnceShiftJIS[]  = "\x8F\xAA\x89\x7A\x82\xB5\x82\xCC\x91\x4B\x81\x69\x31\x89\xF1\x81\x6A";
constexpr const char kRyuugyoHagoromoShiftJIS[]   = "\x97\xB4\x8B\x9B\x82\xCC\x89\x48\x88\xDF";
constexpr const char kBorderEscapeUpShiftJIS[]    = "\x8F\xE3\x89\xF1\x94\xF0\x8C\x8B\x8A\x45";
constexpr const char kBorderEscape1ShiftJIS[]     = "\x31\x89\xF1\x94\xF0\x8C\x8B\x8A\x45";
constexpr const char kBorderEscapeFwdShiftJIS[]   = "\x91\x4F\x89\xF1\x94\xF0\x8C\x8B\x8A\x45";
constexpr const char kBorderEscapeBackShiftJIS[]  = "\x8C\xE3\x82\xEB\x89\xF1\x94\xF0\x8C\x8B\x8A\x45";
constexpr const char kZeniBEUpShiftJIS[]          = "\x91\x4B\x2B\x8F\xE3\x89\xF1\x94\xF0\x8C\x8B\x8A\x45";
constexpr const char kZeniBE1ShiftJIS[]           = "\x91\x4B\x2B\x31\x89\xF1\x94\xF0\x8C\x8B\x8A\x45";
constexpr const char kZeniBEFwdShiftJIS[]         = "\x91\x4B\x2B\x91\x4F\x89\xF1\x94\xF0\x8C\x8B\x8A\x45";
constexpr const char kZeniBEBackShiftJIS[]        = "\x91\x4B\x2B\x8C\xE3\x82\xEB\x89\xF1\x94\xF0\x8C\x8B\x8A\x45";
// Post-guard & wakeup reversal menu labels & options
constexpr const char kSkipOptionShiftJIS[]        = "\x83\x58\x83\x4C\x83\x62\x83\x76";
constexpr const char kAfterGuard1ShiftJIS[]       = "\x83\x4B\x81\x5B\x83\x68\x8C\xE3\x31";
constexpr const char kAfterGuard2ShiftJIS[]       = "\x83\x4B\x81\x5B\x83\x68\x8C\xE3\x32";
constexpr const char kAfterGuard3ShiftJIS[]       = "\x83\x4B\x81\x5B\x83\x68\x8C\xE3\x33";
constexpr const char kAfterAirGuardShiftJIS[]     = "\x8B\xF3\x92\x86\x83\x4B\x81\x5B\x83\x68\x8C\xE3";
constexpr const char kAfterGroundBeShiftJIS[]     = "\x92\x6E\x8F\xE3\x8C\x8B\x8A\x45\x8C\xE3";
constexpr const char kAfterAirBeShiftJIS[]        = "\x8B\xF3\x92\x86\x8C\x8B\x8A\x45\x8C\xE3";
constexpr const char kFly1ShiftJIS[]              = "\x31\x94\xF2\xE3\xC4";
constexpr const char kFly2ShiftJIS[]              = "\x32\x94\xF2\xE3\xC4";
constexpr const char kFly3ShiftJIS[]              = "\x33\x94\xF2\xE3\xC4";
constexpr const char kFly4ShiftJIS[]              = "\x34\x94\xF2\xE3\xC4";
constexpr const char kFly6ShiftJIS[]              = "\x36\x94\xF2\xE3\xC4";
constexpr const char kFly7ShiftJIS[]              = "\x37\x94\xF2\xE3\xC4";
constexpr const char kFly8ShiftJIS[]              = "\x38\x94\xF2\xE3\xC4";
constexpr const char kFly9ShiftJIS[]              = "\x39\x94\xF2\xE3\xC4";
constexpr const char kWakeupReversalShiftJIS[]    = "\x8B\x4E\x82\xAB\x8F\xE3\x82\xAA\x82\xE8";
constexpr const char kWakeupReversal1ShiftJIS[]   = "\x8B\x4E\x82\xAB\x8F\xE3\x82\xAA\x82\xE8\x31";
constexpr const char kWakeupReversal2ShiftJIS[]   = "\x8B\x4E\x82\xAB\x8F\xE3\x82\xAA\x82\xE8\x32";
constexpr const char kWakeupReversal3ShiftJIS[]   = "\x8B\x4E\x82\xAB\x8F\xE3\x82\xAA\x82\xE8\x33";
constexpr const char kWakeupStartLabelShiftJIS[]  = "\x8B\x4E\x82\xAB\x8F\xE3\x82\xAA\x82\xE8\x8A\x4A\x8E\x6E";
constexpr const char kAfterHitShiftJIS[]          = "\x83\x71\x83\x62\x83\x67\x8C\xE3";
constexpr const char kGuardOptionShiftJIS[]       = "\x83\x4B\x81\x5B\x83\x68";
constexpr const char kChickenGuardOptionShiftJIS[] = "\x83\x60\x83\x4C\x83\x93\x83\x4B\x81\x5B\x83\x68";
constexpr const char kGuardTimeShiftJIS[]         = "\x83\x4B\x81\x5B\x83\x68\x8E\x9E\x8A\xD4";
constexpr const char kTalismanShiftJIS[]          = "\x97\xEC\x8C\x82";
constexpr const char kUseCardShiftJIS[]           = "\x83\x4A\x81\x5B\x83\x68\x8E\x67\x97\x70";
constexpr const char kJumpShiftJIS[]              = "\x83\x57\x83\x83\x83\x93\x83\x76";
constexpr const char kNormalJumpShiftJIS[]        = "\x92\xCA\x8F\xED\x83\x57\x83\x83\x83\x93\x83\x76";
constexpr const char kBackJumpShiftJIS[]          = "\x8C\xE3\x82\xEB\x83\x57\x83\x83\x83\x93\x83\x76";
constexpr const char kBackHighJumpShiftJIS[]      = "\x8C\xE3\x82\xEB\x83\x6E\x83\x43\x83\x57\x83\x83\x83\x93\x83\x76";
constexpr const char kFwdJumpShiftJIS[]           = "\x91\x4F\x83\x57\x83\x83\x83\x93\x83\x76";
constexpr const char kFwdHighJumpShiftJIS[]       = "\x91\x4F\x83\x6E\x83\x43\x83\x57\x83\x83\x83\x93\x83\x76";
constexpr const char kDashShiftJIS[]              = "\x83\x5F\x83\x62\x83\x56\x83\x85";
constexpr const char kFwdDashShiftJIS[]           = "\x91\x4F\x83\x5F\x83\x62\x83\x56\x83\x85";
constexpr const char kBackDashShiftJIS[]          = "\x8C\xE3\x82\xEB\x83\x5F\x83\x62\x83\x56\x83\x85";
constexpr const char kBackstepShiftJIS[]          = "\x83\x6F\x83\x62\x83\x4E\x83\x58\x83\x65\x83\x62\x83\x76";
// Config menu labels & UI text
constexpr const char kPageLeftBindShiftJIS[]  = "\x83\x79\x81\x5B\x83\x57\x90\xD8\x91\xD6\x81\x69\x8D\xB6\x81\x6A";
constexpr const char kPageRightBindShiftJIS[] = "\x83\x79\x81\x5B\x83\x57\x90\xD8\x91\xD6\x81\x69\x89\x45\x81\x6A";
constexpr const char kTimeStopBindShiftJIS[]  = "\x8E\x9E\x8A\xD4\x92\xE2\x8E\x7E";
constexpr const char kFrameStepBindShiftJIS[] = "\x83\x52\x83\x7D\x91\x97\x82\xE8";
constexpr const char kRecord1PBindShiftJIS[]  = "\x31\x50\x91\x80\x8D\xEC\x98\x5E\x89\xE6\x2F\x92\xE2\x8E\x7E";
constexpr const char kControl2PBindShiftJIS[] = "\x32\x50\x91\x80\x8D\xEC\x90\xD8\x91\xD6\x81\x45\x98\x5E\x89\xE6";
constexpr const char kResetPosBindShiftJIS[]  = "\x8F\x89\x8A\xFA\x88\xCA\x92\x75\x83\x8A\x83\x5A\x83\x62\x83\x67";
constexpr const char kMacroPlay1PBindShiftJIS[] = "\x31\x50\x83\x7D\x83\x4E\x83\x8D\x8E\xC0\x8D\x73";
constexpr const char kMacroPlay2PBindShiftJIS[] = "\x32\x50\x83\x7D\x83\x4E\x83\x8D\x8E\xC0\x8D\x73";
constexpr const char kSaveSceneBindShiftJIS[] = "\x83\x56\x81\x5B\x83\x93\x95\xDB\x91\xB6";
constexpr const char kAutoRecoverHpShiftJIS[] = "\x48\x50\x82\xCC\x8E\xA9\x93\xAE\x89\xF1\x95\x9C";
constexpr const char kHp1PShiftJIS[]          = "1PHP";
constexpr const char kHp2PShiftJIS[]          = "2PHP";
constexpr const char kButtonLabelShiftJIS[]   = "\x83\x7B\x83\x5E\x83\x93";
constexpr const char kInitPos1PShiftJIS[]     = "\x31\x50\x8F\x89\x8A\xFA\x88\xCA\x92\x75";
constexpr const char kInitPos2PShiftJIS[]     = "\x32\x50\x8F\x89\x8A\xFA\x88\xCA\x92\x75";
constexpr const char kShowHitboxesShiftJIS[]  = "\x94\xBB\x92\xE8\x82\xCC\x95\x5C\x8E\xA6";
constexpr const char kShowFrameAdvShiftJIS[]  = "\x97\x4C\x97\x98\x8D\xB7\x82\xCC\x95\x5C\x8E\xA6";
constexpr const char kOnceOptionShiftJIS[]    = "\x31\x89\xF1";
constexpr const char kFrameAdvCountMoveShiftJIS[] = "\x83\x5F\x83\x62\x83\x56\x83\x85\x81\x41\x48\x4A\x81\x41\x94\xF2\xE3\xC4\x82\xF0\x97\x4C\x97\x98\x8D\xB7\x82\xC9\x83\x4A\x83\x45\x83\x93\x83\x67\x82\xB7\x82\xE9";
constexpr const char kFrameAdvSpellShiftJIS[] = "\x83\x58\x83\x79\x83\x4A\x82\xDC\x82\xC5\x82\xCC\x97\x4C\x97\x98\x8D\xB7\x82\xCC\x95\x5C\x8E\xA6";
constexpr const char kShowKeyLogShiftJIS[]    = "\x83\x4C\x81\x5B\x83\x8D\x83\x4F\x82\xCC\x95\x5C\x8E\xA6";
constexpr const char kSkipMacroWaitShiftJIS[] = "\x93\xFC\x97\xCD\x82\xCC\x82\xA0\x82\xE9\x82\xC6\x82\xB1\x82\xEB\x82\xA9\x82\xE7\x98\x5E\x89\xE6\x82\xF0\x8D\xC4\x90\xB6";
constexpr const char kMacroPlayDelayShiftJIS[] = "\x83\x7D\x83\x4E\x83\x8D\x8D\xC4\x90\xB6\x83\x66\x83\x42\x83\x8C\x83\x43";
constexpr const char kHitLabelShiftJIS[]      = "\x83\x71\x83\x62\x83\x67";
constexpr const char kGuardLabelShiftJIS[]    = "\x83\x4B\x81\x5B\x83\x68";
constexpr const char kGuardGapLabelShiftJIS[] = "\x8C\x84\x8A\xD4";
constexpr const char kWaitingInputShiftJIS[]  = "\x93\xFC\x97\xCD\x91\xD2\x82\xBF\x2E\x2E\x2E";
constexpr const char kHud1PRecordShiftJIS[]   = "\x31\x50\x98\x5E\x89\xE6\x92\x86";
constexpr const char kHud2PActiveShiftJIS[]   = "\x32\x50\x91\x80\x8D\xEC\x92\x86";
constexpr const char kHud2PRecordShiftJIS[]   = "\x32\x50\x98\x5E\x89\xE6\x92\x86";
constexpr const char kKeyBindHintShiftJIS[]   = "\x5A\x2F\x31\x3A\x93\x6F\x98\x5E\x20\x20\x42\x53\x3A\x89\xF0\x8F\x9C\x20\x20\x45\x73\x63\x3A\x8E\xE6\x8F\xC1";
constexpr const char kNumInputHintShiftJIS[]  = "\x5A\x2F\x31\x3A\x93\xFC\x97\xCD\x20\x20\x42\x53\x2F\x44\x65\x6C\x3A\x8F\x89\x8A\xFA\x92\x6C\x20\x20\x45\x6E\x74\x65\x72\x3A\x8C\x88\x92\xE8\x20\x20\x45\x73\x63\x3A\x8E\xE6\x8F\xC1";
constexpr const char kConfirmBtnShiftJIS[] = "\x8C\x88\x92\xE8";
constexpr const char kTrimBtnShiftJIS[] = "\x8B\xF3\x94\x92\x8D\xED\x8F\x9C";
constexpr const char kFilenamePlaceholderShiftJIS[] = "\x83\x74\x83\x40\x83\x43\x83\x8B\x96\xBC\x93\xFC\x97\xCD";
constexpr const char kMacroEditorHintShiftJIS[] = "\x5A\x2F\x31\x3A\x93\xFC\x97\xCD\x2F\x8C\x88\x92\xE8\x20\x20\x42\x53\x2F\x44\x65\x6C\x3A\x8F\xC1\x8B\x8E\x20\x20\x35\x2F\x36\x3A\x83\x79\x81\x5B\x83\x57\x20\x20\x58\x2F\x45\x53\x43\x3A\x96\xDF\x82\xE9";
constexpr const char kMacroEditorTypingHintShiftJIS[] = "\x83\x4C\x81\x5B\x83\x7B\x81\x5B\x83\x68\x93\xFC\x97\xCD\x20\x20\x45\x6E\x74\x65\x72\x3A\x8A\x6D\x92\xE8\x20\x20\x42\x53\x3A\x8D\xED\x8F\x9C\x20\x20\x45\x73\x63\x3A\x8E\xE6\x8F\xC1";
constexpr const char kMacroEditorCellPressHintShiftJIS[] = "\x93\xFC\x97\xCD\x8E\xF3\x95\x74\x92\x86\x3A\x20\x8F\x5C\x8E\x9A\x83\x4C\x81\x5B\x2F\x41\x42\x43\x44\x53\x50\x82\xF0\x93\xFC\x97\xCD\x28\x93\xAF\x8E\x9E\x89\x9F\x82\xB5\x89\xC2\x29\x20\x20\x45\x73\x63\x3A\x8E\xE6\x8F\xC1";
// Playable character names (indexed by SokuLib::Character 0..21)
constexpr std::array<const char *, 22> kCharacterNamesShiftJIS = {{
	"\x94\x8E\x97\xED\x97\xEC\x96\xB2",                                                                     // 0: Reimu
	"\x96\xB6\x89\x4A\x96\x82\x97\x9D\x8D\xB9",                                                             // 1: Marisa
	"\x8F\x5C\x98\x5A\x96\xE9\x8D\xE7\x96\xE9",                                                             // 2: Sakuya
	"\x83\x41\x83\x8A\x83\x58\x81\x45\x83\x7D\x81\x5B\x83\x4B\x83\x67\x83\x8D\x83\x43\x83\x68",             // 3: Alice
	"\x83\x70\x83\x60\x83\x85\x83\x8A\x81\x5B\x81\x45\x83\x6D\x81\x5B\x83\x8C\x83\x62\x83\x57",             // 4: Patchouli
	"\x8D\xB0\xE9\xAE\x97\x64\x96\xB2",                                                                     // 5: Youmu
	"\x83\x8C\x83\x7E\x83\x8A\x83\x41\x81\x45\x83\x58\x83\x4A\x81\x5B\x83\x8C\x83\x62\x83\x67",             // 6: Remilia
	"\x90\xBC\x8D\x73\x8E\x9B\x97\x48\x81\x58\x8E\x71",                                                     // 7: Yuyuko
	"\x94\xAA\x89\x5F\x8E\x87",                                                                             // 8: Yukari
	"\x88\xC9\x90\x81\xE4\xC2\x8D\x81",                                                                     // 9: Suika
	"\x97\xE9\x90\xE5\x81\x45\x97\x44\x93\xDC\x89\xD8\x89\x40\x81\x45\x83\x43\x83\x69\x83\x6F",             // 10: Reisen
	"\x8E\xCB\x96\xBD\x8A\xDB\x95\xB6",                                                                     // 11: Aya
	"\x8F\xAC\x96\xEC\x92\xCB\x8F\xAC\x92\xAC",                                                             // 12: Komachi
	"\x89\x69\x8D\x5D\x88\xDF\x8B\xE8",                                                                     // 13: Iku
	"\x94\xE4\x93\xDF\x96\xBC\x8B\x8F\x93\x56\x8E\x71",                                                     // 14: Tenshi
	"\x93\x8C\x95\x97\x92\x4A\x91\x81\x95\x63",                                                             // 15: Sanae
	"\x83\x60\x83\x8B\x83\x6D",                                                                             // 16: Cirno
	"\x8D\x67\x94\xFC\x97\xE9",                                                                             // 17: Meiling
	"\x97\xEC\x89\x47\x98\x48\x8B\xF3",                                                                     // 18: Utsuho
	"\x89\x6B\x96\xEE\x90\x7A\x96\x4B\x8E\x71",                                                             // 19: Suwako
	"\x83\x89\x83\x93\x83\x5F\x83\x80",                                                                     // 20: Random
	"\x91\xE5\x83\x69\x83\x7D\x83\x59",                                                                     // 21: Namazu
}};
// Menu labels & options
constexpr const char kMenuPrefixShiftJIS[]  = "\x83\x81\x83\x6A\x83\x85\x81\x5B";
constexpr const char kInputDelayShiftJIS[]  = "\x93\xFC\x97\xCD\x92\x78\x89\x84";
constexpr const char kHighJumpShiftJIS[]    = "\x83\x6E\x83\x43\x83\x57\x83\x83\x83\x93\x83\x76";
constexpr const char kGuardBackWalkShiftJIS[] = "\x83\x4B\x81\x5B\x83\x68\x92\x86\x8C\xE3\x82\xEB\x95\xE0\x82\xAB";
constexpr const char kYesShiftJIS[]         = "\x82\xA0\x82\xE8";
constexpr const char kDisabledShiftJIS[]    = "\x96\xB3\x8C\xF8";
constexpr const char kEnabledShiftJIS[]     = "\x97\x4C\x8C\xF8";
constexpr const char kGuardDirRandomShiftJIS[]  = "\x83\x4B\x81\x5B\x83\x68\x95\xFB\x8C\xFC\x83\x89\x83\x93\x83\x5F\x83\x80";
constexpr const char kDefaultCrouchGuardShiftJIS[] = "\x82\xB5\x82\xE1\x82\xAA\x82\xDD\x83\x4B\x81\x5B\x83\x68";
constexpr const char kGuardRandomShiftJIS[]     = "\x83\x89\x83\x93\x83\x5F\x83\x80";
constexpr const char kAirTechShiftJIS[]         = "\x8B\xF3\x92\x86\x8E\xF3\x82\xAF\x90\x67";
constexpr const char kAirTechNoneShiftJIS[]     = "\x82\xC8\x82\xB5";
constexpr const char kAirTechFrontShiftJIS[]    = "\x91\x4F";
constexpr const char kAirTechBackShiftJIS[]     = "\x8C\xE3\x82\xEB";
constexpr const char kAirTechFrontNoneShiftJIS[]= "\x91\x4F\x2F\x82\xC8\x82\xB5";
constexpr const char kAirTechNoneBackShiftJIS[]    = "\x82\xC8\x82\xB5\x2F\x8C\xE3\x82\xEB";
constexpr const char kAirTechDelayShiftJIS[]       = "\x8B\xF3\x92\x86\x8E\xF3\x90\x67\x83\x66\x83\x42\x83\x8C\x83\x43";
constexpr const char kGroundTechShiftJIS[]         = "\x92\x6E\x8F\xE3\x8B\x4E\x82\xAB\x8F\xE3\x82\xAA\x82\xE8";
constexpr const char kGroundTechNeutralShiftJIS[]  = "\x82\xBB\x82\xCC\x8F\xEA";
constexpr const char kGroundTechFrontNeuShiftJIS[] = "\x91\x4F\x2F\x82\xBB\x82\xCC\x8F\xEA";
constexpr const char kGroundTechNeuBackShiftJIS[]  = "\x82\xBB\x82\xCC\x8F\xEA\x2F\x8C\xE3\x82\xEB";
constexpr const char kSpiritShiftJIS[]             = "\x97\xEC\x97\xCD";
constexpr const char kNormalShiftJIS[]             = "\x92\xCA\x8F\xED";
constexpr const char kInstantRecoveryShiftJIS[]    = "\x91\xA6\x8E\x9E\x89\xF1\x95\x9C";
constexpr const char kInfSpiritShiftJIS[]          = "\x97\xEC\x97\xCD\x96\xB3\x8C\xC0";
constexpr const char kInfCardsShiftJIS[]           = "\x83\x4A\x81\x5B\x83\x68\x96\xB3\x8C\xC0";
constexpr const char kOffShiftJIS[]                = "\x83\x49\x83\x74";
constexpr const char kBothShiftJIS[]               = "\x97\xBC\x95\xFB";
// System card buff labels
constexpr const char kControlRodShiftJIS[]         = "\x90\xA7\x8C\xE4\x96\x5F";
constexpr const char kSacrificialDollShiftJIS[]    = "\x90\x67\x91\xE3\x82\xED\x82\xE8\x90\x6C\x8C\x60";
constexpr const char kTenguFanShiftJIS[]           = "\x93\x56\x8B\xE7\x92\x63\x90\xEE";
constexpr const char kThreeDropsShiftJIS[]         = "\x8E\x4F\x93\x48";
// Sanae Omikuji & MAX gauge labels
constexpr const char kOmikujiShiftJIS[]            = "\x82\xA8\x82\xDD\x82\xAD\x82\xB6";
constexpr const char kOmikujiKichiShiftJIS[]       = "\x8B\x67";
constexpr const char kOmikujiDaikichiShiftJIS[]    = "\x91\xE5\x8B\x67";
constexpr const char kOmikujiKyouShiftJIS[]        = "\x8B\xA5";
constexpr const char kOmikujiDaikyouShiftJIS[]     = "\x91\xE5\x8B\xA5";
constexpr const char kSanaeMaxGaugeShiftJIS[]      = "\x4D\x41\x58\x83\x51\x81\x5B\x83\x57";
constexpr const char kKanakoShiftJIS[]             = "\x90\x5F\x93\xDE\x8E\x71";
constexpr const char kSuwakoAssistShiftJIS[]       = "\x90\x7A\x96\x4B\x8E\x71";
// Sakuya / Suika / Youmu / Patchouli infinite duration labels
constexpr const char kInfPrivateSqShiftJIS[]       = "\x83\x76\x83\x89\x83\x78\x96\xB3\x8C\xC0";
constexpr const char kInfMppShiftJIS[]             = "\x4D\x50\x50\x96\xB3\x8C\xC0";
constexpr const char kInfTeketenShiftJIS[]         = "\x83\x65\x83\x50\x83\x65\x83\x93\x96\xB3\x8C\xC0";
constexpr const char kInfPhiloStoneShiftJIS[]      = "\x8C\xAB\x8E\xD2\x82\xCC\x90\xCE\x96\xB3\x8C\xC0";
// Yukari / Yuyuko / Reisen character-specific labels
constexpr const char kYukariPillowShiftJIS[]       = "\x96\x8D\x90\xCE\x9F\xF9\x97\xAC\x20\x92\x69\x90\x94";
constexpr const char kResButterflyLvShiftJIS[]     = "\x94\xBD\x8D\xB0\x92\xB1\x83\x8C\x83\x78\x83\x8B";
constexpr const char kReisenElixirShiftJIS[]       = "\x82\xA8\x96\xF2\x83\x8C\x83\x78\x83\x8B";
// Up/Down:Select  Left/Right:Change  5/6:Switch
constexpr const char kHintTextShiftJIS[] =
	"\x81\xAA\x81\xAB\x3A\x91\x49\x91\xF0\x20\x20"
	"\x81\xA9\x81\xA8\x3A\x92\x6C\x95\xCF\x8D\x58\x20\x20"
	"\x35\x2F\x36\x3A\x89\xE6\x96\xCA\x90\xD8\x91\xD6";

constexpr const char *kBoolOptionsShiftJIS[] = {
	kDisabledShiftJIS,
	kEnabledShiftJIS,
};

enum AutoJumpMode : int {
	AUTO_JUMP_DISABLED = 0,
	AUTO_JUMP_FWD = 1,
	AUTO_JUMP_NEUTRAL = 2,
	AUTO_JUMP_BACK = 3,
	AUTO_JUMP_FWD_HIGH = 4,
	AUTO_JUMP_NEUTRAL_HIGH = 5,
	AUTO_JUMP_BACK_HIGH = 6,
};

constexpr const char *kAutoJumpOptionsShiftJIS[] = {
	kDisabledShiftJIS,
	kFwdJumpShiftJIS,
	kNormalJumpShiftJIS,
	kBackJumpShiftJIS,
	kFwdHighJumpShiftJIS,
	kHighJumpShiftJIS,
	kBackHighJumpShiftJIS,
};

constexpr const char *kGuardBackWalkOptionsShiftJIS[] = {
	kAirTechNoneShiftJIS,
	kYesShiftJIS,
};

constexpr const char *kAirTechOptionsShiftJIS[] = {
	kAirTechNoneShiftJIS,
	kAirTechFrontShiftJIS,
	kAirTechBackShiftJIS,
	kGuardRandomShiftJIS,
	kAirTechFrontNoneShiftJIS,
	kAirTechNoneBackShiftJIS,
};

constexpr const char *kGroundTechOptionsShiftJIS[] = {
	kGroundTechNeutralShiftJIS,
	kAirTechFrontShiftJIS,
	kAirTechBackShiftJIS,
	kGuardRandomShiftJIS,
	kGroundTechFrontNeuShiftJIS,
	kGroundTechNeuBackShiftJIS,
};

constexpr const char *kSpiritOptionsShiftJIS[] = {
	kNormalShiftJIS,
	kInstantRecoveryShiftJIS,
};

constexpr const char *kPlayerTargetOptionsShiftJIS[] = {
	kOffShiftJIS,
	"1P",
	"2P",
	kBothShiftJIS,
};

constexpr const char *kOmikujiOptionsShiftJIS[] = {
	kAirTechNoneShiftJIS,
	kOmikujiKichiShiftJIS,
	kOmikujiDaikichiShiftJIS,
	kOmikujiKyouShiftJIS,
	kOmikujiDaikyouShiftJIS,
};

constexpr const char *kSanaeMaxGaugeOptionsShiftJIS[] = {
	kAirTechNoneShiftJIS,
	kKanakoShiftJIS,
	kSuwakoAssistShiftJIS,
	kBothShiftJIS,
};

constexpr const char *kOnOffOptionsShiftJIS[] = {
	"OFF",
	"ON",
};

constexpr const char *kShowFrameAdvOptionsShiftJIS[] = {
	"OFF",
	"ON",
	kOnceOptionShiftJIS,
};

constexpr const char *kTriggerGuardCountOptionsShiftJIS[] = {
	"1",  "2",  "3",  "4",  "5",  "6",  "7",  "8",  "9",  "10",
	"11", "12", "13", "14", "15", "16", "17", "18", "19", "20",
	"21", "22", "23", "24", "25", "26", "27", "28", "29", "30",
};

constexpr const char *kTriggerGuardProbOptionsShiftJIS[] = {
	"10%", "20%", "30%", "40%", "50%", "60%", "70%", "80%", "90%", "100%",
};

enum GuardReversalMode : int {
	GUARD_REV_NONE = 0,
	GUARD_REV_ZENI = 1,
	GUARD_REV_ZENI_ONCE = 2,
	GUARD_REV_HAGOROMO = 3,
	GUARD_REV_BE_UP = 4,
	GUARD_REV_BE_1 = 5,
	GUARD_REV_BE_FWD = 6,
	GUARD_REV_BE_BACK = 7,
	GUARD_REV_ZENI_BE_UP = 8,
	GUARD_REV_ZENI_BE_1 = 9,
	GUARD_REV_ZENI_BE_FWD = 10,
	GUARD_REV_ZENI_BE_BACK = 11,
	GUARD_REV_MACRO = 12,
	GUARD_REV_RANDOM_MACRO = 13,
};

constexpr const char *kGuardReversalOptionsShiftJIS[] = {
	kAirTechNoneShiftJIS,
	kYoigoshiZeniShiftJIS,
	kYoigoshiZeniOnceShiftJIS,
	kRyuugyoHagoromoShiftJIS,
	kBorderEscapeUpShiftJIS,
	kBorderEscape1ShiftJIS,
	kBorderEscapeFwdShiftJIS,
	kBorderEscapeBackShiftJIS,
	kZeniBEUpShiftJIS,
	kZeniBE1ShiftJIS,
	kZeniBEFwdShiftJIS,
	kZeniBEBackShiftJIS,
	kMacroOptionShiftJIS,
	kRandomMacroOptionShiftJIS,
};

constexpr const char *kAirGuardReversalOptionsShiftJIS[] = {
	kAirTechNoneShiftJIS,
	kBorderEscapeFwdShiftJIS,
	kBorderEscapeBackShiftJIS,
	kMacroOptionShiftJIS,
	kRandomMacroOptionShiftJIS,
};

constexpr const char *kAfterAirGuardOptionsShiftJIS[] = {
	kAirTechNoneShiftJIS,
	"JA",
	"J6A",
	"J2A",
	"J8A",
	kFwdDashShiftJIS,
	kBackDashShiftJIS,
	kMacroOptionShiftJIS,
	kRandomMacroOptionShiftJIS,
};

enum AfterBeMode : int {
	AFTER_BE_NONE = 0,
	AFTER_BE_JA = 1,
	AFTER_BE_J6A = 2,
	AFTER_BE_J2A = 3,
	AFTER_BE_J8A = 4,
	AFTER_BE_FLY_1 = 5,
	AFTER_BE_FLY_2 = 6,
	AFTER_BE_FLY_3 = 7,
	AFTER_BE_FLY_4 = 8,
	AFTER_BE_FLY_6 = 9,
	AFTER_BE_FLY_7 = 10,
	AFTER_BE_FLY_8 = 11,
	AFTER_BE_FLY_9 = 12,
	AFTER_BE_FWD_AIRDASH = 13,
	AFTER_BE_BACK_AIRDASH = 14,
	AFTER_BE_GUARD = 15,
	AFTER_BE_MACRO = 16,
	AFTER_BE_RANDOM_MACRO = 17,
};

constexpr const char *kAfterBeOptionsShiftJIS[] = {
	kAirTechNoneShiftJIS,
	"JA",
	"J6A",
	"J2A",
	"J8A",
	kFly1ShiftJIS,
	kFly2ShiftJIS,
	kFly3ShiftJIS,
	kFly4ShiftJIS,
	kFly6ShiftJIS,
	kFly7ShiftJIS,
	kFly8ShiftJIS,
	kFly9ShiftJIS,
	kFwdDashShiftJIS,
	kBackDashShiftJIS,
	kGuardOptionShiftJIS,
	kMacroOptionShiftJIS,
	kRandomMacroOptionShiftJIS,
};

enum AfterGuardMode : int {
	AFTER_GUARD_NONE = 0,
	AFTER_GUARD_TALISMAN = 1,
	AFTER_GUARD_1A = 2,
	AFTER_GUARD_2A = 3,
	AFTER_GUARD_4A = 4,
	AFTER_GUARD_5A = 5,
	AFTER_GUARD_236B = 6,
	AFTER_GUARD_236C = 7,
	AFTER_GUARD_623B = 8,
	AFTER_GUARD_623C = 9,
	AFTER_GUARD_421B = 10,
	AFTER_GUARD_421C = 11,
	AFTER_GUARD_USE_CARD = 12,
	AFTER_GUARD_JUMP = 13,
	AFTER_GUARD_HIGH_JUMP = 14,
	AFTER_GUARD_BACK_JUMP = 15,
	AFTER_GUARD_BACK_HIGH_JUMP = 16,
	AFTER_GUARD_FWD_JUMP = 17,
	AFTER_GUARD_FWD_HIGH_JUMP = 18,
	AFTER_GUARD_DASH = 19,
	AFTER_GUARD_BACKSTEP = 20,
	AFTER_GUARD_GUARD = 21,
	AFTER_GUARD_CHICKEN_GUARD = 22,
	AFTER_GUARD_MACRO = 23,
	AFTER_GUARD_RANDOM_MACRO = 24,
};

constexpr const char *kAfterGuardOptionsShiftJIS[] = {
	kAirTechNoneShiftJIS,
	kTalismanShiftJIS,
	"1A",
	"2A",
	"4A",
	"5A",
	"236B",
	"236C",
	"623B",
	"623C",
	"421B",
	"421C",
	kUseCardShiftJIS,
	kJumpShiftJIS,
	kHighJumpShiftJIS,
	kBackJumpShiftJIS,
	kBackHighJumpShiftJIS,
	kFwdJumpShiftJIS,
	kFwdHighJumpShiftJIS,
	kDashShiftJIS,
	kBackstepShiftJIS,
	kGuardOptionShiftJIS,
	kChickenGuardOptionShiftJIS,
	kMacroOptionShiftJIS,
	kRandomMacroOptionShiftJIS,
};

constexpr const char *kAfterGuardSlotOptionsShiftJIS[] = {
	kSkipOptionShiftJIS,
	kAirTechNoneShiftJIS,
	kTalismanShiftJIS,
	"1A",
	"2A",
	"4A",
	"5A",
	"236B",
	"236C",
	"623B",
	"623C",
	"421B",
	"421C",
	kUseCardShiftJIS,
	kJumpShiftJIS,
	kHighJumpShiftJIS,
	kBackJumpShiftJIS,
	kBackHighJumpShiftJIS,
	kFwdJumpShiftJIS,
	kFwdHighJumpShiftJIS,
	kDashShiftJIS,
	kBackstepShiftJIS,
	kGuardOptionShiftJIS,
	kChickenGuardOptionShiftJIS,
	kMacroOptionShiftJIS,
	kRandomMacroOptionShiftJIS,
};

constexpr float kScreenWidth = 640.0f;
constexpr float kScreenHeight = 480.0f;
constexpr int kSlideDurationFrames = 14;
constexpr int kMacroEditorCols = 20;
constexpr int kMacroEditorRows = 15;
constexpr int kMacroEditorPageCount = 6;
constexpr size_t kMacroNewNameMaxLen = 24;
constexpr int kTestPageCount = 8;
constexpr int kPageCount = 1 + kTestPageCount; // 0: Practice, 1: Guard/Wakeup, 2: 1P Char, 3: 2P Char, 4: BE/SysCard, 5: Reversal, 6: Macro, 7: Settings, 8: Key Config
constexpr int kTestPageIdxBeSysCard  = 3;
constexpr int kTestPageIdxReversal   = 4;
constexpr int kTestPageIdxMacro      = 5;
constexpr int kTestPageIdxSettings   = 6;
constexpr int kTestPageIdxKeyConfig  = 7;
constexpr int kMaxMenuCount = 20;

// Layout on 640x480 logical screen
constexpr int kPanelX = 136;
constexpr unsigned kPanelW = 368;

constexpr int kTitleY = 92;
constexpr int kRowLabelX = 184;
constexpr int kRowValueCenterX = 416;
constexpr int kRowStartY = 128;
constexpr int kRowStepY = 23;
constexpr int kHintY = 370;

constexpr unsigned kTitleTexW = 368;
constexpr unsigned kTitleTexH = 36;
constexpr unsigned kLabelTexW = 320;
constexpr unsigned kLabelTexH = 28;
constexpr unsigned kValueTexW = 224;
constexpr unsigned kValueTexH = 28;
constexpr unsigned kArrowTexW = 28;
constexpr unsigned kArrowTexH = 28;
constexpr unsigned kHintTexW = 384;
constexpr unsigned kHintTexH = 24;

struct PracticeMenu {};

enum class BindDevice : int {
	None = 0,
	Keyboard = 1,
	Gamepad = 2,
	GameButton = 3, // In-game logical button (code 5 = changeCard / Button 5, code 6 = spellcard / Button 6)
};

struct KeyBind {
	BindDevice device = BindDevice::None;
	int padIndex = 0;
	int code = 0;
};

struct VirtualKeyManager {
	SokuLib::KeymapManager *keymapManager = nullptr;
	unsigned char disableShortcuts = 0;
	unsigned char pad[11] = {};
};

enum class CharBuffKind {
	None,
	ControlRod,      // float +0x844 (0..4)
	SacrificialDoll, // float +0x840 (0..4)
	TenguFan,        // short +0x834 (0..4)
	ThreeDrops,      // short +0x850 / +0x852 (0..4)
};

struct MenuItemSpec {
	const char *labelSjis;          // nullptr -> "Menu<N>"
	const char *const *optionsSjis; // nullptr -> numeric [minVal..maxVal]
	int optionCount;
	int minVal;
	int maxVal;
	int defaultIndex;
	bool hasCheckbox;
	bool defaultChecked;
	int radioGroup;        // -1 = independent, >= 0 = mutually exclusive checkbox group
	int skillIndex;        // -1 = none, >= 0 = CharacterManager skillLevelB/A index (0..31)
	bool isAltSkill;       // true for rewrite/alt skills that require level >= 1 to dispatch
	CharBuffKind buffKind; // system card buff binding
	bool isKeyBind;        // true for interactive key/button registration item
	int numInputSlot;      // -1 = none, >= 0 = interactive numeric keyboard input slot
	bool isCheckOnly = false; // true for checkbox-only toggle items without right-hand value
	int macroFolderPlayer = -1; // -1 = none, 0 = 1P folder selector, 1 = 2P folder selector
	int macroFilePlayer = -1;   // -1 = none, 0 = 1P .mcr file selector, 1 = 2P .mcr file selector

	int count() const
	{
		if (isKeyBind || numInputSlot >= 0 || isCheckOnly || macroFolderPlayer >= 0 || macroFilePlayer >= 0)
			return 1;
		return optionsSjis ? optionCount : (maxVal - minVal + 1);
	}
};

constexpr MenuItemSpec makeNumericItem(
	const char *labelSjis,
	int minVal,
	int maxVal,
	int defaultIndex = 0,
	bool hasCheckbox = false,
	bool defaultChecked = false,
	int radioGroup = -1)
{
	return {labelSjis, nullptr, 0, minVal, maxVal, defaultIndex, hasCheckbox, defaultChecked, radioGroup, -1, false, CharBuffKind::None, false, -1};
}

constexpr MenuItemSpec makeOptionsItem(
	const char *labelSjis,
	const char *const *optionsSjis,
	int optionCount,
	int defaultIndex = 0,
	bool hasCheckbox = false,
	bool defaultChecked = false,
	int radioGroup = -1)
{
	return {labelSjis, optionsSjis, optionCount, 0, 0, defaultIndex, hasCheckbox, defaultChecked, radioGroup, -1, false, CharBuffKind::None, false, -1};
}

constexpr MenuItemSpec makeSkillItem(
	const char *labelSjis,
	int defaultLevel,
	bool defaultChecked,
	int radioGroup,
	int skillIndex,
	bool isAltSkill)
{
	return {labelSjis, nullptr, 0, 0, 4, defaultLevel, true, defaultChecked, radioGroup, skillIndex, isAltSkill, CharBuffKind::None, false, -1};
}

constexpr MenuItemSpec makeBuffItem(const char *labelSjis, CharBuffKind buffKind, int maxVal = 4)
{
	return {labelSjis, nullptr, 0, 0, maxVal, 0, false, false, -1, -1, false, buffKind, false, -1};
}

constexpr MenuItemSpec makeKeyBindItem(const char *labelSjis)
{
	return {labelSjis, nullptr, 0, 0, 0, 0, false, false, -1, -1, false, CharBuffKind::None, true, -1};
}

constexpr MenuItemSpec makeNumInputItem(const char *labelSjis, int slot)
{
	return {labelSjis, nullptr, 0, 0, 0, 0, false, false, -1, -1, false, CharBuffKind::None, false, slot, false};
}

constexpr MenuItemSpec makeCheckboxItem(const char *labelSjis, bool defaultChecked = true)
{
	return {labelSjis, nullptr, 0, 0, 0, 0, true, defaultChecked, -1, -1, false, CharBuffKind::None, false, -1, true, -1, -1};
}

constexpr MenuItemSpec makeMacroFolderItem(const char *labelSjis, int playerIdx)
{
	return {labelSjis, nullptr, 0, 0, 0, 0, false, false, -1, -1, false, CharBuffKind::None, false, -1, false, playerIdx, -1};
}

constexpr MenuItemSpec makeMacroFileItem(const char *labelSjis, int playerIdx)
{
	return {labelSjis, nullptr, 0, 0, 0, 0, false, false, -1, -1, false, CharBuffKind::None, false, -1, false, -1, playerIdx};
}

enum NumInputSlot : int {
	kNumInputInitPos1P = 0,
	kNumInputInitPos2P = 1,
	kNumInputHp1P = 2,
	kNumInputHp2P = 3,
	kNumInputGuardTime = 4,
	kNumInputSlotCount = 5,
};

struct MenuPageSpec {
	int itemCount;
	std::array<MenuItemSpec, kMaxMenuCount> items;
};

constexpr MenuPageSpec kGuardWakeupPageSpec = {
	14,
	{{
		makeNumericItem(kInputDelayShiftJIS, 0, 10, 0),
		makeNumInputItem(kHp1PShiftJIS, kNumInputHp1P),
		makeNumInputItem(kHp2PShiftJIS, kNumInputHp2P),
		makeOptionsItem(kAutoRecoverHpShiftJIS, kOnOffOptionsShiftJIS, 2, 1),
		makeOptionsItem(kJumpShiftJIS, kAutoJumpOptionsShiftJIS, static_cast<int>(sizeof(kAutoJumpOptionsShiftJIS) / sizeof(kAutoJumpOptionsShiftJIS[0])), 0),
		makeOptionsItem(kGuardBackWalkShiftJIS, kGuardBackWalkOptionsShiftJIS, 2, 0),
		makeOptionsItem(kGuardDirRandomShiftJIS, kOnOffOptionsShiftJIS, 2, 0),
		makeOptionsItem(kDefaultCrouchGuardShiftJIS, kOnOffOptionsShiftJIS, 2, 0),
		makeOptionsItem(kAirTechShiftJIS, kAirTechOptionsShiftJIS, 6, 0),
		makeNumericItem(kAirTechDelayShiftJIS, 0, 30, 0),
		makeOptionsItem(kGroundTechShiftJIS, kGroundTechOptionsShiftJIS, 6, 0),
		makeOptionsItem(kSpiritShiftJIS, kSpiritOptionsShiftJIS, 2, 0),
		makeOptionsItem(kInfSpiritShiftJIS, kPlayerTargetOptionsShiftJIS, 4, 0),
		makeOptionsItem(kInfCardsShiftJIS, kPlayerTargetOptionsShiftJIS, 4, 0),
	}}
};

constexpr MenuPageSpec kBeSysCardPageSpec = {
	11,
	{{
		makeNumericItem(kGuardReversalDelayShiftJIS, 0, 31, 0),
		makeNumericItem(kAfterGuardDelayShiftJIS, 0, 31, 0),
		makeOptionsItem(kTriggerGuardCountShiftJIS, kTriggerGuardCountOptionsShiftJIS, static_cast<int>(sizeof(kTriggerGuardCountOptionsShiftJIS) / sizeof(kTriggerGuardCountOptionsShiftJIS[0])), 0),
		makeOptionsItem(kTriggerGuardProbShiftJIS, kTriggerGuardProbOptionsShiftJIS, static_cast<int>(sizeof(kTriggerGuardProbOptionsShiftJIS) / sizeof(kTriggerGuardProbOptionsShiftJIS[0])), 9),
		makeOptionsItem(kActionOverwriteShiftJIS, kOnOffOptionsShiftJIS, 2, 1),
		makeOptionsItem(kWhileGuardingShiftJIS, kGuardReversalOptionsShiftJIS, static_cast<int>(sizeof(kGuardReversalOptionsShiftJIS) / sizeof(kGuardReversalOptionsShiftJIS[0])), 0),
		makeOptionsItem(kAfterGroundBeShiftJIS, kAfterBeOptionsShiftJIS, static_cast<int>(sizeof(kAfterBeOptionsShiftJIS) / sizeof(kAfterBeOptionsShiftJIS[0])), 0),
		makeOptionsItem(kWhileAirGuardingShiftJIS, kAirGuardReversalOptionsShiftJIS, static_cast<int>(sizeof(kAirGuardReversalOptionsShiftJIS) / sizeof(kAirGuardReversalOptionsShiftJIS[0])), 0),
		makeOptionsItem(kAfterAirBeShiftJIS, kAfterBeOptionsShiftJIS, static_cast<int>(sizeof(kAfterBeOptionsShiftJIS) / sizeof(kAfterBeOptionsShiftJIS[0])), 0),
		makeOptionsItem(kAfterAirGuardShiftJIS, kAfterAirGuardOptionsShiftJIS, static_cast<int>(sizeof(kAfterAirGuardOptionsShiftJIS) / sizeof(kAfterAirGuardOptionsShiftJIS[0])), 0),
		makeNumInputItem(kGuardTimeShiftJIS, kNumInputGuardTime),
	}}
};

constexpr MenuPageSpec kReversalPageSpec = {
	9,
	{{
		makeNumericItem(kDelayShiftJIS, 0, 31, 0),
		makeOptionsItem(kAfterGuard1ShiftJIS, kAfterGuardOptionsShiftJIS, static_cast<int>(sizeof(kAfterGuardOptionsShiftJIS) / sizeof(kAfterGuardOptionsShiftJIS[0])), 0),
		makeOptionsItem(kAfterGuard2ShiftJIS, kAfterGuardSlotOptionsShiftJIS, static_cast<int>(sizeof(kAfterGuardSlotOptionsShiftJIS) / sizeof(kAfterGuardSlotOptionsShiftJIS[0])), 0),
		makeOptionsItem(kAfterGuard3ShiftJIS, kAfterGuardSlotOptionsShiftJIS, static_cast<int>(sizeof(kAfterGuardSlotOptionsShiftJIS) / sizeof(kAfterGuardSlotOptionsShiftJIS[0])), 0),
		makeOptionsItem(kWakeupReversal1ShiftJIS, kAfterGuardOptionsShiftJIS, static_cast<int>(sizeof(kAfterGuardOptionsShiftJIS) / sizeof(kAfterGuardOptionsShiftJIS[0])), 0),
		makeOptionsItem(kWakeupReversal2ShiftJIS, kAfterGuardSlotOptionsShiftJIS, static_cast<int>(sizeof(kAfterGuardSlotOptionsShiftJIS) / sizeof(kAfterGuardSlotOptionsShiftJIS[0])), 0),
		makeOptionsItem(kWakeupReversal3ShiftJIS, kAfterGuardSlotOptionsShiftJIS, static_cast<int>(sizeof(kAfterGuardSlotOptionsShiftJIS) / sizeof(kAfterGuardSlotOptionsShiftJIS[0])), 0),
		makeOptionsItem(kAfterHitShiftJIS, kAfterGuardOptionsShiftJIS, static_cast<int>(sizeof(kAfterGuardOptionsShiftJIS) / sizeof(kAfterGuardOptionsShiftJIS[0])), 0),
		makeNumInputItem(kGuardTimeShiftJIS, kNumInputGuardTime),
	}}
};

enum MacroFolderSlot : int {
	kMacroFolderSlot1P = 0,
	kMacroFolderSlot2P = 1,
	kMacroFolderSlot1PRandom = 2,
	kMacroFolderSlot2PRandom = 3,
	kMacroFolderSlotCount = 4,
};

constexpr MenuPageSpec kMacroPageSpec = {
	8,
	{{
		makeNumericItem(kMacroPlayDelayShiftJIS, -20, 0, 20),
		makeMacroFolderItem(kRandomMacroRefFolder1PShiftJIS, kMacroFolderSlot1PRandom),
		makeMacroFolderItem(kMacroRefFolder1PShiftJIS, kMacroFolderSlot1P),
		makeMacroFileItem(kActiveMacro1PShiftJIS, 0),
		makeMacroFolderItem(kRandomMacroRefFolder2PShiftJIS, kMacroFolderSlot2PRandom),
		makeMacroFolderItem(kMacroRefFolder2PShiftJIS, kMacroFolderSlot2P),
		makeMacroFileItem(kActiveMacro2PShiftJIS, 1),
		makeOptionsItem(kSkipMacroWaitShiftJIS, kOnOffOptionsShiftJIS, 2, 0),
	}}
};

constexpr MenuPageSpec kSettingsPageSpec = {
	12,
	{{
		makeNumInputItem(kInitPos1PShiftJIS, kNumInputInitPos1P),
		makeNumInputItem(kInitPos2PShiftJIS, kNumInputInitPos2P),
		makeOptionsItem(kShowHitboxesShiftJIS, kOnOffOptionsShiftJIS, 2, 0),
		makeOptionsItem(kShowFrameAdvShiftJIS, kShowFrameAdvOptionsShiftJIS, 3, 0),
		makeCheckboxItem(kHitLabelShiftJIS, true),
		makeCheckboxItem(kGuardLabelShiftJIS, true),
		makeCheckboxItem(kGuardGapLabelShiftJIS, true),
		makeCheckboxItem(kWakeupReversalShiftJIS, true),
		makeCheckboxItem(kWakeupStartLabelShiftJIS, true),
		makeOptionsItem(kFrameAdvCountMoveShiftJIS, kOnOffOptionsShiftJIS, 2, 1),
		makeOptionsItem(kFrameAdvSpellShiftJIS, kOnOffOptionsShiftJIS, 2, 0),
		makeOptionsItem(kShowKeyLogShiftJIS, kOnOffOptionsShiftJIS, 2, 0),
	}}
};

constexpr MenuPageSpec kKeyConfigPageSpec = {
	10,
	{{
		makeKeyBindItem(kPageLeftBindShiftJIS),
		makeKeyBindItem(kPageRightBindShiftJIS),
		makeKeyBindItem(kTimeStopBindShiftJIS),
		makeKeyBindItem(kFrameStepBindShiftJIS),
		makeKeyBindItem(kRecord1PBindShiftJIS),
		makeKeyBindItem(kControl2PBindShiftJIS),
		makeKeyBindItem(kResetPosBindShiftJIS),
		makeKeyBindItem(kMacroPlay1PBindShiftJIS),
		makeKeyBindItem(kMacroPlay2PBindShiftJIS),
		makeKeyBindItem(kSaveSceneBindShiftJIS),
	}}
};

constexpr MenuPageSpec kDefaultCharPageSpec = {
	10,
	{{
		makeNumericItem(nullptr, 1, 10, 0),
		makeNumericItem(nullptr, 1, 10, 0),
		makeNumericItem(nullptr, 1, 10, 0),
		makeNumericItem(nullptr, 1, 10, 0),
		makeNumericItem(nullptr, 1, 10, 0),
		makeNumericItem(nullptr, 1, 10, 0),
		makeNumericItem(nullptr, 1, 10, 0),
		makeNumericItem(nullptr, 1, 10, 0),
		makeNumericItem(nullptr, 1, 10, 0),
		makeNumericItem(nullptr, 1, 10, 0),
	}}
};

#include "char_pages.hpp"

struct CachedTextSprite {
	SokuLib::DrawUtils::Sprite sprite;
	int width = 0;
};

typedef HRESULT(STDMETHODCALLTYPE *DrawPrimitiveUPFn)(
	IDirect3DDevice9 *device,
	D3DPRIMITIVETYPE primitiveType,
	UINT primitiveCount,
	const void *vertexStreamZeroData,
	UINT vertexStreamZeroStride);

int (PracticeMenu::*ogPracticeMenuOnProcess)() = nullptr;
int (PracticeMenu::*ogPracticeMenuOnRender)() = nullptr;
PracticeMenu *(PracticeMenu::*ogPracticeMenuOnDestruct)(unsigned char) = nullptr;
int (SokuLib::Battle::*ogBattleOnRender)() = nullptr;
SokuLib::Battle *(SokuLib::Battle::*ogBattleOnDestruct)(char) = nullptr;
int (SokuLib::BattleManager::*ogBattleManagerOnProcess)() = nullptr;
void (SokuLib::KeymapManager::*ogKeymapManagerSetInputs)() = nullptr;
void (SokuLib::CharacterManager::*ogP1ReadInputs)() = nullptr;
void (SokuLib::CharacterManager::*ogP2ReadInputs)() = nullptr;
int (SokuLib::CharacterManager::*ogCheckGuardProj1)(int) = nullptr;
int (SokuLib::CharacterManager::*ogCheckGuardProj2)(int) = nullptr;
int (SokuLib::CharacterManager::*ogCheckGuardMelee)(int) = nullptr;
void (SokuLib::CharacterManager::*ogUpdateAirTech)() = nullptr;
void (SokuLib::CharacterManager::*ogCharPostUpdate)() = nullptr;
void (SokuLib::PracticeSettings::*ogPracticeUpdate)() = nullptr;
void (SokuLib::CharacterManager::*ogConsumeCards)(int, int, int) = nullptr;
void (SokuLib::CharacterManager::*ogDrainCardGauge)(int) = nullptr;
unsigned int (__cdecl *ogSanaeOmikujiRand)(unsigned int) = nullptr;
void *(SokuLib::CharacterManager::*ogYukariPillowCreateGround)(int, float, float, int, int, void *, int) = nullptr;
void *(SokuLib::CharacterManager::*ogYukariPillowCreateAir)(int, float, float, int, int, void *, int) = nullptr;

std::mt19937 g_rng(0x506B0123);

void seedRng()
{
	std::random_device rd;
	LARGE_INTEGER qpc{};
	::QueryPerformanceCounter(&qpc);
	std::seed_seq seq{
		rd(), rd(), rd(), rd(),
		static_cast<unsigned int>(::GetTickCount()),
		static_cast<unsigned int>(::GetCurrentProcessId()),
		static_cast<unsigned int>(qpc.LowPart),
		static_cast<unsigned int>(qpc.HighPart),
	};
	g_rng.seed(seq);
}
bool g_airTechRolled = false;
SokuLib::AirTechDir g_rolledAirTech = SokuLib::AIRTECH_OFF;
int g_airTechDelayRemaining = 0;
bool g_groundTechRolled = false;
unsigned short g_rolledGroundTech = 0; // 0: Neutral(0xC7), 1: Forward(0xC5), 2: Backward(0xC6)
bool g_guardReversalActive = false;
bool g_guardReversalFired = false;
int g_guardReversalDelayRemaining = 0;
int g_continuousGuardCount = 0;
bool g_guardReversalZeniOnceDone = false;
int g_guardReversalPendingBeDir = -1; // -1 = none, 0..3 = pending BE direction (fires 1 frame after Zeni)
void resetGuardReversalState();
bool g_postGuardArmed = false;
bool g_postGuardCounting = false;
int g_postGuardDelayRemaining = 0;
int g_postGuardRolledMode = AFTER_GUARD_NONE;
bool g_postGuardPreCheckDone = false;
bool g_postGuardPreRolled = false;
int g_postGuardPreRolledMode = AFTER_GUARD_NONE;
bool g_postGuardPreMacroCounting = false;
int g_postGuardPreMacroDelayRemaining = 0;
bool g_postGuardPreFired = false;
bool g_postAirGuardArmed = false;
bool g_postAirGuardCounting = false;
int g_postAirGuardDelayRemaining = 0;
bool g_postAirGuardPreMacroCounting = false;
int g_postAirGuardPreMacroDelayRemaining = 0;
bool g_postAirGuardPreFired = false;
bool g_postBeArmed = false;
bool g_postBeCounting = false;
int g_postBeDelayRemaining = 0;
bool g_postBeFiredForCurrentBe = false;
bool g_postBeIsAir = false;
SokuLib::Action g_postBeSourceAction = SokuLib::ACTION_IDLE;
bool g_postBePreMacroCounting = false;
int g_postBePreMacroDelayRemaining = 0;
bool g_wakeupArmed = false;
bool g_wakeupCounting = false;
int g_wakeupDelayRemaining = 0;
int g_wakeupRolledMode = AFTER_GUARD_NONE;
bool g_wakeupPreCheckDone = false;
bool g_wakeupPreRolled = false;
int g_wakeupPreRolledMode = AFTER_GUARD_NONE;
bool g_wakeupPreMacroCounting = false;
int g_wakeupPreMacroDelayRemaining = 0;
bool g_wakeupPreFired = false;
bool g_postHitArmed = false;
bool g_postHitCounting = false;
int g_postHitDelayRemaining = 0;
bool g_postHitPreMacroCounting = false;
int g_postHitPreMacroDelayRemaining = 0;
bool g_postHitPreFired = false;
bool g_postHitLastComboTracked = false;
unsigned short g_postHitLastComboHits = 0;
void resetPostGuardReversalState();
void resetPostAirGuardReversalState();
void resetPostBeReversalState();
void resetWakeupReversalState();
void resetPostHitReversalState();
int g_timedGuardFrames = 0;
bool g_chickenGuardActive = false;
bool g_chickenGuardAirborneSeen = false;
int g_chickenGuardLaunchTimeout = 0;
bool g_backWalkApplied = false;
bool g_autoJumpApplied = false;
bool g_postGuardCleanupNextFrame = false;

void resetChickenGuardState()
{
	g_chickenGuardActive = false;
	g_chickenGuardAirborneSeen = false;
	g_chickenGuardLaunchTimeout = 0;
}
std::array<bool, 2> g_charBuffDirty = {false, false};
std::array<bool, 2> g_dropsInvulApplied = {false, false};

DrawPrimitiveUPFn ogDrawPrimitiveUP = nullptr;
void **g_hookedD3DVtable = nullptr;

bool g_translatingPracticeMenu = false;
float g_practiceOffsetX = 0.0f;
std::vector<unsigned char> g_vertexScratch;

// Input delay queues for Practice mode
struct InputDelayBuffer {
	std::deque<SokuLib::KeyInput> queue;
	SokuLib::KeyInput state{};

	void reset()
	{
		queue.clear();
		state = SokuLib::KeyInput{};
	}
};
InputDelayBuffer g_delayP1;
InputDelayBuffer g_delayP2;

// Page state: 0 = Practice, 1 = Guard/Wakeup, 2 = 1P Char, 3 = 2P Char, 4 = Reversal, 5 = Config
int g_currentPage = 0;
int g_targetPage = 0;
int g_slideDir = 1; // +1 = slide left, -1 = slide right
int g_slideFrame = 0;
bool g_isAnimating = false;
int g_lastPracticeMenuRow = 0;
PracticeMenu *g_lastPracticeMenuPtr = nullptr;

// Config keybinds
enum ConfigBindSlot : int {
	kBindSlotPageLeft = 0,
	kBindSlotPageRight = 1,
	kBindSlotTimeStop = 2,
	kBindSlotFrameStep = 3,
	kBindSlotRecord1P = 4,
	kBindSlotControl2P = 5,
	kBindSlotResetPos = 6,
	kBindSlotMacroPlay1P = 7,
	kBindSlotMacroPlay2P = 8,
	kBindSlotSaveScene = 9,
	kConfigBindCount = 10,
};
constexpr int kGuardAutoRecoverHpIdx = 3;
constexpr int kSettingsShowHitboxesIdx = 2;
constexpr int kSettingsShowFrameAdvIdx = 3;
constexpr int kSettingsFrameAdvHitIdx = 4;
constexpr int kSettingsFrameAdvGuardIdx = 5;
constexpr int kSettingsFrameAdvGapIdx = 6;
constexpr int kSettingsFrameAdvWakeupIdx = 7;
constexpr int kSettingsFrameAdvWakeupStartIdx = 8;
constexpr int kSettingsCountMoveInFrameAdvIdx = 9;
constexpr int kSettingsSpellFrameAdvIdx = 10;
constexpr int kSettingsShowKeyLogIdx = 11;
constexpr int kMacroPlayDelayIdx = 0;
constexpr int kMacroSkipWaitIdx = 7;

struct ConfigBindIniSpec {
	const char *devKey;
	const char *padKey;
	const char *codeKey;
	KeyBind defaultBind;
};
constexpr std::array<ConfigBindIniSpec, kConfigBindCount> kConfigBindIniTable = {{
	{"PageLeftDevice",    "PageLeftPad",    "PageLeftCode",    {BindDevice::GameButton, 0, 5}},
	{"PageRightDevice",   "PageRightPad",   "PageRightCode",   {BindDevice::GameButton, 0, 6}},
	{"TimeStopDevice",    "TimeStopPad",    "TimeStopCode",    {BindDevice::Keyboard, 0, 0x57}},
	{"FrameStepDevice",   "FrameStepPad",   "FrameStepCode",   {BindDevice::Keyboard, 0, 0x58}},
	{"Record1PDevice",    "Record1PPad",    "Record1PCode",    {}},
	{"Control2PDevice",   "Control2PPad",   "Control2PCode",   {}},
	{"ResetPosDevice",    "ResetPosPad",    "ResetPosCode",    {}},
	{"MacroPlay1PDevice",  "MacroPlay1PPad",  "MacroPlay1PCode",  {}},
	{"MacroPlayDevice",    "MacroPlayPad",    "MacroPlayCode",    {}},
	{"SaveSceneDevice",    "SaveScenePad",    "SaveSceneCode",    {}},
}};

std::array<KeyBind, kConfigBindCount> g_configBinds = {{
	{BindDevice::GameButton, 0, 5},
	{BindDevice::GameButton, 0, 6},
	{BindDevice::Keyboard, 0, 0x57},
	{BindDevice::Keyboard, 0, 0x58},
	{},
	{},
	{},
	{},
	{},
	{},
}};
int g_bindingCaptureSlot = -1; // -1 = inactive, 0..kConfigBindCount-1 = capturing that slot
// Config initial Practice X positions (0 = 1P default 480, 1 = 2P default 800; valid range 40..1240)
constexpr int kInitPosSlotCount = 2;
constexpr int kStageMinPosX = 40;
constexpr int kStageMaxPosX = 1240;
constexpr std::array<int, kInitPosSlotCount> kDefaultInitPos = {480, 800};
std::array<int, kInitPosSlotCount> g_initPosValues = kDefaultInitPos;
// Page 1 1P / 2P HP settings (valid range 1..10000; step 1, 100..10000 by 100; default 10000)
constexpr int kHpMinVal = 1;
constexpr int kHpMaxVal = 10000;
constexpr std::array<int, 2> kDefaultHpValues = {10000, 10000};
std::array<int, 2> g_hpValues = kDefaultHpValues;
std::array<bool, 2> g_hpNeedsApply = {false, false};
// Page 5 Reversal Guard Time setting (frames; valid range 1..999; step by 1; default 180 = 3s)
constexpr int kGuardTimeMinVal = 1;
constexpr int kGuardTimeMaxVal = 999;
constexpr int kDefaultGuardTimeFrames = 180;
int g_guardTimeFrames = kDefaultGuardTimeFrames;
int g_numInputCaptureSlot = -1; // -1 = inactive, 0..kNumInputSlotCount-1 = typing digits
std::string g_numInputBuffer;
bool g_menuBsPrevDown = false;
bool g_menuDelPrevDown = false;
std::array<bool, 256> g_capturePrevKeys{};
std::array<std::array<bool, 32>, 8> g_capturePrevPads{};
enum class Control2PState : int {
	Off = 0,
	Control = 1,
	Recording = 2,
};
Control2PState g_control2PState = Control2PState::Off;
bool is2PControlActive() { return g_control2PState != Control2PState::Off; }

struct MacroInputState {
	int dir = 5; // Numpad 1..9 (5=neutral), relative to 2P facing (6=forward, 4=back)
	bool a = false;
	bool b = false;
	bool c = false;
	bool d = false;
	bool s = false; // Button 5: changeCard
	bool p = false; // Button 6: spellcard
};
std::vector<std::string> g_macroRecTokens;
int g_macroRecIdleFrames = 0;
MacroInputState g_macroRecPrevState{};

void resetMacroRecording()
{
	g_macroRecTokens.clear();
	g_macroRecIdleFrames = 0;
	g_macroRecPrevState = MacroInputState{};
}

// 1P macro recording state (driven in P1_ReadInputs)
bool g_record1PActive = false;
std::vector<std::string> g_p1MacroRecTokens;
int g_p1MacroRecIdleFrames = 0;
MacroInputState g_p1MacroRecPrevState{};

void reset1PMacroRecording()
{
	g_p1MacroRecTokens.clear();
	g_p1MacroRecIdleFrames = 0;
	g_p1MacroRecPrevState = MacroInputState{};
}

// 2P macro playback state (driven in P2_ReadInputs)
enum class MacroPlayOrigin : int {
	Normal = 0,
	GuardMid = 1,
	PreRecovery = 2,
};

enum class PreRecoverySource : int {
	None = 0,
	AfterGuard = 1,
	Wakeup = 2,
	AfterHit = 3,
	AfterAirGuard = 4,
	AfterBe = 5,
};

std::vector<MacroInputState> g_macroPlayFrames;
size_t g_macroPlayIndex = 0;
bool g_macroPlaying = false;
SokuLib::KeyInput g_macroPlayInputState{};
MacroPlayOrigin g_macroPlayOrigin = MacroPlayOrigin::Normal;
PreRecoverySource g_macroPreRecoverySource = PreRecoverySource::None;
unsigned short g_macroPreStartComboHits = 0;
int g_macroPreLastRem = -1;

void stopMacroPlayback()
{
	g_macroPlaying = false;
	g_macroPlayIndex = 0;
	g_macroPlayFrames.clear();
	g_macroPlayInputState = SokuLib::KeyInput{};
	g_macroPlayOrigin = MacroPlayOrigin::Normal;
	g_macroPreRecoverySource = PreRecoverySource::None;
	g_macroPreStartComboHits = 0;
	g_macroPreLastRem = -1;
}

// 1P macro playback state (driven in P1_ReadInputs)
std::vector<MacroInputState> g_p1MacroPlayFrames;
size_t g_p1MacroPlayIndex = 0;
bool g_p1MacroPlaying = false;
SokuLib::KeyInput g_p1MacroPlayInputState{};

void stop1PMacroPlayback()
{
	g_p1MacroPlaying = false;
	g_p1MacroPlayIndex = 0;
	g_p1MacroPlayFrames.clear();
	g_p1MacroPlayInputState = SokuLib::KeyInput{};
}
std::array<bool, kConfigBindCount> g_configBindPrevDown{};
bool g_frameStepPaused = false;
bool g_suppressP1InputThisCall = false;
bool g_injectP1MacroInputThisCall = false;
bool g_p1InputSaved = false;
SokuLib::KeyInput g_savedP1KmInput{};
SokuLib::KeyInput g_redirected2PInput{};
SokuLib::KeymapManager g_virtual2PKeymapMgr{};
VirtualKeyManager g_virtual2PKeyMgr{};

// Interactive menu state (persisted across pauses; per-player x per-character for char pages)
struct TestPageState {
	int selectedRow = 0; // 0 = Title (Left/Right switches page), 1..itemCount = Menu items
	std::array<int, kMaxMenuCount> values{};
	std::array<bool, kMaxMenuCount> checked{};
};
TestPageState g_guardPageState;
TestPageState g_beSysCardPageState;
TestPageState g_reversalPageState;
TestPageState g_macroPageState;
TestPageState g_settingsPageState;
TestPageState g_keyConfigPageState;
std::array<std::array<TestPageState, kCharacterNamesShiftJIS.size()>, 2> g_charPageStates;
std::array<TestPageState, 2> g_charPageFallbackStates;

// Native menu fonts & sprites
SokuLib::SWRFont g_titleFont;
SokuLib::SWRFont g_menuFont;
SokuLib::SWRFont g_compactMenuFont;
SokuLib::SWRFont g_hintFont;

std::array<CachedTextSprite, kTestPageCount> g_titleSprites;
std::array<int, kTestPageCount> g_titleBaseX = {kPanelX + 140, kPanelX + 140, kPanelX + 140, kPanelX + 140, kPanelX + 140, kPanelX + 140, kPanelX + 140, kPanelX + 140};
std::unordered_map<std::string, CachedTextSprite> g_labelCache;
std::unordered_map<std::string, CachedTextSprite> g_valueCache;
SokuLib::DrawUtils::Sprite g_hintSprite;
SokuLib::DrawUtils::Sprite g_keyBindHintSprite;
SokuLib::DrawUtils::Sprite g_numInputHintSprite;
SokuLib::DrawUtils::Sprite g_macroEditorHintSprite;
SokuLib::DrawUtils::Sprite g_macroEditorTypingHintSprite;
SokuLib::DrawUtils::Sprite g_macroEditorCellPressHintSprite;
SokuLib::DrawUtils::Sprite g_leftArrowSprite;
SokuLib::DrawUtils::Sprite g_rightArrowSprite;
std::array<CachedTextSprite, kMacroEditorPageCount> g_macroEditorPageTitleSprites;
std::array<std::string, kMacroEditorPageCount> g_macroEditorPageTitleCached;
CachedTextSprite g_macroEditorConfirmBtnSprite;
CachedTextSprite g_macroEditorTrimBtnSprite;
CachedTextSprite g_macroEditorPlaceholderSprite;
CachedTextSprite g_macroEditorNameSprite;
std::string g_macroEditorNameCached;
CachedTextSprite g_macroEditorPlusSprite;

int g_hintBaseX = kPanelX + 40;
int g_keyBindHintBaseX = kPanelX + 40;
int g_numInputHintBaseX = kPanelX + 40;
int g_macroEditorHintBaseX = 120;
int g_macroEditorTypingHintBaseX = 140;
int g_macroEditorCellPressHintBaseX = 100;
bool g_assetsLoaded = false;

// Macro editor subpage state (vertical downward slide from Macro page, 6 horizontal pages)
enum class MacroCellCaptureMode : int {
	None = 0,
	Press = 1,
};
struct MacroEditorEvent {
	bool pressed = true; // true = '+' (press), false = '-' (release)
	int dir = 0;         // 1..9 if direction event, 0 if button event
	int btn = -1;        // 0..5 (A,B,C,D,S,P) if button event, -1 if direction event
};
struct MacroEditorCell {
	std::vector<MacroEditorEvent> events; // empty = wait / no input event on this frame
	bool empty() const { return events.empty(); }
};
std::vector<MacroEditorCell> g_macroEditorCells;
MacroCellCaptureMode g_macroEditorCellCaptureMode = MacroCellCaptureMode::None;
unsigned char g_macroCellLockedBtns = 0;
bool g_macroCellLockedDir = false;
unsigned char g_macroCellCapturedBtns = 0;
int g_macroCellCapturedH = 0;
int g_macroCellCapturedV = 0;
bool g_macroCellHasAnyCaptured = false;
bool g_inMacroEditor = false;
bool g_macroEditorAnimating = false;
bool g_macroEditorTargetOpen = false;
int g_macroEditorSlideFrame = 0;
int g_macroEditorPage = 0;
int g_macroEditorTargetPage = 0;
bool g_macroEditorHAnimating = false;
int g_macroEditorHSlideDir = 1;
int g_macroEditorHSlideFrame = 0;
int g_macroEditorPlayerIdx = 0;
std::wstring g_macroEditorDirW;
std::wstring g_macroEditorFilePathW;
std::string g_macroEditorTitleSjis;
int g_macroEditorCol = 0;
int g_macroEditorRow = 0;       // -1 = Title, 0..14 = Grid, 15 = Bottom bar
int g_macroEditorBottomCol = 1; // 0 = Trim button, 1 = Filename input box, 2 = Confirm button
bool g_macroEditorTypingName = false;
std::string g_macroEditorNewNameBuf;
std::string g_macroEditorNewNameBackup;
int g_macroEditorCreateFlashFrames = 0;
int g_macroEditorTrimFlashFrames = 0;
SokuLib::KeymapManager g_macroProfileProbeKm{};
bool g_macroProfileProbeInit = false;

// Battle HUD indicator for active 2P control / recording, frame advantage & 1P key log display
SokuLib::SWRFont g_hudFont;
SokuLib::SWRFont g_hudAdvFont;
SokuLib::SWRFont g_hudKeyLogFont;
constexpr size_t kMaxFrameAdvHistory = 5;
constexpr size_t kMaxKeyLogHistory = 13;
constexpr int kKeyLogButtonCount = 6;
CachedTextSprite g_hud1PRecSprite;
CachedTextSprite g_hud2PSprite;
CachedTextSprite g_hud2PRecSprite;
std::array<CachedTextSprite, kMaxFrameAdvHistory> g_hudFrameAdvSprites;
std::array<std::string, kMaxFrameAdvHistory> g_hudFrameAdvCachedTexts;
std::array<CachedTextSprite, kKeyLogButtonCount> g_hudKeyLogBtnSprites;
std::array<CachedTextSprite, kMaxKeyLogHistory> g_hudKeyLogFrameSprites;
std::array<int, kMaxKeyLogHistory> g_hudKeyLogFrameCachedVals = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
bool g_hudAssetsLoaded = false;

struct KeyLogEntry {
	int dir = 5;               // Screen-space numpad direction 1..9 (5 = neutral)
	unsigned char buttons = 0; // bit0=A, bit1=B, bit2=C, bit3=D, bit4=S(changeCard), bit5=P(spellcard)
	int frames = 1;            // Consecutive held frames (1..99)
};

struct KeyLogTracker {
	unsigned lastBattleFrame = 0;
	bool hasLastBattleFrame = false;
	int prevDir = 5;
	unsigned char prevButtons = 0;
	std::deque<KeyLogEntry> history; // Front = most recent, up to kMaxKeyLogHistory entries
};
KeyLogTracker g_keyLog;

void resetKeyLogTracker()
{
	g_keyLog = KeyLogTracker{};
}

enum class FrameAdvKind : int {
	None = 0,
	Hit = 1,
	Guard = 2,
	Wakeup = 3,
	WakeupStart = 4,
	GuardGap = 5,
};

enum class CharStunState : int {
	None = 0,
	Hit = 1,
	Guard = 2,
	Wakeup = 3,
};

struct FrameAdvEntry {
	FrameAdvKind kind = FrameAdvKind::None;
	int frames = 0; // P1 perspective: >0 = P1 advantage, <0 = P1 disadvantage
	int flashFrames = 0;
};

struct FrameAdvTracker {
	unsigned lastBattleFrame = 0;
	bool hasLastBattleFrame = false;

	bool tracking = false;
	int defenderIdx = -1; // 1 = 2P defending, 0 = 1P defending
	FrameAdvKind currentKind = FrameAdvKind::None;
	CharStunState prevDefStun = CharStunState::None;

	bool p1Ready = false;
	unsigned p1ReadyFrame = 0;
	bool p2Ready = false;
	unsigned p2ReadyFrame = 0;

	bool wakeupStartPending = false;
	unsigned wakeupStartFrame = 0;

	bool spellInUse[2] = {false, false};
	SokuLib::Action spellActionId[2] = {SokuLib::ACTION_IDLE, SokuLib::ACTION_IDLE};
	bool spellLocked[2] = {false, false};
	unsigned spellEndFrame[2] = {0, 0};
	bool trackingFromSpell = false;
	std::array<bool, 6> recordedOnce{};

	// Guard gap tracking per player (0 = 1P defending, 1 = 2P defending)
	bool guardGapPrevBlocking[2] = {false, false};
	bool guardGapCounting[2] = {false, false};
	int guardGapFrames[2] = {0, 0};

	std::deque<FrameAdvEntry> history; // Front = most recent, up to kMaxFrameAdvHistory entries
};
FrameAdvTracker g_frameAdv;

void pushFrameAdvHistory(FrameAdvKind kind, int frames)
{
	if (kind == FrameAdvKind::None)
		return;
	g_frameAdv.history.push_front({kind, frames, 12});
	while (g_frameAdv.history.size() > kMaxFrameAdvHistory)
		g_frameAdv.history.pop_back();
}

void resetFrameAdvTracker(bool clearResult)
{
	g_frameAdv.tracking = false;
	g_frameAdv.defenderIdx = -1;
	g_frameAdv.currentKind = FrameAdvKind::None;
	g_frameAdv.prevDefStun = CharStunState::None;
	g_frameAdv.p1Ready = false;
	g_frameAdv.p1ReadyFrame = 0;
	g_frameAdv.p2Ready = false;
	g_frameAdv.p2ReadyFrame = 0;
	g_frameAdv.wakeupStartPending = false;
	g_frameAdv.wakeupStartFrame = 0;
	g_frameAdv.trackingFromSpell = false;
	if (clearResult) {
		g_frameAdv.lastBattleFrame = 0;
		g_frameAdv.hasLastBattleFrame = false;
		g_frameAdv.spellInUse[0] = g_frameAdv.spellInUse[1] = false;
		g_frameAdv.spellActionId[0] = g_frameAdv.spellActionId[1] = SokuLib::ACTION_IDLE;
		g_frameAdv.spellLocked[0] = g_frameAdv.spellLocked[1] = false;
		g_frameAdv.spellEndFrame[0] = g_frameAdv.spellEndFrame[1] = 0;
		g_frameAdv.recordedOnce.fill(false);
		g_frameAdv.guardGapPrevBlocking[0] = g_frameAdv.guardGapPrevBlocking[1] = false;
		g_frameAdv.guardGapCounting[0] = g_frameAdv.guardGapCounting[1] = false;
		g_frameAdv.guardGapFrames[0] = g_frameAdv.guardGapFrames[1] = 0;
		g_frameAdv.history.clear();
	}
}

char g_iniPath[1024 + MAX_PATH] = "";
std::wstring g_moduleDirW;
struct RandomMacroFolderEntry {
	std::wstring folderNameW; // empty = current 1P/2P character folder
	std::string labelSjis;
};
std::array<std::vector<RandomMacroFolderEntry>, kMacroFolderSlotCount> g_macroFolders;
std::array<int, kMacroFolderSlotCount> g_macroFolderIdx = {0, 0, 0, 0};
std::array<std::wstring, kMacroFolderSlotCount> g_selectedMacroFolderW;
struct ActiveMacroFileEntry {
	std::wstring fileNameW; // empty = None (fallback to character macro.mcr)
	std::string labelSjis;
};
std::array<std::vector<ActiveMacroFileEntry>, 2> g_activeMacroFiles;
std::array<int, 2> g_activeMacroFileIdx = {0, 0};
std::array<std::wstring, 2> g_selectedActiveMacroFileW;
std::array<std::wstring, 2> g_activeMacroListDirW;
void refreshMacroFolderListForSlot(int slot);
std::string getSelectedMacroFolderSjis(int slot);
void refreshActiveMacroFileListForPlayer(int playerIdx);
std::string getSelectedActiveMacroFileSjis(int playerIdx);
std::wstring resolveMacroDirW(int playerIdx);
std::wstring sjisToWide(const char *sjis);
bool hasMcrExtension(const std::wstring &name);
bool loadMacroFileByPath(const std::wstring &filePath, std::string &outContent);
void drawKeyLogButtonCircle(float cx, float cy, float radius, D3DCOLOR fillCol, D3DCOLOR borderCol);
char g_configuredFontName[0x100] = "";
int g_menuFontSize = 15;
bool g_switchOnAnyRow = false;

bool isFontInstalled(const char *faceName)
{
	if (!faceName || faceName[0] == '\0')
		return false;

	HDC dc = ::CreateCompatibleDC(nullptr);
	if (!dc)
		return false;

	HFONT hf = ::CreateFontA(16, 0, 0, 0, FW_NORMAL, 0, 0, 0, SHIFTJIS_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY, FIXED_PITCH | FF_MODERN, faceName);
	bool matched = false;
	if (hf) {
		HGDIOBJ old = ::SelectObject(dc, hf);
		char resolved[0x100] = {};
		if (::GetTextFaceA(dc, static_cast<int>(sizeof(resolved)), resolved) > 0) {
			matched = (_stricmp(resolved, SokuLib::defaultFontName) != 0) || (_stricmp(faceName, SokuLib::defaultFontName) == 0);
		}
		::SelectObject(dc, old);
		::DeleteObject(hf);
	}
	::DeleteDC(dc);
	return matched;
}

const char *resolvePracticeMenuFontName()
{
	if (g_configuredFontName[0] != '\0')
		return g_configuredFontName;

	static constexpr const char *kCandidates[] = {
		"HGPMinchoE",
		"HGPMinchoB",
		"Yu Mincho Demibold",
		"MS PMincho",
		"MS Mincho",
	};
	for (const char *candidate : kCandidates) {
		if (isFontInstalled(candidate))
			return candidate;
	}
	return SokuLib::defaultFontName;
}

UINT getVertexCount(D3DPRIMITIVETYPE type, UINT primitiveCount)
{
	switch (type) {
	case D3DPT_POINTLIST:     return primitiveCount;
	case D3DPT_LINELIST:      return primitiveCount * 2;
	case D3DPT_LINESTRIP:     return primitiveCount + 1;
	case D3DPT_TRIANGLELIST:  return primitiveCount * 3;
	case D3DPT_TRIANGLESTRIP: return primitiveCount + 2;
	case D3DPT_TRIANGLEFAN:   return primitiveCount + 2;
	default:                  return 0;
	}
}

HRESULT STDMETHODCALLTYPE HookedDrawPrimitiveUP(
	IDirect3DDevice9 *device,
	D3DPRIMITIVETYPE primitiveType,
	UINT primitiveCount,
	const void *vertexStreamZeroData,
	UINT vertexStreamZeroStride)
{
	if (g_translatingPracticeMenu && g_practiceOffsetX != 0.0f &&
		vertexStreamZeroData != nullptr && vertexStreamZeroStride >= sizeof(float) * 4) {
		DWORD fvf = 0;
		if (SUCCEEDED(device->GetFVF(&fvf)) && (fvf & D3DFVF_POSITION_MASK) == D3DFVF_XYZRHW) {
			const UINT vertCount = getVertexCount(primitiveType, primitiveCount);
			if (vertCount > 0 && vertCount <= 1024) {
				const size_t totalBytes = static_cast<size_t>(vertCount) * vertexStreamZeroStride;
				g_vertexScratch.resize(totalBytes);
				std::memcpy(g_vertexScratch.data(), vertexStreamZeroData, totalBytes);
				for (UINT i = 0; i < vertCount; ++i) {
					float *xPtr = reinterpret_cast<float *>(g_vertexScratch.data() + static_cast<size_t>(i) * vertexStreamZeroStride);
					*xPtr += g_practiceOffsetX;
				}
				return ogDrawPrimitiveUP(device, primitiveType, primitiveCount, g_vertexScratch.data(), vertexStreamZeroStride);
			}
		}
	}
	return ogDrawPrimitiveUP(device, primitiveType, primitiveCount, vertexStreamZeroData, vertexStreamZeroStride);
}

void ensureDrawPrimitiveHooked()
{
	if (!SokuLib::pd3dDev)
		return;

	void **vtable = *reinterpret_cast<void ***>(SokuLib::pd3dDev);
	if (!vtable || vtable == g_hookedD3DVtable)
		return;

	DWORD oldProtect = 0;
	if (::VirtualProtect(&vtable[kVtblIdxDrawPrimitiveUP], sizeof(void *), PAGE_EXECUTE_READWRITE, &oldProtect)) {
		if (vtable[kVtblIdxDrawPrimitiveUP] != reinterpret_cast<void *>(&HookedDrawPrimitiveUP)) {
			ogDrawPrimitiveUP = reinterpret_cast<DrawPrimitiveUPFn>(vtable[kVtblIdxDrawPrimitiveUP]);
			vtable[kVtblIdxDrawPrimitiveUP] = reinterpret_cast<void *>(&HookedDrawPrimitiveUP);
		}
		::VirtualProtect(&vtable[kVtblIdxDrawPrimitiveUP], sizeof(void *), oldProtect, &oldProtect);
		g_hookedD3DVtable = vtable;
	}
}

void initMenuFont(
	SokuLib::SWRFont &font,
	const char *faceName,
	int height,
	LONG weight,
	BYTE r1, BYTE r2,
	BYTE g1, BYTE g2,
	BYTE b1, BYTE b2,
	BYTE shadow)
{
	SokuLib::FontDescription desc{};
	desc.r1 = r1;
	desc.r2 = r2;
	desc.g1 = g1;
	desc.g2 = g2;
	desc.b1 = b1;
	desc.b2 = b2;
	desc.height = height;
	desc.weight = weight;
	desc.italic = 0;
	desc.shadow = shadow;
	desc.useOffset = 0;
	desc.bufferSize = 100000;
	desc.offsetX = 0;
	desc.offsetY = 0;
	desc.charSpaceX = 0;
	desc.charSpaceY = 2;
	std::strncpy(desc.faceName, faceName, sizeof(desc.faceName) - 1);
	desc.faceName[sizeof(desc.faceName) - 1] = '\0';

	font.create();
	font.setIndirect(desc);
}

bool createTextSprite(
	SokuLib::DrawUtils::Sprite &sprite,
	const char *text,
	SokuLib::SWRFont &font,
	unsigned texW,
	unsigned texH,
	SokuLib::Vector2<int> *outRealSize = nullptr)
{
	SokuLib::Vector2<int> realSize{0, 0};
	if (!sprite.texture.createFromText(text, font, {texW, texH}, &realSize))
		return false;

	sprite.setSize({texW, texH});
	sprite.rect = {0, 0, static_cast<int>(texW), static_cast<int>(texH)};
	sprite.tint = SokuLib::DrawUtils::DxSokuColor::White;
	if (outRealSize)
		*outRealSize = realSize;
	return true;
}

std::string getItemLabelText(const MenuItemSpec &spec, int itemIndex)
{
	if (spec.labelSjis != nullptr)
		return spec.labelSjis;

	char buf[32];
	std::snprintf(buf, sizeof(buf), "%s%d", kMenuPrefixShiftJIS, itemIndex + 1);
	return buf;
}

std::string getItemOptionText(const MenuItemSpec &spec, int valueIndex)
{
	if (spec.optionsSjis != nullptr) {
		if (valueIndex >= 0 && valueIndex < spec.optionCount)
			return spec.optionsSjis[valueIndex];
		return "";
	}
	char buf[16];
	std::snprintf(buf, sizeof(buf), "%d", spec.minVal + valueIndex);
	return buf;
}

CachedTextSprite &getOrCreateCachedText(
	std::unordered_map<std::string, CachedTextSprite> &cache,
	const std::string &text,
	SokuLib::SWRFont &font,
	unsigned texW,
	unsigned texH)
{
	auto it = cache.find(text);
	if (it != cache.end())
		return it->second;

	auto &entry = cache[text];
	SokuLib::Vector2<int> realSize{0, 0};
	if (createTextSprite(entry.sprite, text.c_str(), font, texW, texH, &realSize)) {
		entry.width = (realSize.x > 0 && realSize.x < static_cast<int>(texW)) ? realSize.x : 16;
	}
	return entry;
}

std::string getCharacterNameSjis(SokuLib::Character chrId)
{
	const auto idx = static_cast<size_t>(chrId);
	if (idx < kCharacterNamesShiftJIS.size())
		return kCharacterNamesShiftJIS[idx];
	if (idx < SokuLib::charactersName.size())
		return SokuLib::charactersName[idx];
	return "???";
}

SokuLib::Character getActivePlayerCharacter(bool isP2)
{
	auto *battleMgr = *reinterpret_cast<SokuLib::BattleManager **>(SokuLib::ADDR_BATTLE_MANAGER);
	if (battleMgr != nullptr) {
		const auto &chr = isP2 ? battleMgr->rightCharacterManager : battleMgr->leftCharacterManager;
		return static_cast<SokuLib::Character>(chr.characterIndex);
	}
	return isP2 ? SokuLib::rightChar : SokuLib::leftChar;
}

int getConnectedJoypadCount()
{
	const int count = *reinterpret_cast<const int *>(kAddrInputDeviceMgr + 0x120);
	if (count < 0)
		return 0;
	return (count > 8) ? 8 : count;
}

const unsigned char *getRawJoyState(int joyIdx)
{
	if (joyIdx < 0 || joyIdx >= getConnectedJoypadCount())
		return nullptr;
	using GetJoyStateFn = const unsigned char *(__thiscall *)(void *, int);
	return reinterpret_cast<GetJoyStateFn>(kAddrFnGetJoyState)(
		reinterpret_cast<void *>(kAddrInputDeviceMgr), joyIdx);
}

bool isRawKeyDown(int dikCode)
{
	if (dikCode <= 0 || dikCode >= 256)
		return false;
	const auto *keys = reinterpret_cast<const unsigned char *>(kAddrKeyStateArray);
	return (keys[dikCode] & 0x80) != 0;
}

bool isRawPadButtonDown(int padIdx, int btnIdx)
{
	if (btnIdx < 0 || btnIdx >= 32)
		return false;
	const unsigned char *joy = getRawJoyState(padIdx);
	return joy != nullptr && joy[0x30 + btnIdx] != 0;
}

bool isKeyBindDown(const KeyBind &bind)
{
	if (bind.device == BindDevice::Keyboard)
		return isRawKeyDown(bind.code);
	if (bind.device == BindDevice::Gamepad)
		return isRawPadButtonDown(bind.padIndex, bind.code);
	return false;
}

std::string getDikKeyName(int code)
{
	switch (code) {
	case 0x02: return "1"; case 0x03: return "2"; case 0x04: return "3"; case 0x05: return "4";
	case 0x06: return "5"; case 0x07: return "6"; case 0x08: return "7"; case 0x09: return "8";
	case 0x0A: return "9"; case 0x0B: return "0";
	case 0x0C: return "-"; case 0x0D: return "^"; case 0x0F: return "Tab";
	case 0x10: return "Q"; case 0x11: return "W"; case 0x12: return "E"; case 0x13: return "R";
	case 0x14: return "T"; case 0x15: return "Y"; case 0x16: return "U"; case 0x17: return "I";
	case 0x18: return "O"; case 0x19: return "P"; case 0x1A: return "@"; case 0x1B: return "[";
	case 0x1C: return "Enter"; case 0x1D: return "LCtrl";
	case 0x1E: return "A"; case 0x1F: return "S"; case 0x20: return "D"; case 0x21: return "F";
	case 0x22: return "G"; case 0x23: return "H"; case 0x24: return "J"; case 0x25: return "K";
	case 0x26: return "L"; case 0x27: return ";"; case 0x28: return ":"; case 0x29: return "Hankaku";
	case 0x2A: return "LShift"; case 0x2B: return "]";
	case 0x2C: return "Z"; case 0x2D: return "X"; case 0x2E: return "C"; case 0x2F: return "V";
	case 0x30: return "B"; case 0x31: return "N"; case 0x32: return "M";
	case 0x33: return ","; case 0x34: return "."; case 0x35: return "/"; case 0x36: return "RShift";
	case 0x37: return "Num*"; case 0x38: return "LAlt"; case 0x39: return "Space"; case 0x3A: return "Caps";
	case 0x3B: return "F1"; case 0x3C: return "F2"; case 0x3D: return "F3"; case 0x3E: return "F4";
	case 0x3F: return "F5"; case 0x40: return "F6"; case 0x41: return "F7"; case 0x42: return "F8";
	case 0x43: return "F9"; case 0x44: return "F10"; case 0x57: return "F11"; case 0x58: return "F12";
	case 0x47: return "Num7"; case 0x48: return "Num8"; case 0x49: return "Num9"; case 0x4A: return "Num-";
	case 0x4B: return "Num4"; case 0x4C: return "Num5"; case 0x4D: return "Num6"; case 0x4E: return "Num+";
	case 0x4F: return "Num1"; case 0x50: return "Num2"; case 0x51: return "Num3";
	case 0x52: return "Num0"; case 0x53: return "Num.";
	case 0x70: return "Kana"; case 0x73: return "\\"; case 0x79: return "Convert"; case 0x7B: return "NoConv";
	case 0x7D: return "Yen";
	case 0x9C: return "NumEnt"; case 0x9D: return "RCtrl"; case 0xB5: return "Num/"; case 0xB8: return "RAlt";
	case 0xC7: return "Home"; case 0xC8: return "Up"; case 0xC9: return "PgUp";
	case 0xCB: return "Left"; case 0xCD: return "Right";
	case 0xCF: return "End"; case 0xD0: return "Down"; case 0xD1: return "PgDn";
	case 0xD2: return "Ins";
	default: {
		char buf[16];
		std::snprintf(buf, sizeof(buf), "Key %02X", code);
		return buf;
	}
	}
}

std::string formatKeyBind(const KeyBind &bind)
{
	if (bind.device == BindDevice::Keyboard)
		return getDikKeyName(bind.code);
	if (bind.device == BindDevice::Gamepad) {
		char buf[24];
		if (bind.padIndex == 0)
			std::snprintf(buf, sizeof(buf), "Pad B%d", bind.code + 1);
		else
			std::snprintf(buf, sizeof(buf), "P%d B%d", bind.padIndex + 1, bind.code + 1);
		return buf;
	}
	if (bind.device == BindDevice::GameButton) {
		char buf[24];
		std::snprintf(buf, sizeof(buf), "%s%d", kButtonLabelShiftJIS, bind.code);
		return buf;
	}
	return kAirTechNoneShiftJIS;
}

void saveConfigBind(int slot)
{
	if (g_iniPath[0] == '\0' || slot < 0 || slot >= kConfigBindCount)
		return;
	const auto &iniSpec = kConfigBindIniTable[slot];
	const auto &bind = g_configBinds[slot];
	char buf[16];
	std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(bind.device));
	WritePrivateProfileStringA("Control", iniSpec.devKey, buf, g_iniPath);
	std::snprintf(buf, sizeof(buf), "%d", bind.padIndex);
	WritePrivateProfileStringA("Control", iniSpec.padKey, buf, g_iniPath);
	std::snprintf(buf, sizeof(buf), "%d", bind.code);
	WritePrivateProfileStringA("Control", iniSpec.codeKey, buf, g_iniPath);
}

bool isAutoRecoverHpEnabled()
{
	return g_guardPageState.values[kGuardAutoRecoverHpIdx] != 0;
}

bool isHpNumInputSlot(int slot)
{
	return slot == kNumInputHp1P || slot == kNumInputHp2P;
}

bool isGuardTimeNumInputSlot(int slot)
{
	return slot == kNumInputGuardTime;
}

bool isArrowSteppableNumInputSlot(int slot)
{
	return isHpNumInputSlot(slot) || isGuardTimeNumInputSlot(slot);
}

int getNumInputValue(int slot)
{
	if (slot == kNumInputInitPos1P)
		return g_initPosValues[0];
	if (slot == kNumInputInitPos2P)
		return g_initPosValues[1];
	if (slot == kNumInputHp1P)
		return g_hpValues[0];
	if (slot == kNumInputHp2P)
		return g_hpValues[1];
	if (slot == kNumInputGuardTime)
		return g_guardTimeFrames;
	return 0;
}

void setNumInputValue(int slot, int val)
{
	if (slot == kNumInputInitPos1P) {
		g_initPosValues[0] = val;
	} else if (slot == kNumInputInitPos2P) {
		g_initPosValues[1] = val;
	} else if (slot == kNumInputHp1P) {
		g_hpValues[0] = val;
		g_hpNeedsApply[0] = true;
	} else if (slot == kNumInputHp2P) {
		g_hpValues[1] = val;
		g_hpNeedsApply[1] = true;
	} else if (slot == kNumInputGuardTime) {
		g_guardTimeFrames = val;
	}
}

void resetNumInputValueToDefault(int slot)
{
	if (slot == kNumInputInitPos1P) {
		setNumInputValue(slot, kDefaultInitPos[0]);
	} else if (slot == kNumInputInitPos2P) {
		setNumInputValue(slot, kDefaultInitPos[1]);
	} else if (slot == kNumInputHp1P) {
		setNumInputValue(slot, kDefaultHpValues[0]);
	} else if (slot == kNumInputHp2P) {
		setNumInputValue(slot, kDefaultHpValues[1]);
	} else if (slot == kNumInputGuardTime) {
		setNumInputValue(slot, kDefaultGuardTimeFrames);
	}
}

bool stepGuardTimeAxis(int axisValue, int &val)
{
	int dir = 0;
	if (axisValue == 1 || (axisValue > 24 && (axisValue % 3) == 0))
		dir = 1;
	else if (axisValue == -1 || (axisValue < -24 && (axisValue % 3) == 0))
		dir = -1;
	else
		return false;

	if (dir > 0)
		val = (val >= kGuardTimeMaxVal) ? kGuardTimeMinVal : (val + 1);
	else
		val = (val <= kGuardTimeMinVal) ? kGuardTimeMaxVal : (val - 1);
	return true;
}

bool stepHpAxis(int axisValue, int &hpVal)
{
	int dir = 0;
	if (axisValue == 1 || (axisValue > 30 && (axisValue % 6) == 0))
		dir = 1;
	else if (axisValue == -1 || (axisValue < -30 && (axisValue % 6) == 0))
		dir = -1;
	else
		return false;

	if (dir > 0) {
		if (hpVal < 100)
			hpVal = 100;
		else if (hpVal >= kHpMaxVal)
			hpVal = kHpMinVal;
		else
			hpVal = (hpVal / 100 + 1) * 100;
	} else {
		if (hpVal <= kHpMinVal)
			hpVal = kHpMaxVal;
		else if (hpVal <= 100)
			hpVal = kHpMinVal;
		else
			hpVal = ((hpVal - 1) / 100) * 100;
	}
	return true;
}

bool isShowHitboxesEnabled()
{
	return g_settingsPageState.values[kSettingsShowHitboxesIdx] != 0;
}

int getShowFrameAdvantageMode()
{
	const int v = g_settingsPageState.values[kSettingsShowFrameAdvIdx];
	return (v >= 0 && v <= 2) ? v : 0; // 0=OFF, 1=ON, 2=Once (first occurrence per kind until ResetPos)
}

bool isShowFrameAdvantageEnabled()
{
	return getShowFrameAdvantageMode() != 0;
}

bool isShowFrameAdvantageOnceMode()
{
	return getShowFrameAdvantageMode() == 2;
}

bool isCountMoveInFrameAdvEnabled()
{
	return g_settingsPageState.values[kSettingsCountMoveInFrameAdvIdx] != 0;
}

bool isSpellFrameAdvEnabled()
{
	return g_settingsPageState.values[kSettingsSpellFrameAdvIdx] != 0;
}

bool isShowKeyLogEnabled()
{
	return g_settingsPageState.values[kSettingsShowKeyLogIdx] != 0;
}

// Macro page, Menu 0: Macro Play Delay (-20..0, default 0).
// Returns lead frames before recovery end (0..20; e.g. -10 -> start 10 frames before recovery ends).
int getConfiguredMacroPlayLeadFrames()
{
	const int val = kMacroPageSpec.items[kMacroPlayDelayIdx].minVal + g_macroPageState.values[kMacroPlayDelayIdx];
	if (val >= 0)
		return 0;
	const int lead = -val;
	return (lead > 20) ? 20 : lead;
}

bool isSkipMacroLeadingWaitEnabled()
{
	return g_macroPageState.values[kMacroSkipWaitIdx] != 0;
}

bool isFrameAdvKindEnabled(FrameAdvKind kind)
{
	switch (kind) {
	case FrameAdvKind::Hit:         return g_settingsPageState.checked[kSettingsFrameAdvHitIdx];
	case FrameAdvKind::Guard:       return g_settingsPageState.checked[kSettingsFrameAdvGuardIdx];
	case FrameAdvKind::GuardGap:    return g_settingsPageState.checked[kSettingsFrameAdvGapIdx];
	case FrameAdvKind::Wakeup:      return g_settingsPageState.checked[kSettingsFrameAdvWakeupIdx];
	case FrameAdvKind::WakeupStart: return g_settingsPageState.checked[kSettingsFrameAdvWakeupStartIdx];
	default:                        return false;
	}
}

void pruneDisabledFrameAdvHistory()
{
	auto it = g_frameAdv.history.begin();
	while (it != g_frameAdv.history.end()) {
		if (!isFrameAdvKindEnabled(it->kind))
			it = g_frameAdv.history.erase(it);
		else
			++it;
	}
}

bool tryParseValidNumInRange(const std::string &text, int minVal, int maxVal, int &outVal)
{
	if (text.empty() || text.size() > 5)
		return false;
	int val = 0;
	for (char c : text) {
		if (c < '0' || c > '9')
			return false;
		val = val * 10 + (c - '0');
	}
	if (val < minVal || val > maxVal)
		return false;
	outVal = val;
	return true;
}

bool tryParseValidInitPos(const std::string &text, int &outVal)
{
	return tryParseValidNumInRange(text, kStageMinPosX, kStageMaxPosX, outVal);
}

char dikToDigitChar(int code)
{
	switch (code) {
	case 0x02: case 0x4F: return '1';
	case 0x03: case 0x50: return '2';
	case 0x04: case 0x51: return '3';
	case 0x05: case 0x4B: return '4';
	case 0x06: case 0x4C: return '5';
	case 0x07: case 0x4D: return '6';
	case 0x08: case 0x47: return '7';
	case 0x09: case 0x48: return '8';
	case 0x0A: case 0x49: return '9';
	case 0x0B: case 0x52: return '0';
	case 0x0C: case 0x4A: return '-';
	default: return '\0';
	}
}

void beginNumInputCapture(int slot)
{
	if (slot < 0 || slot >= kNumInputSlotCount)
		return;
	g_numInputCaptureSlot = slot;
	g_numInputBuffer.clear();
	for (int k = 0; k < 256; ++k)
		g_capturePrevKeys[k] = isRawKeyDown(k);
}

void processNumInputCapture()
{
	const int slot = g_numInputCaptureSlot;
	if (slot < 0 || slot >= kNumInputSlotCount) {
		g_numInputCaptureSlot = -1;
		g_numInputBuffer.clear();
		return;
	}

	std::array<bool, 256> risingKeys{};
	for (int k = 1; k < 256; ++k) {
		const bool down = isRawKeyDown(k);
		risingKeys[k] = down && !g_capturePrevKeys[k];
		g_capturePrevKeys[k] = down;
	}

	if (risingKeys[0x01]) { // DIK_ESCAPE -> cancel
		g_numInputCaptureSlot = -1;
		g_numInputBuffer.clear();
		SokuLib::playSEWaveBuffer(0x29);
		return;
	}

	if (risingKeys[0x1C] || risingKeys[0x9C]) { // DIK_RETURN / DIK_NUMPADENTER -> confirm
		int parsed = 0;
		if (isHpNumInputSlot(slot)) {
			if (tryParseValidNumInRange(g_numInputBuffer, kHpMinVal, kHpMaxVal, parsed)) {
				setNumInputValue(slot, parsed);
				SokuLib::playSEWaveBuffer(0x28);
			} else {
				SokuLib::playSEWaveBuffer(0x29);
			}
		} else if (isGuardTimeNumInputSlot(slot)) {
			if (tryParseValidNumInRange(g_numInputBuffer, kGuardTimeMinVal, kGuardTimeMaxVal, parsed)) {
				setNumInputValue(slot, parsed);
				SokuLib::playSEWaveBuffer(0x28);
			} else {
				SokuLib::playSEWaveBuffer(0x29);
			}
		} else {
			if (tryParseValidInitPos(g_numInputBuffer, parsed)) {
				setNumInputValue(slot, parsed);
				SokuLib::playSEWaveBuffer(0x28);
			} else {
				resetNumInputValueToDefault(slot);
				SokuLib::playSEWaveBuffer(0x29);
			}
		}
		g_numInputCaptureSlot = -1;
		g_numInputBuffer.clear();
		return;
	}

	if (risingKeys[0x0E]) { // DIK_BACK -> backspace
		if (!g_numInputBuffer.empty()) {
			g_numInputBuffer.pop_back();
			SokuLib::playSEWaveBuffer(0x27);
		}
		return;
	}

	if (risingKeys[0xD3]) { // DIK_DELETE -> clear buffer
		if (!g_numInputBuffer.empty()) {
			g_numInputBuffer.clear();
			SokuLib::playSEWaveBuffer(0x27);
		}
		return;
	}

	for (int k = 1; k < 256; ++k) {
		if (!risingKeys[k])
			continue;
		const char ch = dikToDigitChar(k);
		if (ch == '\0')
			continue;
		if (ch == '-' && !g_numInputBuffer.empty())
			continue;
		if (g_numInputBuffer.size() < 5) {
			g_numInputBuffer.push_back(ch);
			SokuLib::playSEWaveBuffer(0x27);
		}
	}
}

void beginKeyBindCapture(int slot)
{
	if (slot < 0 || slot >= kConfigBindCount)
		return;
	g_bindingCaptureSlot = slot;
	for (int k = 0; k < 256; ++k)
		g_capturePrevKeys[k] = isRawKeyDown(k);
	const int padCount = getConnectedJoypadCount();
	for (int p = 0; p < 8; ++p) {
		for (int b = 0; b < 32; ++b)
			g_capturePrevPads[p][b] = (p < padCount) ? isRawPadButtonDown(p, b) : false;
	}
}

void processKeyBindCapture()
{
	const int slot = g_bindingCaptureSlot;
	if (slot < 0 || slot >= kConfigBindCount) {
		g_bindingCaptureSlot = -1;
		return;
	}
	auto syncSlotPrevDown = [&](bool down) {
		g_configBindPrevDown[slot] = down;
	};

	// Detect rising edge on Esc (cancel), Backspace/Delete (clear), any other DIK key, or any pad button
	for (int k = 1; k < 256; ++k) {
		const bool down = isRawKeyDown(k);
		const bool rising = down && !g_capturePrevKeys[k];
		g_capturePrevKeys[k] = down;
		if (!rising)
			continue;

		if (k == 0x01) { // DIK_ESCAPE -> cancel
			g_bindingCaptureSlot = -1;
			SokuLib::playSEWaveBuffer(0x29);
			return;
		}
		if (k == 0x0E || k == 0xD3) { // DIK_BACK / DIK_DELETE -> clear binding
			g_configBinds[slot] = KeyBind{};
			saveConfigBind(slot);
			g_bindingCaptureSlot = -1;
			syncSlotPrevDown(false);
			SokuLib::playSEWaveBuffer(0x29);
			return;
		}
		g_configBinds[slot] = {BindDevice::Keyboard, 0, k};
		saveConfigBind(slot);
		g_bindingCaptureSlot = -1;
		syncSlotPrevDown(true);
		SokuLib::playSEWaveBuffer(0x28);
		return;
	}

	const int padCount = getConnectedJoypadCount();
	for (int p = 0; p < padCount; ++p) {
		for (int b = 0; b < 32; ++b) {
			const bool down = isRawPadButtonDown(p, b);
			const bool rising = down && !g_capturePrevPads[p][b];
			g_capturePrevPads[p][b] = down;
			if (!rising)
				continue;

			g_configBinds[slot] = {BindDevice::Gamepad, p, b};
			saveConfigBind(slot);
			g_bindingCaptureSlot = -1;
			syncSlotPrevDown(true);
			SokuLib::playSEWaveBuffer(0x28);
			return;
		}
	}
}

const MenuPageSpec &getTestPageSpec(int testPageIdx)
{
	if (testPageIdx == 1)
		return getCharPageSpec(getActivePlayerCharacter(false));
	if (testPageIdx == 2)
		return getCharPageSpec(getActivePlayerCharacter(true));
	if (testPageIdx == kTestPageIdxBeSysCard)
		return kBeSysCardPageSpec;
	if (testPageIdx == kTestPageIdxReversal)
		return kReversalPageSpec;
	if (testPageIdx == kTestPageIdxMacro)
		return kMacroPageSpec;
	if (testPageIdx == kTestPageIdxSettings)
		return kSettingsPageSpec;
	if (testPageIdx == kTestPageIdxKeyConfig)
		return kKeyConfigPageSpec;
	return kGuardWakeupPageSpec;
}

TestPageState &getCharPageState(int playerIdx, SokuLib::Character chrId)
{
	const int p = (playerIdx == 1) ? 1 : 0;
	const auto idx = static_cast<size_t>(chrId);
	if (idx < g_charPageStates[p].size())
		return g_charPageStates[p][idx];
	return g_charPageFallbackStates[p];
}

TestPageState &getTestPageState(int testPageIdx)
{
	if (testPageIdx == 1)
		return getCharPageState(0, getActivePlayerCharacter(false));
	if (testPageIdx == 2)
		return getCharPageState(1, getActivePlayerCharacter(true));
	if (testPageIdx == kTestPageIdxBeSysCard)
		return g_beSysCardPageState;
	if (testPageIdx == kTestPageIdxReversal)
		return g_reversalPageState;
	if (testPageIdx == kTestPageIdxMacro)
		return g_macroPageState;
	if (testPageIdx == kTestPageIdxSettings)
		return g_settingsPageState;
	if (testPageIdx == kTestPageIdxKeyConfig)
		return g_keyConfigPageState;
	return g_guardPageState;
}

std::string getPageTitleText(int testPageIdx)
{
	if (testPageIdx == 1)
		return std::string("1P ") + getCharacterNameSjis(getActivePlayerCharacter(false));
	if (testPageIdx == 2)
		return std::string("2P ") + getCharacterNameSjis(getActivePlayerCharacter(true));
	if (testPageIdx == kTestPageIdxBeSysCard)
		return kBeSysCardTitleShiftJIS;
	if (testPageIdx == kTestPageIdxReversal)
		return kReversalTitleShiftJIS;
	if (testPageIdx == kTestPageIdxMacro)
		return kMacroTitleShiftJIS;
	if (testPageIdx == kTestPageIdxSettings)
		return kSettingsTitleShiftJIS;
	if (testPageIdx == kTestPageIdxKeyConfig)
		return kKeyConfigTitleShiftJIS;
	return kPage1TitleShiftJIS;
}

void initStateFromSpec(TestPageState &state, const MenuPageSpec &spec)
{
	state.selectedRow = 0;
	for (int i = 0; i < spec.itemCount; ++i) {
		state.values[i] = spec.items[i].defaultIndex;
		state.checked[i] = spec.items[i].defaultChecked;
	}
}

void initDefaultPageValues()
{
	initStateFromSpec(g_guardPageState, kGuardWakeupPageSpec);
	initStateFromSpec(g_beSysCardPageState, kBeSysCardPageSpec);
	initStateFromSpec(g_reversalPageState, kReversalPageSpec);
	initStateFromSpec(g_macroPageState, kMacroPageSpec);
	initStateFromSpec(g_settingsPageState, kSettingsPageSpec);
	initStateFromSpec(g_keyConfigPageState, kKeyConfigPageSpec);
	for (int p = 0; p < 2; ++p) {
		initStateFromSpec(g_charPageFallbackStates[p], kDefaultCharPageSpec);
		for (size_t c = 0; c < g_charPageStates[p].size(); ++c) {
			initStateFromSpec(g_charPageStates[p][c], getCharPageSpec(static_cast<SokuLib::Character>(c)));
		}
	}
}

void loadAssets()
{
	if (g_assetsLoaded)
		return;

	const char *menuFontFace = resolvePracticeMenuFontName();
	const bool isPreBoldFace =
		(_stricmp(menuFontFace, "HGPMinchoE") == 0) ||
		(_stricmp(menuFontFace, "HGMinchoE") == 0) ||
		(_stricmp(menuFontFace, "HGPMinchoB") == 0) ||
		(_stricmp(menuFontFace, "HGMinchoB") == 0);
	const LONG menuWeight = isPreBoldFace ? FW_NORMAL : FW_BOLD;

	initMenuFont(g_titleFont,       menuFontFace, 20,             menuWeight, 255, 232, 255, 232, 255, 240, 2);
	initMenuFont(g_menuFont,        menuFontFace, g_menuFontSize, menuWeight, 255, 232, 255, 232, 255, 240, 2);
	const int compactSize = (g_menuFontSize > 12) ? 12 : g_menuFontSize;
	initMenuFont(g_compactMenuFont, menuFontFace, compactSize,    menuWeight, 255, 232, 255, 232, 255, 240, 2);
	initMenuFont(g_hintFont,        menuFontFace, 13,             FW_NORMAL,  230, 195, 230, 195, 235, 205, 1);

	for (int p = 0; p < kTestPageCount; ++p) {
		const std::string titleText = getPageTitleText(p);
		SokuLib::Vector2<int> titleReal{0, 0};
		if (createTextSprite(g_titleSprites[p].sprite, titleText.c_str(), g_titleFont, kTitleTexW, kTitleTexH, &titleReal)) {
			const int w = (titleReal.x > 0 && titleReal.x < static_cast<int>(kPanelW)) ? titleReal.x : 80;
			g_titleSprites[p].width = w;
			g_titleBaseX[p] = kPanelX + (static_cast<int>(kPanelW) - w) / 2;
		}
	}

	SokuLib::Vector2<int> hintReal{0, 0};
	if (createTextSprite(g_hintSprite, kHintTextShiftJIS, g_hintFont, kHintTexW, kHintTexH, &hintReal)) {
		const int measuredW = (hintReal.x > 0 && hintReal.x < static_cast<int>(kPanelW)) ? hintReal.x : 260;
		g_hintBaseX = kPanelX + (static_cast<int>(kPanelW) - measuredW) / 2;
	}

	SokuLib::Vector2<int> bindHintReal{0, 0};
	if (createTextSprite(g_keyBindHintSprite, kKeyBindHintShiftJIS, g_hintFont, kHintTexW, kHintTexH, &bindHintReal)) {
		const int measuredW = (bindHintReal.x > 0 && bindHintReal.x < static_cast<int>(kPanelW)) ? bindHintReal.x : 220;
		g_keyBindHintBaseX = kPanelX + (static_cast<int>(kPanelW) - measuredW) / 2;
	}

	SokuLib::Vector2<int> numHintReal{0, 0};
	if (createTextSprite(g_numInputHintSprite, kNumInputHintShiftJIS, g_hintFont, kHintTexW, kHintTexH, &numHintReal)) {
		const int measuredW = (numHintReal.x > 0 && numHintReal.x < static_cast<int>(kPanelW)) ? numHintReal.x : 240;
		g_numInputHintBaseX = kPanelX + (static_cast<int>(kPanelW) - measuredW) / 2;
	}

	SokuLib::Vector2<int> macroEditorHintReal{0, 0};
	if (createTextSprite(g_macroEditorHintSprite, kMacroEditorHintShiftJIS, g_hintFont, 560, kHintTexH, &macroEditorHintReal)) {
		const int measuredW = (macroEditorHintReal.x > 0 && macroEditorHintReal.x < 560) ? macroEditorHintReal.x : 380;
		g_macroEditorHintBaseX = (static_cast<int>(kScreenWidth) - measuredW) / 2;
	}

	SokuLib::Vector2<int> macroEditorTypingHintReal{0, 0};
	if (createTextSprite(g_macroEditorTypingHintSprite, kMacroEditorTypingHintShiftJIS, g_hintFont, 560, kHintTexH, &macroEditorTypingHintReal)) {
		const int measuredW = (macroEditorTypingHintReal.x > 0 && macroEditorTypingHintReal.x < 560) ? macroEditorTypingHintReal.x : 300;
		g_macroEditorTypingHintBaseX = (static_cast<int>(kScreenWidth) - measuredW) / 2;
	}

	SokuLib::Vector2<int> macroCellPressHintReal{0, 0};
	if (createTextSprite(g_macroEditorCellPressHintSprite, kMacroEditorCellPressHintShiftJIS, g_hintFont, 560, kHintTexH, &macroCellPressHintReal)) {
		const int measuredW = (macroCellPressHintReal.x > 0 && macroCellPressHintReal.x < 560) ? macroCellPressHintReal.x : 360;
		g_macroEditorCellPressHintBaseX = (static_cast<int>(kScreenWidth) - measuredW) / 2;
	}

	SokuLib::Vector2<int> confirmBtnReal{0, 0};
	if (createTextSprite(g_macroEditorConfirmBtnSprite.sprite, kConfirmBtnShiftJIS, g_compactMenuFont, 64, 24, &confirmBtnReal)) {
		g_macroEditorConfirmBtnSprite.width = (confirmBtnReal.x > 0 && confirmBtnReal.x < 64) ? confirmBtnReal.x : 26;
	}

	SokuLib::Vector2<int> trimBtnReal{0, 0};
	if (createTextSprite(g_macroEditorTrimBtnSprite.sprite, kTrimBtnShiftJIS, g_compactMenuFont, 96, 24, &trimBtnReal)) {
		g_macroEditorTrimBtnSprite.width = (trimBtnReal.x > 0 && trimBtnReal.x < 96) ? trimBtnReal.x : 52;
	}

	SokuLib::Vector2<int> plusReal{0, 0};
	if (createTextSprite(g_macroEditorPlusSprite.sprite, "+", g_compactMenuFont, 24, 24, &plusReal)) {
		g_macroEditorPlusSprite.width = (plusReal.x > 0 && plusReal.x < 24) ? plusReal.x : 8;
	}

	SokuLib::Vector2<int> placeholderReal{0, 0};
	if (createTextSprite(g_macroEditorPlaceholderSprite.sprite, kFilenamePlaceholderShiftJIS, g_compactMenuFont, 176, 24, &placeholderReal)) {
		g_macroEditorPlaceholderSprite.width = (placeholderReal.x > 0 && placeholderReal.x < 176) ? placeholderReal.x : 96;
	}

	for (int p = 0; p < kTestPageCount; ++p) {
		const auto &specPage = getTestPageSpec(p);
		for (int i = 0; i < specPage.itemCount; ++i) {
			const auto &spec = specPage.items[i];
			const std::string labelText = getItemLabelText(spec, i);
			const bool useCompact = (
				labelText == kFrameAdvCountMoveShiftJIS ||
				labelText == kSkipMacroWaitShiftJIS ||
				labelText == kRandomMacroRefFolder1PShiftJIS ||
				labelText == kRandomMacroRefFolder2PShiftJIS);
			getOrCreateCachedText(g_labelCache, labelText, useCompact ? g_compactMenuFont : g_menuFont, kLabelTexW, kLabelTexH);
			if (spec.isKeyBind || spec.numInputSlot >= 0 || spec.isCheckOnly || spec.macroFolderPlayer >= 0 || spec.macroFilePlayer >= 0)
				continue;
			const int optCount = spec.count();
			for (int v = 0; v < optCount; ++v) {
				getOrCreateCachedText(g_valueCache, getItemOptionText(spec, v), g_menuFont, kValueTexW, kValueTexH);
			}
		}
	}

	createTextSprite(g_leftArrowSprite, "<", g_menuFont, kArrowTexW, kArrowTexH);
	createTextSprite(g_rightArrowSprite, ">", g_menuFont, kArrowTexW, kArrowTexH);

	g_assetsLoaded = true;
}

void unloadAssets()
{
	if (!g_assetsLoaded)
		return;

	for (auto &entry : g_titleSprites)
		entry.sprite.texture.destroy();
	for (auto &kv : g_labelCache)
		kv.second.sprite.texture.destroy();
	g_labelCache.clear();
	for (auto &kv : g_valueCache)
		kv.second.sprite.texture.destroy();
	g_valueCache.clear();

	g_hintSprite.texture.destroy();
	g_keyBindHintSprite.texture.destroy();
	g_numInputHintSprite.texture.destroy();
	g_macroEditorHintSprite.texture.destroy();
	g_macroEditorTypingHintSprite.texture.destroy();
	g_macroEditorCellPressHintSprite.texture.destroy();
	for (int p = 0; p < kMacroEditorPageCount; ++p) {
		g_macroEditorPageTitleSprites[p].sprite.texture.destroy();
		g_macroEditorPageTitleSprites[p].width = 0;
		g_macroEditorPageTitleCached[p].clear();
	}
	g_macroEditorConfirmBtnSprite.sprite.texture.destroy();
	g_macroEditorConfirmBtnSprite.width = 0;
	g_macroEditorTrimBtnSprite.sprite.texture.destroy();
	g_macroEditorTrimBtnSprite.width = 0;
	g_macroEditorPlusSprite.sprite.texture.destroy();
	g_macroEditorPlusSprite.width = 0;
	g_macroEditorPlaceholderSprite.sprite.texture.destroy();
	g_macroEditorPlaceholderSprite.width = 0;
	g_macroEditorNameSprite.sprite.texture.destroy();
	g_macroEditorNameSprite.width = 0;
	g_macroEditorNameCached.clear();
	g_leftArrowSprite.texture.destroy();
	g_rightArrowSprite.texture.destroy();

	g_titleFont.destruct();
	g_menuFont.destruct();
	g_compactMenuFont.destruct();
	g_hintFont.destruct();
	g_assetsLoaded = false;
}

void unloadHudAssets()
{
	if (!g_hudAssetsLoaded)
		return;
	g_hud1PRecSprite.sprite.texture.destroy();
	g_hud1PRecSprite.width = 0;
	g_hud2PSprite.sprite.texture.destroy();
	g_hud2PSprite.width = 0;
	g_hud2PRecSprite.sprite.texture.destroy();
	g_hud2PRecSprite.width = 0;
	for (size_t i = 0; i < kMaxFrameAdvHistory; ++i) {
		g_hudFrameAdvSprites[i].sprite.texture.destroy();
		g_hudFrameAdvSprites[i].width = 0;
		g_hudFrameAdvCachedTexts[i].clear();
	}
	for (int i = 0; i < kKeyLogButtonCount; ++i) {
		g_hudKeyLogBtnSprites[i].sprite.texture.destroy();
		g_hudKeyLogBtnSprites[i].width = 0;
	}
	for (size_t i = 0; i < kMaxKeyLogHistory; ++i) {
		g_hudKeyLogFrameSprites[i].sprite.texture.destroy();
		g_hudKeyLogFrameSprites[i].width = 0;
		g_hudKeyLogFrameCachedVals[i] = -1;
	}
	g_hudFont.destruct();
	g_hudAdvFont.destruct();
	g_hudKeyLogFont.destruct();
	g_hudAssetsLoaded = false;
}

void ensureHudAssetsLoaded()
{
	if (g_hudAssetsLoaded)
		return;
	const char *fontFace = resolvePracticeMenuFontName();
	const bool isPreBoldFace =
		(_stricmp(fontFace, "HGPMinchoE") == 0) ||
		(_stricmp(fontFace, "HGMinchoE") == 0) ||
		(_stricmp(fontFace, "HGPMinchoB") == 0) ||
		(_stricmp(fontFace, "HGMinchoB") == 0);
	const LONG weight = isPreBoldFace ? FW_NORMAL : FW_BOLD;
	initMenuFont(g_hudFont, fontFace, 16, weight, 255, 240, 235, 190, 120, 90, 2);
	initMenuFont(g_hudAdvFont, fontFace, 16, weight, 255, 235, 255, 235, 255, 235, 2);
	initMenuFont(g_hudKeyLogFont, fontFace, 13, weight, 255, 245, 255, 245, 255, 245, 1);
	SokuLib::Vector2<int> rec1Size{0, 0};
	if (createTextSprite(g_hud1PRecSprite.sprite, kHud1PRecordShiftJIS, g_hudFont, 128, 28, &rec1Size)) {
		g_hud1PRecSprite.width = (rec1Size.x > 0 && rec1Size.x < 128) ? rec1Size.x : 76;
	}
	SokuLib::Vector2<int> realSize{0, 0};
	if (createTextSprite(g_hud2PSprite.sprite, kHud2PActiveShiftJIS, g_hudFont, 128, 28, &realSize)) {
		g_hud2PSprite.width = (realSize.x > 0 && realSize.x < 128) ? realSize.x : 76;
	}
	SokuLib::Vector2<int> recSize{0, 0};
	if (createTextSprite(g_hud2PRecSprite.sprite, kHud2PRecordShiftJIS, g_hudFont, 128, 28, &recSize)) {
		g_hud2PRecSprite.width = (recSize.x > 0 && recSize.x < 128) ? recSize.x : 76;
	}
	static constexpr const char *kKeyLogBtnLabels[kKeyLogButtonCount] = {"A", "B", "C", "D", "S", "P"};
	for (int i = 0; i < kKeyLogButtonCount; ++i) {
		SokuLib::Vector2<int> btnSize{0, 0};
		if (createTextSprite(g_hudKeyLogBtnSprites[i].sprite, kKeyLogBtnLabels[i], g_hudKeyLogFont, 24, 24, &btnSize)) {
			g_hudKeyLogBtnSprites[i].width = (btnSize.x > 0 && btnSize.x < 24) ? btnSize.x : 9;
		}
	}
	g_hudAssetsLoaded = true;
}

void resetTransientSlideState()
{
	if (g_isAnimating)
		g_currentPage = g_targetPage;
	if (g_currentPage < 0 || g_currentPage >= kPageCount)
		g_currentPage = 0;
	g_targetPage = g_currentPage;
	g_slideDir = 1;
	g_slideFrame = 0;
	g_isAnimating = false;
	g_inMacroEditor = false;
	g_macroEditorAnimating = false;
	g_macroEditorTargetOpen = false;
	g_macroEditorSlideFrame = 0;
	g_macroEditorHAnimating = false;
	g_macroEditorHSlideFrame = 0;
	g_macroEditorPage = 0;
	g_macroEditorTargetPage = 0;
	g_macroEditorTypingName = false;
	g_macroEditorCellCaptureMode = MacroCellCaptureMode::None;
	g_macroCellHasAnyCaptured = false;
	g_macroProfileProbeInit = false;
	g_macroEditorCreateFlashFrames = 0;
	g_macroEditorTrimFlashFrames = 0;
	g_translatingPracticeMenu = false;
	g_practiceOffsetX = 0.0f;
}

char dikToFilenameChar(int dik, bool shift)
{
	switch (dik) {
	case 0x10: return shift ? 'Q' : 'q';
	case 0x11: return shift ? 'W' : 'w';
	case 0x12: return shift ? 'E' : 'e';
	case 0x13: return shift ? 'R' : 'r';
	case 0x14: return shift ? 'T' : 't';
	case 0x15: return shift ? 'Y' : 'y';
	case 0x16: return shift ? 'U' : 'u';
	case 0x17: return shift ? 'I' : 'i';
	case 0x18: return shift ? 'O' : 'o';
	case 0x19: return shift ? 'P' : 'p';
	case 0x1E: return shift ? 'A' : 'a';
	case 0x1F: return shift ? 'S' : 's';
	case 0x20: return shift ? 'D' : 'd';
	case 0x21: return shift ? 'F' : 'f';
	case 0x22: return shift ? 'G' : 'g';
	case 0x23: return shift ? 'H' : 'h';
	case 0x24: return shift ? 'J' : 'j';
	case 0x25: return shift ? 'K' : 'k';
	case 0x26: return shift ? 'L' : 'l';
	case 0x2C: return shift ? 'Z' : 'z';
	case 0x2D: return shift ? 'X' : 'x';
	case 0x2E: return shift ? 'C' : 'c';
	case 0x2F: return shift ? 'V' : 'v';
	case 0x30: return shift ? 'B' : 'b';
	case 0x31: return shift ? 'N' : 'n';
	case 0x32: return shift ? 'M' : 'm';
	case 0x02: return shift ? '\0' : '1';
	case 0x03: return shift ? '\0' : '2';
	case 0x04: return shift ? '\0' : '3';
	case 0x05: return shift ? '\0' : '4';
	case 0x06: return shift ? '\0' : '5';
	case 0x07: return shift ? '\0' : '6';
	case 0x08: return shift ? '\0' : '7';
	case 0x09: return shift ? '\0' : '8';
	case 0x0A: return shift ? '\0' : '9';
	case 0x0B: return shift ? '\0' : '0';
	case 0x4F: return '1';
	case 0x50: return '2';
	case 0x51: return '3';
	case 0x4B: return '4';
	case 0x4C: return '5';
	case 0x4D: return '6';
	case 0x47: return '7';
	case 0x48: return '8';
	case 0x49: return '9';
	case 0x52: return '0';
	case 0x0C: return shift ? '_' : '-';
	case 0x4A: return '-';
	case 0x73: return '_';
	case 0x34: return shift ? '\0' : '.';
	case 0x53: return '.';
	case 0x39: return ' ';
	default: return '\0';
	}
}

void beginMacroNameCapture()
{
	g_macroEditorTypingName = true;
	g_macroEditorNewNameBackup = g_macroEditorNewNameBuf;
	for (int k = 0; k < 256; ++k)
		g_capturePrevKeys[k] = isRawKeyDown(k);
	SokuLib::playSEWaveBuffer(0x28);
}

void processMacroNameCapture()
{
	std::array<bool, 256> risingKeys{};
	for (int k = 1; k < 256; ++k) {
		const bool down = isRawKeyDown(k);
		risingKeys[k] = down && !g_capturePrevKeys[k];
		g_capturePrevKeys[k] = down;
	}

	if (risingKeys[0x01]) { // DIK_ESCAPE -> cancel & restore
		g_macroEditorNewNameBuf = g_macroEditorNewNameBackup;
		g_macroEditorTypingName = false;
		SokuLib::playSEWaveBuffer(0x29);
		return;
	}

	if (risingKeys[0x1C] || risingKeys[0x9C]) { // DIK_RETURN / DIK_NUMPADENTER -> finish typing
		g_macroEditorTypingName = false;
		SokuLib::playSEWaveBuffer(0x28);
		return;
	}

	if (risingKeys[0x0E]) { // DIK_BACK -> backspace
		if (!g_macroEditorNewNameBuf.empty()) {
			g_macroEditorNewNameBuf.pop_back();
			SokuLib::playSEWaveBuffer(0x27);
		}
		return;
	}

	if (risingKeys[0xD3]) { // DIK_DELETE -> clear
		if (!g_macroEditorNewNameBuf.empty()) {
			g_macroEditorNewNameBuf.clear();
			SokuLib::playSEWaveBuffer(0x27);
		}
		return;
	}

	const bool shiftDown = isRawKeyDown(0x2A) || isRawKeyDown(0x36);
	for (int k = 1; k < 256; ++k) {
		if (!risingKeys[k])
			continue;
		const char ch = dikToFilenameChar(k, shiftDown);
		if (ch == '\0')
			continue;
		if (g_macroEditorNewNameBuf.size() < kMacroNewNameMaxLen) {
			g_macroEditorNewNameBuf.push_back(ch);
			SokuLib::playSEWaveBuffer(0x27);
		}
	}
}

std::vector<MacroInputState> parseMacroText(const std::string &raw);
std::string buildMacroTransitionToken(const MacroInputState &prev, const MacroInputState &cur);

MacroEditorCell macroInputStateToEditorCell(const MacroInputState &st)
{
	MacroEditorCell cell;
	if (st.dir >= 1 && st.dir <= 9 && st.dir != 5)
		cell.events.push_back({true, st.dir, -1});
	if (st.a) cell.events.push_back({true, 0, 0});
	if (st.b) cell.events.push_back({true, 0, 1});
	if (st.c) cell.events.push_back({true, 0, 2});
	if (st.d) cell.events.push_back({true, 0, 3});
	if (st.s) cell.events.push_back({true, 0, 4});
	if (st.p) cell.events.push_back({true, 0, 5});
	return cell;
}

MacroInputState editorCellToMacroInputState(const MacroEditorCell &cell)
{
	MacroInputState st{};
	for (const auto &ev : cell.events) {
		if (!ev.pressed)
			continue;
		if (ev.dir >= 1 && ev.dir <= 9 && ev.dir != 5) {
			st.dir = ev.dir;
		} else {
			switch (ev.btn) {
			case 0: st.a = true; break;
			case 1: st.b = true; break;
			case 2: st.c = true; break;
			case 3: st.d = true; break;
			case 4: st.s = true; break;
			case 5: st.p = true; break;
			default: break;
			}
		}
	}
	return st;
}

std::vector<MacroEditorCell> parseMacroTextForEditor(const std::string &raw)
{
	const std::vector<MacroInputState> states = parseMacroText(raw);
	std::vector<MacroEditorCell> cells;
	cells.reserve(states.size());
	for (const auto &st : states) {
		cells.push_back(macroInputStateToEditorCell(st));
	}
	return cells;
}

std::string serializeMacroEditorCells(const std::vector<MacroEditorCell> &cells)
{
	std::vector<std::string> tokens;
	MacroInputState prev{};
	int idleFrames = 0;

	for (const auto &cell : cells) {
		const MacroInputState cur = editorCellToMacroInputState(cell);
		const std::string tok = buildMacroTransitionToken(prev, cur);
		if (tok.empty()) {
			++idleFrames;
			continue;
		}
		if (idleFrames > 0) {
			tokens.push_back("{" + std::to_string(idleFrames) + "}");
			idleFrames = 0;
		}
		tokens.push_back(tok);
		prev = cur;
	}

	if (idleFrames > 0) {
		tokens.push_back("{" + std::to_string(idleFrames) + "}");
		idleFrames = 0;
	}
	const MacroInputState neutral{};
	const std::string releaseTok = buildMacroTransitionToken(prev, neutral);
	if (!releaseTok.empty()) {
		tokens.push_back(releaseTok);
	}

	std::string out;
	for (size_t i = 0; i < tokens.size(); ++i) {
		if (i > 0)
			out.push_back(' ');
		out += tokens[i];
	}
	return out;
}

bool trimMacroEditorLeadingEmptyFrames()
{
	size_t firstInput = 0;
	while (firstInput < g_macroEditorCells.size() && g_macroEditorCells[firstInput].empty())
		++firstInput;
	if (firstInput == 0) {
		SokuLib::playSEWaveBuffer(0x29);
		return false;
	}
	g_macroEditorCells.erase(
		g_macroEditorCells.begin(),
		g_macroEditorCells.begin() + static_cast<ptrdiff_t>(firstInput));
	g_macroEditorTrimFlashFrames = 35;
	SokuLib::playSEWaveBuffer(0x28);
	return true;
}

bool createNewMacroFileInCurrentDir()
{
	std::string trimmed = g_macroEditorNewNameBuf;
	while (!trimmed.empty() && trimmed.front() == ' ')
		trimmed.erase(trimmed.begin());
	while (!trimmed.empty() && trimmed.back() == ' ')
		trimmed.pop_back();
	if (trimmed.empty() || trimmed == "." || trimmed == "..") {
		SokuLib::playSEWaveBuffer(0x29);
		return false;
	}
	for (char ch : trimmed) {
		if (ch == '\\' || ch == '/' || ch == ':' || ch == '*' || ch == '?' || ch == '"' || ch == '<' || ch == '>' || ch == '|') {
			SokuLib::playSEWaveBuffer(0x29);
			return false;
		}
	}
	if (g_macroEditorDirW.empty()) {
		SokuLib::playSEWaveBuffer(0x29);
		return false;
	}

	std::wstring fileNameW = sjisToWide(trimmed.c_str());
	if (fileNameW.empty()) {
		SokuLib::playSEWaveBuffer(0x29);
		return false;
	}
	if (!hasMcrExtension(fileNameW)) {
		fileNameW += L".mcr";
	} else if (fileNameW.size() <= 4) {
		SokuLib::playSEWaveBuffer(0x29);
		return false;
	}

	std::wstring dirW = g_macroEditorDirW;
	if (!dirW.empty() && dirW.back() != L'\\' && dirW.back() != L'/')
		dirW.push_back(L'\\');
	const std::wstring fullPathW = dirW + fileNameW;

	HANDLE hFile = ::CreateFileW(
		fullPathW.c_str(),
		GENERIC_WRITE,
		FILE_SHARE_READ,
		nullptr,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		SokuLib::playSEWaveBuffer(0x29);
		return false;
	}
	const std::string content = serializeMacroEditorCells(g_macroEditorCells);
	if (!content.empty()) {
		DWORD written = 0;
		::WriteFile(hFile, content.data(), static_cast<DWORD>(content.size()), &written, nullptr);
	}
	::CloseHandle(hFile);

	refreshActiveMacroFileListForPlayer(0);
	refreshActiveMacroFileListForPlayer(1);
	g_macroEditorCreateFlashFrames = 45;
	SokuLib::playSEWaveBuffer(0x28);
	return true;
}

void startMacroEditorPageSlide(int direction)
{
	g_macroEditorHSlideDir = (direction >= 0) ? 1 : -1;
	g_macroEditorTargetPage = (g_macroEditorPage + (g_macroEditorHSlideDir > 0 ? 1 : (kMacroEditorPageCount - 1))) % kMacroEditorPageCount;
	g_macroEditorHSlideFrame = 0;
	g_macroEditorHAnimating = true;
	SokuLib::playSEWaveBuffer(0x27);
}

void enterMacroEditor(int playerIdx)
{
	const int pIdx = (playerIdx == 1) ? 1 : 0;
	if (g_selectedActiveMacroFileW[pIdx].empty())
		return;
	std::wstring dirPath = resolveMacroDirW(pIdx);
	if (!dirPath.empty() && dirPath.back() != L'\\' && dirPath.back() != L'/')
		dirPath.push_back(L'\\');
	g_macroEditorPlayerIdx = pIdx;
	g_macroEditorDirW = dirPath;
	g_macroEditorFilePathW = dirPath + g_selectedActiveMacroFileW[pIdx];
	g_macroEditorTitleSjis = getSelectedActiveMacroFileSjis(pIdx);
	g_macroEditorCells.clear();
	std::string rawMacro;
	if (loadMacroFileByPath(g_macroEditorFilePathW, rawMacro)) {
		g_macroEditorCells = parseMacroTextForEditor(rawMacro);
	}
	g_macroEditorPage = 0;
	g_macroEditorTargetPage = 0;
	g_macroEditorHAnimating = false;
	g_macroEditorHSlideFrame = 0;
	g_macroEditorCol = 0;
	g_macroEditorRow = 0;
	g_macroEditorBottomCol = 1;
	g_macroEditorTypingName = false;
	g_macroEditorCellCaptureMode = MacroCellCaptureMode::None;
	g_macroCellHasAnyCaptured = false;
	g_macroEditorNewNameBuf.clear();
	g_macroEditorNewNameBackup.clear();
	g_macroEditorCreateFlashFrames = 0;
	g_macroEditorTrimFlashFrames = 0;
	g_macroEditorAnimating = true;
	g_macroEditorTargetOpen = true;
	g_macroEditorSlideFrame = 0;
	SokuLib::playSEWaveBuffer(0x28);
}

void exitMacroEditor()
{
	g_macroEditorTypingName = false;
	g_macroEditorCellCaptureMode = MacroCellCaptureMode::None;
	g_macroCellHasAnyCaptured = false;
	g_macroEditorHAnimating = false;
	g_macroEditorHSlideFrame = 0;
	g_macroEditorAnimating = true;
	g_macroEditorTargetOpen = false;
	g_macroEditorSlideFrame = 0;
	SokuLib::playSEWaveBuffer(0x29);
}

const SokuLib::KeyInput &getActiveMenuInput();

void applyEventsToMacroEditorCell(size_t frameIdx, int dir, unsigned char btnMask)
{
	if (frameIdx >= static_cast<size_t>(kMacroEditorPageCount * kMacroEditorCols * kMacroEditorRows))
		return;
	if (g_macroEditorCells.size() <= frameIdx)
		g_macroEditorCells.resize(frameIdx + 1);

	auto &evs = g_macroEditorCells[frameIdx].events;
	if (dir >= 1 && dir <= 9 && dir != 5) {
		evs.erase(
			std::remove_if(evs.begin(), evs.end(), [](const MacroEditorEvent &e) {
				return e.dir >= 1 && e.dir <= 9;
			}),
			evs.end());
		evs.push_back({true, dir, -1});
	}
	for (int b = 0; b < kKeyLogButtonCount; ++b) {
		if ((btnMask & (1u << b)) == 0)
			continue;
		evs.erase(
			std::remove_if(evs.begin(), evs.end(), [&](const MacroEditorEvent &e) {
				return e.btn == b;
			}),
			evs.end());
		evs.push_back({true, 0, b});
	}

	auto eventSortKey = [](const MacroEditorEvent &e) -> int {
		if (e.dir >= 1 && e.dir <= 9)
			return 0;
		return 10 + e.btn;
	};
	std::sort(evs.begin(), evs.end(), [&](const MacroEditorEvent &a, const MacroEditorEvent &b) {
		return eventSortKey(a) < eventSortKey(b);
	});
}

bool clearMacroEditorCell(size_t frameIdx)
{
	if (frameIdx >= g_macroEditorCells.size() || g_macroEditorCells[frameIdx].empty())
		return false;
	g_macroEditorCells[frameIdx].events.clear();
	while (!g_macroEditorCells.empty() && g_macroEditorCells.back().empty())
		g_macroEditorCells.pop_back();
	SokuLib::playSEWaveBuffer(0x29);
	return true;
}

SokuLib::KeymapManager *getPracticeProfileKeymapManager()
{
	auto *battleMgr = *reinterpret_cast<SokuLib::BattleManager **>(SokuLib::ADDR_BATTLE_MANAGER);
	if (battleMgr != nullptr &&
		battleMgr->leftCharacterManager.keyManager != nullptr &&
		battleMgr->leftCharacterManager.keyManager->keymapManager != nullptr) {
		return battleMgr->leftCharacterManager.keyManager->keymapManager;
	}
	auto *p1Km = *reinterpret_cast<SokuLib::KeymapManager **>(kAddrP1KeymapMgrPtr);
	if (p1Km != nullptr)
		return p1Km;
	auto *activeKm = *reinterpret_cast<SokuLib::KeymapManager **>(kAddrActiveKeymapMgrPtr);
	if (activeKm != nullptr)
		return activeKm;
	return &SokuLib::inputMgrs;
}

const SokuLib::KeyInput &updatePracticeProfileInput()
{
	SokuLib::KeymapManager *srcKm = getPracticeProfileKeymapManager();
	if (!srcKm || !ogKeymapManagerSetInputs)
		return getActiveMenuInput();

	if (!g_macroProfileProbeInit) {
		g_macroProfileProbeKm = *srcKm;
		g_macroProfileProbeKm.input = SokuLib::KeyInput{};
		g_macroProfileProbeKm.pause = 0;
		g_macroProfileProbeKm.select = 0;
		g_macroProfileProbeInit = true;
	} else {
		g_macroProfileProbeKm.isPlayer = srcKm->isPlayer;
		g_macroProfileProbeKm.bindingUp = srcKm->bindingUp;
		g_macroProfileProbeKm.bindingDown = srcKm->bindingDown;
		g_macroProfileProbeKm.bindingLeft = srcKm->bindingLeft;
		g_macroProfileProbeKm.bindingRight = srcKm->bindingRight;
		g_macroProfileProbeKm.bindingA = srcKm->bindingA;
		g_macroProfileProbeKm.bindingB = srcKm->bindingB;
		g_macroProfileProbeKm.bindingC = srcKm->bindingC;
		g_macroProfileProbeKm.bindingD = srcKm->bindingD;
		g_macroProfileProbeKm.bindingChangeCard = srcKm->bindingChangeCard;
		g_macroProfileProbeKm.bindingSpellCard = srcKm->bindingSpellCard;
		g_macroProfileProbeKm.bindingPause = srcKm->bindingPause;
		g_macroProfileProbeKm.bindingSelect = srcKm->bindingSelect;
	}
	(g_macroProfileProbeKm.*ogKeymapManagerSetInputs)();
	return g_macroProfileProbeKm.input;
}

const SokuLib::KeyInput &getPracticeProfileInput()
{
	if (!g_macroProfileProbeInit)
		return updatePracticeProfileInput();
	return g_macroProfileProbeKm.input;
}

void beginMacroCellInputCapture(MacroCellCaptureMode mode)
{
	g_macroEditorCellCaptureMode = mode;
	const auto &input = getPracticeProfileInput();
	unsigned char heldBtns = 0;
	if (input.a > 0) heldBtns |= (1u << 0);
	if (input.b > 0) heldBtns |= (1u << 1);
	if (input.c > 0) heldBtns |= (1u << 2);
	if (input.d > 0) heldBtns |= (1u << 3);
	if (input.changeCard > 0) heldBtns |= (1u << 4);
	if (input.spellcard > 0) heldBtns |= (1u << 5);
	g_macroCellLockedBtns = heldBtns;
	g_macroCellLockedDir = (input.horizontalAxis != 0 || input.verticalAxis != 0);
	g_macroCellCapturedBtns = 0;
	g_macroCellCapturedH = 0;
	g_macroCellCapturedV = 0;
	g_macroCellHasAnyCaptured = false;
	g_capturePrevKeys[0x01] = isRawKeyDown(0x01); // DIK_ESCAPE
	SokuLib::playSEWaveBuffer(0x28);
}

void processMacroCellInputCapture()
{
	if (g_macroEditorCellCaptureMode == MacroCellCaptureMode::None)
		return;

	const bool escDown = isRawKeyDown(0x01);
	const bool escRising = escDown && !g_capturePrevKeys[0x01];
	g_capturePrevKeys[0x01] = escDown;
	if (escRising) {
		g_macroEditorCellCaptureMode = MacroCellCaptureMode::None;
		g_macroCellHasAnyCaptured = false;
		g_configBindPrevDown[kBindSlotPageLeft] = isKeyBindDown(g_configBinds[kBindSlotPageLeft]);
		g_configBindPrevDown[kBindSlotPageRight] = isKeyBindDown(g_configBinds[kBindSlotPageRight]);
		SokuLib::playSEWaveBuffer(0x29);
		return;
	}

	// Strictly accept only keys/buttons mapped to D-pad + ABCDSP in the Practice participant profile
	const auto &input = getPracticeProfileInput();
	unsigned char curBtns = 0;
	if (input.a > 0) curBtns |= (1u << 0);
	if (input.b > 0) curBtns |= (1u << 1);
	if (input.c > 0) curBtns |= (1u << 2);
	if (input.d > 0) curBtns |= (1u << 3);
	if (input.changeCard > 0) curBtns |= (1u << 4);
	if (input.spellcard > 0) curBtns |= (1u << 5);

	const int curH = (input.horizontalAxis == 0) ? 0 : (input.horizontalAxis > 0 ? 1 : -1);
	const int curV = (input.verticalAxis == 0) ? 0 : (input.verticalAxis > 0 ? 1 : -1);
	const bool curDirActive = (curH != 0 || curV != 0);

	// Ignore buttons/directions that were still held when entering capture until released
	g_macroCellLockedBtns &= curBtns;
	if (!curDirActive)
		g_macroCellLockedDir = false;

	const unsigned char activeBtns = static_cast<unsigned char>(curBtns & ~g_macroCellLockedBtns);
	const bool activeDir = curDirActive && !g_macroCellLockedDir;

	if (activeBtns != 0) {
		g_macroCellCapturedBtns |= activeBtns;
		g_macroCellHasAnyCaptured = true;
	}
	if (activeDir) {
		if (curH != 0)
			g_macroCellCapturedH = curH;
		if (curV != 0)
			g_macroCellCapturedV = curV;
		g_macroCellHasAnyCaptured = true;
	}

	// Commit chord (single or simultaneous inputs) once all captured keys/buttons are released
	if (g_macroCellHasAnyCaptured && activeBtns == 0 && !activeDir) {
		const size_t frameIdx = static_cast<size_t>(
			g_macroEditorPage * (kMacroEditorCols * kMacroEditorRows) +
			g_macroEditorRow * kMacroEditorCols +
			g_macroEditorCol);
		const int dir = (g_macroCellCapturedH != 0 || g_macroCellCapturedV != 0)
			? (5 + g_macroCellCapturedH - 3 * g_macroCellCapturedV)
			: 0;
		applyEventsToMacroEditorCell(frameIdx, dir, g_macroCellCapturedBtns);
		g_macroEditorCellCaptureMode = MacroCellCaptureMode::None;
		g_macroCellHasAnyCaptured = false;
		g_configBindPrevDown[kBindSlotPageLeft] = isKeyBindDown(g_configBinds[kBindSlotPageLeft]);
		g_configBindPrevDown[kBindSlotPageRight] = isKeyBindDown(g_configBinds[kBindSlotPageRight]);
		SokuLib::playSEWaveBuffer(0x28);
	}
}

void startPageSlide(int direction)
{
	g_slideDir = (direction >= 0) ? 1 : -1;
	g_targetPage = (g_currentPage + (g_slideDir > 0 ? 1 : (kPageCount - 1))) % kPageCount;
	g_slideFrame = 0;
	g_isAnimating = true;
	SokuLib::playSEWaveBuffer(0x27);
}

// Matches th123's native MenuCursor::update (0x0041FBF0) repeat cadence and wrap-around
bool stepMenuAxis(int axisValue, int &pos, int count)
{
	if (count <= 0)
		return false;
	if (axisValue == 1 || (axisValue > 30 && (axisValue % 6) == 0)) {
		pos = (pos + 1) % count;
		return true;
	}
	if (axisValue == -1 || (axisValue < -30 && (axisValue % 6) == 0)) {
		pos = (pos + count - 1) % count;
		return true;
	}
	return false;
}

const SokuLib::KeyInput &getActiveMenuInput()
{
	auto *km = *reinterpret_cast<SokuLib::KeymapManager **>(kAddrActiveKeymapMgrPtr);
	if (km != nullptr)
		return km->input;
	return SokuLib::inputMgrs.input;
}

bool isMenuFadingOut(PracticeMenu *This)
{
	auto *exitObj = *reinterpret_cast<int **>(reinterpret_cast<char *>(This) + 0x284);
	return exitObj != nullptr && *reinterpret_cast<int *>(reinterpret_cast<char *>(exitObj) + 0x84) != 0;
}

int getPracticeCursorRow(PracticeMenu *This)
{
	return *reinterpret_cast<int *>(reinterpret_cast<char *>(This) + 0x268);
}

void ensurePracticeMenuCursorRestored(PracticeMenu *This)
{
	if (!This || This == g_lastPracticeMenuPtr)
		return;
	g_lastPracticeMenuPtr = This;
	for (int s = 0; s < kMacroFolderSlotCount; ++s)
		refreshMacroFolderListForSlot(s);
	refreshActiveMacroFileListForPlayer(0);
	refreshActiveMacroFileListForPlayer(1);
	g_configBindPrevDown[kBindSlotPageLeft] = isKeyBindDown(g_configBinds[kBindSlotPageLeft]);
	g_configBindPrevDown[kBindSlotPageRight] = isKeyBindDown(g_configBinds[kBindSlotPageRight]);
	if (g_lastPracticeMenuRow > 0 && g_lastPracticeMenuRow <= 7) {
		*reinterpret_cast<int *>(reinterpret_cast<char *>(This) + 0x268) = g_lastPracticeMenuRow;
		reinterpret_cast<void(__thiscall *)(PracticeMenu *, int)>(kAddrFnPracticeSyncRow)(This, g_lastPracticeMenuRow);
	}
}

void drawCheckbox(int x, int y, bool checked, bool selected)
{
	SokuLib::DrawUtils::RectangleShape box;
	box.setPosition({x, y});
	box.setSize({12, 12});
	box.setFillColor(selected
		? SokuLib::DrawUtils::DxSokuColor{24, 30, 48, 200}
		: SokuLib::DrawUtils::DxSokuColor{16, 20, 32, 170});
	box.setBorderColor(selected
		? SokuLib::DrawUtils::DxSokuColor{255, 255, 255, 255}
		: SokuLib::DrawUtils::DxSokuColor{175, 175, 195, 255});
	box.draw();

	if (checked && SokuLib::pd3dDev) {
		const D3DCOLOR checkColor = selected ? D3DCOLOR_ARGB(255, 255, 240, 128) : D3DCOLOR_ARGB(255, 210, 195, 110);
		SokuLib::textureMgr.setTexture(0, 0);
		for (int dy = 0; dy <= 1; ++dy) {
			const float fy = static_cast<float>(y + dy);
			const float fx = static_cast<float>(x);
			SokuLib::DrawUtils::Vertex line[3] = {
				{fx + 2.5f, fy + 6.0f, 0.0f, 1.0f, checkColor, 0.0f, 0.0f},
				{fx + 5.0f, fy + 9.0f, 0.0f, 1.0f, checkColor, 0.0f, 0.0f},
				{fx + 10.0f, fy + 2.5f, 0.0f, 1.0f, checkColor, 0.0f, 0.0f},
			};
			SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_LINESTRIP, 2, line, sizeof(SokuLib::DrawUtils::Vertex));
		}
	}
}

void renderTestPage(int testPageIdx, float offsetX, float offsetY = 0.0f)
{
	loadAssets();

	if (SokuLib::pd3dDev) {
		SokuLib::pd3dDev->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		SokuLib::pd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		SokuLib::pd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		SokuLib::pd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	}

	const auto &specPage = getTestPageSpec(testPageIdx);
	const auto &page = getTestPageState(testPageIdx);
	const int itemCount = specPage.itemCount;
	const int selectedRow = (page.selectedRow >= 0 && page.selectedRow <= itemCount) ? page.selectedRow : 0;
	const int dx = static_cast<int>(std::lround(offsetX));
	const int dy = static_cast<int>(std::lround(offsetY));

	bool pageHasCheckbox = false;
	for (int i = 0; i < itemCount; ++i) {
		if (specPage.items[i].hasCheckbox) {
			pageHasCheckbox = true;
			break;
		}
	}

	int titleY = kTitleY;
	int rowStartY = kRowStartY;
	int rowStepY = kRowStepY;
	int hintY = kHintY;
	if (itemCount >= 20) {
		titleY = 32;
		rowStartY = 58;
		rowStepY = 17;
		hintY = 408;
	} else if (itemCount > 17) {
		titleY = 44;
		rowStartY = 70;
		rowStepY = 17;
		hintY = 398;
	} else if (itemCount > 15) {
		titleY = 48;
		rowStartY = 74;
		rowStepY = 18;
		hintY = 392;
	} else if (itemCount > 12) {
		titleY = 54;
		rowStartY = 82;
		rowStepY = 19;
		hintY = 392;
	} else if (itemCount > 10) {
		titleY = 70;
		rowStartY = 104;
		rowStepY = 21;
		hintY = 368;
	}

	const bool isConfigPage = (testPageIdx == kTestPageIdxMacro || testPageIdx == kTestPageIdxSettings || testPageIdx == kTestPageIdxKeyConfig);
	const bool charCheckboxLayout = pageHasCheckbox && !isConfigPage;
	const int labelX = charCheckboxLayout ? 166 : (isConfigPage ? 148 : kRowLabelX);
	const int valueCenterX = charCheckboxLayout ? 456 : (isConfigPage ? 446 : kRowValueCenterX);
	const int checkboxX = isConfigPage ? 164 : 144;
	const float cursorX = static_cast<float>((charCheckboxLayout || isConfigPage) ? kPanelX : (kRowLabelX - 10)) + offsetX;
	const float cursorW = (charCheckboxLayout || isConfigPage) ? static_cast<float>(kPanelW) : 304.0f;

	// Native th123 pause cursor bar + spinning gears on selected row (0 = Title, 1..itemCount = Menu items)
	const int cursorRowOffset = (rowStepY <= 18) ? 3 : ((rowStepY <= 19) ? 4 : 5);
	const float cursorY = ((selectedRow == 0)
		? static_cast<float>(titleY + 7)
		: static_cast<float>(rowStartY + (selectedRow - 1) * rowStepY + cursorRowOffset)) + offsetY;
	SokuLib::MenuCursor::render(cursorX, cursorY, cursorW);

	const SokuLib::DrawUtils::DxSokuColor activeColor{255, 255, 255, 255};
	const SokuLib::DrawUtils::DxSokuColor inactiveColor{165, 165, 180, 255};

	auto &titleEntry = g_titleSprites[testPageIdx];
	const int titleX = g_titleBaseX[testPageIdx];
	const int titleW = titleEntry.width;
	if (titleEntry.sprite.texture.hasTexture()) {
		titleEntry.sprite.tint = (selectedRow == 0) ? activeColor : inactiveColor;
		titleEntry.sprite.setPosition({titleX + dx, titleY + dy});
		titleEntry.sprite.draw();
	}
	if (selectedRow == 0) {
		if (g_leftArrowSprite.texture.hasTexture()) {
			g_leftArrowSprite.tint = activeColor;
			g_leftArrowSprite.setPosition({titleX - 24 + dx, titleY + 2 + dy});
			g_leftArrowSprite.draw();
		}
		if (g_rightArrowSprite.texture.hasTexture()) {
			g_rightArrowSprite.tint = activeColor;
			g_rightArrowSprite.setPosition({titleX + titleW + 14 + dx, titleY + 2 + dy});
			g_rightArrowSprite.draw();
		}
	}

	for (int i = 0; i < itemCount; ++i) {
		const auto &itemSpec = specPage.items[i];
		const int rowY = rowStartY + i * rowStepY + dy;
		const bool isSelected = (selectedRow == i + 1);
		const auto rowTint = isSelected ? activeColor : inactiveColor;

		if (itemSpec.hasCheckbox) {
			drawCheckbox(checkboxX + dx, rowY + (rowStepY <= 19 ? 2 : 3), page.checked[i], isSelected);
		}

		const int rowLabelX = (isConfigPage && itemSpec.isCheckOnly) ? (checkboxX + 20) : labelX;
		const std::string labelKey = getItemLabelText(itemSpec, i);
		auto labelIt = g_labelCache.find(labelKey);
		if (labelIt != g_labelCache.end() && labelIt->second.sprite.texture.hasTexture()) {
			const bool useCompactLabel = (
				labelKey == kFrameAdvCountMoveShiftJIS ||
				labelKey == kSkipMacroWaitShiftJIS ||
				labelKey == kRandomMacroRefFolder1PShiftJIS ||
				labelKey == kRandomMacroRefFolder2PShiftJIS);
			const int labelYOffset = (useCompactLabel && g_menuFontSize > 12) ? 2 : 0;
			labelIt->second.sprite.tint = rowTint;
			labelIt->second.sprite.setPosition({rowLabelX + dx, rowY + labelYOffset});
			labelIt->second.sprite.draw();
		}

		if (itemSpec.isCheckOnly)
			continue;

		const int valIdx = page.values[i];
		int valW = 16;
		if (itemSpec.isKeyBind) {
			const int bindSlot = (i >= 0 && i < kConfigBindCount) ? i : 0;
			const bool capturingThis = (g_bindingCaptureSlot == bindSlot) && isSelected;
			const std::string bindText = capturingThis ? std::string(kWaitingInputShiftJIS) : formatKeyBind(g_configBinds[bindSlot]);
			auto &valEntry = getOrCreateCachedText(g_valueCache, bindText, g_menuFont, kValueTexW, kValueTexH);
			if (valEntry.sprite.texture.hasTexture()) {
				valW = valEntry.width;
				const int valX = valueCenterX - valW / 2 + dx;
				valEntry.sprite.tint = capturingThis
					? SokuLib::DrawUtils::DxSokuColor{255, 240, 128, 255}
					: rowTint;
				valEntry.sprite.setPosition({valX, rowY});
				valEntry.sprite.draw();
			}
		} else if (itemSpec.macroFolderPlayer >= 0 || itemSpec.macroFilePlayer >= 0) {
			const std::string dynText = (itemSpec.macroFolderPlayer >= 0)
				? getSelectedMacroFolderSjis(itemSpec.macroFolderPlayer)
				: getSelectedActiveMacroFileSjis(itemSpec.macroFilePlayer);
			const bool useCompact = (dynText.size() > 22);
			auto &drawEntry = getOrCreateCachedText(
				g_valueCache, dynText, useCompact ? g_compactMenuFont : g_menuFont, kValueTexW, kValueTexH);
			if (drawEntry.sprite.texture.hasTexture()) {
				valW = drawEntry.width;
				const int valX = valueCenterX - valW / 2 + dx;
				const int yOff = (useCompact && g_menuFontSize > 12) ? 2 : 0;
				drawEntry.sprite.tint = rowTint;
				drawEntry.sprite.setPosition({valX, rowY + yOff});
				drawEntry.sprite.draw();
			}
			if (isSelected) {
				const int halfSpan = (valW / 2 > 14) ? (valW / 2) : 14;
				if (g_leftArrowSprite.texture.hasTexture()) {
					g_leftArrowSprite.tint = activeColor;
					g_leftArrowSprite.setPosition({valueCenterX - halfSpan - 16 + dx, rowY});
					g_leftArrowSprite.draw();
				}
				if (g_rightArrowSprite.texture.hasTexture()) {
					g_rightArrowSprite.tint = activeColor;
					g_rightArrowSprite.setPosition({valueCenterX + halfSpan + 8 + dx, rowY});
					g_rightArrowSprite.draw();
				}
			}
		} else if (itemSpec.numInputSlot >= 0) {
			const int numSlot = (itemSpec.numInputSlot < kNumInputSlotCount) ? itemSpec.numInputSlot : 0;
			const bool editingThis = (g_numInputCaptureSlot == numSlot) && isSelected;
			const std::string numText = editingThis
				? (g_numInputBuffer + "_")
				: std::to_string(getNumInputValue(numSlot));
			auto &valEntry = getOrCreateCachedText(g_valueCache, numText, g_menuFont, kValueTexW, kValueTexH);
			if (valEntry.sprite.texture.hasTexture()) {
				valW = valEntry.width;
				const int valX = valueCenterX - valW / 2 + dx;
				valEntry.sprite.tint = editingThis
					? SokuLib::DrawUtils::DxSokuColor{255, 240, 128, 255}
					: rowTint;
				valEntry.sprite.setPosition({valX, rowY});
				valEntry.sprite.draw();
			}
			if (isSelected && !editingThis && isArrowSteppableNumInputSlot(numSlot)) {
				const int halfSpan = (valW / 2 > 14) ? (valW / 2) : 14;
				if (g_leftArrowSprite.texture.hasTexture()) {
					g_leftArrowSprite.tint = activeColor;
					g_leftArrowSprite.setPosition({valueCenterX - halfSpan - 16 + dx, rowY});
					g_leftArrowSprite.draw();
				}
				if (g_rightArrowSprite.texture.hasTexture()) {
					g_rightArrowSprite.tint = activeColor;
					g_rightArrowSprite.setPosition({valueCenterX + halfSpan + 8 + dx, rowY});
					g_rightArrowSprite.draw();
				}
			}
		} else {
			auto valIt = g_valueCache.find(getItemOptionText(itemSpec, valIdx));
			if (valIt != g_valueCache.end() && valIt->second.sprite.texture.hasTexture()) {
				valW = valIt->second.width;
				const int valX = valueCenterX - valW / 2 + dx;
				valIt->second.sprite.tint = rowTint;
				valIt->second.sprite.setPosition({valX, rowY});
				valIt->second.sprite.draw();
			}

			if (isSelected) {
				const int halfSpan = (valW / 2 > 14) ? (valW / 2) : 14;
				if (g_leftArrowSprite.texture.hasTexture()) {
					g_leftArrowSprite.tint = activeColor;
					g_leftArrowSprite.setPosition({valueCenterX - halfSpan - 16 + dx, rowY});
					g_leftArrowSprite.draw();
				}
				if (g_rightArrowSprite.texture.hasTexture()) {
					g_rightArrowSprite.tint = activeColor;
					g_rightArrowSprite.setPosition({valueCenterX + halfSpan + 8 + dx, rowY});
					g_rightArrowSprite.draw();
				}
			}
		}
	}

	const bool onKeyBindRow = (selectedRow > 0 && selectedRow <= itemCount && specPage.items[selectedRow - 1].isKeyBind);
	const bool onNumInputRow = (selectedRow > 0 && selectedRow <= itemCount && specPage.items[selectedRow - 1].numInputSlot >= 0);
	if (onKeyBindRow && g_keyBindHintSprite.texture.hasTexture()) {
		g_keyBindHintSprite.setPosition({g_keyBindHintBaseX + dx, hintY + dy});
		g_keyBindHintSprite.draw();
	} else if (onNumInputRow && g_numInputHintSprite.texture.hasTexture()) {
		g_numInputHintSprite.setPosition({g_numInputHintBaseX + dx, hintY + dy});
		g_numInputHintSprite.draw();
	} else if (g_hintSprite.texture.hasTexture()) {
		g_hintSprite.setPosition({g_hintBaseX + dx, hintY + dy});
		g_hintSprite.draw();
	}
}

void drawMacroEditorDirIcon(float cx, float cy, int dir, bool pressed, float scale)
{
	if (!SokuLib::pd3dDev)
		return;

	DWORD prevCull = D3DCULL_CCW;
	SokuLib::pd3dDev->GetRenderState(D3DRS_CULLMODE, &prevCull);
	SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	SokuLib::textureMgr.setTexture(0, 0);

	if (dir == 5 || dir < 1 || dir > 9) {
		const D3DCOLOR dotCol = pressed
			? D3DCOLOR_ARGB(220, 210, 222, 240)
			: D3DCOLOR_ARGB(200, 82, 90, 108);
		const float r = 2.0f * scale;
		SokuLib::DrawUtils::Vertex quad[4] = {
			{cx - r, cy - r, 0.0f, 1.0f, dotCol, 0.0f, 0.0f},
			{cx + r, cy - r, 0.0f, 1.0f, dotCol, 0.0f, 0.0f},
			{cx + r, cy + r, 0.0f, 1.0f, dotCol, 0.0f, 0.0f},
			{cx - r, cy + r, 0.0f, 1.0f, dotCol, 0.0f, 0.0f},
		};
		SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(SokuLib::DrawUtils::Vertex));
		SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, prevCull);
		return;
	}

	const float dx = static_cast<float>(((dir - 1) % 3) - 1);
	const float dy = static_cast<float>(1 - ((dir - 1) / 3));
	const float len = std::sqrt(dx * dx + dy * dy);
	const float ux = dx / len;
	const float uy = dy / len;
	const float px = -uy;
	const float py = ux;

	auto drawArrow = [&](float ox, float oy, D3DCOLOR col) {
		const float x0 = cx + ox;
		const float y0 = cy + oy;
		SokuLib::DrawUtils::Vertex head[3] = {
			{x0 + ux * (6.0f * scale),                              y0 + uy * (6.0f * scale),                              0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 + ux * (0.2f * scale) + px * (5.2f * scale),        y0 + uy * (0.2f * scale) + py * (5.2f * scale),        0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 + ux * (0.2f * scale) - px * (5.2f * scale),        y0 + uy * (0.2f * scale) - py * (5.2f * scale),        0.0f, 1.0f, col, 0.0f, 0.0f},
		};
		SokuLib::DrawUtils::Vertex shaft[4] = {
			{x0 + ux * (0.8f * scale) + px * (2.1f * scale),        y0 + uy * (0.8f * scale) + py * (2.1f * scale),        0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 + ux * (0.8f * scale) - px * (2.1f * scale),        y0 + uy * (0.8f * scale) - py * (2.1f * scale),        0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 - ux * (5.2f * scale) - px * (2.1f * scale),        y0 - uy * (5.2f * scale) - py * (2.1f * scale),        0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 - ux * (5.2f * scale) + px * (2.1f * scale),        y0 - uy * (5.2f * scale) + py * (2.1f * scale),        0.0f, 1.0f, col, 0.0f, 0.0f},
		};
		SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, head, sizeof(SokuLib::DrawUtils::Vertex));
		SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, shaft, sizeof(SokuLib::DrawUtils::Vertex));
	};

	const D3DCOLOR shadowCol = pressed
		? D3DCOLOR_ARGB(200, 0, 0, 0)
		: D3DCOLOR_ARGB(220, 8, 10, 16);
	const D3DCOLOR fgCol = pressed
		? D3DCOLOR_ARGB(255, 242, 247, 255)
		: D3DCOLOR_ARGB(240, 86, 94, 112);
	drawArrow(1.0f * scale, 1.0f * scale, shadowCol);
	drawArrow(0.0f, 0.0f, fgCol);

	SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, prevCull);
}

void drawMacroEditorBtnIcon(float cx, float cy, int btn, bool pressed, float radius)
{
	if (btn < 0 || btn >= kKeyLogButtonCount)
		return;
	struct BtnPal {
		unsigned char fr, fg, fb;
		unsigned char br, bg, bb;
	};
	static constexpr BtnPal kBtnPals[kKeyLogButtonCount] = {
		{195,  48,  48, 255, 135, 135}, // A
		{ 42, 115, 210, 130, 205, 255}, // B
		{ 42, 165,  82, 130, 245, 165}, // C
		{195, 148,  30, 255, 225, 110}, // D
		{135,  70, 195, 215, 160, 255}, // S
		{195,  65, 140, 255, 155, 215}, // P
	};
	const auto &pal = kBtnPals[btn];
	const D3DCOLOR fillCol = pressed
		? D3DCOLOR_ARGB(235, pal.fr, pal.fg, pal.fb)
		: D3DCOLOR_ARGB(235, static_cast<unsigned char>(pal.fr * 28 / 100), static_cast<unsigned char>(pal.fg * 28 / 100), static_cast<unsigned char>(pal.fb * 28 / 100));
	const D3DCOLOR borderCol = pressed
		? D3DCOLOR_ARGB(245, pal.br, pal.bg, pal.bb)
		: D3DCOLOR_ARGB(220, static_cast<unsigned char>(pal.br * 42 / 100), static_cast<unsigned char>(pal.bg * 42 / 100), static_cast<unsigned char>(pal.bb * 42 / 100));

	drawKeyLogButtonCircle(cx, cy, radius, fillCol, borderCol);

	auto &btnSprite = g_hudKeyLogBtnSprites[btn];
	if (btnSprite.sprite.texture.hasTexture()) {
		const int lx = static_cast<int>(std::lround(cx)) - btnSprite.width / 2;
		const int ly = static_cast<int>(std::lround(cy)) - 7;
		btnSprite.sprite.tint = pressed
			? SokuLib::DrawUtils::DxSokuColor{255, 255, 255, 255}
			: SokuLib::DrawUtils::DxSokuColor{130, 136, 148, 235};
		btnSprite.sprite.setPosition({lx, ly});
		btnSprite.sprite.draw();
	}
}

void drawMacroEditorCellIcons(int cellX, int cellY, const MacroEditorCell &cell)
{
	if (cell.empty())
		return;

	if (cell.events.size() == 1) {
		const auto &ev = cell.events[0];
		if (ev.dir >= 1 && ev.dir <= 9) {
			drawMacroEditorDirIcon(static_cast<float>(cellX + 10), static_cast<float>(cellY + 10), ev.dir, ev.pressed, 1.0f);
		} else if (ev.btn >= 0 && ev.btn < kKeyLogButtonCount) {
			drawMacroEditorBtnIcon(static_cast<float>(cellX + 10), static_cast<float>(cellY + 10), ev.btn, ev.pressed, 7.5f);
		}
		return;
	}

	// Simultaneous / multi-event cell: show primary direction + primary button icons, plus corner pip
	const MacroEditorEvent *primaryBtn = nullptr;
	const MacroEditorEvent *primaryDir = nullptr;
	bool anyPressed = false;
	for (const auto &ev : cell.events) {
		if (ev.pressed)
			anyPressed = true;
		if (ev.btn >= 0 && ev.btn < kKeyLogButtonCount) {
			if (!primaryBtn || (!primaryBtn->pressed && ev.pressed))
				primaryBtn = &ev;
		} else if (ev.dir >= 1 && ev.dir <= 9) {
			if (!primaryDir || (!primaryDir->pressed && ev.pressed))
				primaryDir = &ev;
		}
	}

	if (primaryDir && primaryBtn) {
		drawMacroEditorDirIcon(static_cast<float>(cellX + 6), static_cast<float>(cellY + 6), primaryDir->dir, primaryDir->pressed, 0.58f);
		drawMacroEditorBtnIcon(static_cast<float>(cellX + 12), static_cast<float>(cellY + 12), primaryBtn->btn, primaryBtn->pressed, 6.5f);
	} else if (primaryBtn) {
		drawMacroEditorBtnIcon(static_cast<float>(cellX + 10), static_cast<float>(cellY + 10), primaryBtn->btn, primaryBtn->pressed, 7.5f);
	} else if (primaryDir) {
		drawMacroEditorDirIcon(static_cast<float>(cellX + 10), static_cast<float>(cellY + 10), primaryDir->dir, primaryDir->pressed, 1.0f);
	}

	SokuLib::DrawUtils::RectangleShape pip;
	pip.setPosition({cellX + 15, cellY + 2});
	pip.setSize({3u, 3u});
	pip.setFillColor(anyPressed
		? SokuLib::DrawUtils::DxSokuColor{255, 232, 115, 245}
		: SokuLib::DrawUtils::DxSokuColor{125, 138, 162, 220});
	pip.setBorderColor(SokuLib::DrawUtils::DxSokuColor{0, 0, 0, 180});
	pip.draw();
}

void renderMacroEditorPage(int pageIdx, float offsetX, float offsetY)
{
	loadAssets();
	ensureHudAssetsLoaded();

	if (SokuLib::pd3dDev) {
		SokuLib::pd3dDev->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		SokuLib::pd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		SokuLib::pd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		SokuLib::pd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	}

	const int dx = static_cast<int>(std::lround(offsetX));
	const int dy = static_cast<int>(std::lround(offsetY));
	const int safePage = (pageIdx >= 0 && pageIdx < kMacroEditorPageCount) ? pageIdx : 0;
	const bool isActivePage = (!g_macroEditorHAnimating && !g_macroEditorAnimating && safePage == g_macroEditorPage);

	// Title: <selected_filename>(N)
	const std::string pageTitle = g_macroEditorTitleSjis + "(" + std::to_string(safePage + 1) + ")";
	auto &titleEntry = g_macroEditorPageTitleSprites[safePage];
	if (pageTitle != g_macroEditorPageTitleCached[safePage] || !titleEntry.sprite.texture.hasTexture()) {
		titleEntry.sprite.texture.destroy();
		titleEntry.width = 0;
		g_macroEditorPageTitleCached[safePage] = pageTitle;
		if (!pageTitle.empty()) {
			SokuLib::Vector2<int> realSize{0, 0};
			if (createTextSprite(titleEntry.sprite, pageTitle.c_str(), g_titleFont, 448, kTitleTexH, &realSize)) {
				titleEntry.width = (realSize.x > 0 && realSize.x < 448) ? realSize.x : 140;
			}
		}
	}
	const bool titleSelected = (isActivePage && g_macroEditorRow == -1);
	if (titleEntry.sprite.texture.hasTexture()) {
		const int titleX = (static_cast<int>(kScreenWidth) - titleEntry.width) / 2 + dx;
		const int titleY = 14 + dy;
		titleEntry.sprite.tint = titleSelected
			? SokuLib::DrawUtils::DxSokuColor{255, 240, 128, 255}
			: SokuLib::DrawUtils::DxSokuColor{255, 255, 255, 255};
		titleEntry.sprite.setPosition({titleX, titleY});
		titleEntry.sprite.draw();

		if (titleSelected) {
			if (g_leftArrowSprite.texture.hasTexture()) {
				g_leftArrowSprite.tint = SokuLib::DrawUtils::DxSokuColor{255, 240, 128, 255};
				g_leftArrowSprite.setPosition({titleX - 20, titleY + 3});
				g_leftArrowSprite.draw();
			}
			if (g_rightArrowSprite.texture.hasTexture()) {
				g_rightArrowSprite.tint = SokuLib::DrawUtils::DxSokuColor{255, 240, 128, 255};
				g_rightArrowSprite.setPosition({titleX + titleEntry.width + 8, titleY + 3});
				g_rightArrowSprite.draw();
			}
		}
	}

	// 20x15 selectable grid of squares (300 frames/page, 6 pages = 1800 frames max)
	constexpr int cellSize = 20;
	constexpr int cellGap = 3;
	constexpr int cellStep = cellSize + cellGap;
	constexpr int gridW = kMacroEditorCols * cellSize + (kMacroEditorCols - 1) * cellGap;
	constexpr int gridStartX = (static_cast<int>(kScreenWidth) - gridW) / 2;
	constexpr int gridStartY = 42;
	const size_t pageBaseFrame = static_cast<size_t>(safePage * kMacroEditorCols * kMacroEditorRows);
	const size_t macroLeadFrames = static_cast<size_t>(getConfiguredMacroPlayLeadFrames());

	for (int r = 0; r < kMacroEditorRows; ++r) {
		const int y = gridStartY + r * cellStep + dy;
		for (int c = 0; c < kMacroEditorCols; ++c) {
			const int x = gridStartX + c * cellStep + dx;
			const size_t frameIdx = pageBaseFrame + static_cast<size_t>(r * kMacroEditorCols + c);
			const bool isSelected = (isActivePage && r == g_macroEditorRow && c == g_macroEditorCol);
			const bool capturingCell = (isSelected && g_macroEditorCellCaptureMode != MacroCellCaptureMode::None);
			const bool isLeadDelayCell = (frameIdx < macroLeadFrames);

			SokuLib::DrawUtils::RectangleShape cell;
			cell.setPosition({x, y});
			cell.setSize({static_cast<unsigned int>(cellSize), static_cast<unsigned int>(cellSize)});
			if (capturingCell) {
				cell.setFillColor(SokuLib::DrawUtils::DxSokuColor{32, 126, 168, 242});
				cell.setBorderColor(SokuLib::DrawUtils::DxSokuColor{140, 250, 255, 255});
			} else if (isSelected) {
				cell.setFillColor(SokuLib::DrawUtils::DxSokuColor{64, 104, 178, 235});
				cell.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 238, 128, 255});
			} else if (isLeadDelayCell) {
				cell.setFillColor(SokuLib::DrawUtils::DxSokuColor{28, 28, 30, 245});
				cell.setBorderColor(SokuLib::DrawUtils::DxSokuColor{92, 92, 98, 235});
			} else {
				cell.setFillColor(SokuLib::DrawUtils::DxSokuColor{18, 24, 42, 200});
				cell.setBorderColor(SokuLib::DrawUtils::DxSokuColor{130, 148, 185, 215});
			}
			cell.draw();

			if (frameIdx < g_macroEditorCells.size() && !g_macroEditorCells[frameIdx].empty()) {
				drawMacroEditorCellIcons(x, y, g_macroEditorCells[frameIdx]);
			}

			if (isSelected) {
				SokuLib::DrawUtils::RectangleShape outline;
				outline.setPosition({x - 1, y - 1});
				outline.setSize({static_cast<unsigned int>(cellSize + 2), static_cast<unsigned int>(cellSize + 2)});
				outline.setFillColor(SokuLib::DrawUtils::DxSokuColor{0, 0, 0, 0});
				outline.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 255, 255, 240});
				outline.draw();
			}
		}
	}

	// Bottom-center bar: [Trim] [Filename Input] [Confirm]
	constexpr int barYBase = 394;
	constexpr int barH = 22;
	constexpr int trimXBase = 156;
	constexpr int trimW = 76;
	constexpr int boxXBase = 240;
	constexpr int boxW = 180;
	constexpr int btnXBase = 428;
	constexpr int btnW = 56;
	const int barY = barYBase + dy;
	const int trimX = trimXBase + dx;
	const int boxX = boxXBase + dx;
	const int btnX = btnXBase + dx;

	const bool onBottomBar = (isActivePage && g_macroEditorRow == kMacroEditorRows);
	const bool trimSelected = (onBottomBar && g_macroEditorBottomCol == 0);
	const bool inputSelected = (onBottomBar && g_macroEditorBottomCol == 1);
	const bool btnSelected = (onBottomBar && g_macroEditorBottomCol == 2);
	const bool typingHere = (isActivePage && g_macroEditorTypingName);
	const bool flashTrim = (isActivePage && g_macroEditorTrimFlashFrames > 0);
	const bool flashSuccess = (isActivePage && g_macroEditorCreateFlashFrames > 0);

	// Trim button (removes leading no-input frames from frame 1)
	SokuLib::DrawUtils::RectangleShape trimBtn;
	trimBtn.setPosition({trimX, barY});
	trimBtn.setSize({static_cast<unsigned int>(trimW), static_cast<unsigned int>(barH)});
	if (flashTrim) {
		trimBtn.setFillColor(SokuLib::DrawUtils::DxSokuColor{160, 62, 48, 240});
		trimBtn.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 190, 150, 255});
	} else if (trimSelected) {
		trimBtn.setFillColor(SokuLib::DrawUtils::DxSokuColor{64, 104, 178, 235});
		trimBtn.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 238, 128, 255});
	} else {
		trimBtn.setFillColor(SokuLib::DrawUtils::DxSokuColor{24, 34, 58, 220});
		trimBtn.setBorderColor(SokuLib::DrawUtils::DxSokuColor{130, 148, 185, 220});
	}
	trimBtn.draw();

	if (trimSelected) {
		SokuLib::DrawUtils::RectangleShape outline;
		outline.setPosition({trimX - 1, barY - 1});
		outline.setSize({static_cast<unsigned int>(trimW + 2), static_cast<unsigned int>(barH + 2)});
		outline.setFillColor(SokuLib::DrawUtils::DxSokuColor{0, 0, 0, 0});
		outline.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 255, 255, 240});
		outline.draw();
	}

	if (g_macroEditorTrimBtnSprite.sprite.texture.hasTexture()) {
		g_macroEditorTrimBtnSprite.sprite.tint = (trimSelected || flashTrim)
			? SokuLib::DrawUtils::DxSokuColor{255, 250, 180, 255}
			: SokuLib::DrawUtils::DxSokuColor{230, 236, 250, 255};
		g_macroEditorTrimBtnSprite.sprite.setPosition({trimX + (trimW - g_macroEditorTrimBtnSprite.width) / 2, barY + 4});
		g_macroEditorTrimBtnSprite.sprite.draw();
	}

	// Filename input block
	SokuLib::DrawUtils::RectangleShape inputBox;
	inputBox.setPosition({boxX, barY});
	inputBox.setSize({static_cast<unsigned int>(boxW), static_cast<unsigned int>(barH)});
	if (typingHere) {
		inputBox.setFillColor(SokuLib::DrawUtils::DxSokuColor{42, 72, 132, 240});
		inputBox.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 240, 128, 255});
	} else if (inputSelected) {
		inputBox.setFillColor(SokuLib::DrawUtils::DxSokuColor{38, 62, 112, 235});
		inputBox.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 238, 128, 255});
	} else {
		inputBox.setFillColor(SokuLib::DrawUtils::DxSokuColor{16, 22, 38, 220});
		inputBox.setBorderColor(SokuLib::DrawUtils::DxSokuColor{130, 148, 185, 220});
	}
	inputBox.draw();

	if (inputSelected || typingHere) {
		SokuLib::DrawUtils::RectangleShape outline;
		outline.setPosition({boxX - 1, barY - 1});
		outline.setSize({static_cast<unsigned int>(boxW + 2), static_cast<unsigned int>(barH + 2)});
		outline.setFillColor(SokuLib::DrawUtils::DxSokuColor{0, 0, 0, 0});
		outline.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 255, 255, 240});
		outline.draw();
	}

	const std::string displayName = typingHere ? (g_macroEditorNewNameBuf + "_") : g_macroEditorNewNameBuf;
	if (!displayName.empty()) {
		if (displayName != g_macroEditorNameCached || !g_macroEditorNameSprite.sprite.texture.hasTexture()) {
			g_macroEditorNameSprite.sprite.texture.destroy();
			g_macroEditorNameSprite.width = 0;
			g_macroEditorNameCached = displayName;
			SokuLib::Vector2<int> nameReal{0, 0};
			if (createTextSprite(g_macroEditorNameSprite.sprite, displayName.c_str(), g_compactMenuFont, 168, 24, &nameReal)) {
				g_macroEditorNameSprite.width = (nameReal.x > 0 && nameReal.x < 168) ? nameReal.x : 40;
			}
		}
		if (g_macroEditorNameSprite.sprite.texture.hasTexture()) {
			g_macroEditorNameSprite.sprite.tint = typingHere
				? SokuLib::DrawUtils::DxSokuColor{255, 245, 160, 255}
				: SokuLib::DrawUtils::DxSokuColor{255, 255, 255, 255};
			g_macroEditorNameSprite.sprite.setPosition({boxX + 6, barY + 4});
			g_macroEditorNameSprite.sprite.draw();
		}
	} else if (g_macroEditorPlaceholderSprite.sprite.texture.hasTexture()) {
		g_macroEditorPlaceholderSprite.sprite.tint = SokuLib::DrawUtils::DxSokuColor{150, 162, 190, 200};
		g_macroEditorPlaceholderSprite.sprite.setPosition({boxX + 6, barY + 4});
		g_macroEditorPlaceholderSprite.sprite.draw();
	}

	// Confirm button
	SokuLib::DrawUtils::RectangleShape confirmBtn;
	confirmBtn.setPosition({btnX, barY});
	confirmBtn.setSize({static_cast<unsigned int>(btnW), static_cast<unsigned int>(barH)});
	if (flashSuccess) {
		confirmBtn.setFillColor(SokuLib::DrawUtils::DxSokuColor{36, 126, 68, 240});
		confirmBtn.setBorderColor(SokuLib::DrawUtils::DxSokuColor{150, 255, 175, 255});
	} else if (btnSelected) {
		confirmBtn.setFillColor(SokuLib::DrawUtils::DxSokuColor{64, 104, 178, 235});
		confirmBtn.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 238, 128, 255});
	} else {
		confirmBtn.setFillColor(SokuLib::DrawUtils::DxSokuColor{24, 34, 58, 220});
		confirmBtn.setBorderColor(SokuLib::DrawUtils::DxSokuColor{130, 148, 185, 220});
	}
	confirmBtn.draw();

	if (btnSelected) {
		SokuLib::DrawUtils::RectangleShape outline;
		outline.setPosition({btnX - 1, barY - 1});
		outline.setSize({static_cast<unsigned int>(btnW + 2), static_cast<unsigned int>(barH + 2)});
		outline.setFillColor(SokuLib::DrawUtils::DxSokuColor{0, 0, 0, 0});
		outline.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 255, 255, 240});
		outline.draw();
	}

	if (g_macroEditorConfirmBtnSprite.sprite.texture.hasTexture()) {
		g_macroEditorConfirmBtnSprite.sprite.tint = (btnSelected || flashSuccess)
			? SokuLib::DrawUtils::DxSokuColor{255, 250, 180, 255}
			: SokuLib::DrawUtils::DxSokuColor{230, 236, 250, 255};
		g_macroEditorConfirmBtnSprite.sprite.setPosition({btnX + (btnW - g_macroEditorConfirmBtnSprite.width) / 2, barY + 4});
		g_macroEditorConfirmBtnSprite.sprite.draw();
	}

	// Hint line
	const bool capturingPressHere = (isActivePage && g_macroEditorCellCaptureMode == MacroCellCaptureMode::Press);
	if (typingHere && g_macroEditorTypingHintSprite.texture.hasTexture()) {
		g_macroEditorTypingHintSprite.setPosition({g_macroEditorTypingHintBaseX + dx, 422 + dy});
		g_macroEditorTypingHintSprite.draw();
	} else if (capturingPressHere && g_macroEditorCellPressHintSprite.texture.hasTexture()) {
		g_macroEditorCellPressHintSprite.setPosition({g_macroEditorCellPressHintBaseX + dx, 422 + dy});
		g_macroEditorCellPressHintSprite.draw();
	} else if (g_macroEditorHintSprite.texture.hasTexture()) {
		g_macroEditorHintSprite.setPosition({g_macroEditorHintBaseX + dx, 422 + dy});
		g_macroEditorHintSprite.draw();
	}

	// Bottom detail bar: live chord preview during capture, or simultaneous input breakdown (e.g., -> + A)
	if (isActivePage && g_macroEditorRow >= 0 && g_macroEditorRow < kMacroEditorRows) {
		const size_t selFrameIdx = pageBaseFrame + static_cast<size_t>(g_macroEditorRow * kMacroEditorCols + g_macroEditorCol);
		std::vector<MacroEditorEvent> detailEvs;
		bool showDetail = false;
		if (g_macroEditorCellCaptureMode != MacroCellCaptureMode::None && g_macroCellHasAnyCaptured) {
			if (g_macroCellCapturedH != 0 || g_macroCellCapturedV != 0) {
				const int dir = 5 + g_macroCellCapturedH - 3 * g_macroCellCapturedV;
				if (dir >= 1 && dir <= 9 && dir != 5)
					detailEvs.push_back({true, dir, -1});
			}
			for (int b = 0; b < kKeyLogButtonCount; ++b) {
				if ((g_macroCellCapturedBtns & (1u << b)) != 0)
					detailEvs.push_back({true, 0, b});
			}
			showDetail = !detailEvs.empty();
		} else if (selFrameIdx < g_macroEditorCells.size() && g_macroEditorCells[selFrameIdx].events.size() >= 2) {
			detailEvs = g_macroEditorCells[selFrameIdx].events;
			showDetail = true;
		}
		if (showDetail) {
			const auto &evs = detailEvs;
			constexpr int detailYBase = 446;
			constexpr int detailH = 24;
			constexpr int iconSlotW = 18;
			constexpr int plusSlotW = 12;
			const int evCount = static_cast<int>(evs.size());
			const int pillW = 12 + evCount * iconSlotW + (evCount - 1) * plusSlotW + 12;
			const int pillX = (static_cast<int>(kScreenWidth) - pillW) / 2 + dx;
			const int detailY = detailYBase + dy;

			SokuLib::DrawUtils::RectangleShape pill;
			pill.setPosition({pillX, detailY});
			pill.setSize({static_cast<unsigned int>(pillW), static_cast<unsigned int>(detailH)});
			pill.setFillColor(SokuLib::DrawUtils::DxSokuColor{14, 20, 36, 235});
			pill.setBorderColor(capturingPressHere
				? SokuLib::DrawUtils::DxSokuColor{140, 250, 255, 235}
				: SokuLib::DrawUtils::DxSokuColor{225, 208, 128, 235});
			pill.draw();

			int curX = pillX + 12;

			for (int i = 0; i < evCount; ++i) {
				if (i > 0) {
					if (g_macroEditorPlusSprite.sprite.texture.hasTexture()) {
						const int px = curX + (plusSlotW - g_macroEditorPlusSprite.width) / 2;
						g_macroEditorPlusSprite.sprite.tint = SokuLib::DrawUtils::DxSokuColor{240, 244, 255, 255};
						g_macroEditorPlusSprite.sprite.setPosition({px, detailY + 5});
						g_macroEditorPlusSprite.sprite.draw();
					}
					curX += plusSlotW;
				}
				const auto &ev = evs[static_cast<size_t>(i)];
				const float icx = static_cast<float>(curX + iconSlotW / 2);
				const float icy = static_cast<float>(detailY + detailH / 2);
				if (ev.dir >= 1 && ev.dir <= 9) {
					drawMacroEditorDirIcon(icx, icy, ev.dir, ev.pressed, 1.0f);
				} else if (ev.btn >= 0 && ev.btn < kKeyLogButtonCount) {
					drawMacroEditorBtnIcon(icx, icy, ev.btn, ev.pressed, 7.5f);
				}
				curX += iconSlotW;
			}
		}
	}
}

int renderPage(PracticeMenu *This, int pageIdx, float offsetX)
{
	if (pageIdx == 0) {
		if (offsetX == 0.0f)
			return (This->*ogPracticeMenuOnRender)();

		g_practiceOffsetX = offsetX;
		g_translatingPracticeMenu = true;
		const int ret = (This->*ogPracticeMenuOnRender)();
		g_translatingPracticeMenu = false;
		g_practiceOffsetX = 0.0f;
		return ret;
	}

	renderTestPage(pageIdx - 1, offsetX);
	return 0;
}

int __fastcall PracticeMenu_OnProcess(PracticeMenu *This)
{
	if (SokuLib::mainMode != SokuLib::BATTLE_MODE_PRACTICE)
		return (This->*ogPracticeMenuOnProcess)();

	if (isMenuFadingOut(This))
		return (This->*ogPracticeMenuOnProcess)();

	ensurePracticeMenuCursorRestored(This);

	const bool bsDown = isRawKeyDown(0x0E);  // DIK_BACK
	const bool delDown = isRawKeyDown(0xD3); // DIK_DELETE
	const bool bsOrDelRising = (bsDown && !g_menuBsPrevDown) || (delDown && !g_menuDelPrevDown);
	g_menuBsPrevDown = bsDown;
	g_menuDelPrevDown = delDown;

	const bool pageLeftRawDown = isKeyBindDown(g_configBinds[kBindSlotPageLeft]);
	const bool pageRightRawDown = isKeyBindDown(g_configBinds[kBindSlotPageRight]);
	const bool pageLeftRawRising = pageLeftRawDown && !g_configBindPrevDown[kBindSlotPageLeft];
	const bool pageRightRawRising = pageRightRawDown && !g_configBindPrevDown[kBindSlotPageRight];
	g_configBindPrevDown[kBindSlotPageLeft] = pageLeftRawDown;
	g_configBindPrevDown[kBindSlotPageRight] = pageRightRawDown;

	if (g_isAnimating) {
		++g_slideFrame;
		if (g_slideFrame >= kSlideDurationFrames) {
			g_currentPage = g_targetPage;
			g_isAnimating = false;
			g_slideFrame = 0;
		}
		return 1;
	}

	if (g_macroEditorAnimating) {
		++g_macroEditorSlideFrame;
		if (g_macroEditorSlideFrame >= kSlideDurationFrames) {
			g_inMacroEditor = g_macroEditorTargetOpen;
			g_macroEditorAnimating = false;
			g_macroEditorSlideFrame = 0;
		}
		return 1;
	}

	if (g_macroEditorHAnimating) {
		++g_macroEditorHSlideFrame;
		if (g_macroEditorHSlideFrame >= kSlideDurationFrames) {
			g_macroEditorPage = g_macroEditorTargetPage;
			g_macroEditorHAnimating = false;
			g_macroEditorHSlideFrame = 0;
		}
		return 1;
	}

	if (g_macroEditorCreateFlashFrames > 0)
		--g_macroEditorCreateFlashFrames;
	if (g_macroEditorTrimFlashFrames > 0)
		--g_macroEditorTrimFlashFrames;

	if (g_bindingCaptureSlot >= 0) {
		processKeyBindCapture();
		return 1;
	}

	if (g_numInputCaptureSlot >= 0) {
		processNumInputCapture();
		return 1;
	}

	if (g_inMacroEditor && g_macroEditorTypingName) {
		processMacroNameCapture();
		return 1;
	}

	const auto &profileInput = updatePracticeProfileInput();

	if (g_inMacroEditor && g_macroEditorCellCaptureMode != MacroCellCaptureMode::None) {
		processMacroCellInputCapture();
		return 1;
	}

	const auto &input = getActiveMenuInput();

	auto isConfigBindTriggered = [&](int slot, bool rawRising) -> bool {
		const auto &bind = g_configBinds[slot];
		if (bind.device == BindDevice::GameButton) {
			switch (bind.code) {
			case 1: return input.a == 1 || profileInput.a == 1;
			case 2: return input.b == 1 || profileInput.b == 1;
			case 3: return input.c == 1 || profileInput.c == 1;
			case 4: return input.d == 1 || profileInput.d == 1;
			case 5: return input.changeCard == 1 || profileInput.changeCard == 1;
			case 6: return input.spellcard == 1 || profileInput.spellcard == 1;
			default: return false;
			}
		}
		return rawRising;
	};

	if (g_inMacroEditor) {
		if (isConfigBindTriggered(kBindSlotPageRight, pageRightRawRising)) {
			startMacroEditorPageSlide(1);
			return 1;
		}
		if (isConfigBindTriggered(kBindSlotPageLeft, pageLeftRawRising)) {
			startMacroEditorPageSlide(-1);
			return 1;
		}

		int vRow = g_macroEditorRow + 1; // 0 = Title, 1..kMacroEditorRows = Grid, kMacroEditorRows+1 = Bottom bar
		if (stepMenuAxis(input.verticalAxis, vRow, kMacroEditorRows + 2)) {
			g_macroEditorRow = vRow - 1;
			SokuLib::playSEWaveBuffer(0x27);
			return 1;
		}

		if (input.verticalAxis == 0) {
			if (g_macroEditorRow == -1) {
				if (input.horizontalAxis == 1 || input.horizontalAxis == -1) {
					startMacroEditorPageSlide(input.horizontalAxis);
					return 1;
				}
			} else if (g_macroEditorRow >= 0 && g_macroEditorRow < kMacroEditorRows) {
				if (stepMenuAxis(input.horizontalAxis, g_macroEditorCol, kMacroEditorCols)) {
					SokuLib::playSEWaveBuffer(0x27);
					return 1;
				}
			} else if (g_macroEditorRow == kMacroEditorRows) {
				if (stepMenuAxis(input.horizontalAxis, g_macroEditorBottomCol, 3)) {
					SokuLib::playSEWaveBuffer(0x27);
					return 1;
				}
			}
		}

		if (g_macroEditorRow >= 0 && g_macroEditorRow < kMacroEditorRows) {
			if (input.a == 1 || SokuLib::checkKeyOneshot(0x2C, false, false, false)) {
				beginMacroCellInputCapture(MacroCellCaptureMode::Press);
				return 1;
			}
			if (bsOrDelRising) {
				const size_t frameIdx = static_cast<size_t>(
					g_macroEditorPage * (kMacroEditorCols * kMacroEditorRows) +
					g_macroEditorRow * kMacroEditorCols +
					g_macroEditorCol);
				clearMacroEditorCell(frameIdx);
				return 1;
			}
		} else if (g_macroEditorRow == kMacroEditorRows) {
			if (input.a == 1 || SokuLib::checkKeyOneshot(0x2C, false, false, false)) {
				if (g_macroEditorBottomCol == 0) {
					trimMacroEditorLeadingEmptyFrames();
				} else if (g_macroEditorBottomCol == 1) {
					beginMacroNameCapture();
				} else {
					createNewMacroFileInCurrentDir();
				}
				return 1;
			}
			if (g_macroEditorBottomCol == 1 && bsOrDelRising && !g_macroEditorNewNameBuf.empty()) {
				g_macroEditorNewNameBuf.clear();
				SokuLib::playSEWaveBuffer(0x29);
				return 1;
			}
		}

		if (input.b == 1 || SokuLib::checkKeyOneshot(1, false, false, false)) {
			exitMacroEditor();
			return 1;
		}
		return 1;
	}

	if (isConfigBindTriggered(kBindSlotPageRight, pageRightRawRising)) {
		startPageSlide(1);
		return 1;
	}
	if (isConfigBindTriggered(kBindSlotPageLeft, pageLeftRawRising)) {
		startPageSlide(-1);
		return 1;
	}

	if (g_currentPage >= 1 && g_currentPage < kPageCount) {
		const int testPageIdx = g_currentPage - 1;
		const auto &specPage = getTestPageSpec(testPageIdx);
		auto &page = getTestPageState(testPageIdx);
		const int itemCount = specPage.itemCount;
		const int totalRows = itemCount + 1;
		if (page.selectedRow < 0 || page.selectedRow >= totalRows)
			page.selectedRow = 0;

		// Up / Down moves cursor across row 0 (Title) and rows 1..itemCount
		const bool movedVertical = stepMenuAxis(input.verticalAxis, page.selectedRow, totalRows);
		if (movedVertical) {
			SokuLib::playSEWaveBuffer(0x27);
			return 1;
		}

		// Left / Right: on row 0 switches to adjacent page;
		// on rows 1..itemCount changes the selected item's value according to its spec.
		if (input.verticalAxis == 0) {
			if (page.selectedRow == 0) {
				if (input.horizontalAxis == 1 || input.horizontalAxis == -1) {
					startPageSlide(input.horizontalAxis);
					return 1;
				}
			} else {
				const int itemIdx = page.selectedRow - 1;
				const auto &itemSpec = specPage.items[itemIdx];
				if (itemSpec.isCheckOnly) {
					if (input.horizontalAxis == 1 || input.horizontalAxis == -1) {
						page.checked[itemIdx] = !page.checked[itemIdx];
						if (testPageIdx == kTestPageIdxSettings &&
							itemIdx >= kSettingsFrameAdvHitIdx && itemIdx <= kSettingsFrameAdvWakeupStartIdx) {
							pruneDisabledFrameAdvHistory();
						}
						SokuLib::playSEWaveBuffer(0x28);
						return 1;
					}
				} else if (itemSpec.macroFolderPlayer >= 0) {
					const int slot = (itemSpec.macroFolderPlayer < kMacroFolderSlotCount) ? itemSpec.macroFolderPlayer : 0;
					if (g_macroFolders[slot].empty())
						refreshMacroFolderListForSlot(slot);
					const int folderCount = static_cast<int>(g_macroFolders[slot].size());
					if (folderCount > 0 && stepMenuAxis(input.horizontalAxis, g_macroFolderIdx[slot], folderCount)) {
						g_selectedMacroFolderW[slot] = g_macroFolders[slot][static_cast<size_t>(g_macroFolderIdx[slot])].folderNameW;
						if (slot == kMacroFolderSlot1P || slot == kMacroFolderSlot2P)
							refreshActiveMacroFileListForPlayer(slot);
						SokuLib::playSEWaveBuffer(0x27);
						return 1;
					}
				} else if (itemSpec.macroFilePlayer >= 0) {
					const int pIdx = (itemSpec.macroFilePlayer == 1) ? 1 : 0;
					refreshActiveMacroFileListForPlayer(pIdx);
					const int fileCount = static_cast<int>(g_activeMacroFiles[pIdx].size());
					if (fileCount > 0 && stepMenuAxis(input.horizontalAxis, g_activeMacroFileIdx[pIdx], fileCount)) {
						g_selectedActiveMacroFileW[pIdx] = g_activeMacroFiles[pIdx][static_cast<size_t>(g_activeMacroFileIdx[pIdx])].fileNameW;
						SokuLib::playSEWaveBuffer(0x27);
						return 1;
					}
				} else if (itemSpec.numInputSlot >= 0 && isHpNumInputSlot(itemSpec.numInputSlot)) {
					int hpVal = getNumInputValue(itemSpec.numInputSlot);
					if (stepHpAxis(input.horizontalAxis, hpVal)) {
						setNumInputValue(itemSpec.numInputSlot, hpVal);
						SokuLib::playSEWaveBuffer(0x27);
						return 1;
					}
				} else if (itemSpec.numInputSlot >= 0 && isGuardTimeNumInputSlot(itemSpec.numInputSlot)) {
					int guardFrames = getNumInputValue(itemSpec.numInputSlot);
					if (stepGuardTimeAxis(input.horizontalAxis, guardFrames)) {
						setNumInputValue(itemSpec.numInputSlot, guardFrames);
						SokuLib::playSEWaveBuffer(0x27);
						return 1;
					}
				} else if (!itemSpec.isKeyBind && itemSpec.numInputSlot < 0) {
					const int optCount = itemSpec.count();
					if (stepMenuAxis(input.horizontalAxis, page.values[itemIdx], optCount)) {
						if (testPageIdx == 1 || testPageIdx == 2)
							g_charBuffDirty[testPageIdx - 1] = true;
						if (testPageIdx == kTestPageIdxSettings && itemIdx == kSettingsShowFrameAdvIdx) {
							if (isShowFrameAdvantageOnceMode() || !isShowFrameAdvantageEnabled())
								resetFrameAdvTracker(true);
						}
						if (testPageIdx == kTestPageIdxSettings && itemIdx == kSettingsSpellFrameAdvIdx) {
							if (!isSpellFrameAdvEnabled()) {
								g_frameAdv.spellInUse[0] = g_frameAdv.spellInUse[1] = false;
								g_frameAdv.spellActionId[0] = g_frameAdv.spellActionId[1] = SokuLib::ACTION_IDLE;
								g_frameAdv.spellLocked[0] = g_frameAdv.spellLocked[1] = false;
								g_frameAdv.spellEndFrame[0] = g_frameAdv.spellEndFrame[1] = 0;
								if (!isShowFrameAdvantageEnabled())
									resetFrameAdvTracker(true);
							}
						}
						if (testPageIdx == kTestPageIdxSettings && itemIdx == kSettingsShowKeyLogIdx) {
							if (!isShowKeyLogEnabled())
								resetKeyLogTracker();
						}
						SokuLib::playSEWaveBuffer(0x27);
						return 1;
					}
				}
			}
		}

		// Z key (DIK_Z = 0x2C) or Button 1 (input.a):
		// - on keybind items: start key/button capture (Backspace/Delete clears)
		// - on checkbox items: toggle checkbox
		if (page.selectedRow > 0) {
			const int itemIdx = page.selectedRow - 1;
			const auto &itemSpec = specPage.items[itemIdx];
			if (itemSpec.isKeyBind) {
				const int bindSlot = (itemIdx >= 0 && itemIdx < kConfigBindCount) ? itemIdx : 0;
				if (input.a == 1 || SokuLib::checkKeyOneshot(0x2C, false, false, false)) {
					beginKeyBindCapture(bindSlot);
					SokuLib::playSEWaveBuffer(0x28);
					return 1;
				}
				if (bsOrDelRising) {
					g_configBinds[bindSlot] = KeyBind{};
					saveConfigBind(bindSlot);
					g_configBindPrevDown[bindSlot] = false;
					SokuLib::playSEWaveBuffer(0x29);
					return 1;
				}
			} else if (itemSpec.macroFolderPlayer >= 0) {
				const int slot = (itemSpec.macroFolderPlayer < kMacroFolderSlotCount) ? itemSpec.macroFolderPlayer : 0;
				if (bsOrDelRising) {
					g_macroFolderIdx[slot] = 0;
					g_selectedMacroFolderW[slot].clear();
					if (slot == kMacroFolderSlot1P || slot == kMacroFolderSlot2P)
						refreshActiveMacroFileListForPlayer(slot);
					SokuLib::playSEWaveBuffer(0x29);
					return 1;
				}
			} else if (itemSpec.macroFilePlayer >= 0) {
				const int pIdx = (itemSpec.macroFilePlayer == 1) ? 1 : 0;
				if (input.a == 1 || SokuLib::checkKeyOneshot(0x2C, false, false, false)) {
					refreshActiveMacroFileListForPlayer(pIdx);
					if (!g_selectedActiveMacroFileW[pIdx].empty()) {
						enterMacroEditor(pIdx);
						return 1;
					}
					SokuLib::playSEWaveBuffer(0x29);
					return 1;
				}
				if (bsOrDelRising) {
					g_activeMacroFileIdx[pIdx] = 0;
					g_selectedActiveMacroFileW[pIdx].clear();
					SokuLib::playSEWaveBuffer(0x29);
					return 1;
				}
			} else if (itemSpec.numInputSlot >= 0) {
				const int numSlot = (itemSpec.numInputSlot < kNumInputSlotCount) ? itemSpec.numInputSlot : 0;
				if (input.a == 1 || SokuLib::checkKeyOneshot(0x2C, false, false, false)) {
					beginNumInputCapture(numSlot);
					SokuLib::playSEWaveBuffer(0x28);
					return 1;
				}
				if (bsOrDelRising) {
					resetNumInputValueToDefault(numSlot);
					SokuLib::playSEWaveBuffer(0x29);
					return 1;
				}
			} else if (itemSpec.hasCheckbox &&
				(input.a == 1 || SokuLib::checkKeyOneshot(0x2C, false, false, false))) {
				if (itemSpec.radioGroup >= 0) {
					for (int j = 0; j < itemCount; ++j) {
						if (specPage.items[j].radioGroup == itemSpec.radioGroup)
							page.checked[j] = (j == itemIdx);
					}
				} else {
					page.checked[itemIdx] = !page.checked[itemIdx];
				}
				if (testPageIdx == kTestPageIdxSettings &&
					itemIdx >= kSettingsFrameAdvHitIdx && itemIdx <= kSettingsFrameAdvWakeupStartIdx) {
					pruneDisabledFrameAdvHistory();
				}
				SokuLib::playSEWaveBuffer(0x28);
				return 1;
			}
		}

		if (input.b == 1 || SokuLib::checkKeyOneshot(1, false, false, false)) {
			SokuLib::playSEWaveBuffer(0x29);
			return 0;
		}
		return 1;
	}

	// Page 0 (normal Practice menu):
	// Allow horizontal page switching on rows without horizontal options (0: Resume, 8: Char Select, 9: Title),
	// or on any row if SwitchOnAnyRow=1 in PracticeHard.ini.
	const int row = getPracticeCursorRow(This);
	const bool canSwitchHere = g_switchOnAnyRow || row == 0 || row == 8 || row == 9;
	if (canSwitchHere && input.verticalAxis == 0 && (input.horizontalAxis == 1 || input.horizontalAxis == -1)) {
		startPageSlide(input.horizontalAxis);
		return 1;
	}

	return (This->*ogPracticeMenuOnProcess)();
}

int __fastcall PracticeMenu_OnRender(PracticeMenu *This)
{
	if (SokuLib::mainMode != SokuLib::BATTLE_MODE_PRACTICE)
		return (This->*ogPracticeMenuOnRender)();

	if (!isMenuFadingOut(This))
		ensurePracticeMenuCursorRestored(This);

	ensureDrawPrimitiveHooked();

	if (g_macroEditorAnimating) {
		const float t = static_cast<float>(g_macroEditorSlideFrame) / static_cast<float>(kSlideDurationFrames);
		const float inv = 1.0f - t;
		const float ease = 1.0f - inv * inv * inv;
		if (g_macroEditorTargetOpen) {
			const float macroOutY = -kScreenHeight * ease;
			const float editorInY = kScreenHeight * (1.0f - ease);
			renderTestPage(kTestPageIdxMacro, 0.0f, macroOutY);
			renderMacroEditorPage(g_macroEditorPage, 0.0f, editorInY);
		} else {
			const float editorOutY = kScreenHeight * ease;
			const float macroInY = -kScreenHeight * (1.0f - ease);
			renderTestPage(kTestPageIdxMacro, 0.0f, macroInY);
			renderMacroEditorPage(g_macroEditorPage, 0.0f, editorOutY);
		}
		return 1;
	}

	if (g_inMacroEditor) {
		if (g_macroEditorHAnimating) {
			const float t = static_cast<float>(g_macroEditorHSlideFrame) / static_cast<float>(kSlideDurationFrames);
			const float inv = 1.0f - t;
			const float ease = 1.0f - inv * inv * inv;
			const float outOffsetX = -static_cast<float>(g_macroEditorHSlideDir) * kScreenWidth * ease;
			const float inOffsetX = static_cast<float>(g_macroEditorHSlideDir) * kScreenWidth * (1.0f - ease);
			renderMacroEditorPage(g_macroEditorPage, outOffsetX, 0.0f);
			renderMacroEditorPage(g_macroEditorTargetPage, inOffsetX, 0.0f);
			return 1;
		}
		renderMacroEditorPage(g_macroEditorPage, 0.0f, 0.0f);
		return 1;
	}

	if (!g_isAnimating)
		return renderPage(This, g_currentPage, 0.0f);

	const float t = static_cast<float>(g_slideFrame) / static_cast<float>(kSlideDurationFrames);
	const float inv = 1.0f - t;
	const float ease = 1.0f - inv * inv * inv;

	const float outOffsetX = -static_cast<float>(g_slideDir) * kScreenWidth * ease;
	const float inOffsetX = static_cast<float>(g_slideDir) * kScreenWidth * (1.0f - ease);

	const int ret = renderPage(This, g_currentPage, outOffsetX);
	const int retIn = renderPage(This, g_targetPage, inOffsetX);
	return (g_targetPage == 0) ? retIn : ret;
}

PracticeMenu *__fastcall PracticeMenu_OnDestruct(PracticeMenu *This, int, unsigned char param)
{
	if (SokuLib::mainMode == SokuLib::BATTLE_MODE_PRACTICE && This) {
		if (isMenuFadingOut(This)) {
			g_lastPracticeMenuRow = 0;
		} else {
			const int row = getPracticeCursorRow(This);
			g_lastPracticeMenuRow = (row >= 0 && row <= 7) ? row : 0;
		}
	}
	g_bindingCaptureSlot = -1;
	g_numInputCaptureSlot = -1;
	g_numInputBuffer.clear();
	g_menuBsPrevDown = isRawKeyDown(0x0E);
	g_menuDelPrevDown = isRawKeyDown(0xD3);
	for (int i = 0; i < kConfigBindCount; ++i)
		g_configBindPrevDown[i] = isKeyBindDown(g_configBinds[i]);
	g_frameStepPaused = false;
	g_lastPracticeMenuPtr = nullptr;
	g_macroProfileProbeInit = false;
	unloadAssets();
	resetTransientSlideState();
	g_airTechRolled = false;
	g_airTechDelayRemaining = 0;
	g_groundTechRolled = false;
	resetGuardReversalState();
	resetPostGuardReversalState();
	resetPostAirGuardReversalState();
	resetPostBeReversalState();
	resetWakeupReversalState();
	resetPostHitReversalState();
	g_timedGuardFrames = 0;
	resetChickenGuardState();
	g_backWalkApplied = false;
	g_autoJumpApplied = false;
	g_postGuardCleanupNextFrame = false;
	resetFrameAdvTracker(!isShowFrameAdvantageEnabled());
	stopMacroPlayback();
	stop1PMacroPlayback();
	return (This->*ogPracticeMenuOnDestruct)(param);
}

bool isActivePracticeBattle();

bool isCharGuardAction(SokuLib::Action action)
{
	return (action >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
	        action <= SokuLib::ACTION_WRONGBLOCK_LOW_HUGE_BLOCKSTUN) ||
	       action == SokuLib::ACTION_GROUND_CRUSHED ||
	       action == SokuLib::ACTION_AIR_CRUSHED;
}

bool isCharWakeupAction(SokuLib::Action action)
{
	return action == SokuLib::ACTION_FORWARD_TECH ||
	       action == SokuLib::ACTION_BACKWARD_TECH ||
	       action == SokuLib::ACTION_NEUTRAL_TECH ||
	       action == SokuLib::ACTION_FORWARD_AIRTECH ||
	       action == SokuLib::ACTION_BACKWARD_AIRTECH;
}

bool isCharHitAction(SokuLib::Action action)
{
	return action >= SokuLib::ACTION_STAND_GROUND_HIT_SMALL_HITSTUN && action <= 142;
}

bool isGroundHitstunAction(SokuLib::Action action)
{
	return action >= SokuLib::ACTION_STAND_GROUND_HIT_SMALL_HITSTUN &&
	       action < SokuLib::ACTION_AIR_HIT_SMALL_HITSTUN;
}

bool isCharGuardCancelAction(SokuLib::Action action)
{
	return (action >= SokuLib::ACTION_BE2 && action <= SokuLib::ACTION_jBE6) ||
	       action == SokuLib::ACTION_HANGEKI;
}

CharStunState getCharStunState(SokuLib::Action action)
{
	if (isCharGuardAction(action))
		return CharStunState::Guard;
	if (isCharWakeupAction(action))
		return CharStunState::Wakeup;
	if (isCharHitAction(action))
		return CharStunState::Hit;
	return CharStunState::None;
}

FrameAdvKind stunToFrameAdvKind(CharStunState stun)
{
	switch (stun) {
	case CharStunState::Hit:    return FrameAdvKind::Hit;
	case CharStunState::Guard:  return FrameAdvKind::Guard;
	case CharStunState::Wakeup: return FrameAdvKind::Wakeup;
	default:                    return FrameAdvKind::None;
	}
}

bool isCharSpellcardAction(SokuLib::Action action)
{
	return (action >= SokuLib::ACTION_USING_SC_ID_200 && action < SokuLib::ACTION_SKILL_CARD) ||
	       (action >= 700 && action < 800);
}

void notifySpellcardUsed(const SokuLib::CharacterManager *chr)
{
	if (!chr || !isShowFrameAdvantageEnabled() || !isSpellFrameAdvEnabled())
		return;
	auto *battleMgr = *reinterpret_cast<SokuLib::BattleManager **>(SokuLib::ADDR_BATTLE_MANAGER);
	if (!battleMgr)
		return;
	int idx = -1;
	if (chr == &battleMgr->leftCharacterManager)
		idx = 0;
	else if (chr == &battleMgr->rightCharacterManager)
		idx = 1;
	if (idx < 0)
		return;
	g_frameAdv.spellInUse[idx] = true;
	g_frameAdv.spellActionId[idx] = chr->objectBase.action;
	g_frameAdv.spellLocked[idx] = false;
	g_frameAdv.spellEndFrame[idx] = 0;
}

bool isCharDashHjFlyAction(SokuLib::Action action)
{
	return (action >= SokuLib::ACTION_FORWARD_DASH && action <= SokuLib::ACTION_GROUNDDASH_RECOVERY) ||
	       (action >= SokuLib::ACTION_LILYPAD_FORWARD_DASH && action <= SokuLib::ACTION_FORWARD_HIGH_JUMP_FROM_GROUND_DASH) ||
	       action == SokuLib::ACTION_FLY ||
	       action == SokuLib::ACTION_SUWAKO_j2D ||
	       action == SokuLib::ACTION_SUWAKO_j1D_j3D;
}

bool isCharNeutralActionable(const SokuLib::CharacterManager &chr)
{
	if (chr.objectBase.hitstop != 0)
		return false;
	const auto action = chr.objectBase.action;
	if (action <= SokuLib::ACTION_LANDING)
		return true;
	if (!isCountMoveInFrameAdvEnabled() && isCharDashHjFlyAction(action))
		return true;
	return false;
}

void updateFrameAdvantageTracker(SokuLib::BattleManager *mgr)
{
	const bool showGeneral = isShowFrameAdvantageEnabled();
	const bool spellMode = isSpellFrameAdvEnabled();
	if (!mgr || !isActivePracticeBattle() || !showGeneral)
		return;

	const unsigned curFrame = mgr->frameCount;
	if (curFrame <= 1 || (g_frameAdv.hasLastBattleFrame && curFrame < g_frameAdv.lastBattleFrame)) {
		resetFrameAdvTracker(true);
	}
	if (g_frameAdv.hasLastBattleFrame && curFrame == g_frameAdv.lastBattleFrame)
		return;
	g_frameAdv.lastBattleFrame = curFrame;
	g_frameAdv.hasLastBattleFrame = true;

	for (auto &entry : g_frameAdv.history) {
		if (entry.flashFrames > 0)
			--entry.flashFrames;
	}

	const auto &p1 = mgr->leftCharacterManager;
	const auto &p2 = mgr->rightCharacterManager;

	const auto act1 = p1.objectBase.action;
	const auto act2 = p2.objectBase.action;
	const CharStunState stun1 = getCharStunState(act1);
	const CharStunState stun2 = getCharStunState(act2);

	// Track guard gap frames (frames spent out of blockstun between two guarded hits) for both players
	{
		auto isBlockingAction = [](SokuLib::Action a) -> bool {
			return (a >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
			        a <= SokuLib::ACTION_WRONGBLOCK_LOW_HUGE_BLOCKSTUN);
		};
		const SokuLib::CharacterManager *chrs[2] = {&p1, &p2};
		const SokuLib::Action acts[2] = {act1, act2};
		for (int i = 0; i < 2; ++i) {
			const bool blocking = isBlockingAction(acts[i]);
			if (blocking) {
				if (g_frameAdv.guardGapCounting[i] && g_frameAdv.guardGapFrames[i] > 0) {
					if (isFrameAdvKindEnabled(FrameAdvKind::GuardGap)) {
						bool allowEmit = true;
						if (isShowFrameAdvantageOnceMode()) {
							const size_t kIdx = static_cast<size_t>(FrameAdvKind::GuardGap);
							if (kIdx < g_frameAdv.recordedOnce.size()) {
								if (g_frameAdv.recordedOnce[kIdx])
									allowEmit = false;
								else
									g_frameAdv.recordedOnce[kIdx] = true;
							}
						}
						if (allowEmit)
							pushFrameAdvHistory(FrameAdvKind::GuardGap, g_frameAdv.guardGapFrames[i]);
					}
				}
				g_frameAdv.guardGapCounting[i] = false;
				g_frameAdv.guardGapFrames[i] = 0;
				g_frameAdv.guardGapPrevBlocking[i] = true;
			} else {
				const bool aborted =
					isCharGuardCancelAction(acts[i]) ||
					isCharHitAction(acts[i]) ||
					isCharWakeupAction(acts[i]) ||
					acts[i] == SokuLib::ACTION_GROUND_CRUSHED ||
					acts[i] == SokuLib::ACTION_AIR_CRUSHED;
				if (aborted) {
					g_frameAdv.guardGapCounting[i] = false;
					g_frameAdv.guardGapFrames[i] = 0;
				} else {
					const auto *opp = chrs[i]->objectBase.opponent;
					const bool frozen = (chrs[i]->objectBase.hitstop > 0) || (opp != nullptr && opp->timeStop > 0);
					if (g_frameAdv.guardGapPrevBlocking[i]) {
						g_frameAdv.guardGapCounting[i] = true;
						g_frameAdv.guardGapFrames[i] = frozen ? 0 : 1;
					} else if (g_frameAdv.guardGapCounting[i]) {
						if (!frozen)
							++g_frameAdv.guardGapFrames[i];
						if (g_frameAdv.guardGapFrames[i] > 60) {
							g_frameAdv.guardGapCounting[i] = false;
							g_frameAdv.guardGapFrames[i] = 0;
						}
					}
				}
				g_frameAdv.guardGapPrevBlocking[i] = false;
			}
		}
	}

	if (!spellMode) {
		g_frameAdv.spellInUse[0] = g_frameAdv.spellInUse[1] = false;
		g_frameAdv.spellActionId[0] = g_frameAdv.spellActionId[1] = SokuLib::ACTION_IDLE;
		g_frameAdv.spellLocked[0] = g_frameAdv.spellLocked[1] = false;
		g_frameAdv.spellEndFrame[0] = g_frameAdv.spellEndFrame[1] = 0;
	} else {
		const SokuLib::CharacterManager *chrs[2] = {&p1, &p2};
		const CharStunState stuns[2] = {stun1, stun2};
		for (int i = 0; i < 2; ++i) {
			const auto act = chrs[i]->objectBase.action;
			const bool inSpell = isCharSpellcardAction(act);
			if (stuns[i] != CharStunState::None) {
				// Caster was hit/guarded/knocked down: abort spell lock
				g_frameAdv.spellInUse[i] = false;
				g_frameAdv.spellActionId[i] = SokuLib::ACTION_IDLE;
				g_frameAdv.spellLocked[i] = false;
				g_frameAdv.spellEndFrame[i] = 0;
			} else if (inSpell) {
				g_frameAdv.spellInUse[i] = true;
				g_frameAdv.spellActionId[i] = act;
				g_frameAdv.spellLocked[i] = false;
				g_frameAdv.spellEndFrame[i] = 0;
			} else if (g_frameAdv.spellInUse[i]) {
				if (g_frameAdv.spellActionId[i] <= SokuLib::ACTION_LANDING && act > SokuLib::ACTION_LANDING) {
					// Capture custom non-600 spell action id right after consumeCards
					g_frameAdv.spellActionId[i] = act;
				} else if (act != g_frameAdv.spellActionId[i] && chrs[i]->objectBase.hitstop == 0) {
					// Spellcard recovery ended: freeze caster's ready frame here regardless of any subsequent actions
					g_frameAdv.spellInUse[i] = false;
					g_frameAdv.spellActionId[i] = SokuLib::ACTION_IDLE;
					g_frameAdv.spellLocked[i] = true;
					g_frameAdv.spellEndFrame[i] = curFrame;
				}
			}
			// Clear stale lock if no opponent stun occurred within 10 seconds
			if (g_frameAdv.spellLocked[i] && !g_frameAdv.tracking &&
				curFrame > g_frameAdv.spellEndFrame[i] &&
				(curFrame - g_frameAdv.spellEndFrame[i]) > 600) {
				g_frameAdv.spellLocked[i] = false;
				g_frameAdv.spellEndFrame[i] = 0;
			}
		}
	}

	const bool p1Neutral = isCharNeutralActionable(p1);
	const bool p2Neutral = isCharNeutralActionable(p2);

	auto emitResult = [&](FrameAdvKind kind, int frames) {
		if (!isFrameAdvKindEnabled(kind))
			return;
		if (!showGeneral && !g_frameAdv.trackingFromSpell)
			return;
		if (isShowFrameAdvantageOnceMode()) {
			const size_t kIdx = static_cast<size_t>(kind);
			if (kIdx < g_frameAdv.recordedOnce.size()) {
				if (g_frameAdv.recordedOnce[kIdx])
					return;
				g_frameAdv.recordedOnce[kIdx] = true;
			}
		}
		pushFrameAdvHistory(kind, frames);
	};

	auto beginTracking = [&](int defenderIdx, CharStunState stun, bool atkNeutral) {
		const int atkIdx = 1 - defenderIdx;
		const bool atkLocked = g_frameAdv.spellLocked[atkIdx];
		g_frameAdv.tracking = true;
		g_frameAdv.defenderIdx = defenderIdx;
		g_frameAdv.currentKind = stunToFrameAdvKind(stun);
		g_frameAdv.prevDefStun = stun;
		g_frameAdv.wakeupStartPending = false;
		g_frameAdv.wakeupStartFrame = 0;
		g_frameAdv.trackingFromSpell = atkLocked || g_frameAdv.spellInUse[atkIdx];
		const bool ready = atkLocked ? true : atkNeutral;
		const unsigned readyFrame = atkLocked ? g_frameAdv.spellEndFrame[atkIdx] : (atkNeutral ? curFrame : 0);
		if (defenderIdx == 1) {
			g_frameAdv.p2Ready = false;
			g_frameAdv.p2ReadyFrame = 0;
			g_frameAdv.p1Ready = ready;
			g_frameAdv.p1ReadyFrame = readyFrame;
		} else {
			g_frameAdv.p1Ready = false;
			g_frameAdv.p1ReadyFrame = 0;
			g_frameAdv.p2Ready = ready;
			g_frameAdv.p2ReadyFrame = readyFrame;
		}
		if (stun == CharStunState::Wakeup) {
			g_frameAdv.wakeupStartPending = true;
			g_frameAdv.wakeupStartFrame = curFrame;
			if (ready) {
				const int adv = (defenderIdx == 1)
					? (static_cast<int>(curFrame) - static_cast<int>(readyFrame))
					: (static_cast<int>(readyFrame) - static_cast<int>(curFrame));
				emitResult(FrameAdvKind::WakeupStart, adv);
				g_frameAdv.wakeupStartPending = false;
			}
		}
	};

	if (!g_frameAdv.tracking) {
		if (stun2 != CharStunState::None) {
			beginTracking(1, stun2, p1Neutral);
		} else if (stun1 != CharStunState::None) {
			beginTracking(0, stun1, p2Neutral);
		}
		return;
	}

	// If the attacker gets hit/guarded while the previous defender is no longer stunned, switch to the new interaction
	if (g_frameAdv.defenderIdx == 1 && stun1 != CharStunState::None && stun2 == CharStunState::None) {
		beginTracking(0, stun1, p2Neutral);
		return;
	}
	if (g_frameAdv.defenderIdx == 0 && stun2 != CharStunState::None && stun1 == CharStunState::None) {
		beginTracking(1, stun2, p1Neutral);
		return;
	}

	const bool defIsP2 = (g_frameAdv.defenderIdx == 1);
	const int atkIdx = defIsP2 ? 0 : 1;
	const CharStunState defStun = defIsP2 ? stun2 : stun1;
	const SokuLib::Action defAct = defIsP2 ? act2 : act1;
	const bool atkNeutral = defIsP2 ? p1Neutral : p2Neutral;
	const bool atkSpellLocked = g_frameAdv.spellLocked[atkIdx];
	bool &defReady = defIsP2 ? g_frameAdv.p2Ready : g_frameAdv.p1Ready;
	unsigned &defReadyFrame = defIsP2 ? g_frameAdv.p2ReadyFrame : g_frameAdv.p1ReadyFrame;
	bool &atkReady = defIsP2 ? g_frameAdv.p1Ready : g_frameAdv.p2Ready;
	unsigned &atkReadyFrame = defIsP2 ? g_frameAdv.p1ReadyFrame : g_frameAdv.p2ReadyFrame;

	if (g_frameAdv.spellInUse[atkIdx] || atkSpellLocked)
		g_frameAdv.trackingFromSpell = true;

	// If defender transitions directly from Wakeup into Guard or Hit (meaty setup with 0-frame gap),
	// finalize the wakeup advantage at this frame and end the spell lock before starting Guard/Hit tracking.
	if (g_frameAdv.prevDefStun == CharStunState::Wakeup &&
		(defStun == CharStunState::Guard || defStun == CharStunState::Hit)) {
		if (atkSpellLocked) {
			atkReady = true;
			atkReadyFrame = g_frameAdv.spellEndFrame[atkIdx];
		}
		if (atkReady) {
			const int adv = defIsP2
				? (static_cast<int>(curFrame) - static_cast<int>(atkReadyFrame))
				: (static_cast<int>(atkReadyFrame) - static_cast<int>(curFrame));
			emitResult(FrameAdvKind::Wakeup, adv);
		}
		g_frameAdv.spellLocked[atkIdx] = false;
		g_frameAdv.spellEndFrame[atkIdx] = 0;
		beginTracking(g_frameAdv.defenderIdx, defStun, atkNeutral);
		return;
	}

	// Update defender state
	if (defStun != CharStunState::None) {
		if (defReady) {
			defReady = false;
			defReadyFrame = 0;
		}
		if (defStun == CharStunState::Wakeup && g_frameAdv.prevDefStun != CharStunState::Wakeup) {
			g_frameAdv.wakeupStartPending = true;
			g_frameAdv.wakeupStartFrame = curFrame;
		}
		g_frameAdv.currentKind = stunToFrameAdvKind(defStun);
		g_frameAdv.prevDefStun = defStun;
	} else {
		if (!defReady) {
			// Guard cancel (Border Escape / Hagoromo) aborts normal blockstun advantage measurement
			if (g_frameAdv.prevDefStun == CharStunState::Guard && isCharGuardCancelAction(defAct)) {
				g_frameAdv.spellLocked[atkIdx] = false;
				g_frameAdv.spellEndFrame[atkIdx] = 0;
				resetFrameAdvTracker(false);
				return;
			}
			defReady = true;
			defReadyFrame = curFrame;
		}
		g_frameAdv.prevDefStun = CharStunState::None;
	}

	// Update attacker state (when spell-locked, caster's ready frame stays permanently frozen at spellEndFrame)
	if (atkSpellLocked) {
		atkReady = true;
		atkReadyFrame = g_frameAdv.spellEndFrame[atkIdx];
	} else if (atkNeutral) {
		if (!atkReady) {
			atkReady = true;
			atkReadyFrame = curFrame;
		}
	} else if (!defReady) {
		// Attacker started another move/dash/setup while defender is still stunned or waking up
		atkReady = false;
		atkReadyFrame = 0;
	}

	if (g_frameAdv.wakeupStartPending && atkReady) {
		const int adv = defIsP2
			? (static_cast<int>(g_frameAdv.wakeupStartFrame) - static_cast<int>(atkReadyFrame))
			: (static_cast<int>(atkReadyFrame) - static_cast<int>(g_frameAdv.wakeupStartFrame));
		emitResult(FrameAdvKind::WakeupStart, adv);
		g_frameAdv.wakeupStartPending = false;
	}

	if (g_frameAdv.p1Ready && g_frameAdv.p2Ready) {
		const int adv = static_cast<int>(g_frameAdv.p2ReadyFrame) - static_cast<int>(g_frameAdv.p1ReadyFrame);
		emitResult(g_frameAdv.currentKind, adv);
		g_frameAdv.spellLocked[atkIdx] = false;
		g_frameAdv.spellEndFrame[atkIdx] = 0;
		resetFrameAdvTracker(false);
		return;
	}

	// Safety guard against unbounded tracking (e.g. > 10 seconds with one side continuously acting)
	const unsigned refFrame = defReady ? defReadyFrame : (atkReady ? atkReadyFrame : curFrame);
	if (curFrame > refFrame && (curFrame - refFrame) > 600) {
		g_frameAdv.spellLocked[atkIdx] = false;
		g_frameAdv.spellEndFrame[atkIdx] = 0;
		resetFrameAdvTracker(false);
	}
}

void updateKeyLogTracker(SokuLib::BattleManager *mgr)
{
	if (!mgr || !isActivePracticeBattle() || !isShowKeyLogEnabled())
		return;

	const unsigned curFrame = mgr->frameCount;
	if (!g_keyLog.hasLastBattleFrame || curFrame < g_keyLog.lastBattleFrame) {
		resetKeyLogTracker();
		g_keyLog.hasLastBattleFrame = true;
		g_keyLog.lastBattleFrame = curFrame;
	} else if (curFrame == g_keyLog.lastBattleFrame) {
		return;
	} else {
		g_keyLog.lastBattleFrame = curFrame;
	}

	const auto &inp = mgr->leftCharacterManager.keyMap;
	const int hx = (inp.horizontalAxis > 0) ? 1 : ((inp.horizontalAxis < 0) ? -1 : 0);
	const int vy = (inp.verticalAxis > 0) ? 1 : ((inp.verticalAxis < 0) ? -1 : 0);
	const int dir = 5 + hx - vy * 3;
	unsigned char buttons = 0;
	if (inp.a > 0)          buttons |= 0x01;
	if (inp.b > 0)          buttons |= 0x02;
	if (inp.c > 0)          buttons |= 0x04;
	if (inp.d > 0)          buttons |= 0x08;
	if (inp.changeCard > 0) buttons |= 0x10;
	if (inp.spellcard > 0)  buttons |= 0x20;

	const bool isNeutral = (dir == 5 && buttons == 0);
	if (dir == g_keyLog.prevDir && buttons == g_keyLog.prevButtons) {
		if (!isNeutral && !g_keyLog.history.empty() && g_keyLog.history.front().frames < 99)
			++g_keyLog.history.front().frames;
		return;
	}

	g_keyLog.prevDir = dir;
	g_keyLog.prevButtons = buttons;
	if (!isNeutral) {
		g_keyLog.history.push_front({dir, buttons, 1});
		while (g_keyLog.history.size() > kMaxKeyLogHistory)
			g_keyLog.history.pop_back();
	}
}

int __fastcall BattleManager_OnProcess(SokuLib::BattleManager *This)
{
	if (isActivePracticeBattle()) {
		const bool timeStopBound = (g_configBinds[kBindSlotTimeStop].device != BindDevice::None);
		const bool frameStepBound = (g_configBinds[kBindSlotFrameStep].device != BindDevice::None);
		const bool timeStopDown = timeStopBound && isKeyBindDown(g_configBinds[kBindSlotTimeStop]);
		const bool frameStepDown = frameStepBound && isKeyBindDown(g_configBinds[kBindSlotFrameStep]);
		const bool timeStopRising = timeStopDown && !g_configBindPrevDown[kBindSlotTimeStop];
		const bool frameStepRising = frameStepDown && !g_configBindPrevDown[kBindSlotFrameStep];
		g_configBindPrevDown[kBindSlotTimeStop] = timeStopDown;
		g_configBindPrevDown[kBindSlotFrameStep] = frameStepDown;

		if (timeStopRising) {
			g_frameStepPaused = !g_frameStepPaused;
			if (g_frameStepPaused)
				return 0;
		}
		if (g_frameStepPaused) {
			if (isRawKeyDown(0x01)) { // DIK_ESCAPE: unpause and allow opening pause menu
				g_frameStepPaused = false;
			} else if (!frameStepRising) {
				return 0;
			}
		}
	} else {
		g_frameStepPaused = false;
		g_configBindPrevDown[kBindSlotTimeStop] = isKeyBindDown(g_configBinds[kBindSlotTimeStop]);
		g_configBindPrevDown[kBindSlotFrameStep] = isKeyBindDown(g_configBinds[kBindSlotFrameStep]);
	}

	const int ret = (This->*ogBattleManagerOnProcess)();
	updateFrameAdvantageTracker(This);
	updateKeyLogTracker(This);
	return ret;
}

std::string formatFrameAdvantageText(FrameAdvKind kind, int frames)
{
	const char *label = "";
	switch (kind) {
	case FrameAdvKind::Hit:         label = kHitLabelShiftJIS; break;
	case FrameAdvKind::Guard:       label = kGuardLabelShiftJIS; break;
	case FrameAdvKind::GuardGap:    label = kGuardGapLabelShiftJIS; break;
	case FrameAdvKind::Wakeup:      label = kWakeupReversalShiftJIS; break;
	case FrameAdvKind::WakeupStart: label = kWakeupStartLabelShiftJIS; break;
	default:                        return "";
	}
	char buf[64];
	if (kind == FrameAdvKind::GuardGap)
		std::snprintf(buf, sizeof(buf), "%s %dF", label, frames);
	else if (frames > 0)
		std::snprintf(buf, sizeof(buf), "%s +%dF", label, frames);
	else
		std::snprintf(buf, sizeof(buf), "%s %dF", label, frames);
	return buf;
}

void drawWorldQuad(
	const float wx[4],
	const float wy[4],
	D3DCOLOR fillColor,
	D3DCOLOR borderColor)
{
	if (!SokuLib::pd3dDev)
		return;

	const float tx = SokuLib::camera.translate.x;
	const float ty = SokuLib::camera.translate.y;
	const float sc = SokuLib::camera.scale;

	SokuLib::DrawUtils::Vertex fillVerts[4];
	SokuLib::DrawUtils::Vertex lineVerts[5];
	for (int i = 0; i < 4; ++i) {
		const float sx = (wx[i] + tx) * sc;
		const float sy = (wy[i] + ty) * sc;
		fillVerts[i] = {sx, sy, 0.0f, 1.0f, fillColor, 0.0f, 0.0f};
		lineVerts[i] = {sx, sy, 0.0f, 1.0f, borderColor, 0.0f, 0.0f};
	}
	lineVerts[4] = lineVerts[0];

	SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, fillVerts, sizeof(SokuLib::DrawUtils::Vertex));
	SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_LINESTRIP, 4, lineVerts, sizeof(SokuLib::DrawUtils::Vertex));
}

void drawBoxWithOptionalRotation(
	const SokuLib::Box &b,
	const SokuLib::RotationBox *rot,
	D3DCOLOR fillColor,
	D3DCOLOR borderColor)
{
	float wx[4];
	float wy[4];
	if (rot != nullptr) {
		// Matches th123.exe 0x0046A9B1..0x0046AC12:
		// corners are (left,top) -> (left+pt1) -> (right,bottom) -> (left+pt2)
		wx[0] = static_cast<float>(b.left);
		wy[0] = static_cast<float>(b.top);
		wx[1] = static_cast<float>(b.left + rot->pt1.x);
		wy[1] = static_cast<float>(b.top + rot->pt1.y);
		wx[2] = static_cast<float>(b.right);
		wy[2] = static_cast<float>(b.bottom);
		wx[3] = static_cast<float>(b.left + rot->pt2.x);
		wy[3] = static_cast<float>(b.top + rot->pt2.y);
	} else {
		wx[0] = static_cast<float>(b.left);
		wy[0] = static_cast<float>(b.top);
		wx[1] = static_cast<float>(b.right);
		wy[1] = static_cast<float>(b.top);
		wx[2] = static_cast<float>(b.right);
		wy[2] = static_cast<float>(b.bottom);
		wx[3] = static_cast<float>(b.left);
		wy[3] = static_cast<float>(b.bottom);
	}
	drawWorldQuad(wx, wy, fillColor, borderColor);
}

bool hasFrameBoxVectorEntries(const SokuLib::FrameData *fd, size_t vecOffset)
{
	if (!fd)
		return false;
	const auto *fdBytes = reinterpret_cast<const char *>(fd);
	const auto *beginPtr = *reinterpret_cast<const char *const *>(fdBytes + vecOffset + 4);
	const auto *endPtr = *reinterpret_cast<const char *const *>(fdBytes + vecOffset + 8);
	return beginPtr != nullptr && endPtr != nullptr && endPtr > beginPtr;
}

void drawCharPushbox(const SokuLib::CharacterManager &chr, D3DCOLOR fillColor, D3DCOLOR borderColor)
{
	const auto *fd = chr.objectBase.frameData;
	if (!fd || !fd->collisionBox)
		return;
	const auto &cb = *fd->collisionBox;
	const float px = chr.objectBase.position.x;
	const float py = chr.objectBase.position.y;
	float x1, x2;
	if (chr.objectBase.direction == SokuLib::RIGHT) {
		x1 = px + static_cast<float>(cb.left);
		x2 = px + static_cast<float>(cb.right);
	} else {
		x1 = px - static_cast<float>(cb.right);
		x2 = px - static_cast<float>(cb.left);
	}
	const float y1 = static_cast<float>(cb.top) - py;
	const float y2 = static_cast<float>(cb.bottom) - py;
	const float wx[4] = {x1, x2, x2, x1};
	const float wy[4] = {y1, y1, y2, y2};
	drawWorldQuad(wx, wy, fillColor, borderColor);
}

void drawObjectHurtboxes(const SokuLib::ObjectManager &obj, D3DCOLOR fillColor, D3DCOLOR borderColor)
{
	if (!obj.frameData || obj.hurtBoxCount == 0)
		return;
	if (!hasFrameBoxVectorEntries(obj.frameData, 0x58))
		return;
	const int count = (obj.hurtBoxCount <= 5) ? static_cast<int>(obj.hurtBoxCount) : 5;
	for (int i = 0; i < count; ++i)
		drawBoxWithOptionalRotation(obj.hurtBoxes[i], obj.hurtBoxesRotation[i], fillColor, borderColor);
}

void drawObjectHitboxes(const SokuLib::ObjectManager &obj, D3DCOLOR fillColor, D3DCOLOR borderColor, bool isProjectile)
{
	if (!obj.frameData || obj.hitBoxCount == 0)
		return;
	const auto *objBytes = reinterpret_cast<const char *>(&obj);
	const int extraAtkBox = *reinterpret_cast<const int *>(objBytes + 0x1B0);
	if (!hasFrameBoxVectorEntries(obj.frameData, 0x68) && extraAtkBox == 0)
		return;
	if (isProjectile) {
		const int isActive = *reinterpret_cast<const int *>(objBytes + 0x34C); // PF_IS_ACTIVE
		const DWORD attackFlags = *reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(obj.frameData) + 0x50); // FF_AFLAGS
		const bool projActive = (obj.hitCount > 0 && isActive != 0) || (attackFlags != 0);
		if (!projActive)
			return;
	}
	const int count = (obj.hitBoxCount <= 5) ? static_cast<int>(obj.hitBoxCount) : 5;
	for (int i = 0; i < count; ++i)
		drawBoxWithOptionalRotation(obj.hitBoxes[i], obj.hitBoxesRotation[i], fillColor, borderColor);
}

void renderPracticeHitboxes()
{
	if (!SokuLib::pd3dDev)
		return;
	auto *battleMgr = *reinterpret_cast<SokuLib::BattleManager **>(SokuLib::ADDR_BATTLE_MANAGER);
	if (!battleMgr)
		return;

	constexpr D3DCOLOR kPushFill          = D3DCOLOR_ARGB(48, 255, 230, 32);
	constexpr D3DCOLOR kPushBorder        = D3DCOLOR_ARGB(235, 255, 235, 48);
	constexpr D3DCOLOR kHurtFill          = D3DCOLOR_ARGB(55, 32, 255, 64);
	constexpr D3DCOLOR kHurtBorder        = D3DCOLOR_ARGB(235, 48, 255, 80);
	constexpr D3DCOLOR kCounterHurtFill   = D3DCOLOR_ARGB(64, 32, 235, 255);
	constexpr D3DCOLOR kCounterHurtBorder = D3DCOLOR_ARGB(240, 64, 245, 255);
	constexpr D3DCOLOR kHitFill           = D3DCOLOR_ARGB(72, 255, 32, 32);
	constexpr D3DCOLOR kHitBorder         = D3DCOLOR_ARGB(240, 255, 48, 48);

	DWORD prevCull = D3DCULL_CCW;
	DWORD prevAlphaBlend = TRUE;
	DWORD prevSrcBlend = D3DBLEND_SRCALPHA;
	DWORD prevDestBlend = D3DBLEND_INVSRCALPHA;
	DWORD prevFvf = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;
	SokuLib::pd3dDev->GetRenderState(D3DRS_CULLMODE, &prevCull);
	SokuLib::pd3dDev->GetRenderState(D3DRS_ALPHABLENDENABLE, &prevAlphaBlend);
	SokuLib::pd3dDev->GetRenderState(D3DRS_SRCBLEND, &prevSrcBlend);
	SokuLib::pd3dDev->GetRenderState(D3DRS_DESTBLEND, &prevDestBlend);
	SokuLib::pd3dDev->GetFVF(&prevFvf);

	// Use th123's texture manager & native vertex format so other mods (e.g. ReplayInputView+) stay in sync
	SokuLib::textureMgr.setTexture(0, 0);
	if (prevFvf != (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1))
		SokuLib::pd3dDev->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
	SokuLib::pd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	SokuLib::pd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	SokuLib::pd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);

	const SokuLib::CharacterManager *chars[2] = {
		&battleMgr->leftCharacterManager,
		&battleMgr->rightCharacterManager
	};

	auto forEachProjectile = [](const SokuLib::CharacterManager &chr, auto &&fn) {
		const auto &list = chr.objects.list;
		if (!list.head || list.size == 0)
			return;
		const unsigned int limit = (list.size < 512u) ? list.size : 512u;
		const auto *node = list.head->next;
		for (unsigned int k = 0; k < limit && node != nullptr && node != list.head; ++k) {
			if (node->val != nullptr)
				fn(*node->val);
			node = node->next;
		}
	};

	// Layer 1 (bottom): Collision / Pushbox (Yellow)
	for (const auto *chr : chars)
		drawCharPushbox(*chr, kPushFill, kPushBorder);

	// Layer 2 (middle): Character Hurtboxes (Green normal, Cyan during Counter-Hit frames)
	// Projectiles are intentionally excluded so bullet clash boxes do not render as green hurtboxes.
	for (const auto *chr : chars) {
		const DWORD frameFlags = chr->objectBase.frameData
			? *reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(chr->objectBase.frameData) + 0x4C)
			: 0u;
		const bool isCounterHit = (frameFlags & 0x40u) != 0; // FF_CH_ON_HIT
		drawObjectHurtboxes(
			chr->objectBase,
			isCounterHit ? kCounterHurtFill : kHurtFill,
			isCounterHit ? kCounterHurtBorder : kHurtBorder);
	}

	// Layer 3 (top): Hitboxes (Red) for characters and active projectiles
	for (const auto *chr : chars) {
		drawObjectHitboxes(chr->objectBase, kHitFill, kHitBorder, false);
		forEachProjectile(*chr, [&](const SokuLib::ObjectManager &obj) {
			drawObjectHitboxes(obj, kHitFill, kHitBorder, true);
		});
	}

	SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, prevCull);
	SokuLib::pd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, prevAlphaBlend);
	SokuLib::pd3dDev->SetRenderState(D3DRS_SRCBLEND, prevSrcBlend);
	SokuLib::pd3dDev->SetRenderState(D3DRS_DESTBLEND, prevDestBlend);
	if (prevFvf != (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1))
		SokuLib::pd3dDev->SetFVF(prevFvf);
}

void drawKeyLogDirectionIcon(float cx, float cy, int dir, unsigned char alpha, bool isNewest)
{
	if (!SokuLib::pd3dDev)
		return;

	DWORD prevCull = D3DCULL_CCW;
	SokuLib::pd3dDev->GetRenderState(D3DRS_CULLMODE, &prevCull);
	SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	SokuLib::textureMgr.setTexture(0, 0);

	if (dir == 5 || dir < 1 || dir > 9) {
		const D3DCOLOR dotCol = D3DCOLOR_ARGB(static_cast<unsigned char>(alpha * 3 / 5), 160, 172, 195);
		const float r = 2.0f;
		SokuLib::DrawUtils::Vertex quad[4] = {
			{cx - r, cy - r, 0.0f, 1.0f, dotCol, 0.0f, 0.0f},
			{cx + r, cy - r, 0.0f, 1.0f, dotCol, 0.0f, 0.0f},
			{cx + r, cy + r, 0.0f, 1.0f, dotCol, 0.0f, 0.0f},
			{cx - r, cy + r, 0.0f, 1.0f, dotCol, 0.0f, 0.0f},
		};
		SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad, sizeof(SokuLib::DrawUtils::Vertex));
		SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, prevCull);
		return;
	}

	const float dx = static_cast<float>(((dir - 1) % 3) - 1);
	const float dy = static_cast<float>(1 - ((dir - 1) / 3));
	const float len = std::sqrt(dx * dx + dy * dy);
	const float ux = dx / len;
	const float uy = dy / len;
	const float px = -uy;
	const float py = ux;

	auto drawArrow = [&](float ox, float oy, D3DCOLOR col) {
		const float x0 = cx + ox;
		const float y0 = cy + oy;
		SokuLib::DrawUtils::Vertex head[3] = {
			{x0 + ux * 6.0f,              y0 + uy * 6.0f,              0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 + ux * 0.2f + px * 5.2f,  y0 + uy * 0.2f + py * 5.2f,  0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 + ux * 0.2f - px * 5.2f,  y0 + uy * 0.2f - py * 5.2f,  0.0f, 1.0f, col, 0.0f, 0.0f},
		};
		SokuLib::DrawUtils::Vertex shaft[4] = {
			{x0 + ux * 0.8f + px * 2.1f,  y0 + uy * 0.8f + py * 2.1f,  0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 + ux * 0.8f - px * 2.1f,  y0 + uy * 0.8f - py * 2.1f,  0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 - ux * 5.2f - px * 2.1f,  y0 - uy * 5.2f - py * 2.1f,  0.0f, 1.0f, col, 0.0f, 0.0f},
			{x0 - ux * 5.2f + px * 2.1f,  y0 - uy * 5.2f + py * 2.1f,  0.0f, 1.0f, col, 0.0f, 0.0f},
		};
		SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, head, sizeof(SokuLib::DrawUtils::Vertex));
		SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, shaft, sizeof(SokuLib::DrawUtils::Vertex));
	};

	const D3DCOLOR shadowCol = D3DCOLOR_ARGB(static_cast<unsigned char>(alpha * 4 / 5), 0, 0, 0);
	const D3DCOLOR fgCol = isNewest
		? D3DCOLOR_ARGB(alpha, 255, 245, 190)
		: D3DCOLOR_ARGB(alpha, 240, 245, 255);
	drawArrow(1.0f, 1.0f, shadowCol);
	drawArrow(0.0f, 0.0f, fgCol);

	SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, prevCull);
}

void drawKeyLogButtonCircle(float cx, float cy, float radius, D3DCOLOR fillCol, D3DCOLOR borderCol)
{
	if (!SokuLib::pd3dDev)
		return;

	constexpr int kSegs = 24;
	constexpr float kTwoPi = 6.28318530718f;

	SokuLib::DrawUtils::Vertex fillVerts[kSegs + 2];
	SokuLib::DrawUtils::Vertex borderVerts[kSegs + 1];
	fillVerts[0] = {cx, cy, 0.0f, 1.0f, fillCol, 0.0f, 0.0f};
	for (int s = 0; s <= kSegs; ++s) {
		const float angle = (kTwoPi * static_cast<float>(s)) / static_cast<float>(kSegs);
		const float vx = cx + std::cos(angle) * radius;
		const float vy = cy + std::sin(angle) * radius;
		fillVerts[s + 1] = {vx, vy, 0.0f, 1.0f, fillCol, 0.0f, 0.0f};
		borderVerts[s]   = {vx, vy, 0.0f, 1.0f, borderCol, 0.0f, 0.0f};
	}

	DWORD prevCull = D3DCULL_CCW;
	SokuLib::pd3dDev->GetRenderState(D3DRS_CULLMODE, &prevCull);
	SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	SokuLib::textureMgr.setTexture(0, 0);
	SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, kSegs, fillVerts, sizeof(SokuLib::DrawUtils::Vertex));
	SokuLib::pd3dDev->DrawPrimitiveUP(D3DPT_LINESTRIP, kSegs, borderVerts, sizeof(SokuLib::DrawUtils::Vertex));
	SokuLib::pd3dDev->SetRenderState(D3DRS_CULLMODE, prevCull);
}

void renderKeyLogHud()
{
	const size_t count = (g_keyLog.history.size() < kMaxKeyLogHistory) ? g_keyLog.history.size() : kMaxKeyLogHistory;
	if (count == 0)
		return;

	constexpr int kBaseX = 122;
	constexpr int kBaseY = 98;
	constexpr int kRowH = 20;
	constexpr int kRowStep = 22;
	constexpr unsigned char kBgAlphas[kMaxKeyLogHistory]     = {195, 185, 176, 168, 160, 152, 144, 136, 128, 120, 112, 104, 96};
	constexpr unsigned char kBorderAlphas[kMaxKeyLogHistory] = {240, 220, 204, 190, 176, 164, 152, 140, 130, 120, 110, 102, 95};
	constexpr unsigned char kTextAlphas[kMaxKeyLogHistory]   = {255, 244, 234, 224, 214, 204, 194, 184, 174, 164, 154, 144, 134};

	struct BtnPalette {
		unsigned char fr, fg, fb;
		unsigned char br, bg, bb;
	};
	static constexpr BtnPalette kBtnPalettes[kKeyLogButtonCount] = {
		{195,  48,  48, 255, 135, 135}, // A
		{ 42, 115, 210, 130, 205, 255}, // B
		{ 42, 165,  82, 130, 245, 165}, // C
		{195, 148,  30, 255, 225, 110}, // D
		{135,  70, 195, 215, 160, 255}, // S (Card Switch)
		{195,  65, 140, 255, 155, 215}, // P (Spellcard Use)
	};

	for (size_t i = 0; i < count; ++i) {
		const auto &entry = g_keyLog.history[i];
		const int y = kBaseY + static_cast<int>(i) * kRowStep;
		const unsigned char bgAlpha = kBgAlphas[i];
		const unsigned char borderAlpha = kBorderAlphas[i];
		const unsigned char textAlpha = kTextAlphas[i];

		int btnCount = 0;
		for (int b = 0; b < kKeyLogButtonCount; ++b) {
			if ((entry.buttons & (1u << b)) != 0)
				++btnCount;
		}
		const unsigned int boxW = static_cast<unsigned int>(48 + btnCount * 18 + (btnCount > 0 ? 4 : 0));

		SokuLib::DrawUtils::RectangleShape bg;
		bg.setPosition({kBaseX, y});
		bg.setSize({boxW, static_cast<unsigned int>(kRowH)});
		bg.setFillColor(SokuLib::DrawUtils::DxSokuColor{16, 20, 32, bgAlpha});
		bg.setBorderColor(i == 0
			? SokuLib::DrawUtils::DxSokuColor{195, 225, 255, borderAlpha}
			: SokuLib::DrawUtils::DxSokuColor{140, 155, 185, borderAlpha});
		bg.draw();

		// Frame duration (1..99)
		auto &frameSlot = g_hudKeyLogFrameSprites[i];
		if (g_hudKeyLogFrameCachedVals[i] != entry.frames || !frameSlot.sprite.texture.hasTexture()) {
			frameSlot.sprite.texture.destroy();
			frameSlot.width = 0;
			char buf[8];
			std::snprintf(buf, sizeof(buf), "%d", entry.frames);
			SokuLib::Vector2<int> realSize{0, 0};
			if (createTextSprite(frameSlot.sprite, buf, g_hudKeyLogFont, 32, 24, &realSize)) {
				frameSlot.width = (realSize.x > 0 && realSize.x < 32) ? realSize.x : 12;
				g_hudKeyLogFrameCachedVals[i] = entry.frames;
			}
		}
		if (frameSlot.sprite.texture.hasTexture()) {
			const int fx = kBaseX + 22 - frameSlot.width;
			frameSlot.sprite.tint = SokuLib::DrawUtils::DxSokuColor{215, 225, 240, textAlpha};
			frameSlot.sprite.setPosition({fx, y + 3});
			frameSlot.sprite.draw();
		}

		// Direction arrow icon
		drawKeyLogDirectionIcon(static_cast<float>(kBaseX + 35), static_cast<float>(y + 10), entry.dir, textAlpha, i == 0);

		// Pressed button badges (circular)
		int bx = kBaseX + 48;
		for (int b = 0; b < kKeyLogButtonCount; ++b) {
			if ((entry.buttons & (1u << b)) == 0)
				continue;
			const auto &pal = kBtnPalettes[b];
			const unsigned char badgeFillAlpha = (textAlpha > 20) ? static_cast<unsigned char>(textAlpha - 20) : textAlpha;
			drawKeyLogButtonCircle(
				static_cast<float>(bx + 8),
				static_cast<float>(y + 10),
				8.0f,
				D3DCOLOR_ARGB(badgeFillAlpha, pal.fr, pal.fg, pal.fb),
				D3DCOLOR_ARGB(borderAlpha, pal.br, pal.bg, pal.bb));

			auto &btnSprite = g_hudKeyLogBtnSprites[b];
			if (btnSprite.sprite.texture.hasTexture()) {
				const int lx = bx + (16 - btnSprite.width) / 2;
				btnSprite.sprite.tint = SokuLib::DrawUtils::DxSokuColor{255, 255, 255, textAlpha};
				btnSprite.sprite.setPosition({lx, y + 3});
				btnSprite.sprite.draw();
			}
			bx += 18;
		}
	}
}

int __fastcall Battle_OnRender(SokuLib::Battle *This)
{
	const int ret = (This->*ogBattleOnRender)();
	const bool inPracticeBattle =
		(SokuLib::sceneId == SokuLib::SCENE_BATTLE) &&
		(SokuLib::mainMode == SokuLib::BATTLE_MODE_PRACTICE) &&
		(SokuLib::subMode != SokuLib::BATTLE_SUBMODE_REPLAY);
	if (!inPracticeBattle)
		return ret;

	if (isShowHitboxesEnabled())
		renderPracticeHitboxes();

	if (!SokuLib::menuManager.empty())
		return ret;

	const bool show1PRecBadge = g_record1PActive;
	const bool show2PBadge = is2PControlActive();
	const bool showFrameAdv = isShowFrameAdvantageEnabled() && !g_frameAdv.history.empty();
	const bool showKeyLog = isShowKeyLogEnabled() && !g_keyLog.history.empty();
	if (!show1PRecBadge && !show2PBadge && !showFrameAdv && !showKeyLog)
		return ret;

	ensureHudAssetsLoaded();
	DWORD prevAlphaBlend = TRUE;
	DWORD prevSrcBlend = D3DBLEND_SRCALPHA;
	DWORD prevDestBlend = D3DBLEND_INVSRCALPHA;
	if (SokuLib::pd3dDev) {
		SokuLib::pd3dDev->GetRenderState(D3DRS_ALPHABLENDENABLE, &prevAlphaBlend);
		SokuLib::pd3dDev->GetRenderState(D3DRS_SRCBLEND, &prevSrcBlend);
		SokuLib::pd3dDev->GetRenderState(D3DRS_DESTBLEND, &prevDestBlend);
		SokuLib::pd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		SokuLib::pd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		SokuLib::pd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	}

	if (show1PRecBadge && g_hud1PRecSprite.sprite.texture.hasTexture()) {
		const int w = g_hud1PRecSprite.width;
		const int x = 22;
		const int y = 62;
		SokuLib::DrawUtils::RectangleShape bg;
		bg.setPosition({x - 8, y - 2});
		bg.setSize({static_cast<unsigned int>(w + 16), 20u});
		bg.setFillColor(SokuLib::DrawUtils::DxSokuColor{48, 12, 16, 195});
		bg.setBorderColor(SokuLib::DrawUtils::DxSokuColor{255, 80, 80, 240});
		bg.draw();

		g_hud1PRecSprite.sprite.tint = SokuLib::DrawUtils::DxSokuColor::White;
		g_hud1PRecSprite.sprite.setPosition({x, y});
		g_hud1PRecSprite.sprite.draw();
	}

	if (show2PBadge) {
		const bool isRecording = (g_control2PState == Control2PState::Recording);
		auto &hudSprite = isRecording ? g_hud2PRecSprite : g_hud2PSprite;
		if (hudSprite.sprite.texture.hasTexture()) {
			const int w = hudSprite.width;
			const int x = 626 - w;
			const int y = 62;
			SokuLib::DrawUtils::RectangleShape bg;
			bg.setPosition({x - 8, y - 2});
			bg.setSize({static_cast<unsigned int>(w + 16), 20u});
			bg.setFillColor(isRecording
				? SokuLib::DrawUtils::DxSokuColor{48, 12, 16, 195}
				: SokuLib::DrawUtils::DxSokuColor{16, 20, 32, 185});
			bg.setBorderColor(isRecording
				? SokuLib::DrawUtils::DxSokuColor{255, 80, 80, 240}
				: SokuLib::DrawUtils::DxSokuColor{255, 220, 120, 230});
			bg.draw();

			hudSprite.sprite.tint = SokuLib::DrawUtils::DxSokuColor::White;
			hudSprite.sprite.setPosition({x, y});
			hudSprite.sprite.draw();
		}
	}

	if (showFrameAdv) {
		const int baseY = show2PBadge ? 86 : 62;
		const size_t count = (g_frameAdv.history.size() < kMaxFrameAdvHistory) ? g_frameAdv.history.size() : kMaxFrameAdvHistory;
		for (size_t i = 0; i < count; ++i) {
			const auto &entry = g_frameAdv.history[i];
			const std::string text = formatFrameAdvantageText(entry.kind, entry.frames);
			if (text.empty())
				continue;

			auto &spriteSlot = g_hudFrameAdvSprites[i];
			auto &cachedText = g_hudFrameAdvCachedTexts[i];
			if (text != cachedText || !spriteSlot.sprite.texture.hasTexture()) {
				spriteSlot.sprite.texture.destroy();
				spriteSlot.width = 0;
				SokuLib::Vector2<int> realSize{0, 0};
				if (createTextSprite(spriteSlot.sprite, text.c_str(), g_hudAdvFont, 256, 28, &realSize)) {
					spriteSlot.width = (realSize.x > 0 && realSize.x < 256) ? realSize.x : 112;
					cachedText = text;
				}
			}

			if (spriteSlot.sprite.texture.hasTexture()) {
				const int w = spriteSlot.width;
				const int x = 626 - w;
				const int y = baseY + static_cast<int>(i) * 24;
				const bool flash = (i == 0 && entry.flashFrames > 0);
				const int adv = entry.frames;
				constexpr unsigned char kBgAlphas[kMaxFrameAdvHistory]     = {190, 165, 145, 125, 110};
				constexpr unsigned char kBorderAlphas[kMaxFrameAdvHistory] = {235, 195, 165, 140, 120};
				constexpr unsigned char kTextAlphas[kMaxFrameAdvHistory]   = {255, 220, 190, 165, 145};
				const unsigned char bgAlpha     = (i == 0 && flash) ? 210 : kBgAlphas[i];
				const unsigned char borderAlpha = (i == 0 && flash) ? 255 : kBorderAlphas[i];
				const unsigned char textAlpha   = kTextAlphas[i];

				SokuLib::DrawUtils::DxSokuColor fillColor{16, 20, 32, bgAlpha};
				SokuLib::DrawUtils::DxSokuColor borderColor{215, 220, 235, borderAlpha};
				SokuLib::DrawUtils::DxSokuColor textTint{255, 255, 255, textAlpha};
				if (entry.kind == FrameAdvKind::GuardGap) {
					fillColor = flash
						? SokuLib::DrawUtils::DxSokuColor{72, 54, 18, bgAlpha}
						: SokuLib::DrawUtils::DxSokuColor{46, 36, 14, bgAlpha};
					borderColor = flash
						? SokuLib::DrawUtils::DxSokuColor{255, 230, 130, borderAlpha}
						: SokuLib::DrawUtils::DxSokuColor{245, 200, 90, borderAlpha};
					textTint = SokuLib::DrawUtils::DxSokuColor{255, 232, 155, textAlpha};
				} else if (adv > 0) {
					fillColor = flash
						? SokuLib::DrawUtils::DxSokuColor{24, 52, 78, bgAlpha}
						: SokuLib::DrawUtils::DxSokuColor{14, 28, 44, bgAlpha};
					borderColor = flash
						? SokuLib::DrawUtils::DxSokuColor{160, 235, 255, borderAlpha}
						: SokuLib::DrawUtils::DxSokuColor{100, 200, 255, borderAlpha};
					textTint = SokuLib::DrawUtils::DxSokuColor{170, 235, 255, textAlpha};
				} else if (adv < 0) {
					fillColor = flash
						? SokuLib::DrawUtils::DxSokuColor{72, 22, 28, bgAlpha}
						: SokuLib::DrawUtils::DxSokuColor{42, 14, 20, bgAlpha};
					borderColor = flash
						? SokuLib::DrawUtils::DxSokuColor{255, 160, 160, borderAlpha}
						: SokuLib::DrawUtils::DxSokuColor{255, 100, 100, borderAlpha};
					textTint = SokuLib::DrawUtils::DxSokuColor{255, 175, 175, textAlpha};
				} else if (flash) {
					fillColor = SokuLib::DrawUtils::DxSokuColor{44, 48, 64, bgAlpha};
					borderColor = SokuLib::DrawUtils::DxSokuColor{255, 255, 255, borderAlpha};
				}

				SokuLib::DrawUtils::RectangleShape bg;
				bg.setPosition({x - 8, y - 2});
				bg.setSize({static_cast<unsigned int>(w + 16), 20u});
				bg.setFillColor(fillColor);
				bg.setBorderColor(borderColor);
				bg.draw();

				spriteSlot.sprite.tint = textTint;
				spriteSlot.sprite.setPosition({x, y});
				spriteSlot.sprite.draw();
			}
		}
	}

	if (showKeyLog) {
		renderKeyLogHud();
	}

	if (SokuLib::pd3dDev) {
		SokuLib::pd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, prevAlphaBlend);
		SokuLib::pd3dDev->SetRenderState(D3DRS_SRCBLEND, prevSrcBlend);
		SokuLib::pd3dDev->SetRenderState(D3DRS_DESTBLEND, prevDestBlend);
	}
	return ret;
}

SokuLib::Battle *__fastcall Battle_OnDestruct(SokuLib::Battle *This, int, char unknown)
{
	g_control2PState = Control2PState::Off;
	g_record1PActive = false;
	resetMacroRecording();
	reset1PMacroRecording();
	stopMacroPlayback();
	stop1PMacroPlayback();
	g_configBindPrevDown.fill(false);
	g_frameStepPaused = false;
	g_suppressP1InputThisCall = false;
	g_injectP1MacroInputThisCall = false;
	g_p1InputSaved = false;
	resetGuardReversalState();
	resetPostGuardReversalState();
	resetPostAirGuardReversalState();
	resetPostBeReversalState();
	resetWakeupReversalState();
	resetPostHitReversalState();
	g_timedGuardFrames = 0;
	resetChickenGuardState();
	g_backWalkApplied = false;
	g_autoJumpApplied = false;
	g_postGuardCleanupNextFrame = false;
	resetFrameAdvTracker(true);
	resetKeyLogTracker();
	auto *battleMgr = *reinterpret_cast<SokuLib::BattleManager **>(SokuLib::ADDR_BATTLE_MANAGER);
	if (battleMgr != nullptr &&
		battleMgr->rightCharacterManager.keyManager == reinterpret_cast<SokuLib::KeyManager *>(&g_virtual2PKeyMgr)) {
		battleMgr->rightCharacterManager.keyManager = nullptr;
	}
	unloadHudAssets();
	return (This->*ogBattleOnDestruct)(unknown);
}

int getConfiguredInputDelay()
{
	return g_guardPageState.values[0]; // Page 1, Menu 1: 0..10 frames
}

int getConfiguredAutoJumpMode()
{
	return g_guardPageState.values[4]; // Page 1, Menu 5: AutoJumpMode (0=Disabled..6=BackHighJump)
}

int getConfiguredGuardBackWalkMode()
{
	return g_guardPageState.values[5]; // Page 1, Menu 6: 0=None, 1=On (while guard accepted)
}

bool isGuardDirRandomEnabled()
{
	return g_guardPageState.values[6] != 0; // Page 1, Menu 7: 0=OFF, 1=ON
}

bool isDefaultCrouchGuardEnabled()
{
	return g_guardPageState.values[7] != 0; // Page 1, Menu 8: 0=OFF, 1=ON
}

int getConfiguredAirTechMode()
{
	return g_guardPageState.values[8]; // Page 1, Menu 9: 0=None, 1=Front, 2=Back, 3=Random, 4=Front/None, 5=None/Back
}

int getConfiguredAirTechDelay()
{
	return g_guardPageState.values[9]; // Page 1, Menu 10: 0..30 frames
}

int getConfiguredGroundTechMode()
{
	return g_guardPageState.values[10]; // Page 1, Menu 11: 0=Neutral, 1=Front, 2=Back, 3=Random, 4=Front/Neutral, 5=Neutral/Back
}

bool isPracticeGuardAccepting()
{
	if (g_timedGuardFrames > 0)
		return true;
	if (SokuLib::practiceSettings == nullptr)
		return false;
	const auto guard = SokuLib::practiceSettings->guard;
	if (guard == SokuLib::GUARD_OFF)
		return false;
	if (guard == SokuLib::GUARD_AFTER_1HIT) {
		// PracticeSettings+0x0C is th123's internal guard-accepting flag updated in PracticeSettings::updateBattle (0x0042A310)
		return *reinterpret_cast<const int *>(reinterpret_cast<const char *>(SokuLib::practiceSettings) + 0x0C) > 0;
	}
	return true;
}

int getConfiguredGuardReversalDelay()
{
	return g_beSysCardPageState.values[0]; // BE/SysCard, Menu 1: Guard/Air-Guard reversal delay (0..31 frames)
}

int getConfiguredAfterGuardDelay()
{
	return g_beSysCardPageState.values[1]; // BE/SysCard, Menu 2: Post-BE / After-Air-Guard delay (0..31 frames)
}

int getConfiguredOtherReversalDelay()
{
	return g_reversalPageState.values[0]; // Reversal, Menu 1: Delay for Reversal page actions (0..31 frames)
}

// BE/SysCard, Menu 3: Trigger Guard Count (1..30 consecutive guards)
int getConfiguredTriggerGuardCount()
{
	const int idx = g_beSysCardPageState.values[2];
	return idx + 1;
}

// BE/SysCard, Menu 4: Trigger Probability for guard-time reversals (10..100 in steps of 10; default 100)
int getConfiguredTriggerGuardProb()
{
	const int idx = g_beSysCardPageState.values[3];
	if (idx < 0 || idx > 9)
		return 100;
	return (idx + 1) * 10;
}

// BE/SysCard, Menu 5: Action Overwrite (0=OFF, 1=ON; default ON)
bool isGuardReversalOverwriteEnabled()
{
	return g_beSysCardPageState.values[4] != 0;
}

// BE/SysCard, Menu 6: GuardReversalMode (13 options)
int getConfiguredGuardReversalMode()
{
	return g_beSysCardPageState.values[5];
}

int collectConfiguredReversalCandidates(int firstSlotIndex, int outCandidates[3])
{
	int count = 0;
	outCandidates[count++] = g_reversalPageState.values[firstSlotIndex];
	for (int offset = 1; offset <= 2; ++offset) {
		const int raw = g_reversalPageState.values[firstSlotIndex + offset];
		if (raw > 0) // 0 = Skip
			outCandidates[count++] = raw - 1;
	}
	return count;
}

bool hasConfiguredReversalSlots(int firstSlotIndex)
{
	int candidates[3];
	const int count = collectConfiguredReversalCandidates(firstSlotIndex, candidates);
	for (int i = 0; i < count; ++i) {
		if (candidates[i] != AFTER_GUARD_NONE)
			return true;
	}
	return false;
}

int rollConfiguredReversalSlots(int firstSlotIndex)
{
	int candidates[3];
	const int count = collectConfiguredReversalCandidates(firstSlotIndex, candidates);
	if (count <= 0)
		return AFTER_GUARD_NONE;
	if (count == 1)
		return candidates[0];
	std::uniform_int_distribution<int> dist(0, count - 1);
	return candidates[dist(g_rng)];
}

// Reversal, Menu 2..4: After-Guard 1..3 (Slot 2 & 3 start with Skip)
bool hasConfiguredAfterGuardReversal()
{
	return hasConfiguredReversalSlots(1);
}

int rollConfiguredAfterGuardMode()
{
	return rollConfiguredReversalSlots(1);
}

// Reversal, Menu 5..7: Wakeup 1..3 (Slot 2 & 3 start with Skip, triggered after ground wakeup 197..199)
bool hasConfiguredWakeupReversal()
{
	return hasConfiguredReversalSlots(4);
}

int rollConfiguredWakeupReversalMode()
{
	return rollConfiguredReversalSlots(4);
}

// Reversal, Menu 8: After-Hit reversal (AfterGuardMode, triggered immediately after hitstun ends)
int getConfiguredAfterHitMode()
{
	return g_reversalPageState.values[7];
}

// Reversal, Menu 9: Timed Guard duration in frames (1..999, default 180)
int getConfiguredGuardTimeFrames()
{
	return g_guardTimeFrames;
}

// BE/SysCard, Menu 7: After-Ground-Border-Escape action (0=None, 1..4=JA/J6A/J2A/J8A, 5..12=1..9Fly, 13..14=AirDash, 15=Guard, 16=Macro)
int getConfiguredAfterGroundBeMode()
{
	return g_beSysCardPageState.values[6];
}

// BE/SysCard, Menu 8: Air Guard reversal (0=None, 1=FwdBE(jBE6), 2=BackBE(jBE4), 3=Macro)
int getConfiguredAirGuardReversalMode()
{
	return g_beSysCardPageState.values[7];
}

// BE/SysCard, Menu 9: After-Air-Border-Escape action (0=None, 1..4=JA/J6A/J2A/J8A, 5..12=1..9Fly, 13..14=AirDash, 15=Guard, 16=Macro)
int getConfiguredAfterAirBeMode()
{
	return g_beSysCardPageState.values[8];
}

// BE/SysCard, Menu 10: After-Air-Guard reversal (0=None, 1=JA, 2=J6A, 3=J2A, 4=J8A, 5=FwdAirDash, 6=BackAirDash, 7=Macro)
int getConfiguredAfterAirGuardMode()
{
	return g_beSysCardPageState.values[9];
}

void showSystemCardBanner(SokuLib::CharacterManager *chr, int cardId, int timer)
{
	auto *infoMgr = *reinterpret_cast<char **>(kAddrInfoMgrPtr);
	if (!chr || !infoMgr)
		return;
	const int teamId = static_cast<int>(*reinterpret_cast<const signed char *>(
		reinterpret_cast<const char *>(chr) + 0x350));
	void *bannerObj = infoMgr + 0x1D4 + teamId * 0x154;
	using ShowCardBannerFn = void(__thiscall *)(void *, int, int);
	reinterpret_cast<ShowCardBannerFn>(kAddrFnShowCardBanner)(bannerObj, cardId, timer);
}

void setCharacterAction(SokuLib::CharacterManager &chr, int actionId)
{
	void **vtable = *reinterpret_cast<void ***>(&chr);
	using SetActionFn = void(__thiscall *)(SokuLib::CharacterManager *, int);
	reinterpret_cast<SetActionFn>(vtable[2])(&chr, actionId);
}

void resetGuardReversalState()
{
	g_guardReversalActive = false;
	g_guardReversalFired = false;
	g_guardReversalDelayRemaining = 0;
	g_continuousGuardCount = 0;
	g_guardReversalZeniOnceDone = false;
	g_guardReversalPendingBeDir = -1;
}

void resetPostGuardReversalState()
{
	g_postGuardArmed = false;
	g_postGuardCounting = false;
	g_postGuardDelayRemaining = 0;
	g_postGuardRolledMode = AFTER_GUARD_NONE;
	g_postGuardPreCheckDone = false;
	g_postGuardPreRolled = false;
	g_postGuardPreRolledMode = AFTER_GUARD_NONE;
	g_postGuardPreMacroCounting = false;
	g_postGuardPreMacroDelayRemaining = 0;
	g_postGuardPreFired = false;
}

void resetPostAirGuardReversalState()
{
	g_postAirGuardArmed = false;
	g_postAirGuardCounting = false;
	g_postAirGuardDelayRemaining = 0;
	g_postAirGuardPreMacroCounting = false;
	g_postAirGuardPreMacroDelayRemaining = 0;
	g_postAirGuardPreFired = false;
}

void resetPostBeReversalState()
{
	g_postBeArmed = false;
	g_postBeCounting = false;
	g_postBeDelayRemaining = 0;
	g_postBeFiredForCurrentBe = false;
	g_postBeIsAir = false;
	g_postBeSourceAction = SokuLib::ACTION_IDLE;
	g_postBePreMacroCounting = false;
	g_postBePreMacroDelayRemaining = 0;
}

bool isGroundBorderEscapeAction(SokuLib::Action action)
{
	return action == SokuLib::ACTION_BE2 ||
		action == SokuLib::ACTION_BE1 ||
		action == SokuLib::ACTION_BE6 ||
		action == SokuLib::ACTION_BE4;
}

bool isGroundDashBorderEscapeAction(SokuLib::Action action)
{
	return action == SokuLib::ACTION_BE6 ||
		action == SokuLib::ACTION_BE4;
}

bool isGroundBeFollowupAction(SokuLib::Action action)
{
	// 204 = ACTION_GROUNDDASH_RECOVERY (BE6 skid recovery on 19 chars)
	// 205 = Suika's backdash / BE4 recovery
	return action == SokuLib::ACTION_GROUNDDASH_RECOVERY ||
		action == static_cast<SokuLib::Action>(205);
}

int getBe6MinDashThreshold(SokuLib::Character chrId)
{
	// Exact counter (+0x7D0) threshold where each character's ACTION_BE6 exits blk=1 into 204 (or Remilia blk 3/6)
	switch (chrId) {
	case SokuLib::CHARACTER_REIMU:     return 13; // cmp ax, 12; jg
	case SokuLib::CHARACTER_MARISA:    return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_SAKUYA:    return 14; // cmp ax, 13; jg
	case SokuLib::CHARACTER_ALICE:     return 13; // cmp ax, 13; jge
	case SokuLib::CHARACTER_PATCHOULI: return 15; // cmp ax, 15; jge
	case SokuLib::CHARACTER_YOUMU:     return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_REMILIA:   return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_YUYUKO:    return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_YUKARI:    return 14; // cmp ax, 13; jg
	case SokuLib::CHARACTER_SUIKA:     return 10; // cmp ax, 9; jg
	case SokuLib::CHARACTER_REISEN:    return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_AYA:       return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_KOMACHI:   return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_IKU:       return 12; // cmp ax, 11; jg
	case SokuLib::CHARACTER_TENSHI:    return 12; // cmp ax, 11; jg
	case SokuLib::CHARACTER_SANAE:     return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_CIRNO:     return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_MEILING:   return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_UTSUHO:    return 16; // cmp ax, 15; jg
	case SokuLib::CHARACTER_SUWAKO:    return 16; // cmp ax, 15; jg
	default:                           return 16;
	}
}

bool isAirBorderEscapeAction(SokuLib::Action action)
{
	return action == SokuLib::ACTION_jBE4 ||
		action == SokuLib::ACTION_jBE6;
}

bool isBorderEscapeAction(SokuLib::Action action)
{
	return isGroundBorderEscapeAction(action) || isAirBorderEscapeAction(action);
}

void resetWakeupReversalState()
{
	g_wakeupArmed = false;
	g_wakeupCounting = false;
	g_wakeupDelayRemaining = 0;
	g_wakeupRolledMode = AFTER_GUARD_NONE;
	g_wakeupPreCheckDone = false;
	g_wakeupPreRolled = false;
	g_wakeupPreRolledMode = AFTER_GUARD_NONE;
	g_wakeupPreMacroCounting = false;
	g_wakeupPreMacroDelayRemaining = 0;
	g_wakeupPreFired = false;
}

int getRemainingActionFrames(const SokuLib::CharacterManager &chr)
{
	static_assert(sizeof(SokuLib::FrameData) == 0xA8, "Unexpected FrameData size");
	const auto *seqBytes = reinterpret_cast<const char *>(chr.objectBase.frameDataReader);
	if (!seqBytes)
		return -1;

	const int poseDur = static_cast<int>(chr.objectBase.animationSubFrameMax);
	const int poseElapsed = static_cast<int>(chr.objectBase.animationSubFrame);
	int remaining = (poseDur > poseElapsed) ? (poseDur - poseElapsed) : 0;

	const auto *curBegin = *reinterpret_cast<const char *const *>(seqBytes + 0x04);
	const auto *curEnd = *reinterpret_cast<const char *const *>(seqBytes + 0x08);
	if (curBegin != nullptr && curEnd != nullptr && curEnd >= curBegin) {
		const size_t poseCount = static_cast<size_t>(curEnd - curBegin) / 0xA8u;
		const size_t curPose = static_cast<size_t>(chr.objectBase.animationCounter);
		for (size_t p = curPose + 1; p < poseCount; ++p) {
			const short dur = *reinterpret_cast<const short *>(curBegin + p * 0xA8u + 0x08u);
			if (dur > 0)
				remaining += static_cast<int>(dur);
		}
	}

	const auto *nextSeq = *reinterpret_cast<const char *const *>(seqBytes + 0x1C);
	int guardSteps = 0;
	while (nextSeq != nullptr && nextSeq != seqBytes && guardSteps < 32) {
		const auto *prevPtr = *reinterpret_cast<const char *const *>(nextSeq + 0x18);
		if (prevPtr == nullptr)
			break;
		const auto *nBegin = *reinterpret_cast<const char *const *>(nextSeq + 0x04);
		const auto *nEnd = *reinterpret_cast<const char *const *>(nextSeq + 0x08);
		if (nBegin != nullptr && nEnd != nullptr && nEnd >= nBegin) {
			const size_t nCount = static_cast<size_t>(nEnd - nBegin) / 0xA8u;
			for (size_t p = 0; p < nCount; ++p) {
				const short dur = *reinterpret_cast<const short *>(nBegin + p * 0xA8u + 0x08u);
				if (dur > 0)
					remaining += static_cast<int>(dur);
			}
		}
		nextSeq = *reinterpret_cast<const char *const *>(nextSeq + 0x1C);
		++guardSteps;
	}
	return remaining;
}

int getRemainingBorderEscapeFrames(const SokuLib::CharacterManager &chr)
{
	static_assert(sizeof(SokuLib::FrameData) == 0xA8, "Unexpected FrameData size");
	const auto *seqBytes = reinterpret_cast<const char *>(chr.objectBase.frameDataReader);
	if (!seqBytes)
		return -1;

	const auto act = chr.objectBase.action;
	const auto chrId = static_cast<SokuLib::Character>(chr.characterIndex);
	const auto *curFrameData = chr.objectBase.frameData;
	const DWORD curFlags = curFrameData
		? *reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(curFrameData) + 0x4C)
		: 0u;

	const int poseDur = static_cast<int>(chr.objectBase.animationSubFrameMax);
	const int poseElapsed = static_cast<int>(chr.objectBase.animationSubFrame);
	int curBlockRem = (poseDur > poseElapsed) ? (poseDur - poseElapsed) : 0;

	const auto *curBegin = *reinterpret_cast<const char *const *>(seqBytes + 0x04);
	const auto *curEnd = *reinterpret_cast<const char *const *>(seqBytes + 0x08);
	if (act == SokuLib::ACTION_GROUNDDASH_RECOVERY) {
		if ((curFlags & 0x20u) != 0)
			return 0;
		int rem = curBlockRem;
		if (curBegin != nullptr && curEnd != nullptr && curEnd >= curBegin) {
			const size_t poseCount = static_cast<size_t>(curEnd - curBegin) / 0xA8u;
			const size_t curPose = static_cast<size_t>(chr.objectBase.animationCounter);
			for (size_t p = curPose + 1; p < poseCount; ++p) {
				const char *posePtr = curBegin + p * 0xA8u;
				const DWORD flags = *reinterpret_cast<const DWORD *>(posePtr + 0x4Cu);
				if ((flags & 0x20u) != 0)
					return rem;
				const short dur = *reinterpret_cast<const short *>(posePtr + 0x08u);
				if (dur > 0)
					rem += static_cast<int>(dur);
			}
		}
		return rem;
	}

	if (act == static_cast<SokuLib::Action>(205)) {
		return getRemainingActionFrames(chr);
	}

	if (act == SokuLib::ACTION_BE6) {
		if (chr.objectBase.actionBlockId >= 1 && (curFlags & 0x20u) != 0)
			return 0;
		const int counter = static_cast<int>(*reinterpret_cast<const short *>(reinterpret_cast<const char *>(&chr) + 0x7D0));
		const int threshold = getBe6MinDashThreshold(chrId);
		// Utsuho's ACTION_GROUNDDASH_RECOVERY starts with 6F of 0x411 (guardable only) before 0x431 (cancellable)
		const int extraPostDash = (chrId == SokuLib::CHARACTER_UTSUHO) ? 6 : 0;
		const bool inStartupBlock =
			(chr.objectBase.actionBlockId == 0) ||
			((chrId == SokuLib::CHARACTER_SAKUYA || chrId == SokuLib::CHARACTER_TENSHI) && chr.objectBase.actionBlockId == 2) ||
			(chrId == SokuLib::CHARACTER_REMILIA && chr.objectBase.actionBlockId == 4);
		if (inStartupBlock) {
			int rem = curBlockRem;
			if (curBegin != nullptr && curEnd != nullptr && curEnd >= curBegin) {
				const size_t poseCount = static_cast<size_t>(curEnd - curBegin) / 0xA8u;
				const size_t curPose = static_cast<size_t>(chr.objectBase.animationCounter);
				for (size_t p = curPose + 1; p < poseCount; ++p) {
					const short dur = *reinterpret_cast<const short *>(curBegin + p * 0xA8u + 0x08u);
					if (dur > 0)
						rem += static_cast<int>(dur);
				}
			}
			int dashRem = threshold - counter;
			// Reimu increments +0x7D0 once during blk=0 pose 3 before entering blk=1
			if (chrId == SokuLib::CHARACTER_REIMU && counter == 0 && dashRem > 0)
				--dashRem;
			if (dashRem < 0)
				dashRem = 0;
			return rem + dashRem + extraPostDash;
		}
		int dashRem = threshold - counter;
		if (dashRem < 0)
			dashRem = 0;
		return dashRem + extraPostDash;
	}

	if (act == SokuLib::ACTION_BE4) {
		if (chrId == SokuLib::CHARACTER_SUIKA) {
			constexpr int kSuikaBe4StopDur = 14; // Suika act=205 total duration (2+3+3+3+3)
			if (chr.objectBase.actionBlockId == 0) {
				int rem = curBlockRem;
				if (curBegin != nullptr && curEnd != nullptr && curEnd >= curBegin) {
					const size_t poseCount = static_cast<size_t>(curEnd - curBegin) / 0xA8u;
					const size_t curPose = static_cast<size_t>(chr.objectBase.animationCounter);
					for (size_t p = curPose + 1; p < poseCount; ++p) {
						const short dur = *reinterpret_cast<const short *>(curBegin + p * 0xA8u + 0x08u);
						if (dur > 0)
							rem += static_cast<int>(dur);
					}
				}
				return rem + 10 + kSuikaBe4StopDur;
			}
			const int counter = static_cast<int>(*reinterpret_cast<const short *>(reinterpret_cast<const char *>(&chr) + 0x7D0));
			int dashRem = 10 - counter;
			if (dashRem < 0)
				dashRem = 0;
			return dashRem + kSuikaBe4StopDur;
		}

		// Check if currently in the final grounded landing block (no following block)
		const auto *nextSeqCheck = *reinterpret_cast<const char *const *>(seqBytes + 0x1C);
		const bool hasNextBlock =
			(nextSeqCheck != nullptr && nextSeqCheck != seqBytes &&
			 *reinterpret_cast<const char *const *>(nextSeqCheck + 0x18) != nullptr);
		if (!hasNextBlock)
			return getRemainingActionFrames(chr);

		// Find the final landing recovery block duration
		const char *lastSeq = seqBytes;
		const char *walkSeq = nextSeqCheck;
		int walkSteps = 0;
		while (walkSeq != nullptr && walkSeq != seqBytes && walkSteps < 32) {
			const auto *prevPtr = *reinterpret_cast<const char *const *>(walkSeq + 0x18);
			if (prevPtr == nullptr)
				break;
			lastSeq = walkSeq;
			walkSeq = *reinterpret_cast<const char *const *>(walkSeq + 0x1C);
			++walkSteps;
		}
		int finalBlockDur = 0;
		const auto *fBegin = *reinterpret_cast<const char *const *>(lastSeq + 0x04);
		const auto *fEnd = *reinterpret_cast<const char *const *>(lastSeq + 0x08);
		if (fBegin != nullptr && fEnd != nullptr && fEnd >= fBegin) {
			const size_t fCount = static_cast<size_t>(fEnd - fBegin) / 0xA8u;
			for (size_t p = 0; p < fCount; ++p) {
				const short dur = *reinterpret_cast<const short *>(fBegin + p * 0xA8u + 0x08u);
				if (dur > 0)
					finalBlockDur += static_cast<int>(dur);
			}
		}

		if (chr.objectBase.position.y > 0.0f || chr.objectBase.speed.y > 0.0f) {
			float simY = chr.objectBase.position.y;
			float simVy = chr.objectBase.speed.y;
			int airFrames = 0;
			while (airFrames < 60 && (simY > 0.0f || simVy > 0.0f)) {
				simVy -= 0.5f;
				simY += simVy;
				++airFrames;
			}
			return airFrames + finalBlockDur;
		}

		// Still in ground startup block before backstep hop launch
		int rem = curBlockRem;
		if (curBegin != nullptr && curEnd != nullptr && curEnd >= curBegin) {
			const size_t poseCount = static_cast<size_t>(curEnd - curBegin) / 0xA8u;
			const size_t curPose = static_cast<size_t>(chr.objectBase.animationCounter);
			for (size_t p = curPose + 1; p < poseCount; ++p) {
				const short dur = *reinterpret_cast<const short *>(curBegin + p * 0xA8u + 0x08u);
				if (dur > 0)
					rem += static_cast<int>(dur);
			}
		}
		return rem + 16 + finalBlockDur;
	}

	if (chr.objectBase.actionBlockId >= 1 && (curFlags & 0x20u) != 0)
		return 0;

	int remaining = curBlockRem;
	int blockId = static_cast<int>(chr.objectBase.actionBlockId);

	if (curBegin != nullptr && curEnd != nullptr && curEnd >= curBegin) {
		const size_t poseCount = static_cast<size_t>(curEnd - curBegin) / 0xA8u;
		const size_t curPose = static_cast<size_t>(chr.objectBase.animationCounter);
		for (size_t p = curPose + 1; p < poseCount; ++p) {
			const char *posePtr = curBegin + p * 0xA8u;
			const DWORD flags = *reinterpret_cast<const DWORD *>(posePtr + 0x4Cu);
			if (blockId >= 1 && (flags & 0x20u) != 0)
				return remaining;
			const short dur = *reinterpret_cast<const short *>(posePtr + 0x08u);
			if (dur > 0)
				remaining += static_cast<int>(dur);
		}
	}

	const auto *nextSeq = *reinterpret_cast<const char *const *>(seqBytes + 0x1C);
	int guardSteps = 0;
	while (nextSeq != nullptr && nextSeq != seqBytes && guardSteps < 32) {
		const auto *prevPtr = *reinterpret_cast<const char *const *>(nextSeq + 0x18);
		if (prevPtr == nullptr)
			break;
		++blockId;
		const auto *nBegin = *reinterpret_cast<const char *const *>(nextSeq + 0x04);
		const auto *nEnd = *reinterpret_cast<const char *const *>(nextSeq + 0x08);
		if (nBegin != nullptr && nEnd != nullptr && nEnd >= nBegin) {
			const size_t nCount = static_cast<size_t>(nEnd - nBegin) / 0xA8u;
			for (size_t p = 0; p < nCount; ++p) {
				const char *posePtr = nBegin + p * 0xA8u;
				const DWORD flags = *reinterpret_cast<const DWORD *>(posePtr + 0x4Cu);
				if (blockId >= 1 && (flags & 0x20u) != 0)
					return remaining;
				const short dur = *reinterpret_cast<const short *>(posePtr + 0x08u);
				if (dur > 0)
					remaining += static_cast<int>(dur);
			}
		}
		nextSeq = *reinterpret_cast<const char *const *>(nextSeq + 0x1C);
		++guardSteps;
	}
	return remaining;
}

void resetPostHitReversalState()
{
	g_postHitArmed = false;
	g_postHitCounting = false;
	g_postHitDelayRemaining = 0;
	g_postHitPreMacroCounting = false;
	g_postHitPreMacroDelayRemaining = 0;
	g_postHitPreFired = false;
	g_postHitLastComboTracked = false;
	g_postHitLastComboHits = 0;
}

void clearDummyNeutralKeyMap(SokuLib::CharacterManager &p2)
{
	p2.keyMap.horizontalAxis = 0;
	p2.keyMap.verticalAxis = 0;
	p2.keyMap.a = 0;
	p2.keyMap.b = 0;
	p2.keyMap.c = 0;
	p2.keyMap.d = 0;
	p2.keyMap.changeCard = 0;
	p2.keyMap.spellcard = 0;
}

void pushInputHistoryMask(SokuLib::CharacterManager &chr, unsigned short mask)
{
	auto *dequePtr = reinterpret_cast<char *>(&chr) + 0x7B0;
	using PushBackFn = void(__thiscall *)(void *, const unsigned short *);
	reinterpret_cast<PushBackFn>(kAddrFnPushInputHistory)(dequePtr, &mask);

	const auto mapSize = *reinterpret_cast<unsigned int *>(dequePtr + 0x08);
	auto &myOff = *reinterpret_cast<unsigned int *>(dequePtr + 0x0C);
	auto &mySize = *reinterpret_cast<unsigned int *>(dequePtr + 0x10);
	while (mySize > 60) {
		++myOff;
		if (mapSize * 8 <= myOff)
			myOff = 0;
		--mySize;
		if (mySize == 0)
			myOff = 0;
	}
}

void clearInjectedP2Inputs(SokuLib::CharacterManager &p2)
{
	auto *p2Bytes = reinterpret_cast<char *>(&p2);
	p2.keyMap.a = 0;
	p2.keyMap.b = 0;
	p2.keyMap.c = 0;
	p2.keyMap.d = 0;
	p2.keyMap.changeCard = 0;
	p2.keyMap.spellcard = 0;
	using ClearFn = void(__thiscall *)(SokuLib::CharacterManager *);
	reinterpret_cast<ClearFn>(kAddrFnClearButtonBuf)(&p2);
	*reinterpret_cast<DWORD *>(p2Bytes + 0x7C4) = 0;
	*reinterpret_cast<DWORD *>(p2Bytes + 0x7C8) = 0;
}

void triggerTalismanReversal(SokuLib::CharacterManager &p2)
{
	auto *p2Bytes = reinterpret_cast<char *>(&p2);
	using ClearCmdBufFn = void(__thiscall *)(SokuLib::CharacterManager *);
	*reinterpret_cast<float *>(p2Bytes + 0x12C) = 0.0f;
	showSystemCardBanner(&p2, 0, 60);
	reinterpret_cast<ClearCmdBufFn>(kAddrFnClearCmdBuf)(&p2);
	setCharacterAction(p2, SokuLib::ACTION_TALISMAN);
}

void buildAfterGuardInput(
	SokuLib::CharacterManager &p2,
	int mode,
	SokuLib::KeyInput &outInput,
	std::vector<unsigned short> &outPrefixMasks)
{
	outInput = SokuLib::KeyInput{};
	outPrefixMasks.clear();

	const int dir = (p2.objectBase.direction >= 0) ? 1 : -1;
	const unsigned short fwdBit  = (dir > 0) ? 0x0002 : 0x0001;
	const unsigned short backBit = (dir > 0) ? 0x0001 : 0x0002;
	constexpr unsigned short downBit = 0x0008;

	// Clear recent 20 frames of input history so stale inputs cannot match another motion
	for (int i = 0; i < 20; ++i)
		outPrefixMasks.push_back(0);

	switch (mode) {
	case 2: // 1A
		outInput.horizontalAxis = -dir;
		outInput.verticalAxis = 1;
		outInput.a = 1;
		break;
	case 3: // 2A
		outInput.verticalAxis = 1;
		outInput.a = 1;
		break;
	case 4: // 4A
		outInput.horizontalAxis = -dir;
		outInput.a = 1;
		break;
	case 5: // 5A
		outInput.a = 1;
		break;
	case 6: // 236B
		outPrefixMasks.push_back(downBit);
		outPrefixMasks.push_back(static_cast<unsigned short>(downBit | fwdBit));
		outInput.horizontalAxis = dir;
		outInput.b = 1;
		break;
	case 7: // 236C
		outPrefixMasks.push_back(downBit);
		outPrefixMasks.push_back(static_cast<unsigned short>(downBit | fwdBit));
		outInput.horizontalAxis = dir;
		outInput.c = 1;
		break;
	case 8: // 623B
		outPrefixMasks.push_back(fwdBit);
		outPrefixMasks.push_back(downBit);
		outInput.horizontalAxis = dir;
		outInput.verticalAxis = 1;
		outInput.b = 1;
		break;
	case 9: // 623C
		outPrefixMasks.push_back(fwdBit);
		outPrefixMasks.push_back(downBit);
		outInput.horizontalAxis = dir;
		outInput.verticalAxis = 1;
		outInput.c = 1;
		break;
	case 10: // 421B
		outPrefixMasks.push_back(backBit);
		outPrefixMasks.push_back(downBit);
		outInput.horizontalAxis = -dir;
		outInput.verticalAxis = 1;
		outInput.b = 1;
		break;
	case 11: // 421C
		outPrefixMasks.push_back(backBit);
		outPrefixMasks.push_back(downBit);
		outInput.horizontalAxis = -dir;
		outInput.verticalAxis = 1;
		outInput.c = 1;
		break;
	case 12: // Use Card
		outInput.spellcard = 1;
		break;
	case 13: // Jump
		outInput.verticalAxis = -1;
		break;
	case 14: // High Jump
		outInput.verticalAxis = -1;
		outInput.d = 1;
		break;
	case AFTER_GUARD_BACK_JUMP: // Back Jump
	case AFTER_GUARD_CHICKEN_GUARD: // Chicken Guard (Back Jump + guard until landing)
		outInput.horizontalAxis = -dir;
		outInput.verticalAxis = -1;
		break;
	case 16: // Back High Jump
		outInput.horizontalAxis = -dir;
		outInput.verticalAxis = -1;
		outInput.d = 1;
		break;
	case 17: // Forward Jump
		outInput.horizontalAxis = dir;
		outInput.verticalAxis = -1;
		break;
	case 18: // Forward High Jump
		outInput.horizontalAxis = dir;
		outInput.verticalAxis = -1;
		outInput.d = 1;
		break;
	case 19: // Dash (NRNR + 6D)
		outPrefixMasks.push_back(fwdBit);
		outPrefixMasks.push_back(0);
		outInput.horizontalAxis = dir;
		outInput.d = 1;
		break;
	case 20: // Backstep (NLNL + 4D)
		outPrefixMasks.push_back(backBit);
		outPrefixMasks.push_back(0);
		outInput.horizontalAxis = -dir;
		outInput.d = 1;
		break;
	default:
		break;
	}
}

void buildAfterAirGuardInput(
	SokuLib::CharacterManager &p2,
	int mode,
	SokuLib::KeyInput &outInput,
	std::vector<unsigned short> &outPrefixMasks)
{
	outInput = SokuLib::KeyInput{};
	outPrefixMasks.clear();

	const int dir = (p2.objectBase.direction >= 0) ? 1 : -1;
	const unsigned short fwdBit  = (dir > 0) ? 0x0002 : 0x0001;
	const unsigned short backBit = (dir > 0) ? 0x0001 : 0x0002;

	// Clear recent 20 frames of input history so stale inputs cannot match another motion
	for (int i = 0; i < 20; ++i)
		outPrefixMasks.push_back(0);

	switch (mode) {
	case 1: // JA
		outInput.a = 1;
		break;
	case 2: // J6A
		outInput.horizontalAxis = dir;
		outInput.a = 1;
		break;
	case 3: // J2A
		outInput.verticalAxis = 1;
		outInput.a = 1;
		break;
	case 4: // J8A
		outInput.verticalAxis = -1;
		outInput.a = 1;
		break;
	case 5: // Forward Air Dash (NRNR + 6D)
		outPrefixMasks.push_back(fwdBit);
		outPrefixMasks.push_back(0);
		outInput.horizontalAxis = dir;
		outInput.d = 1;
		break;
	case 6: // Backward Air Dash (NLNL + 4D)
		outPrefixMasks.push_back(backBit);
		outPrefixMasks.push_back(0);
		outInput.horizontalAxis = -dir;
		outInput.d = 1;
		break;
	default:
		break;
	}
}

void buildAfterBeInput(
	SokuLib::CharacterManager &p2,
	int mode,
	SokuLib::KeyInput &outInput,
	std::vector<unsigned short> &outPrefixMasks)
{
	outInput = SokuLib::KeyInput{};
	outPrefixMasks.clear();

	const int dir = (p2.objectBase.direction >= 0) ? 1 : -1;
	const unsigned short fwdBit  = (dir > 0) ? 0x0002 : 0x0001;
	const unsigned short backBit = (dir > 0) ? 0x0001 : 0x0002;

	// Clear recent 20 frames of input history so stale inputs cannot trigger air dashes when flying
	for (int i = 0; i < 20; ++i)
		outPrefixMasks.push_back(0);

	switch (mode) {
	case AFTER_BE_JA:
		outInput.a = 1;
		break;
	case AFTER_BE_J6A:
		outInput.horizontalAxis = dir;
		outInput.a = 1;
		break;
	case AFTER_BE_J2A:
		outInput.verticalAxis = 1;
		outInput.a = 1;
		break;
	case AFTER_BE_J8A:
		outInput.verticalAxis = -1;
		outInput.a = 1;
		break;
	case AFTER_BE_FLY_1:
		outInput.horizontalAxis = -dir;
		outInput.verticalAxis = 1;
		outInput.d = 1;
		break;
	case AFTER_BE_FLY_2:
		outInput.verticalAxis = 1;
		outInput.d = 1;
		break;
	case AFTER_BE_FLY_3:
		outInput.horizontalAxis = dir;
		outInput.verticalAxis = 1;
		outInput.d = 1;
		break;
	case AFTER_BE_FLY_4:
		outInput.horizontalAxis = -dir;
		outInput.d = 1;
		break;
	case AFTER_BE_FLY_6:
		outInput.horizontalAxis = dir;
		outInput.d = 1;
		break;
	case AFTER_BE_FLY_7:
		outInput.horizontalAxis = -dir;
		outInput.verticalAxis = -1;
		outInput.d = 1;
		break;
	case AFTER_BE_FLY_8:
		outInput.verticalAxis = -1;
		outInput.d = 1;
		break;
	case AFTER_BE_FLY_9:
		outInput.horizontalAxis = dir;
		outInput.verticalAxis = -1;
		outInput.d = 1;
		break;
	case AFTER_BE_FWD_AIRDASH:
		outPrefixMasks.push_back(fwdBit);
		outPrefixMasks.push_back(0);
		outInput.horizontalAxis = dir;
		break;
	case AFTER_BE_BACK_AIRDASH:
		outPrefixMasks.push_back(backBit);
		outPrefixMasks.push_back(0);
		outInput.horizontalAxis = -dir;
		break;
	default:
		break;
	}
}

bool triggerYoigoshiZeni(SokuLib::CharacterManager &p2)
{
	auto *p2Bytes = reinterpret_cast<char *>(&p2);
	const auto action = p2.objectBase.action;
	const bool isGroundRightBlock =
		(action >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
		 action <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN);
	const bool isAirGuard = (action == SokuLib::ACTION_AIR_GUARD);
	if (!isGroundRightBlock && !isAirGuard)
		return false;
	const auto *frameData = p2.objectBase.frameData;
	if (!frameData)
		return false;
	const DWORD frameFlags = *reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(frameData) + 0x4C);
	if ((frameFlags & 0x20u) == 0)
		return false;
	if (*reinterpret_cast<unsigned char *>(p2Bytes + 0x83C) != 0)
		return false;

	using ClearCmdBufFn = void(__thiscall *)(SokuLib::CharacterManager *);
	using ConsumeSpiritFn = void(__thiscall *)(SokuLib::CharacterManager *, int, int);
	using SpawnEffectFn = void(__thiscall *)(SokuLib::CharacterManager *, int, float, float, int, int);

	reinterpret_cast<ClearCmdBufFn>(kAddrFnClearCmdBuf)(&p2);
	reinterpret_cast<ConsumeSpiritFn>(kAddrFnConsumeSpirit)(&p2, 200, 140);
	*reinterpret_cast<float *>(p2Bytes + 0x838) = 15.0f;
	*reinterpret_cast<unsigned char *>(p2Bytes + 0x83C) = 1;
	const bool isCrouchGuard =
		(action >= SokuLib::ACTION_RIGHTBLOCK_LOW_SMALL_BLOCKSTUN &&
		 action <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN);
	const float effY = p2.objectBase.position.y + (isCrouchGuard ? 50.0f : 100.0f);
	const int dir = static_cast<int>(static_cast<unsigned char>(p2.objectBase.direction));
	reinterpret_cast<SpawnEffectFn>(kAddrFnSpawnEffect)(&p2, 0x47, p2.objectBase.position.x, effY, dir, 1);
	return true;
}

bool triggerBorderEscape(SokuLib::CharacterManager &p2, int beDir) // 0=Up(2D), 1=1(1D), 2=Fwd(6D), 3=Back(4D)
{
	auto *p2Bytes = reinterpret_cast<char *>(&p2);
	const auto action = p2.objectBase.action;
	const bool isGroundRightBlock =
		(action >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
		 action <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN);
	const bool isAirGuard = (action == SokuLib::ACTION_AIR_GUARD);
	if (!isGroundRightBlock && !isAirGuard)
		return false;
	const auto *frameData = p2.objectBase.frameData;
	if (!frameData)
		return false;
	const DWORD frameFlags = *reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(frameData) + 0x4C);
	if ((frameFlags & (0x20u | 0x200000u)) == 0)
		return false;
	if (*reinterpret_cast<unsigned char *>(p2Bytes + 0x80E) != 0)
		return false;
	const int weatherCostFlag = *reinterpret_cast<int *>(p2Bytes + 0x52C);
	if (p2.maxSpirit < 200 && weatherCostFlag != 0)
		return false;

	int beAction = SokuLib::ACTION_BE2;
	if (isAirGuard) {
		beAction = (beDir == 2) ? SokuLib::ACTION_jBE6 : SokuLib::ACTION_jBE4;
	} else if (beDir == 0) {
		beAction = SokuLib::ACTION_BE2;
	} else if (beDir == 1) {
		beAction = SokuLib::ACTION_BE1;
	} else if (beDir == 2) {
		beAction = SokuLib::ACTION_BE6;
	} else {
		beAction = SokuLib::ACTION_BE4;
	}

	using ClearCmdBufFn = void(__thiscall *)(SokuLib::CharacterManager *);
	using BreakSpiritFn = void(__thiscall *)(SokuLib::CharacterManager *, int);

	*reinterpret_cast<float *>(p2Bytes + 0x12C) = 0.0f;
	reinterpret_cast<ClearCmdBufFn>(kAddrFnClearCmdBuf)(&p2);
	setCharacterAction(p2, beAction);
	if (weatherCostFlag != 0)
		reinterpret_cast<BreakSpiritFn>(kAddrFnBreakSpiritOrb)(&p2, 1);
	return true;
}

bool triggerRyuugyoHagoromo(SokuLib::CharacterManager &p2)
{
	auto *p2Bytes = reinterpret_cast<char *>(&p2);
	const auto action = p2.objectBase.action;
	const bool isGroundRightBlock =
		(action >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
		 action <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN);
	if (!isGroundRightBlock)
		return false;
	const auto *frameData = p2.objectBase.frameData;
	if (!frameData)
		return false;
	const DWORD frameFlags = *reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(frameData) + 0x4C);
	if ((frameFlags & 0x20u) == 0)
		return false;

	using ClearCmdBufFn = void(__thiscall *)(SokuLib::CharacterManager *);

	*reinterpret_cast<float *>(p2Bytes + 0x12C) = 0.0f;
	showSystemCardBanner(&p2, 13, 60);
	reinterpret_cast<ClearCmdBufFn>(kAddrFnClearCmdBuf)(&p2);
	setCharacterAction(p2, SokuLib::ACTION_HANGEKI);
	return true;
}

bool tryTriggerGuardReversal(SokuLib::CharacterManager &p2, int mode)
{
	switch (mode) {
	case GUARD_REV_ZENI: // Yoigoshi no Zeni (no card banner)
	case GUARD_REV_ZENI_ONCE: // Yoigoshi no Zeni (once per continuous blockstun)
		return triggerYoigoshiZeni(p2);
	case GUARD_REV_HAGOROMO: // Ryuugyo no Hagoromo (Action 696, ground right-block only, with card banner)
		return triggerRyuugyoHagoromo(p2);
	case GUARD_REV_BE_UP: // Up Border Escape (2D)
	case GUARD_REV_BE_1: // 1 Border Escape (1D)
	case GUARD_REV_BE_FWD: // Forward Border Escape (6D)
	case GUARD_REV_BE_BACK: // Back Border Escape (4D)
		return triggerBorderEscape(p2, mode - GUARD_REV_BE_UP);
	case GUARD_REV_ZENI_BE_UP: // Zeni + Up Border Escape (BE fires 1 frame after Zeni)
	case GUARD_REV_ZENI_BE_1: // Zeni + 1 Border Escape (BE fires 1 frame after Zeni)
	case GUARD_REV_ZENI_BE_FWD: // Zeni + Forward Border Escape (BE fires 1 frame after Zeni)
	case GUARD_REV_ZENI_BE_BACK: { // Zeni + Back Border Escape (BE fires 1 frame after Zeni)
		const int beDir = mode - GUARD_REV_ZENI_BE_UP;
		if (triggerYoigoshiZeni(p2)) {
			g_guardReversalPendingBeDir = beDir;
			return true;
		}
		return triggerBorderEscape(p2, beDir);
	}
	default:
		return false;
	}
}

void refillInfiniteSpirit(SokuLib::CharacterManager &chr);
bool startMacroPlayback(SokuLib::CharacterManager &p2);
bool startRandomMacroPlayback(SokuLib::CharacterManager &p2);
void stepMacroPlayback(SokuLib::CharacterManager &p2);

bool rollGuardReversalChance()
{
	const int prob = getConfiguredTriggerGuardProb();
	if (prob >= 100)
		return true;
	std::uniform_int_distribution<int> dist(0, 99);
	return dist(g_rng) < prob;
}

void updateGuardReversal(SokuLib::CharacterManager &p2)
{
	const int groundMode = getConfiguredGuardReversalMode();
	const int airMode = getConfiguredAirGuardReversalMode();
	const bool overwrite = isGuardReversalOverwriteEnabled();
	const int triggerCount = getConfiguredTriggerGuardCount(); // 1..30 = consecutive guard count
	const auto action = p2.objectBase.action;
	const bool isAirGuard = (action == SokuLib::ACTION_AIR_GUARD);
	const bool isGroundRightBlock =
		(action >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
		 action <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN);
	const bool isGroundWrongBlock =
		(action >= SokuLib::ACTION_WRONGBLOCK_HIGH_SMALL_BLOCKSTUN &&
		 action <= SokuLib::ACTION_WRONGBLOCK_LOW_HUGE_BLOCKSTUN);
	const bool isZeniOnce = (!isAirGuard && groundMode == GUARD_REV_ZENI_ONCE);
	const bool isMacroGuardRev = isAirGuard
		? (airMode == 3 || airMode == 4)
		: (groundMode == GUARD_REV_MACRO || groundMode == GUARD_REV_RANDOM_MACRO);

	const bool inAnyGuard = isAirGuard
		? (airMode != 0)
		: (groundMode != GUARD_REV_NONE && (isGroundRightBlock || isGroundWrongBlock));

	if (!inAnyGuard) {
		resetGuardReversalState();
		return;
	}

	// Fallback if guard state was entered without passing through checkGuard (e.g. unpausing mid-blockstun)
	if (g_continuousGuardCount <= 0)
		g_continuousGuardCount = 1;

	// When Action Overwrite is ON (and not Zeni-Once / Macro), do not fire during wrong-block,
	// while preserving g_continuousGuardCount across the continuous blockstring.
	if (!isAirGuard && isGroundWrongBlock && overwrite && !isZeniOnce && !isMacroGuardRev) {
		g_guardReversalActive = false;
		g_guardReversalFired = false;
		g_guardReversalDelayRemaining = 0;
		g_guardReversalPendingBeDir = -1;
		return;
	}

	if (g_continuousGuardCount < triggerCount)
		return;

	const bool oppTimeStop =
		(p2.objectBase.opponent != nullptr && p2.objectBase.opponent->timeStop > 0);
	// Macro / Random Macro starts immediately from the guard frame without waiting for hitstop to end.
	if ((!isMacroGuardRev && p2.objectBase.hitstop > 0) || oppTimeStop)
		return;

	if (g_guardReversalPendingBeDir >= 0) {
		const int pendingDir = g_guardReversalPendingBeDir;
		g_guardReversalPendingBeDir = -1;
		if (!isAirGuard && isGroundRightBlock && triggerBorderEscape(p2, pendingDir)) {
			refillInfiniteSpirit(p2);
		}
		return;
	}

	if (isZeniOnce) {
		// Fire Yoigoshi no Zeni once during a continuous blockstring as soon as it becomes usable
		if (g_guardReversalFired || g_guardReversalZeniOnceDone)
			return;
		if (!isGroundRightBlock)
			return;
		if (*reinterpret_cast<unsigned char *>(reinterpret_cast<char *>(&p2) + 0x83C) != 0)
			return;
		if (!g_guardReversalActive) {
			g_guardReversalActive = true;
			g_guardReversalDelayRemaining = getConfiguredGuardReversalDelay();
		}
		if (g_guardReversalDelayRemaining > 0) {
			--g_guardReversalDelayRemaining;
			return;
		}
		if (!rollGuardReversalChance()) {
			g_guardReversalFired = true;
			return;
		}
		if (triggerYoigoshiZeni(p2)) {
			refillInfiniteSpirit(p2);
			g_guardReversalFired = true;
			g_guardReversalZeniOnceDone = true;
		}
		return;
	}

	if (!g_guardReversalActive) {
		g_guardReversalActive = true;
		g_guardReversalFired = false;
		g_guardReversalDelayRemaining = getConfiguredGuardReversalDelay();
	}

	if (g_guardReversalFired)
		return;

	if (g_guardReversalDelayRemaining > 0) {
		--g_guardReversalDelayRemaining;
		return;
	}

	if (!rollGuardReversalChance()) {
		g_guardReversalFired = true;
		return;
	}

	bool triggered = false;
	if (isAirGuard) {
		if (airMode == 1) {
			triggered = triggerBorderEscape(p2, 2); // Forward Air BE (jBE6)
		} else if (airMode == 2) {
			triggered = triggerBorderEscape(p2, 3); // Backward Air BE (jBE4)
		} else if (airMode == 3 || airMode == 4) {
			const bool started = (airMode == 4) ? startRandomMacroPlayback(p2) : startMacroPlayback(p2);
			if (started) {
				g_macroPlayOrigin = MacroPlayOrigin::GuardMid;
				stepMacroPlayback(p2);
				triggered = true;
			}
		}
	} else if (isGroundRightBlock || (isGroundWrongBlock && isMacroGuardRev)) {
		if (groundMode == GUARD_REV_MACRO || groundMode == GUARD_REV_RANDOM_MACRO) {
			const bool started = (groundMode == GUARD_REV_RANDOM_MACRO)
				? startRandomMacroPlayback(p2)
				: startMacroPlayback(p2);
			if (started) {
				g_macroPlayOrigin = MacroPlayOrigin::GuardMid;
				stepMacroPlayback(p2);
				triggered = true;
			}
		} else if (isGroundRightBlock) {
			triggered = tryTriggerGuardReversal(p2, groundMode);
		}
	}
	if (triggered)
		refillInfiniteSpirit(p2);
	g_guardReversalFired = true;
}

// Page 1, Menu 12: 0=Normal, 1=Instant Recovery (1P & 2P)
bool isInstantSpiritRecoveryEnabled()
{
	return g_guardPageState.values[11] != 0;
}

// Page 1, Menu 13: 0=Off, 1=1P, 2=2P, 3=Both
bool isInfiniteSpiritFor(const SokuLib::CharacterManager *chr)
{
	const int mode = g_guardPageState.values[12];
	if (mode == 0 || !chr)
		return false;
	const auto &mgr = SokuLib::getBattleMgr();
	if (chr == &mgr.leftCharacterManager)
		return (mode == 1 || mode == 3);
	if (chr == &mgr.rightCharacterManager)
		return (mode == 2 || mode == 3);
	return false;
}

// Page 1, Menu 14: 0=Off, 1=1P, 2=2P, 3=Both
bool isInfiniteCardsFor(const SokuLib::CharacterManager *chr)
{
	const int mode = g_guardPageState.values[13];
	if (mode == 0 || !chr)
		return false;
	const auto &mgr = SokuLib::getBattleMgr();
	if (chr == &mgr.leftCharacterManager)
		return (mode == 1 || mode == 3);
	if (chr == &mgr.rightCharacterManager)
		return (mode == 2 || mode == 3);
	return false;
}

void refillInfiniteSpirit(SokuLib::CharacterManager &chr)
{
	if (!isInfiniteSpiritFor(&chr))
		return;

	chr.maxSpirit = 1000;
	chr.currentSpirit = 1000;
	chr.spiritRegenDelay = 0;
	chr.timeWithBrokenOrb = 0;
}

void applyCharacterSkillSettings(SokuLib::CharacterManager &chr, int playerIdx)
{
	const auto chrId = static_cast<SokuLib::Character>(chr.characterIndex);
	const auto &specPage = getCharPageSpec(chrId);
	const auto &page = getCharPageState(playerIdx, chrId);

	auto *skillLevelB = reinterpret_cast<signed char *>(&chr) + 0x6C4;
	bool updated = false;

	for (int i = 0; i < specPage.itemCount; ++i) {
		const auto &item = specPage.items[i];
		if (item.skillIndex < 0 || item.skillIndex >= 32)
			continue;

		updated = true;
		const int rawLevel = item.minVal + page.values[i];
		if (page.checked[i]) {
			// Alt/rewrite skills require level >= 1 in th123 to dispatch on command input
			const int effectiveLevel = (item.isAltSkill && rawLevel < 1) ? 1 : rawLevel;
			skillLevelB[item.skillIndex] = static_cast<signed char>(effectiveLevel);
		} else {
			skillLevelB[item.skillIndex] = -1;
		}
	}

	if (updated) {
		using SyncSkillLevelsFn = void(__thiscall *)(SokuLib::CharacterManager *);
		reinterpret_cast<SyncSkillLevelsFn>(kAddrFnSyncSkillLevels)(&chr);
	}

	const int p = (playerIdx == 1) ? 1 : 0;
	const bool forceSync = g_charBuffDirty[p];
	auto *chrBytes = reinterpret_cast<char *>(&chr);

	for (int i = 0; i < specPage.itemCount; ++i) {
		const auto &item = specPage.items[i];
		if (item.buffKind == CharBuffKind::None)
			continue;

		const int val = item.minVal + page.values[i];
		switch (item.buffKind) {
		case CharBuffKind::ControlRod:
			if (val > 0 || forceSync)
				*reinterpret_cast<float *>(chrBytes + 0x844) = static_cast<float>(val);
			break;
		case CharBuffKind::SacrificialDoll:
			if (val > 0 || forceSync)
				*reinterpret_cast<float *>(chrBytes + 0x840) = static_cast<float>(val);
			break;
		case CharBuffKind::TenguFan:
			if (val > 0 || forceSync)
				*reinterpret_cast<short *>(chrBytes + 0x834) = static_cast<short>(val);
			break;
		case CharBuffKind::ThreeDrops: {
			auto &drops = *reinterpret_cast<short *>(chrBytes + 0x850);
			auto &invulTimer = *reinterpret_cast<short *>(chrBytes + 0x852);
			if (val >= 3) {
				drops = 3;
				invulTimer = (val == 3) ? 420 : 840;
				g_dropsInvulApplied[p] = true;
			} else {
				if (g_dropsInvulApplied[p] || forceSync) {
					invulTimer = 0;
					*reinterpret_cast<int *>(chrBytes + 0x114) = 0;
					drops = static_cast<short>(val);
					g_dropsInvulApplied[p] = false;
				} else if (val > 0 && invulTimer <= 0 && drops < val) {
					drops = static_cast<short>(val);
				}
			}
			break;
		}
		case CharBuffKind::None:
		default:
			break;
		}
	}

	if (forceSync)
		g_charBuffDirty[p] = false;

	// Character-specific extra items (item 17, index 16)
	if (chrId == SokuLib::CHARACTER_SAKUYA && page.values[16] == 1) {
		// Private Square (+0x892): preserve even/odd parity so half-speed slowdown (0x004E786E) works identically
		auto &privSq = *reinterpret_cast<short *>(chrBytes + 0x892);
		if (privSq > 0 && privSq < 290)
			privSq = static_cast<short>(290 + (privSq & 1));
	} else if (chrId == SokuLib::CHARACTER_SUIKA && page.values[16] == 1) {
		// Missing Purple Power (+0x892): 480f timer -> keep at 470 while active
		auto &mppTimer = *reinterpret_cast<short *>(chrBytes + 0x892);
		if (mppTimer > 0 && mppTimer < 470)
			mppTimer = 470;
	} else if (chrId == SokuLib::CHARACTER_YOUMU && page.values[16] == 1) {
		// Youmu Clone / Teketen (+0x8D6): 600f timer -> keep at 590 while active
		auto &cloneTimer = *reinterpret_cast<short *>(chrBytes + 0x8D6);
		if (cloneTimer > 0 && cloneTimer < 590)
			cloneTimer = 590;
	} else if (chrId == SokuLib::CHARACTER_YUKARI) {
		// Yukari Pillow absorbed count (+0x892, short): reset to 0 when explicitly lowered to 0
		if (forceSync && page.values[16] == 0)
			*reinterpret_cast<short *>(chrBytes + 0x892) = 0;
	} else if (chrId == SokuLib::CHARACTER_YUYUKO) {
		// Yuyuko Resurrection Butterfly level (+0x8A0, int, 0..4)
		const int lv = page.values[16];
		if (lv > 0 || forceSync)
			*reinterpret_cast<int *>(chrBytes + 0x8A0) = lv;
	} else if (chrId == SokuLib::CHARACTER_REISEN) {
		// Reisen Elixir count (+0x8A0, int, 0..3): allow 4th-use explosion when set to 3
		const int lv = page.values[16];
		auto &elixir = *reinterpret_cast<int *>(chrBytes + 0x8A0);
		if (forceSync)
			elixir = lv;
		else if (lv > 0 && elixir < lv)
			elixir = lv;
	} else if (chrId == SokuLib::CHARACTER_SANAE) {
		// Sanae MAX gauge (item 18, index 17): 0=None, 1=Kanako(+0x89C), 2=Suwako(+0x8A0), 3=Both
		const int maxGauge = page.values[17];
		if (maxGauge == 1 || maxGauge == 3)
			*reinterpret_cast<int *>(chrBytes + 0x89C) = 0;
		if (maxGauge == 2 || maxGauge == 3)
			*reinterpret_cast<int *>(chrBytes + 0x8A0) = 0;
	} else if (chrId == SokuLib::CHARACTER_PATCHOULI && page.values[19] == 1) {
		// Patchouli Philosopher's Stone (+0x890, short): 1200f timer -> keep at 1190 while active
		auto &stoneTimer = *reinterpret_cast<short *>(chrBytes + 0x890);
		if (stoneTimer > 0 && stoneTimer < 1190)
			stoneTimer = 1190;
	}
}

unsigned short rollConfiguredGroundTech()
{
	// Matches CharacterManager+0x7D0 values in th123.exe (0x0048536F..0x004853A8):
	// 0 = Neutral (ACTION_NEUTRAL_TECH 0xC7), 1 = Forward (0xC5), 2 = Backward (0xC6)
	switch (getConfiguredGroundTechMode()) {
	case 0: // Neutral
		return 0;
	case 1: // Front
		return 1;
	case 2: // Back
		return 2;
	case 3: // Random (Neutral / Front / Back)
		return static_cast<unsigned short>(g_rng() % 3);
	case 4: // Front / Neutral
		return (g_rng() & 1) ? 1 : 0;
	case 5: // Neutral / Back
		return (g_rng() & 1) ? 0 : 2;
	default:
		return 0;
	}
}

bool canAirTechThisFrame(const SokuLib::CharacterManager *chr)
{
	if (!chr || chr->realLimit >= 100)
		return false;
	const auto airFlag = *reinterpret_cast<const short *>(reinterpret_cast<const char *>(chr) + 0x184);
	if (airFlag <= 0)
		return false;
	const auto *frameData = chr->objectBase.frameData;
	if (frameData != nullptr) {
		const DWORD flags = *reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(frameData) + 0x4C);
		if (flags & 0x100000)
			return false;
	}
	return true;
}

SokuLib::AirTechDir rollConfiguredAirTech()
{
	switch (getConfiguredAirTechMode()) {
	case 0: // None
		return SokuLib::AIRTECH_OFF;
	case 1: // Front
		return SokuLib::AIRTECH_FRONT;
	case 2: // Back
		return SokuLib::AIRTECH_BACK;
	case 3: // Random (None / Front / Back)
		switch (g_rng() % 3) {
		case 0:  return SokuLib::AIRTECH_OFF;
		case 1:  return SokuLib::AIRTECH_FRONT;
		default: return SokuLib::AIRTECH_BACK;
		}
	case 4: // Front / None
		return (g_rng() & 1) ? SokuLib::AIRTECH_FRONT : SokuLib::AIRTECH_OFF;
	case 5: // None / Back
		return (g_rng() & 1) ? SokuLib::AIRTECH_OFF : SokuLib::AIRTECH_BACK;
	default:
		return SokuLib::AIRTECH_OFF;
	}
}

bool isPracticeBattleScene()
{
	return (SokuLib::sceneId == SokuLib::SCENE_BATTLE) &&
		(SokuLib::mainMode == SokuLib::BATTLE_MODE_PRACTICE) &&
		(SokuLib::subMode != SokuLib::BATTLE_SUBMODE_REPLAY);
}

bool isActivePracticeBattle()
{
	return isPracticeBattleScene() && SokuLib::menuManager.empty();
}

void updateDelayedInputCounters(SokuLib::KeyInput &state, const SokuLib::KeyInput &sample)
{
	state.a          = sample.a          ? (state.a + 1)          : 0;
	state.b          = sample.b          ? (state.b + 1)          : 0;
	state.c          = sample.c          ? (state.c + 1)          : 0;
	state.d          = sample.d          ? (state.d + 1)          : 0;
	state.changeCard = sample.changeCard ? (state.changeCard + 1) : 0;
	state.spellcard  = sample.spellcard  ? (state.spellcard + 1)  : 0;

	if (sample.horizontalAxis == 0)
		state.horizontalAxis = 0;
	else if (sample.horizontalAxis > 0)
		state.horizontalAxis = (state.horizontalAxis > 0 ? state.horizontalAxis : 0) + 1;
	else
		state.horizontalAxis = (state.horizontalAxis < 0 ? state.horizontalAxis : 0) - 1;

	if (sample.verticalAxis == 0)
		state.verticalAxis = 0;
	else if (sample.verticalAxis > 0)
		state.verticalAxis = (state.verticalAxis > 0 ? state.verticalAxis : 0) + 1;
	else
		state.verticalAxis = (state.verticalAxis < 0 ? state.verticalAxis : 0) - 1;
}

void applyInputDelay(SokuLib::KeyInput &input, InputDelayBuffer &buf, int delayFrames)
{
	while (static_cast<int>(buf.queue.size()) < delayFrames)
		buf.queue.push_front(SokuLib::KeyInput{});
	while (static_cast<int>(buf.queue.size()) > delayFrames)
		buf.queue.pop_front();

	buf.queue.push_back(input);
	const SokuLib::KeyInput delayed = buf.queue.front();
	buf.queue.pop_front();

	updateDelayedInputCounters(buf.state, delayed);
	input = buf.state;
}

void __fastcall KeymapManager_SetInputs(SokuLib::KeymapManager *This)
{
	if (This == &g_virtual2PKeymapMgr) {
		This->input = g_redirected2PInput;
		This->pause = 0;
		This->select = 0;
		return;
	}

	(This->*ogKeymapManagerSetInputs)();

	auto *p1Km = *reinterpret_cast<SokuLib::KeymapManager **>(kAddrP1KeymapMgrPtr);
	auto *p2Km = *reinterpret_cast<SokuLib::KeymapManager **>(kAddrP2KeymapMgrPtr);

	const int delayFrames = getConfiguredInputDelay();
	if (delayFrames > 0 && isActivePracticeBattle()) {
		if (This == p1Km)
			applyInputDelay(This->input, g_delayP1, delayFrames);
		else if (This == p2Km)
			applyInputDelay(This->input, g_delayP2, delayFrames);
	} else {
		if (!g_delayP1.queue.empty())
			g_delayP1.reset();
		if (!g_delayP2.queue.empty())
			g_delayP2.reset();
	}

	if ((g_suppressP1InputThisCall || g_injectP1MacroInputThisCall) && This == p1Km && isActivePracticeBattle()) {
		g_savedP1KmInput = This->input;
		if (g_suppressP1InputThisCall)
			g_redirected2PInput = This->input;
		g_p1InputSaved = true;
		This->input = g_injectP1MacroInputThisCall ? g_p1MacroPlayInputState : SokuLib::KeyInput{};
	}
}

float getEffectiveInitPosX(bool isP2)
{
	const int slot = isP2 ? 1 : 0;
	const int val = g_initPosValues[slot];
	if (val >= kStageMinPosX && val <= kStageMaxPosX)
		return static_cast<float>(val);
	return static_cast<float>(kDefaultInitPos[slot]);
}

void resetCharacterToStartPos(SokuLib::CharacterManager &chr, float startX, SokuLib::Direction startDir)
{
	auto *bytes = reinterpret_cast<char *>(&chr);
	chr.objectBase.position.x = startX;
	chr.objectBase.position.y = 0.0f;
	chr.objectBase.direction = startDir;
	chr.objectBase.speed.x = 0.0f;
	chr.objectBase.speed.y = 0.0f;
	chr.objectBase.gravity.x = 0.0f;
	chr.objectBase.gravity.y = 0.0f;
	chr.objectBase.hitstop = 0;
	chr.untech = 0;
	chr.realLimit = 0;
	chr.damageLimited = false;

	*reinterpret_cast<float *>(bytes + 0x12C) = 0.0f;
	*reinterpret_cast<float *>(bytes + 0x1A4) = 0.0f;
	*reinterpret_cast<float *>(bytes + 0x1A8) = 0.0f;
	*reinterpret_cast<float *>(bytes + 0x744) = 0.0f;
	*reinterpret_cast<float *>(bytes + 0x748) = 0.0f;
	*reinterpret_cast<float *>(bytes + 0x74C) = 0.0f;
	*reinterpret_cast<float *>(bytes + 0x838) = 0.0f;
	*reinterpret_cast<unsigned char *>(bytes + 0x83C) = 0;

	using ClearFn = void(__thiscall *)(SokuLib::CharacterManager *);
	reinterpret_cast<ClearFn>(kAddrFnClearButtonBuf)(&chr);
	reinterpret_cast<ClearFn>(kAddrFnClearCmdBuf)(&chr);
	*reinterpret_cast<DWORD *>(bytes + 0x7C4) = 0;
	*reinterpret_cast<DWORD *>(bytes + 0x7C8) = 0;
	setCharacterAction(chr, SokuLib::ACTION_IDLE);
}

void resetPracticeToInitialPositions()
{
	auto *battleMgr = *reinterpret_cast<SokuLib::BattleManager **>(SokuLib::ADDR_BATTLE_MANAGER);
	if (!battleMgr)
		return;
	auto &p1 = battleMgr->leftCharacterManager;
	auto &p2 = battleMgr->rightCharacterManager;

	const float p1X = getEffectiveInitPosX(false);
	const float p2X = getEffectiveInitPosX(true);
	const SokuLib::Direction p1Dir = (p1X <= p2X) ? SokuLib::RIGHT : SokuLib::LEFT;
	const SokuLib::Direction p2Dir = (p1X <= p2X) ? SokuLib::LEFT : SokuLib::RIGHT;

	resetCharacterToStartPos(p1, p1X, p1Dir);
	resetCharacterToStartPos(p2, p2X, p2Dir);

	auto resetPlayerHp = [](SokuLib::CharacterManager &chr, int idx) {
		const short targetHp = static_cast<short>(g_hpValues[idx]);
		chr.objectBase.hp = targetHp;
		*reinterpret_cast<short *>(reinterpret_cast<char *>(&chr) + 0x498) = targetHp;
		g_hpNeedsApply[idx] = false;
	};
	resetPlayerHp(p1, 0);
	resetPlayerHp(p2, 1);

	g_airTechRolled = false;
	g_airTechDelayRemaining = 0;
	g_groundTechRolled = false;
	resetGuardReversalState();
	resetPostGuardReversalState();
	resetPostAirGuardReversalState();
	resetPostBeReversalState();
	resetWakeupReversalState();
	resetPostHitReversalState();
	g_timedGuardFrames = 0;
	resetChickenGuardState();
	g_backWalkApplied = false;
	g_autoJumpApplied = false;
	stopMacroPlayback();
	stop1PMacroPlayback();
	resetFrameAdvTracker(true);
	resetKeyLogTracker();
	g_postGuardCleanupNextFrame = false;

	using CameraSnapFn = void(__thiscall *)(void *, float *, float *, float *, float *);
	reinterpret_cast<CameraSnapFn>(kAddrFnCameraSnap)(
		reinterpret_cast<void *>(kAddrCameraObj),
		&p1.objectBase.position.x,
		&p1.objectBase.position.y,
		&p2.objectBase.position.x,
		&p2.objectBase.position.y);
	SokuLib::playSEWaveBuffer(0x27);
}

std::wstring sjisToWide(const char *sjis);

bool saveRecordedMacroFileForPlayer(int playerIdx, const std::string &content)
{
	if (g_moduleDirW.empty())
		return false;
	const auto chrId = getActivePlayerCharacter(playerIdx == 1);
	const auto chrIdx = static_cast<size_t>(chrId);
	if (chrIdx >= 20 || chrIdx >= kCharacterNamesShiftJIS.size())
		return false;

	const std::wstring charName = sjisToWide(kCharacterNamesShiftJIS[chrIdx]);
	if (charName.empty())
		return false;

	std::wstring dirPath = g_moduleDirW;
	if (!dirPath.empty() && dirPath.back() != L'\\' && dirPath.back() != L'/')
		dirPath.push_back(L'\\');
	dirPath += charName;

	if (::GetFileAttributesW(dirPath.c_str()) == INVALID_FILE_ATTRIBUTES)
		::CreateDirectoryW(dirPath.c_str(), nullptr);

	const std::wstring filePath = dirPath + L"\\macro.mcr";
	HANDLE hFile = ::CreateFileW(
		filePath.c_str(),
		GENERIC_WRITE,
		FILE_SHARE_READ,
		nullptr,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		nullptr);
	if (hFile == INVALID_HANDLE_VALUE)
		return false;

	DWORD written = 0;
	const BOOL ok = ::WriteFile(
		hFile,
		content.data(),
		static_cast<DWORD>(content.size()),
		&written,
		nullptr);
	::CloseHandle(hFile);
	return ok != FALSE && written == content.size();
}

bool saveRecordedMacroFile(const std::string &content)
{
	return saveRecordedMacroFileForPlayer(1, content);
}

MacroInputState sampleMacroInputState(const SokuLib::CharacterManager &p2, const SokuLib::KeyInput &in)
{
	MacroInputState st{};
	const int facing = (p2.objectBase.direction >= 0) ? 1 : -1;
	const int rawH = (in.horizontalAxis == 0) ? 0 : (in.horizontalAxis > 0 ? 1 : -1);
	const int relH = rawH * facing; // +1 = forward (6), -1 = back (4)
	const int v = (in.verticalAxis == 0) ? 0 : (in.verticalAxis > 0 ? 1 : -1); // -1 = up (8), +1 = down (2)
	st.dir = 5 + relH - 3 * v;
	st.a = (in.a != 0);
	st.b = (in.b != 0);
	st.c = (in.c != 0);
	st.d = (in.d != 0);
	st.s = (in.changeCard != 0);
	st.p = (in.spellcard != 0);
	return st;
}

std::string buildMacroTransitionToken(const MacroInputState &prev, const MacroInputState &cur)
{
	std::string tok;
	if (prev.dir != cur.dir) {
		if (prev.dir != 5) {
			tok.push_back('-');
			tok.push_back(static_cast<char>('0' + prev.dir));
		}
		if (cur.dir != 5) {
			tok.push_back('+');
			tok.push_back(static_cast<char>('0' + cur.dir));
		}
	}
	auto appendBtn = [&](bool p, bool c, char name) {
		if (!p && c) {
			tok.push_back('+');
			tok.push_back(name);
		} else if (p && !c) {
			tok.push_back('-');
			tok.push_back(name);
		}
	};
	appendBtn(prev.a, cur.a, 'A');
	appendBtn(prev.b, cur.b, 'B');
	appendBtn(prev.c, cur.c, 'C');
	appendBtn(prev.d, cur.d, 'D');
	appendBtn(prev.s, cur.s, 'S');
	appendBtn(prev.p, cur.p, 'P');
	return tok;
}

void recordMacroFrame(const SokuLib::CharacterManager &p2, const SokuLib::KeyInput &in)
{
	const MacroInputState cur = sampleMacroInputState(p2, in);
	const std::string tok = buildMacroTransitionToken(g_macroRecPrevState, cur);
	if (tok.empty()) {
		++g_macroRecIdleFrames;
		return;
	}
	if (g_macroRecIdleFrames > 0) {
		g_macroRecTokens.push_back("{" + std::to_string(g_macroRecIdleFrames) + "}");
		g_macroRecIdleFrames = 0;
	}
	g_macroRecTokens.push_back(tok);
	g_macroRecPrevState = cur;
}

std::string finalizeMacroRecording()
{
	if (g_macroRecIdleFrames > 0) {
		g_macroRecTokens.push_back("{" + std::to_string(g_macroRecIdleFrames) + "}");
		g_macroRecIdleFrames = 0;
	}
	const MacroInputState neutral{};
	const std::string releaseTok = buildMacroTransitionToken(g_macroRecPrevState, neutral);
	if (!releaseTok.empty()) {
		g_macroRecTokens.push_back(releaseTok);
		g_macroRecPrevState = neutral;
	}

	std::string out;
	for (size_t i = 0; i < g_macroRecTokens.size(); ++i) {
		if (i > 0)
			out.push_back(' ');
		out += g_macroRecTokens[i];
	}
	return out;
}

void record1PMacroFrame(const SokuLib::CharacterManager &p1, const SokuLib::KeyInput &in)
{
	const MacroInputState cur = sampleMacroInputState(p1, in);
	const std::string tok = buildMacroTransitionToken(g_p1MacroRecPrevState, cur);
	if (tok.empty()) {
		++g_p1MacroRecIdleFrames;
		return;
	}
	if (g_p1MacroRecIdleFrames > 0) {
		g_p1MacroRecTokens.push_back("{" + std::to_string(g_p1MacroRecIdleFrames) + "}");
		g_p1MacroRecIdleFrames = 0;
	}
	g_p1MacroRecTokens.push_back(tok);
	g_p1MacroRecPrevState = cur;
}

std::string finalize1PMacroRecording()
{
	if (g_p1MacroRecIdleFrames > 0) {
		g_p1MacroRecTokens.push_back("{" + std::to_string(g_p1MacroRecIdleFrames) + "}");
		g_p1MacroRecIdleFrames = 0;
	}
	const MacroInputState neutral{};
	const std::string releaseTok = buildMacroTransitionToken(g_p1MacroRecPrevState, neutral);
	if (!releaseTok.empty()) {
		g_p1MacroRecTokens.push_back(releaseTok);
		g_p1MacroRecPrevState = neutral;
	}

	std::string out;
	for (size_t i = 0; i < g_p1MacroRecTokens.size(); ++i) {
		if (i > 0)
			out.push_back(' ');
		out += g_p1MacroRecTokens[i];
	}
	return out;
}

bool loadMacroFileByPath(const std::wstring &filePath, std::string &outContent)
{
	outContent.clear();
	HANDLE hFile = ::CreateFileW(
		filePath.c_str(),
		GENERIC_READ,
		FILE_SHARE_READ | FILE_SHARE_WRITE,
		nullptr,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		nullptr);
	if (hFile == INVALID_HANDLE_VALUE)
		return false;

	LARGE_INTEGER fileSize{};
	if (!::GetFileSizeEx(hFile, &fileSize) || fileSize.QuadPart <= 0 || fileSize.QuadPart > 1024 * 1024) {
		::CloseHandle(hFile);
		return false;
	}

	outContent.resize(static_cast<size_t>(fileSize.QuadPart));
	DWORD bytesRead = 0;
	const BOOL ok = ::ReadFile(
		hFile,
		&outContent[0],
		static_cast<DWORD>(outContent.size()),
		&bytesRead,
		nullptr);
	::CloseHandle(hFile);
	if (!ok || bytesRead == 0) {
		outContent.clear();
		return false;
	}
	outContent.resize(bytesRead);
	return true;
}

bool loadRecordedMacroFileForPlayer(int playerIdx, std::string &outContent)
{
	outContent.clear();
	if (g_moduleDirW.empty())
		return false;
	const auto chrId = getActivePlayerCharacter(playerIdx == 1);
	const auto chrIdx = static_cast<size_t>(chrId);
	if (chrIdx >= 20 || chrIdx >= kCharacterNamesShiftJIS.size())
		return false;

	const std::wstring charName = sjisToWide(kCharacterNamesShiftJIS[chrIdx]);
	if (charName.empty())
		return false;

	std::wstring filePath = g_moduleDirW;
	if (!filePath.empty() && filePath.back() != L'\\' && filePath.back() != L'/')
		filePath.push_back(L'\\');
	filePath += charName;
	filePath += L"\\macro.mcr";
	return loadMacroFileByPath(filePath, outContent);
}

bool loadRecordedMacroFile(std::string &outContent)
{
	return loadRecordedMacroFileForPlayer(1, outContent);
}

std::wstring resolveMacroDirForSlotW(int slot)
{
	if (slot < 0 || slot >= kMacroFolderSlotCount || g_moduleDirW.empty())
		return {};
	std::wstring baseDir = g_moduleDirW;
	if (!baseDir.empty() && baseDir.back() != L'\\' && baseDir.back() != L'/')
		baseDir.push_back(L'\\');

	if (g_selectedMacroFolderW[slot].empty()) {
		const bool isP2 = (slot == kMacroFolderSlot2P || slot == kMacroFolderSlot2PRandom);
		const auto chrId = getActivePlayerCharacter(isP2);
		const auto chrIdx = static_cast<size_t>(chrId);
		if (chrIdx >= 20 || chrIdx >= kCharacterNamesShiftJIS.size())
			return {};
		const std::wstring charName = sjisToWide(kCharacterNamesShiftJIS[chrIdx]);
		if (charName.empty())
			return {};
		return baseDir + charName;
	}
	return baseDir + g_selectedMacroFolderW[slot];
}

std::wstring resolveMacroDirW(int playerIdx)
{
	return resolveMacroDirForSlotW((playerIdx == 1) ? kMacroFolderSlot2P : kMacroFolderSlot1P);
}

bool hasMcrExtension(const std::wstring &name)
{
	if (name.size() < 4)
		return false;
	const wchar_t *ext = name.c_str() + (name.size() - 4);
	return _wcsicmp(ext, L".mcr") == 0;
}

std::vector<std::wstring> collectMcrFilesInDir(const std::wstring &dirPath)
{
	std::vector<std::wstring> out;
	if (dirPath.empty())
		return out;

	std::wstring pattern = dirPath;
	if (pattern.back() != L'\\' && pattern.back() != L'/')
		pattern.push_back(L'\\');
	const std::wstring dirPrefix = pattern;
	pattern += L"*.mcr";

	WIN32_FIND_DATAW fd{};
	HANDLE hFind = ::FindFirstFileW(pattern.c_str(), &fd);
	if (hFind == INVALID_HANDLE_VALUE)
		return out;

	do {
		if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
			continue;
		std::wstring fname(fd.cFileName);
		if (hasMcrExtension(fname))
			out.push_back(dirPrefix + fname);
	} while (::FindNextFileW(hFind, &fd) != FALSE);
	::FindClose(hFind);
	return out;
}

std::vector<MacroInputState> parseMacroText(const std::string &raw)
{
	std::vector<MacroInputState> frames;
	constexpr size_t kMaxMacroFrames = 36000;

	size_t pos = 0;
	if (raw.size() >= 3 &&
		static_cast<unsigned char>(raw[0]) == 0xEF &&
		static_cast<unsigned char>(raw[1]) == 0xBB &&
		static_cast<unsigned char>(raw[2]) == 0xBF) {
		pos = 3;
	}

	MacroInputState cur{};
	while (pos < raw.size() && frames.size() < kMaxMacroFrames) {
		while (pos < raw.size() &&
			(raw[pos] == ' ' || raw[pos] == '\t' || raw[pos] == '\r' || raw[pos] == '\n')) {
			++pos;
		}
		if (pos >= raw.size())
			break;

		const size_t start = pos;
		while (pos < raw.size() &&
			raw[pos] != ' ' && raw[pos] != '\t' && raw[pos] != '\r' && raw[pos] != '\n') {
			++pos;
		}
		const std::string tok = raw.substr(start, pos - start);
		if (tok.empty())
			continue;

		// Wait frames: {N}
		if (tok.size() >= 3 && tok.front() == '{' && tok.back() == '}') {
			int count = 0;
			bool valid = true;
			for (size_t i = 1; i + 1 < tok.size(); ++i) {
				if (tok[i] < '0' || tok[i] > '9') {
					valid = false;
					break;
				}
				if (count < static_cast<int>(kMaxMacroFrames))
					count = count * 10 + (tok[i] - '0');
			}
			if (valid && count > 0) {
				for (int n = 0; n < count && frames.size() < kMaxMacroFrames; ++n)
					frames.push_back(cur);
			}
			continue;
		}

		// Input event token: sequence of +X / -X (e.g., +4+C, -4+1, -6)
		bool appliedAny = false;
		for (size_t i = 0; i + 1 < tok.size(); ) {
			const char op = tok[i];
			if (op != '+' && op != '-') {
				++i;
				continue;
			}
			const bool pressed = (op == '+');
			const char sym = tok[i + 1];
			i += 2;
			if (sym >= '1' && sym <= '9') {
				const int d = sym - '0';
				if (pressed)
					cur.dir = d;
				else if (cur.dir == d)
					cur.dir = 5;
				appliedAny = true;
			} else if (sym == 'A' || sym == 'a') {
				cur.a = pressed;
				appliedAny = true;
			} else if (sym == 'B' || sym == 'b') {
				cur.b = pressed;
				appliedAny = true;
			} else if (sym == 'C' || sym == 'c') {
				cur.c = pressed;
				appliedAny = true;
			} else if (sym == 'D' || sym == 'd') {
				cur.d = pressed;
				appliedAny = true;
			} else if (sym == 'S' || sym == 's') {
				cur.s = pressed;
				appliedAny = true;
			} else if (sym == 'P' || sym == 'p') {
				cur.p = pressed;
				appliedAny = true;
			}
		}
		if (appliedAny && frames.size() < kMaxMacroFrames) {
			frames.push_back(cur);
		}
	}
	return frames;
}

SokuLib::KeyInput macroStateToSample(const SokuLib::CharacterManager &p2, const MacroInputState &st)
{
	SokuLib::KeyInput sample{};
	const int facing = (p2.objectBase.direction >= 0) ? 1 : -1;
	if (st.dir >= 1 && st.dir <= 9) {
		const int relH = ((st.dir - 1) % 3) - 1;
		const int row  = (st.dir - 1) / 3;
		sample.horizontalAxis = relH * facing;
		sample.verticalAxis = (row == 0) ? 1 : ((row == 2) ? -1 : 0);
	}
	sample.a = st.a ? 1 : 0;
	sample.b = st.b ? 1 : 0;
	sample.c = st.c ? 1 : 0;
	sample.d = st.d ? 1 : 0;
	sample.changeCard = st.s ? 1 : 0;
	sample.spellcard = st.p ? 1 : 0;
	return sample;
}

void attachVirtual2PKeyManager(SokuLib::CharacterManager &p1, SokuLib::CharacterManager &p2);

bool isMacroStateNeutral(const MacroInputState &st)
{
	return st.dir == 5 && !st.a && !st.b && !st.c && !st.d && !st.s && !st.p;
}

bool startMacroPlaybackFromFrames(SokuLib::CharacterManager &p2, std::vector<MacroInputState> &&frames)
{
	if (isSkipMacroLeadingWaitEnabled()) {
		size_t firstInput = 0;
		while (firstInput < frames.size() && isMacroStateNeutral(frames[firstInput]))
			++firstInput;
		if (firstInput > 0)
			frames.erase(frames.begin(), frames.begin() + static_cast<ptrdiff_t>(firstInput));
	}
	if (frames.empty())
		return false;

	clearInjectedP2Inputs(p2);
	for (int i = 0; i < 20; ++i)
		pushInputHistoryMask(p2, 0);

	g_macroPlayFrames = std::move(frames);
	g_macroPlayIndex = 0;
	g_macroPlayInputState = SokuLib::KeyInput{};
	g_macroPlaying = true;
	g_macroPlayOrigin = MacroPlayOrigin::Normal;
	g_macroPreRecoverySource = PreRecoverySource::None;
	g_macroPreStartComboHits = 0;
	g_macroPreLastRem = -1;
	return true;
}

bool startMacroPlayback(SokuLib::CharacterManager &p2)
{
	std::string raw;
	if (!g_selectedActiveMacroFileW[1].empty()) {
		std::wstring dirPath = resolveMacroDirW(1);
		if (dirPath.empty())
			return false;
		if (dirPath.back() != L'\\' && dirPath.back() != L'/')
			dirPath.push_back(L'\\');
		if (!loadMacroFileByPath(dirPath + g_selectedActiveMacroFileW[1], raw))
			return false;
		return startMacroPlaybackFromFrames(p2, parseMacroText(raw));
	}
	if (!loadRecordedMacroFileForPlayer(1, raw))
		return false;
	return startMacroPlaybackFromFrames(p2, parseMacroText(raw));
}

bool start1PMacroPlayback(SokuLib::CharacterManager &p1)
{
	std::string raw;
	if (!g_selectedActiveMacroFileW[0].empty()) {
		std::wstring dirPath = resolveMacroDirW(0);
		if (dirPath.empty())
			return false;
		if (dirPath.back() != L'\\' && dirPath.back() != L'/')
			dirPath.push_back(L'\\');
		if (!loadMacroFileByPath(dirPath + g_selectedActiveMacroFileW[0], raw))
			return false;
	} else {
		if (!loadRecordedMacroFileForPlayer(0, raw))
			return false;
	}

	std::vector<MacroInputState> frames = parseMacroText(raw);
	if (isSkipMacroLeadingWaitEnabled()) {
		size_t firstInput = 0;
		while (firstInput < frames.size() && isMacroStateNeutral(frames[firstInput]))
			++firstInput;
		if (firstInput > 0)
			frames.erase(frames.begin(), frames.begin() + static_cast<ptrdiff_t>(firstInput));
	}
	if (frames.empty())
		return false;

	clearInjectedP2Inputs(p1);
	for (int i = 0; i < 20; ++i)
		pushInputHistoryMask(p1, 0);

	g_p1MacroPlayFrames = std::move(frames);
	g_p1MacroPlayIndex = 0;
	g_p1MacroPlayInputState = SokuLib::KeyInput{};
	g_p1MacroPlaying = true;
	return true;
}

bool startRandomMacroPlayback(SokuLib::CharacterManager &p2)
{
	const std::wstring dirPath = resolveMacroDirForSlotW(kMacroFolderSlot2PRandom);
	std::vector<std::wstring> mcrFiles = collectMcrFilesInDir(dirPath);
	if (mcrFiles.empty())
		return false;

	std::shuffle(mcrFiles.begin(), mcrFiles.end(), g_rng);
	for (const auto &filePath : mcrFiles) {
		std::string raw;
		if (!loadMacroFileByPath(filePath, raw))
			continue;
		std::vector<MacroInputState> frames = parseMacroText(raw);
		if (startMacroPlaybackFromFrames(p2, std::move(frames)))
			return true;
	}
	return false;
}

void stepMacroPlayback(SokuLib::CharacterManager &p2)
{
	if (!g_macroPlaying || g_macroPlayIndex >= g_macroPlayFrames.size()) {
		stopMacroPlayback();
		return;
	}

	const SokuLib::KeyInput sample = macroStateToSample(p2, g_macroPlayFrames[g_macroPlayIndex]);
	updateDelayedInputCounters(g_macroPlayInputState, sample);

	auto &mgr = SokuLib::getBattleMgr();
	g_redirected2PInput = g_macroPlayInputState;
	attachVirtual2PKeyManager(mgr.leftCharacterManager, p2);
	(p2.*ogP2ReadInputs)();
	p2.keyManager = nullptr;

	++g_macroPlayIndex;
	if (g_macroPlayIndex >= g_macroPlayFrames.size()) {
		stopMacroPlayback();
		g_postGuardCleanupNextFrame = true;
	}
}

void pollPracticeHotkeys()
{
	if (!isActivePracticeBattle()) {
		if (SokuLib::mainMode != SokuLib::BATTLE_MODE_PRACTICE || SokuLib::sceneId != SokuLib::SCENE_BATTLE) {
			g_control2PState = Control2PState::Off;
			g_record1PActive = false;
			resetMacroRecording();
			reset1PMacroRecording();
			stopMacroPlayback();
			stop1PMacroPlayback();
		}
		g_configBindPrevDown[kBindSlotRecord1P]    = isKeyBindDown(g_configBinds[kBindSlotRecord1P]);
		g_configBindPrevDown[kBindSlotControl2P]   = isKeyBindDown(g_configBinds[kBindSlotControl2P]);
		g_configBindPrevDown[kBindSlotResetPos]    = isKeyBindDown(g_configBinds[kBindSlotResetPos]);
		g_configBindPrevDown[kBindSlotMacroPlay1P] = isKeyBindDown(g_configBinds[kBindSlotMacroPlay1P]);
		g_configBindPrevDown[kBindSlotMacroPlay2P] = isKeyBindDown(g_configBinds[kBindSlotMacroPlay2P]);
		g_configBindPrevDown[kBindSlotSaveScene]   = isKeyBindDown(g_configBinds[kBindSlotSaveScene]);
		return;
	}

	// 1P macro recording toggle: Off -> Recording (1P録画中) -> Off (save 1P char macro.mcr)
	if (g_configBinds[kBindSlotRecord1P].device == BindDevice::None) {
		g_configBindPrevDown[kBindSlotRecord1P] = false;
		if (g_record1PActive) {
			g_record1PActive = false;
			reset1PMacroRecording();
		}
	} else {
		const bool down = isKeyBindDown(g_configBinds[kBindSlotRecord1P]);
		if (down && !g_configBindPrevDown[kBindSlotRecord1P]) {
			if (!g_record1PActive) {
				if (g_control2PState != Control2PState::Off) {
					g_control2PState = Control2PState::Off;
					resetMacroRecording();
					g_redirected2PInput = SokuLib::KeyInput{};
					g_virtual2PKeymapMgr.input = SokuLib::KeyInput{};
				}
				stop1PMacroPlayback();
				reset1PMacroRecording();
				g_record1PActive = true;
				SokuLib::playSEWaveBuffer(0x28);
			} else {
				const std::string macroText = finalize1PMacroRecording();
				saveRecordedMacroFileForPlayer(0, macroText);
				reset1PMacroRecording();
				g_record1PActive = false;
				SokuLib::playSEWaveBuffer(0x29);
			}
		}
		g_configBindPrevDown[kBindSlotRecord1P] = down;
	}

	// Same-controller 2P control toggle & macro recording
	// Cycle: Off -> Control (2P操作中) -> Recording (2P録画中) -> Off (save macro.mcr)
	if (g_configBinds[kBindSlotControl2P].device == BindDevice::None) {
		g_configBindPrevDown[kBindSlotControl2P] = false;
		g_control2PState = Control2PState::Off;
		resetMacroRecording();
	} else {
		const bool down = isKeyBindDown(g_configBinds[kBindSlotControl2P]);
		if (down && !g_configBindPrevDown[kBindSlotControl2P]) {
			if (g_control2PState == Control2PState::Off) {
				if (g_record1PActive) {
					g_record1PActive = false;
					reset1PMacroRecording();
				}
				g_control2PState = Control2PState::Control;
				resetMacroRecording();
				stopMacroPlayback();
				g_redirected2PInput = SokuLib::KeyInput{};
				g_virtual2PKeymapMgr.input = SokuLib::KeyInput{};
				g_airTechRolled = false;
				g_airTechDelayRemaining = 0;
				g_groundTechRolled = false;
				SokuLib::playSEWaveBuffer(0x28);
			} else if (g_control2PState == Control2PState::Control) {
				resetMacroRecording();
				g_control2PState = Control2PState::Recording;
				SokuLib::playSEWaveBuffer(0x28);
			} else {
				const std::string macroText = finalizeMacroRecording();
				saveRecordedMacroFileForPlayer(1, macroText);
				resetMacroRecording();
				g_control2PState = Control2PState::Off;
				g_redirected2PInput = SokuLib::KeyInput{};
				g_virtual2PKeymapMgr.input = SokuLib::KeyInput{};
				g_airTechRolled = false;
				g_airTechDelayRemaining = 0;
				g_groundTechRolled = false;
				SokuLib::playSEWaveBuffer(0x29);
			}
		}
		g_configBindPrevDown[kBindSlotControl2P] = down;
	}

	// Force reset to initial Practice start positions
	if (g_configBinds[kBindSlotResetPos].device == BindDevice::None) {
		g_configBindPrevDown[kBindSlotResetPos] = false;
	} else {
		const bool down = isKeyBindDown(g_configBinds[kBindSlotResetPos]);
		if (down && !g_configBindPrevDown[kBindSlotResetPos]) {
			resetPracticeToInitialPositions();
		}
		g_configBindPrevDown[kBindSlotResetPos] = down;
	}

	// Execute 1P macro (1P active macro or 1P char folder macro.mcr)
	if (g_configBinds[kBindSlotMacroPlay1P].device == BindDevice::None) {
		g_configBindPrevDown[kBindSlotMacroPlay1P] = false;
	} else {
		const bool down = isKeyBindDown(g_configBinds[kBindSlotMacroPlay1P]);
		if (down && !g_configBindPrevDown[kBindSlotMacroPlay1P] && !g_record1PActive) {
			auto *battleMgr = *reinterpret_cast<SokuLib::BattleManager **>(SokuLib::ADDR_BATTLE_MANAGER);
			if (battleMgr != nullptr) {
				if (start1PMacroPlayback(battleMgr->leftCharacterManager))
					SokuLib::playSEWaveBuffer(0x28);
				else
					SokuLib::playSEWaveBuffer(0x29);
			}
		}
		g_configBindPrevDown[kBindSlotMacroPlay1P] = down;
	}

	// Execute 2P macro (2P active macro or 2P char folder macro.mcr)
	if (g_configBinds[kBindSlotMacroPlay2P].device == BindDevice::None) {
		g_configBindPrevDown[kBindSlotMacroPlay2P] = false;
	} else {
		const bool down = isKeyBindDown(g_configBinds[kBindSlotMacroPlay2P]);
		if (down && !g_configBindPrevDown[kBindSlotMacroPlay2P] && g_control2PState != Control2PState::Recording) {
			auto *battleMgr = *reinterpret_cast<SokuLib::BattleManager **>(SokuLib::ADDR_BATTLE_MANAGER);
			if (battleMgr != nullptr) {
				if (g_control2PState == Control2PState::Control) {
					g_control2PState = Control2PState::Off;
					g_redirected2PInput = SokuLib::KeyInput{};
					g_virtual2PKeymapMgr.input = SokuLib::KeyInput{};
				}
				if (startMacroPlayback(battleMgr->rightCharacterManager))
					SokuLib::playSEWaveBuffer(0x28);
				else
					SokuLib::playSEWaveBuffer(0x29);
			}
		}
		g_configBindPrevDown[kBindSlotMacroPlay2P] = down;
	}

	// Save current 1P / 2P X coordinates as InitPos1P / InitPos2P
	if (g_configBinds[kBindSlotSaveScene].device == BindDevice::None) {
		g_configBindPrevDown[kBindSlotSaveScene] = false;
	} else {
		const bool down = isKeyBindDown(g_configBinds[kBindSlotSaveScene]);
		if (down && !g_configBindPrevDown[kBindSlotSaveScene]) {
			auto *battleMgr = *reinterpret_cast<SokuLib::BattleManager **>(SokuLib::ADDR_BATTLE_MANAGER);
			if (battleMgr != nullptr) {
				auto clampInitPos = [](float x) -> int {
					int v = static_cast<int>(std::lround(x));
					if (v < kStageMinPosX)
						v = kStageMinPosX;
					if (v > kStageMaxPosX)
						v = kStageMaxPosX;
					return v;
				};
				g_initPosValues[0] = clampInitPos(battleMgr->leftCharacterManager.objectBase.position.x);
				g_initPosValues[1] = clampInitPos(battleMgr->rightCharacterManager.objectBase.position.x);
				SokuLib::playSEWaveBuffer(0x28);
			}
		}
		g_configBindPrevDown[kBindSlotSaveScene] = down;
	}
}

void attachVirtual2PKeyManager(SokuLib::CharacterManager &p1, SokuLib::CharacterManager &p2)
{
	auto *p1Km = *reinterpret_cast<SokuLib::KeymapManager **>(kAddrP1KeymapMgrPtr);
	if (!p1Km)
		return;
	g_virtual2PKeymapMgr.unknown = p1Km->unknown;
	g_virtual2PKeymapMgr.readInKeys = false;
	g_virtual2PKeyMgr.keymapManager = &g_virtual2PKeymapMgr;
	g_virtual2PKeyMgr.disableShortcuts = p1.keyManager
		? *reinterpret_cast<const unsigned char *>(reinterpret_cast<const char *>(p1.keyManager) + 4)
		: 0;
	p2.keyManager = reinterpret_cast<SokuLib::KeyManager *>(&g_virtual2PKeyMgr);
}

void __fastcall P1_ReadInputs(SokuLib::CharacterManager *This)
{
	pollPracticeHotkeys();

	const bool activePractice = isActivePracticeBattle();
	g_suppressP1InputThisCall = (is2PControlActive() && activePractice);
	g_injectP1MacroInputThisCall = false;
	if (activePractice && g_p1MacroPlaying) {
		if (g_p1MacroPlayIndex < g_p1MacroPlayFrames.size()) {
			const SokuLib::KeyInput sample = macroStateToSample(*This, g_p1MacroPlayFrames[g_p1MacroPlayIndex]);
			updateDelayedInputCounters(g_p1MacroPlayInputState, sample);
			g_injectP1MacroInputThisCall = true;
		} else {
			stop1PMacroPlayback();
		}
	}
	g_p1InputSaved = false;

	(This->*ogP1ReadInputs)();

	const bool playedP1MacroFrame = g_injectP1MacroInputThisCall;
	g_suppressP1InputThisCall = false;
	g_injectP1MacroInputThisCall = false;
	if (g_p1InputSaved) {
		auto *p1Km = *reinterpret_cast<SokuLib::KeymapManager **>(kAddrP1KeymapMgrPtr);
		if (p1Km)
			p1Km->input = g_savedP1KmInput;
		g_p1InputSaved = false;
	}

	if (!activePractice)
		return;

	if (playedP1MacroFrame) {
		++g_p1MacroPlayIndex;
		if (g_p1MacroPlayIndex >= g_p1MacroPlayFrames.size())
			stop1PMacroPlayback();
	} else if (g_record1PActive && !is2PControlActive()) {
		record1PMacroFrame(*This, This->keyMap);
	}

	refillInfiniteSpirit(*This);
	applyCharacterSkillSettings(*This, 0);
}

void __fastcall P2_ReadInputs(SokuLib::CharacterManager *This)
{
	const bool activePractice = isActivePracticeBattle();
	if (activePractice && is2PControlActive()) {
		auto &mgr = SokuLib::getBattleMgr();
		attachVirtual2PKeyManager(mgr.leftCharacterManager, *This);
		(This->*ogP2ReadInputs)();
		if (g_control2PState == Control2PState::Recording) {
			recordMacroFrame(*This, g_redirected2PInput);
		}
		refillInfiniteSpirit(*This);
		applyCharacterSkillSettings(*This, 1);
		g_airTechRolled = false;
		g_airTechDelayRemaining = 0;
		g_groundTechRolled = false;
		resetGuardReversalState();
		resetPostGuardReversalState();
		resetPostAirGuardReversalState();
		resetPostBeReversalState();
		resetWakeupReversalState();
		resetPostHitReversalState();
		g_timedGuardFrames = 0;
		resetChickenGuardState();
		g_backWalkApplied = false;
		g_autoJumpApplied = false;
		stopMacroPlayback();
		g_postGuardCleanupNextFrame = false;
		return;
	}

	if (This->keyManager == reinterpret_cast<SokuLib::KeyManager *>(&g_virtual2PKeyMgr))
		This->keyManager = nullptr;

	if (g_backWalkApplied) {
		This->keyMap.horizontalAxis = 0;
		g_backWalkApplied = false;
	}

	if (g_autoJumpApplied) {
		This->keyMap.horizontalAxis = 0;
		This->keyMap.verticalAxis = 0;
		This->keyMap.d = 0;
		g_autoJumpApplied = false;
	}

	if (g_postGuardCleanupNextFrame) {
		clearInjectedP2Inputs(*This);
		g_postGuardCleanupNextFrame = false;
	}

	const bool isDummyPractice =
		activePractice &&
		SokuLib::practiceSettings != nullptr &&
		SokuLib::practiceSettings->state != SokuLib::DUMMY_STATE_2P_CONTROL;

	if (activePractice && g_macroPlaying && g_macroPlayOrigin == MacroPlayOrigin::PreRecovery) {
		const auto preAct = This->objectBase.action;
		bool cancelPre = false;
		switch (g_macroPreRecoverySource) {
		case PreRecoverySource::AfterGuard:
		case PreRecoverySource::AfterAirGuard:
		case PreRecoverySource::AfterBe:
			if (This->objectBase.hitstop > 0 || isCharHitAction(preAct))
				cancelPre = true;
			break;
		case PreRecoverySource::AfterHit:
			if (This->objectBase.hitstop > 0 ||
				This->combo.nbHits != g_macroPreStartComboHits ||
				(!isGroundHitstunAction(preAct) && isCharHitAction(preAct)))
				cancelPre = true;
			break;
		case PreRecoverySource::Wakeup:
			break;
		default:
			break;
		}
		if (cancelPre)
			stopMacroPlayback();
	}

	if (activePractice && g_macroPlaying) {
		stepMacroPlayback(*This);
		refillInfiniteSpirit(*This);
		applyCharacterSkillSettings(*This, 1);
		return;
	}

	if (isDummyPractice) {
		const auto preAction = This->objectBase.action;
		const bool inGroundBlockstun =
			(preAction >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
			 preAction <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN) ||
			(preAction >= SokuLib::ACTION_WRONGBLOCK_HIGH_SMALL_BLOCKSTUN &&
			 preAction <= SokuLib::ACTION_WRONGBLOCK_LOW_HUGE_BLOCKSTUN);
		const bool inAirGuard = (preAction == SokuLib::ACTION_AIR_GUARD);
		const bool inGroundWakeup =
			(preAction == SokuLib::ACTION_FORWARD_TECH ||
			 preAction == SokuLib::ACTION_BACKWARD_TECH ||
			 preAction == SokuLib::ACTION_NEUTRAL_TECH);

		// Arm all recovery reversals while in blockstun / hitstun / air-guard / ground-wakeup.
		// All of them dispatch in HookedCharPostUpdate right after vtable[0x28] transitions to an
		// actionable state so delay 0 fires on frame 1 before vanilla Practice dummy actions (jump/sit/guard).
		if (!hasConfiguredAfterGuardReversal()) {
			resetPostGuardReversalState();
		} else if (inGroundBlockstun && !g_postGuardPreMacroCounting && !g_postGuardPreFired) {
			g_postGuardArmed = true;
			g_postGuardCounting = false;
			g_postGuardRolledMode = AFTER_GUARD_NONE;
		}

		if (!hasConfiguredWakeupReversal()) {
			resetWakeupReversalState();
		} else if (inGroundWakeup && !g_wakeupPreMacroCounting && !g_wakeupPreFired) {
			g_wakeupArmed = true;
			g_wakeupCounting = false;
			g_wakeupRolledMode = AFTER_GUARD_NONE;
		}

		const int afterHitMode = getConfiguredAfterHitMode();
		if (afterHitMode == 0) {
			resetPostHitReversalState();
		} else if (isCharHitAction(preAction) && !g_postHitPreMacroCounting && !g_postHitPreFired) {
			g_postHitArmed = true;
			g_postHitCounting = false;
		}

		const int afterAirGuardMode = getConfiguredAfterAirGuardMode();
		if (afterAirGuardMode == 0) {
			resetPostAirGuardReversalState();
		} else if (inAirGuard && !g_postAirGuardPreMacroCounting && !g_postAirGuardPreFired) {
			g_postAirGuardArmed = true;
			g_postAirGuardCounting = false;
		}
	} else {
		resetPostGuardReversalState();
		resetPostAirGuardReversalState();
		resetPostBeReversalState();
		resetWakeupReversalState();
		resetPostHitReversalState();
		g_timedGuardFrames = 0;
		resetChickenGuardState();
		stopMacroPlayback();
	}

	(This->*ogP2ReadInputs)();

	if (!activePractice)
		return;

	refillInfiniteSpirit(*This);
	applyCharacterSkillSettings(*This, 1);

	const auto action = This->objectBase.action;
	if (action < SokuLib::ACTION_AIR_HIT_SMALL_HITSTUN || action > SokuLib::ACTION_AIR_HIT_GROUND_SLAMMED) {
		g_airTechRolled = false;
		g_airTechDelayRemaining = 0;
	}

	const bool isKnockedDown =
		(action == SokuLib::ACTION_KNOCKED_DOWN || action == SokuLib::ACTION_KNOCKED_DOWN_STATIC ||
		 action == 95 || action == 96 || action == 99);
	if (!isKnockedDown) {
		g_groundTechRolled = false;
	}

	if (SokuLib::practiceSettings == nullptr ||
		SokuLib::practiceSettings->state == SokuLib::DUMMY_STATE_2P_CONTROL) {
		resetGuardReversalState();
		resetPostGuardReversalState();
		resetPostAirGuardReversalState();
		resetPostBeReversalState();
		resetWakeupReversalState();
		resetPostHitReversalState();
		g_timedGuardFrames = 0;
		resetChickenGuardState();
		return;
	}

	if (isKnockedDown) {
		if (!g_groundTechRolled) {
			g_groundTechRolled = true;
			g_rolledGroundTech = rollConfiguredGroundTech();
		}
		*reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(This) + 0x7D0) = g_rolledGroundTech;
		This->keyMap.a = 0;
		This->keyMap.b = 0;
		This->keyMap.c = 0;
		This->keyMap.d = 0;
	}

	const bool isGroundedActionable =
		(This->objectBase.position.y <= 0.0f) &&
		(action <= SokuLib::ACTION_WALK_BACKWARD || action == SokuLib::ACTION_LANDING);
	const bool reversalPending =
		(g_postGuardArmed || g_postGuardPreMacroCounting ||
		 g_wakeupArmed || g_wakeupPreMacroCounting ||
		 g_postHitArmed || g_postHitPreMacroCounting ||
		 g_postAirGuardArmed || g_postAirGuardPreMacroCounting ||
		 g_postBeArmed || g_postBePreMacroCounting);
	const bool timedGuardActive = (g_timedGuardFrames > 0);

	if (timedGuardActive && This->keyMap.verticalAxis < 0)
		This->keyMap.verticalAxis = 0;

	const int jumpMode = getConfiguredAutoJumpMode();
	if (jumpMode != AUTO_JUMP_DISABLED) {
		// Do not inject continuous Jump while a recovery reversal, timed guard, or chicken guard is active
		if (reversalPending || timedGuardActive || g_chickenGuardActive || !isGroundedActionable) {
			This->keyMap.d = 0;
		} else {
			const int dir = (This->objectBase.direction >= 0) ? 1 : -1;
			const bool isHighJump =
				(jumpMode == AUTO_JUMP_FWD_HIGH ||
				 jumpMode == AUTO_JUMP_NEUTRAL_HIGH ||
				 jumpMode == AUTO_JUMP_BACK_HIGH);
			if (jumpMode == AUTO_JUMP_FWD || jumpMode == AUTO_JUMP_FWD_HIGH)
				This->keyMap.horizontalAxis = dir;
			else if (jumpMode == AUTO_JUMP_BACK || jumpMode == AUTO_JUMP_BACK_HIGH)
				This->keyMap.horizontalAxis = -dir;
			else
				This->keyMap.horizontalAxis = 0;
			This->keyMap.verticalAxis = -1;
			This->keyMap.d = isHighJump ? 1 : 0;
			g_autoJumpApplied = true;
			return;
		}
	}

	// Maintain continuous back-walk through vtable[0x28] when active and no conflicting input is present
	const int backWalkMode = getConfiguredGuardBackWalkMode();
	const bool backWalkWanted = (backWalkMode == 1 && isPracticeGuardAccepting());
	if (backWalkWanted && !reversalPending && isGroundedActionable) {
		const bool hasConflictingInput =
			(This->keyMap.verticalAxis != 0 ||
			 This->keyMap.a != 0 ||
			 This->keyMap.b != 0 ||
			 This->keyMap.c != 0 ||
			 This->keyMap.d != 0 ||
			 This->keyMap.changeCard != 0 ||
			 This->keyMap.spellcard != 0);
		if (!hasConflictingInput) {
			const int dir = (This->objectBase.direction >= 0) ? 1 : -1;
			This->keyMap.horizontalAxis = -dir;
			g_backWalkApplied = true;
		}
	}
}

bool startPreRecoveryMacro(SokuLib::CharacterManager &p2, bool isRandom, PreRecoverySource source, int initialRem)
{
	const bool started = isRandom ? startRandomMacroPlayback(p2) : startMacroPlayback(p2);
	if (!started)
		return false;
	g_macroPlayOrigin = MacroPlayOrigin::PreRecovery;
	g_macroPreRecoverySource = source;
	g_macroPreStartComboHits = p2.combo.nbHits;
	g_macroPreLastRem = initialRem;
	stepMacroPlayback(p2);
	refillInfiniteSpirit(p2);
	applyCharacterSkillSettings(p2, 1);
	return true;
}

void __fastcall HookedCharPostUpdate(SokuLib::CharacterManager *This)
{
	const bool isDummyP2Post =
		isActivePracticeBattle() &&
		!is2PControlActive() &&
		SokuLib::practiceSettings != nullptr &&
		SokuLib::practiceSettings->state != SokuLib::DUMMY_STATE_2P_CONTROL &&
		This == &SokuLib::getBattleMgr().rightCharacterManager;

	const int macroLeadFrames = getConfiguredMacroPlayLeadFrames();

	if (isDummyP2Post && g_chickenGuardActive) {
		const auto cgAct = This->objectBase.action;
		const bool cgInGroundBlk =
			(cgAct >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
			 cgAct <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN) ||
			(cgAct >= SokuLib::ACTION_WRONGBLOCK_HIGH_SMALL_BLOCKSTUN &&
			 cgAct <= SokuLib::ACTION_WRONGBLOCK_LOW_HUGE_BLOCKSTUN);
		const bool cgHitOrCrushed =
			isCharHitAction(cgAct) ||
			cgAct == SokuLib::ACTION_GROUND_CRUSHED ||
			cgAct == SokuLib::ACTION_AIR_CRUSHED;
		const auto *cgFd = This->objectBase.frameData;
		const bool cgFlagAirborne = cgFd &&
			((*reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(cgFd) + 0x4C) & 0x04u) != 0);
		const bool cgInAir =
			(This->objectBase.position.y > 0.0f) || cgFlagAirborne || (cgAct == SokuLib::ACTION_AIR_GUARD);

		if (cgHitOrCrushed) {
			resetChickenGuardState();
		} else if (cgInAir) {
			g_chickenGuardAirborneSeen = true;
			g_chickenGuardLaunchTimeout = 0;
		} else if (g_chickenGuardAirborneSeen) {
			// Landed back on the ground: end chicken guard state
			resetChickenGuardState();
		} else if (cgInGroundBlk) {
			// Guarded a grounded attack before leaving the ground
			resetChickenGuardState();
		} else {
			const bool cgOppTimeStop =
				(This->objectBase.opponent != nullptr && This->objectBase.opponent->timeStop > 0);
			if (This->objectBase.hitstop == 0 && !cgOppTimeStop) {
				if (g_chickenGuardLaunchTimeout > 0)
					--g_chickenGuardLaunchTimeout;
				if (g_chickenGuardLaunchTimeout <= 0)
					resetChickenGuardState();
			}
		}
	}

	if (isDummyP2Post && g_macroPlaying && g_macroPlayOrigin == MacroPlayOrigin::PreRecovery) {
		const auto act = This->objectBase.action;
		const bool inGroundBlk =
			(act >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
			 act <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN) ||
			(act >= SokuLib::ACTION_WRONGBLOCK_HIGH_SMALL_BLOCKSTUN &&
			 act <= SokuLib::ACTION_WRONGBLOCK_LOW_HUGE_BLOCKSTUN);
		const bool inAirBlk = (act == SokuLib::ACTION_AIR_GUARD);
		const bool inWake =
			(act == SokuLib::ACTION_FORWARD_TECH ||
			 act == SokuLib::ACTION_BACKWARD_TECH ||
			 act == SokuLib::ACTION_NEUTRAL_TECH);
		const bool inGrdHit = isGroundHitstunAction(act) && (This->objectBase.position.y <= 0.0f);
		const bool inBe = isBorderEscapeAction(act);
		const bool inBeFollowup = isGroundBeFollowupAction(act);
		const DWORD fFlags = This->objectBase.frameData
			? *reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(This->objectBase.frameData) + 0x4C)
			: 0u;
		bool beNowActionable = true;
		if (inBe) {
			beNowActionable = (This->objectBase.actionBlockId >= 1 && (fFlags & 0x20u) != 0);
		} else if (inBeFollowup) {
			beNowActionable = (act == SokuLib::ACTION_GROUNDDASH_RECOVERY) && ((fFlags & 0x20u) != 0);
		}

		bool stillInStun = false;
		bool cancelPre = false;
		switch (g_macroPreRecoverySource) {
		case PreRecoverySource::AfterGuard:
			if (This->objectBase.hitstop > 0 || isCharHitAction(act)) {
				cancelPre = true;
			} else if (inGroundBlk) {
				const int curRem = getRemainingActionFrames(*This);
				if ((macroLeadFrames > 0 && curRem > macroLeadFrames) ||
					(g_macroPreLastRem >= 0 && curRem > g_macroPreLastRem)) {
					cancelPre = true;
				} else {
					g_macroPreLastRem = curRem;
					stillInStun = true;
				}
			}
			break;
		case PreRecoverySource::AfterAirGuard:
			if (This->objectBase.hitstop > 0 || isCharHitAction(act)) {
				cancelPre = true;
			} else if (inAirBlk) {
				const int curRem = getRemainingActionFrames(*This);
				if ((macroLeadFrames > 0 && curRem > macroLeadFrames) ||
					(g_macroPreLastRem >= 0 && curRem > g_macroPreLastRem)) {
					cancelPre = true;
				} else {
					g_macroPreLastRem = curRem;
					stillInStun = true;
				}
			}
			break;
		case PreRecoverySource::AfterHit:
			if (This->objectBase.hitstop > 0 ||
				This->combo.nbHits != g_macroPreStartComboHits ||
				(!inGrdHit && isCharHitAction(act))) {
				cancelPre = true;
			} else if (inGrdHit) {
				const int curRem = getRemainingActionFrames(*This);
				if ((macroLeadFrames > 0 && curRem > macroLeadFrames) ||
					(g_macroPreLastRem >= 0 && curRem > g_macroPreLastRem)) {
					cancelPre = true;
				} else {
					g_macroPreLastRem = curRem;
					stillInStun = true;
				}
			}
			break;
		case PreRecoverySource::Wakeup:
			stillInStun = inWake;
			break;
		case PreRecoverySource::AfterBe:
			if (This->objectBase.hitstop > 0 || isCharHitAction(act) || inGroundBlk || inAirBlk)
				cancelPre = true;
			else
				stillInStun = !beNowActionable;
			break;
		default:
			break;
		}
		if (cancelPre) {
			stopMacroPlayback();
		} else if (!stillInStun) {
			g_macroPlayOrigin = MacroPlayOrigin::Normal;
			g_macroPreRecoverySource = PreRecoverySource::None;
			g_macroPreStartComboHits = 0;
			g_macroPreLastRem = -1;
		}
	}

	if (isDummyP2Post && !g_macroPlaying) {
		// Dispatch guard-time reversal right after vtable[0x40] (which updates +0x80E spellcard BE lock)
		// and vtable[0x28] (blockstun progression), matching vanilla 0x00463CE0 / vtable[0x50] timing.
		updateGuardReversal(*This);

		if (g_macroPlaying) {
			(This->*ogCharPostUpdate)();
			return;
		}

		const auto postAction = This->objectBase.action;
		const bool inGroundBlockstun =
			(postAction >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
			 postAction <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN) ||
			(postAction >= SokuLib::ACTION_WRONGBLOCK_HIGH_SMALL_BLOCKSTUN &&
			 postAction <= SokuLib::ACTION_WRONGBLOCK_LOW_HUGE_BLOCKSTUN);
		const bool inAirGuard = (postAction == SokuLib::ACTION_AIR_GUARD);
		const bool inGroundWakeup =
			(postAction == SokuLib::ACTION_FORWARD_TECH ||
			 postAction == SokuLib::ACTION_BACKWARD_TECH ||
			 postAction == SokuLib::ACTION_NEUTRAL_TECH);
		const bool isGroundedRecoverable =
			(postAction <= SokuLib::ACTION_WALK_BACKWARD || postAction == SokuLib::ACTION_LANDING);
		const bool isAirRecoverable =
			(postAction >= SokuLib::ACTION_NEUTRAL_JUMP && postAction <= SokuLib::ACTION_FALLING);

		// Reset continuous-guard reversal state as soon as blockstun ends (even on 1-frame gaps)
		if (!inGroundBlockstun && !inAirGuard)
			resetGuardReversalState();

		const bool oppTimeStop =
			(This->objectBase.opponent != nullptr && This->objectBase.opponent->timeStop > 0);
		const bool canActThisFrame = (This->objectBase.hitstop == 0 && !oppTimeStop);

		if (g_timedGuardFrames > 0)
			--g_timedGuardFrames;

		int triggeredReversalMode = AFTER_GUARD_NONE;
		int triggeredAirGuardMode = 0;
		int triggeredAfterBeMode = AFTER_BE_NONE;
		bool suppressDummyAutoAction = false;
		bool startedPreRecoveryThisFrame = false;

		// Menu 7..9: After-Guard reversal
		// - Macro / Random Macro starts macroLeadFrames (0..20) before ground blockstun ends (+ Delay).
		// - Other actions dispatch right before vtable[0x50] on the exact frame blockstun ends.
		if (!hasConfiguredAfterGuardReversal()) {
			resetPostGuardReversalState();
		} else if (inGroundBlockstun) {
			const int rem = getRemainingActionFrames(*This);
			if (This->objectBase.hitstop > 0 || (macroLeadFrames > 0 && rem > macroLeadFrames)) {
				g_postGuardPreCheckDone = false;
				g_postGuardPreRolled = false;
				g_postGuardPreRolledMode = AFTER_GUARD_NONE;
				g_postGuardPreMacroCounting = false;
				g_postGuardPreMacroDelayRemaining = 0;
				g_postGuardPreFired = false;
			}
			g_postGuardArmed = !g_postGuardPreFired;
			g_postGuardCounting = false;
			g_postGuardRolledMode = AFTER_GUARD_NONE;

			if (g_postGuardPreMacroCounting) {
				if (canActThisFrame) {
					if (g_postGuardPreMacroDelayRemaining > 0) {
						--g_postGuardPreMacroDelayRemaining;
					} else {
						const bool isRandom = (g_postGuardPreRolledMode == AFTER_GUARD_RANDOM_MACRO);
						resetPostGuardReversalState();
						g_postGuardPreFired = true;
						g_postGuardPreCheckDone = true;
						startedPreRecoveryThisFrame = startPreRecoveryMacro(*This, isRandom, PreRecoverySource::AfterGuard, rem);
					}
				}
			} else if (macroLeadFrames > 0 && !g_postGuardPreCheckDone && !g_postGuardPreFired && canActThisFrame &&
				rem >= 0 && rem <= macroLeadFrames) {
				g_postGuardPreCheckDone = true;
				const int rolled = rollConfiguredAfterGuardMode();
				if (rolled == AFTER_GUARD_MACRO || rolled == AFTER_GUARD_RANDOM_MACRO) {
					const int delay = getConfiguredOtherReversalDelay();
					if (delay > 0) {
						g_postGuardPreMacroCounting = true;
						g_postGuardPreMacroDelayRemaining = delay - 1;
						g_postGuardPreRolledMode = rolled;
					} else {
						resetPostGuardReversalState();
						g_postGuardPreFired = true;
						g_postGuardPreCheckDone = true;
						startedPreRecoveryThisFrame = startPreRecoveryMacro(
							*This, rolled == AFTER_GUARD_RANDOM_MACRO, PreRecoverySource::AfterGuard, rem);
					}
				} else {
					g_postGuardPreRolled = true;
					g_postGuardPreRolledMode = rolled;
				}
			}
		} else {
			g_postGuardPreFired = false;
			if (g_postGuardPreMacroCounting) {
				if (isGroundedRecoverable) {
					if (canActThisFrame) {
						if (g_postGuardPreMacroDelayRemaining > 0) {
							--g_postGuardPreMacroDelayRemaining;
							suppressDummyAutoAction = true;
						} else {
							const int macroMode = (g_postGuardPreRolledMode == AFTER_GUARD_RANDOM_MACRO)
								? AFTER_GUARD_RANDOM_MACRO
								: AFTER_GUARD_MACRO;
							resetPostGuardReversalState();
							triggeredReversalMode = macroMode;
						}
					} else {
						suppressDummyAutoAction = true;
					}
				} else {
					resetPostGuardReversalState();
				}
			} else if (g_postGuardArmed) {
				if (isGroundedRecoverable) {
					if (canActThisFrame) {
						if (!g_postGuardCounting) {
							g_postGuardRolledMode = g_postGuardPreRolled
								? g_postGuardPreRolledMode
								: rollConfiguredAfterGuardMode();
							g_postGuardPreRolled = false;
							g_postGuardPreRolledMode = AFTER_GUARD_NONE;
							g_postGuardPreCheckDone = false;
							if (g_postGuardRolledMode == AFTER_GUARD_NONE) {
								resetPostGuardReversalState();
							} else {
								g_postGuardCounting = true;
								g_postGuardDelayRemaining = getConfiguredOtherReversalDelay();
							}
						}
						if (g_postGuardCounting) {
							if (g_postGuardDelayRemaining > 0) {
								--g_postGuardDelayRemaining;
								suppressDummyAutoAction = true;
							} else {
								const int mode = g_postGuardRolledMode;
								resetPostGuardReversalState();
								triggeredReversalMode = mode;
							}
						}
					} else if (g_postGuardCounting) {
						suppressDummyAutoAction = true;
					}
				} else {
					resetPostGuardReversalState();
				}
			} else if (g_postGuardPreCheckDone || g_postGuardPreRolled) {
				resetPostGuardReversalState();
			}
		}

		// Menu 10..12: Wakeup reversal
		// - Macro / Random Macro starts macroLeadFrames (0..20) before wakeup recovery ends (+ Delay).
		// - Other actions dispatch right before vtable[0x50] on the exact frame wakeup ends.
		if (!hasConfiguredWakeupReversal()) {
			resetWakeupReversalState();
		} else if (inGroundWakeup) {
			const int rem = getRemainingActionFrames(*This);
			if (macroLeadFrames > 0 && rem > macroLeadFrames) {
				g_wakeupPreCheckDone = false;
				g_wakeupPreRolled = false;
				g_wakeupPreRolledMode = AFTER_GUARD_NONE;
				g_wakeupPreMacroCounting = false;
				g_wakeupPreMacroDelayRemaining = 0;
				g_wakeupPreFired = false;
			}
			g_wakeupArmed = !g_wakeupPreFired;
			g_wakeupCounting = false;
			g_wakeupRolledMode = AFTER_GUARD_NONE;

			if (g_wakeupPreMacroCounting) {
				if (canActThisFrame) {
					if (g_wakeupPreMacroDelayRemaining > 0) {
						--g_wakeupPreMacroDelayRemaining;
					} else {
						const bool isRandom = (g_wakeupPreRolledMode == AFTER_GUARD_RANDOM_MACRO);
						resetWakeupReversalState();
						g_wakeupPreFired = true;
						g_wakeupPreCheckDone = true;
						startedPreRecoveryThisFrame = startPreRecoveryMacro(*This, isRandom, PreRecoverySource::Wakeup, rem);
					}
				}
			} else if (macroLeadFrames > 0 && !g_wakeupPreCheckDone && !g_wakeupPreFired && canActThisFrame &&
				rem >= 0 && rem <= macroLeadFrames) {
				g_wakeupPreCheckDone = true;
				const int rolled = rollConfiguredWakeupReversalMode();
				if (rolled == AFTER_GUARD_MACRO || rolled == AFTER_GUARD_RANDOM_MACRO) {
					const int delay = getConfiguredOtherReversalDelay();
					if (delay > 0) {
						g_wakeupPreMacroCounting = true;
						g_wakeupPreMacroDelayRemaining = delay - 1;
						g_wakeupPreRolledMode = rolled;
					} else {
						resetWakeupReversalState();
						g_wakeupPreFired = true;
						g_wakeupPreCheckDone = true;
						startedPreRecoveryThisFrame = startPreRecoveryMacro(
							*This, rolled == AFTER_GUARD_RANDOM_MACRO, PreRecoverySource::Wakeup, rem);
					}
				} else {
					g_wakeupPreRolled = true;
					g_wakeupPreRolledMode = rolled;
				}
			}
		} else {
			g_wakeupPreFired = false;
			if (g_wakeupPreMacroCounting) {
				if (isGroundedRecoverable) {
					if (canActThisFrame) {
						if (g_wakeupPreMacroDelayRemaining > 0) {
							--g_wakeupPreMacroDelayRemaining;
							suppressDummyAutoAction = true;
						} else {
							const int macroMode = (g_wakeupPreRolledMode == AFTER_GUARD_RANDOM_MACRO)
								? AFTER_GUARD_RANDOM_MACRO
								: AFTER_GUARD_MACRO;
							resetWakeupReversalState();
							triggeredReversalMode = macroMode;
						}
					} else {
						suppressDummyAutoAction = true;
					}
				} else {
					resetWakeupReversalState();
				}
			} else if (g_wakeupArmed) {
				if (isGroundedRecoverable) {
					if (canActThisFrame) {
						if (!g_wakeupCounting) {
							g_wakeupRolledMode = g_wakeupPreRolled
								? g_wakeupPreRolledMode
								: rollConfiguredWakeupReversalMode();
							g_wakeupPreRolled = false;
							g_wakeupPreRolledMode = AFTER_GUARD_NONE;
							g_wakeupPreCheckDone = false;
							if (g_wakeupRolledMode == AFTER_GUARD_NONE) {
								resetWakeupReversalState();
							} else {
								g_wakeupCounting = true;
								g_wakeupDelayRemaining = getConfiguredOtherReversalDelay();
							}
						}
						if (g_wakeupCounting) {
							if (g_wakeupDelayRemaining > 0) {
								--g_wakeupDelayRemaining;
								suppressDummyAutoAction = true;
							} else {
								const int mode = g_wakeupRolledMode;
								resetWakeupReversalState();
								triggeredReversalMode = mode;
							}
						}
					} else if (g_wakeupCounting) {
						suppressDummyAutoAction = true;
					}
				} else {
					resetWakeupReversalState();
				}
			} else if (g_wakeupPreCheckDone || g_wakeupPreRolled) {
				resetWakeupReversalState();
			}
		}

		// Menu 13: After-Hit reversal
		// - Macro / Random Macro starts macroLeadFrames (0..20) before ground hitstun ends (+ Delay).
		// - Other actions dispatch right before vtable[0x50] on the exact frame hitstun ends.
		const int afterHitMode = getConfiguredAfterHitMode();
		const bool isAfterHitMacro = (afterHitMode == AFTER_GUARD_MACRO || afterHitMode == AFTER_GUARD_RANDOM_MACRO);
		const bool inGroundHitstun = isGroundHitstunAction(postAction) && (This->objectBase.position.y <= 0.0f);
		if (afterHitMode == 0) {
			resetPostHitReversalState();
		} else if (inGroundHitstun) {
			const int rem = getRemainingActionFrames(*This);
			const bool newHitDetected =
				(This->objectBase.hitstop > 0) ||
				(g_postHitLastComboTracked && This->combo.nbHits != g_postHitLastComboHits) ||
				(macroLeadFrames > 0 && rem > macroLeadFrames);
			g_postHitLastComboTracked = true;
			g_postHitLastComboHits = This->combo.nbHits;
			if (newHitDetected) {
				g_postHitPreMacroCounting = false;
				g_postHitPreMacroDelayRemaining = 0;
				g_postHitPreFired = false;
			}
			g_postHitArmed = !g_postHitPreFired;
			g_postHitCounting = false;

			if (isAfterHitMacro) {
				if (g_postHitPreMacroCounting) {
					if (canActThisFrame) {
						if (g_postHitPreMacroDelayRemaining > 0) {
							--g_postHitPreMacroDelayRemaining;
						} else {
							resetPostHitReversalState();
							g_postHitPreFired = true;
							g_postHitLastComboTracked = true;
							g_postHitLastComboHits = This->combo.nbHits;
							startedPreRecoveryThisFrame = startPreRecoveryMacro(
								*This, afterHitMode == AFTER_GUARD_RANDOM_MACRO, PreRecoverySource::AfterHit, rem);
						}
					}
				} else if (macroLeadFrames > 0 && !g_postHitPreFired && canActThisFrame &&
					rem >= 0 && rem <= macroLeadFrames) {
					const int delay = getConfiguredOtherReversalDelay();
					if (delay > 0) {
						g_postHitPreMacroCounting = true;
						g_postHitPreMacroDelayRemaining = delay - 1;
					} else {
						resetPostHitReversalState();
						g_postHitPreFired = true;
						g_postHitLastComboTracked = true;
						g_postHitLastComboHits = This->combo.nbHits;
						startedPreRecoveryThisFrame = startPreRecoveryMacro(
							*This, afterHitMode == AFTER_GUARD_RANDOM_MACRO, PreRecoverySource::AfterHit, rem);
					}
				}
			}
		} else if (isCharHitAction(postAction)) {
			g_postHitPreMacroCounting = false;
			g_postHitPreMacroDelayRemaining = 0;
			g_postHitPreFired = false;
			g_postHitLastComboTracked = false;
			g_postHitLastComboHits = 0;
			g_postHitArmed = true;
			g_postHitCounting = false;
		} else {
			g_postHitPreFired = false;
			g_postHitLastComboTracked = false;
			g_postHitLastComboHits = 0;
			if (g_postHitPreMacroCounting) {
				if (isGroundedRecoverable) {
					if (canActThisFrame) {
						if (g_postHitPreMacroDelayRemaining > 0) {
							--g_postHitPreMacroDelayRemaining;
							suppressDummyAutoAction = true;
						} else {
							resetPostHitReversalState();
							triggeredReversalMode = afterHitMode;
						}
					} else {
						suppressDummyAutoAction = true;
					}
				} else {
					resetPostHitReversalState();
				}
			} else if (g_postHitArmed) {
				if (isGroundedRecoverable) {
					if (canActThisFrame) {
						if (!g_postHitCounting) {
							g_postHitCounting = true;
							g_postHitDelayRemaining = getConfiguredOtherReversalDelay();
						}
						if (g_postHitDelayRemaining > 0) {
							--g_postHitDelayRemaining;
							suppressDummyAutoAction = true;
						} else {
							resetPostHitReversalState();
							triggeredReversalMode = afterHitMode;
						}
					} else if (g_postHitCounting) {
						suppressDummyAutoAction = true;
					}
				} else {
					resetPostHitReversalState();
				}
			}
		}

		// Menu 15: After-Air-Guard reversal
		// - Macro / Random Macro starts macroLeadFrames (0..20) before air guard ends (+ After-Guard Delay).
		// - Other actions dispatch right before vtable[0x50] on the exact frame air guard ends.
		const int afterAirGuardMode = getConfiguredAfterAirGuardMode();
		const bool isAfterAirGuardMacro = (afterAirGuardMode == 7 || afterAirGuardMode == 8);
		if (afterAirGuardMode == 0) {
			resetPostAirGuardReversalState();
		} else if (inAirGuard) {
			const int rem = getRemainingActionFrames(*This);
			if (This->objectBase.hitstop > 0 || (macroLeadFrames > 0 && rem > macroLeadFrames)) {
				g_postAirGuardPreMacroCounting = false;
				g_postAirGuardPreMacroDelayRemaining = 0;
				g_postAirGuardPreFired = false;
			}
			g_postAirGuardArmed = !g_postAirGuardPreFired;
			g_postAirGuardCounting = false;

			if (isAfterAirGuardMacro) {
				if (g_postAirGuardPreMacroCounting) {
					if (canActThisFrame) {
						if (g_postAirGuardPreMacroDelayRemaining > 0) {
							--g_postAirGuardPreMacroDelayRemaining;
						} else {
							resetPostAirGuardReversalState();
							g_postAirGuardPreFired = true;
							startedPreRecoveryThisFrame = startPreRecoveryMacro(
								*This, afterAirGuardMode == 8, PreRecoverySource::AfterAirGuard, rem);
						}
					}
				} else if (macroLeadFrames > 0 && !g_postAirGuardPreFired && canActThisFrame &&
					rem >= 0 && rem <= macroLeadFrames) {
					const int delay = getConfiguredAfterGuardDelay();
					if (delay > 0) {
						g_postAirGuardPreMacroCounting = true;
						g_postAirGuardPreMacroDelayRemaining = delay - 1;
					} else {
						resetPostAirGuardReversalState();
						g_postAirGuardPreFired = true;
						startedPreRecoveryThisFrame = startPreRecoveryMacro(
							*This, afterAirGuardMode == 8, PreRecoverySource::AfterAirGuard, rem);
					}
				}
			}
		} else {
			g_postAirGuardPreFired = false;
			if (g_postAirGuardPreMacroCounting) {
				if (isAirRecoverable) {
					if (canActThisFrame) {
						if (g_postAirGuardPreMacroDelayRemaining > 0) {
							--g_postAirGuardPreMacroDelayRemaining;
							suppressDummyAutoAction = true;
						} else {
							resetPostAirGuardReversalState();
							triggeredAirGuardMode = afterAirGuardMode;
						}
					} else {
						suppressDummyAutoAction = true;
					}
				} else {
					resetPostAirGuardReversalState();
				}
			} else if (g_postAirGuardArmed) {
				if (isAirRecoverable) {
					if (canActThisFrame) {
						if (!g_postAirGuardCounting) {
							g_postAirGuardCounting = true;
							g_postAirGuardDelayRemaining = getConfiguredAfterGuardDelay();
						}
						if (g_postAirGuardDelayRemaining > 0) {
							--g_postAirGuardDelayRemaining;
							suppressDummyAutoAction = true;
						} else {
							resetPostAirGuardReversalState();
							triggeredAirGuardMode = afterAirGuardMode;
						}
					} else if (g_postAirGuardCounting) {
						suppressDummyAutoAction = true;
					}
				} else {
					resetPostAirGuardReversalState();
				}
			}
		}

		// After-Border-Escape action (ground BE vs air BE)
		// - Macro / Random Macro starts macroLeadFrames (0..20) before BE recovery ends (+ After-Guard Delay).
		// - Other actions dispatch right before vtable[0x50] on first actionable frame.
		const int afterGroundBeMode = getConfiguredAfterGroundBeMode();
		const int afterAirBeMode = getConfiguredAfterAirBeMode();
		if (afterGroundBeMode == AFTER_BE_NONE && afterAirBeMode == AFTER_BE_NONE) {
			resetPostBeReversalState();
		} else {
			const bool inGroundBe = isGroundBorderEscapeAction(postAction);
			const bool inAirBe = isAirBorderEscapeAction(postAction);
			const bool inBorderEscape = inGroundBe || inAirBe;
			if (!inBorderEscape)
				g_postBeFiredForCurrentBe = false;
			if (inBorderEscape && !g_postBeArmed && !g_postBeFiredForCurrentBe) {
				const int modeForThisBe = inAirBe ? afterAirBeMode : afterGroundBeMode;
				if (modeForThisBe != AFTER_BE_NONE) {
					g_postBeArmed = true;
					g_postBeCounting = false;
					g_postBePreMacroCounting = false;
					g_postBePreMacroDelayRemaining = 0;
					g_postBeIsAir = inAirBe;
					g_postBeSourceAction = postAction;
				}
			}
			if (g_postBeArmed) {
				const int activeBeMode = g_postBeIsAir ? afterAirBeMode : afterGroundBeMode;
				if (activeBeMode == AFTER_BE_NONE) {
					resetPostBeReversalState();
				} else {
					const bool isDashGroundBe =
						!g_postBeIsAir && isGroundDashBorderEscapeAction(g_postBeSourceAction);
					const bool inGroundBeFollowup =
						isDashGroundBe && isGroundBeFollowupAction(postAction);
					const bool inBeOrFollowup = inBorderEscape || inGroundBeFollowup;

					const auto *beFrameData = This->objectBase.frameData;
					const DWORD beFrameFlags = beFrameData
						? *reinterpret_cast<const DWORD *>(reinterpret_cast<const char *>(beFrameData) + 0x4C)
						: 0u;
					const auto *beSeqReader = This->objectBase.frameDataReader;
					const unsigned short curActionLock = beSeqReader
						? *reinterpret_cast<const unsigned short *>(reinterpret_cast<const char *>(beSeqReader) + 0x12)
						: 0u;
					const bool isAirMove =
						(activeBeMode >= AFTER_BE_FLY_1 && activeBeMode <= AFTER_BE_BACK_AIRDASH);
					const bool isBeMacro =
						(activeBeMode == AFTER_BE_MACRO || activeBeMode == AFTER_BE_RANDOM_MACRO);
					const bool isGuardOrMacro =
						(activeBeMode == AFTER_BE_GUARD || isBeMacro);
					const bool airHeightOk =
						!isAirMove || !(This->objectBase.speed.y > 0.0f && This->objectBase.position.y <= 100.0f);

					auto isGroundedBeCancelReady = [&](bool allowBlockZero) -> bool {
						if (!allowBlockZero && This->objectBase.actionBlockId < 1)
							return false;
						if (activeBeMode == AFTER_BE_GUARD)
							return (beFrameFlags & 0x10u) != 0;
						if (activeBeMode == AFTER_BE_FWD_AIRDASH || activeBeMode == AFTER_BE_FLY_6)
							return (beFrameFlags & 0x20u) != 0 && curActionLock <= 5 &&
								postAction != SokuLib::ACTION_GROUNDDASH_RECOVERY;
						if (activeBeMode == AFTER_BE_BACK_AIRDASH || activeBeMode == AFTER_BE_FLY_4)
							return ((beFrameFlags & 0x20u) != 0 && curActionLock <= 5) ||
								(beFrameFlags & 0x200000u) != 0;
						if (activeBeMode >= AFTER_BE_FLY_7 && activeBeMode <= AFTER_BE_FLY_9)
							return ((beFrameFlags & 0x20u) != 0 && curActionLock <= 9) ||
								(beFrameFlags & 0x200000u) != 0;
						if (activeBeMode >= AFTER_BE_FLY_1 && activeBeMode <= AFTER_BE_FLY_3)
							return (beFrameFlags & 0x20u) != 0 && curActionLock <= 5;
						return (beFrameFlags & 0x20u) != 0;
					};

					bool beActionable = false;
					if (isDashGroundBe) {
						if (inBorderEscape) {
							beActionable = isGroundedBeCancelReady(false);
						} else if (inGroundBeFollowup) {
							beActionable = isGroundedBeCancelReady(true);
						} else if (isGroundedRecoverable) {
							beActionable = true;
						} else if (isAirRecoverable) {
							beActionable = airHeightOk;
						}
					} else if (inBorderEscape) {
						if (This->objectBase.actionBlockId >= 1) {
							if (isAirMove)
								beActionable = ((beFrameFlags & (0x20u | 0x200000u)) != 0) && airHeightOk;
							else if (activeBeMode == AFTER_BE_GUARD)
								beActionable = ((beFrameFlags & (0x10u | 0x20u)) != 0);
							else
								beActionable = ((beFrameFlags & 0x20u) != 0);
						}
					} else if (isAirRecoverable) {
						beActionable = airHeightOk;
					} else if (isGuardOrMacro && isGroundedRecoverable) {
						beActionable = true;
					}

					if (isBeMacro && g_postBePreMacroCounting) {
						if (inBeOrFollowup || isAirRecoverable || isGroundedRecoverable) {
							if (canActThisFrame) {
								if (g_postBePreMacroDelayRemaining > 0) {
									--g_postBePreMacroDelayRemaining;
									if (beActionable)
										suppressDummyAutoAction = true;
								} else {
									g_postBeArmed = false;
									g_postBeCounting = false;
									g_postBeDelayRemaining = 0;
									g_postBePreMacroCounting = false;
									g_postBePreMacroDelayRemaining = 0;
									g_postBeSourceAction = SokuLib::ACTION_IDLE;
									g_postBeFiredForCurrentBe = inBorderEscape;
									if (inBeOrFollowup && !beActionable) {
										const int curBeRem = getRemainingBorderEscapeFrames(*This);
										startedPreRecoveryThisFrame = startPreRecoveryMacro(
											*This, activeBeMode == AFTER_BE_RANDOM_MACRO, PreRecoverySource::AfterBe, curBeRem);
									} else {
										triggeredAfterBeMode = activeBeMode;
									}
								}
							} else if (beActionable) {
								suppressDummyAutoAction = true;
							}
						} else {
							resetPostBeReversalState();
						}
					} else if (isBeMacro && inBeOrFollowup && macroLeadFrames > 0) {
						const int rem = getRemainingBorderEscapeFrames(*This);
						if (canActThisFrame && rem >= 0 && rem <= macroLeadFrames) {
							const int delay = getConfiguredAfterGuardDelay();
							if (delay > 0) {
								g_postBePreMacroCounting = true;
								g_postBePreMacroDelayRemaining = delay - 1;
								if (beActionable)
									suppressDummyAutoAction = true;
							} else {
								g_postBeArmed = false;
								g_postBeCounting = false;
								g_postBeDelayRemaining = 0;
								g_postBePreMacroCounting = false;
								g_postBePreMacroDelayRemaining = 0;
								g_postBeSourceAction = SokuLib::ACTION_IDLE;
								g_postBeFiredForCurrentBe = inBorderEscape;
								if (!beActionable) {
									startedPreRecoveryThisFrame = startPreRecoveryMacro(
										*This, activeBeMode == AFTER_BE_RANDOM_MACRO, PreRecoverySource::AfterBe, rem);
								} else {
									triggeredAfterBeMode = activeBeMode;
								}
							}
						}
					} else if (beActionable) {
						if (canActThisFrame) {
							if (!g_postBeCounting) {
								g_postBeCounting = true;
								g_postBeDelayRemaining = getConfiguredAfterGuardDelay();
							}
							if (g_postBeDelayRemaining > 0) {
								--g_postBeDelayRemaining;
								suppressDummyAutoAction = true;
							} else {
								g_postBeArmed = false;
								g_postBeCounting = false;
								g_postBeDelayRemaining = 0;
								g_postBePreMacroCounting = false;
								g_postBePreMacroDelayRemaining = 0;
								g_postBeSourceAction = SokuLib::ACTION_IDLE;
								g_postBeFiredForCurrentBe = inBorderEscape;
								triggeredAfterBeMode = activeBeMode;
							}
						} else if (g_postBeCounting) {
							suppressDummyAutoAction = true;
						}
					} else if (!inBeOrFollowup && !isAirRecoverable) {
						resetPostBeReversalState();
					}
				}
			}
		}

		if (startedPreRecoveryThisFrame || g_macroPlaying) {
			(This->*ogCharPostUpdate)();
			return;
		}

		if (triggeredReversalMode != AFTER_GUARD_NONE || triggeredAirGuardMode != 0 || triggeredAfterBeMode != AFTER_BE_NONE) {
			const bool isRandomMacroTrigger =
				(triggeredReversalMode == AFTER_GUARD_RANDOM_MACRO || triggeredAirGuardMode == 8 || triggeredAfterBeMode == AFTER_BE_RANDOM_MACRO);
			const bool isNormalMacroTrigger =
				(triggeredReversalMode == AFTER_GUARD_MACRO || triggeredAirGuardMode == 7 || triggeredAfterBeMode == AFTER_BE_MACRO);
			if (isNormalMacroTrigger || isRandomMacroTrigger) {
				const bool started = isRandomMacroTrigger ? startRandomMacroPlayback(*This) : startMacroPlayback(*This);
				if (started) {
					stepMacroPlayback(*This);
					refillInfiniteSpirit(*This);
					applyCharacterSkillSettings(*This, 1);
				}
			} else if (triggeredReversalMode == AFTER_GUARD_TALISMAN) {
				clearDummyNeutralKeyMap(*This);
				triggerTalismanReversal(*This);
				refillInfiniteSpirit(*This);
				applyCharacterSkillSettings(*This, 1);
			} else if (triggeredReversalMode == AFTER_GUARD_GUARD || triggeredAfterBeMode == AFTER_BE_GUARD) {
				g_timedGuardFrames = getConfiguredGuardTimeFrames();
				clearDummyNeutralKeyMap(*This);
				if (getConfiguredGuardBackWalkMode() == 1 &&
					This->objectBase.position.y <= 0.0f &&
					isGroundedRecoverable) {
					const int dir = (This->objectBase.direction >= 0) ? 1 : -1;
					This->keyMap.horizontalAxis = -dir;
					g_backWalkApplied = true;
				}
				refillInfiniteSpirit(*This);
				applyCharacterSkillSettings(*This, 1);
			} else {
				if (triggeredReversalMode == AFTER_GUARD_CHICKEN_GUARD) {
					g_chickenGuardActive = true;
					g_chickenGuardAirborneSeen = false;
					g_chickenGuardLaunchTimeout = 16;
				}
				clearInjectedP2Inputs(*This);
				SokuLib::KeyInput injected{};
				std::vector<unsigned short> prefixMasks;
				if (triggeredReversalMode != 0)
					buildAfterGuardInput(*This, triggeredReversalMode, injected, prefixMasks);
				else if (triggeredAirGuardMode != 0)
					buildAfterAirGuardInput(*This, triggeredAirGuardMode, injected, prefixMasks);
				else
					buildAfterBeInput(*This, triggeredAfterBeMode, injected, prefixMasks);
				for (unsigned short m : prefixMasks)
					pushInputHistoryMask(*This, m);

				auto &mgr = SokuLib::getBattleMgr();
				g_redirected2PInput = injected;
				attachVirtual2PKeyManager(mgr.leftCharacterManager, *This);
				(This->*ogP2ReadInputs)();
				This->keyManager = nullptr;
				g_postGuardCleanupNextFrame = true;
				refillInfiniteSpirit(*This);
				applyCharacterSkillSettings(*This, 1);
			}
		} else if (suppressDummyAutoAction) {
			// While counting down reversal delay, suppress vanilla Practice jump/sit/walk and High Jump
			clearDummyNeutralKeyMap(*This);
		} else {
			if (g_timedGuardFrames > 0 && This->keyMap.verticalAxis < 0)
				This->keyMap.verticalAxis = 0;
			const bool backWalkActiveThisFrame =
				(getConfiguredGuardBackWalkMode() == 1 && isPracticeGuardAccepting());
			if (backWalkActiveThisFrame &&
				This->objectBase.position.y <= 0.0f &&
				isGroundedRecoverable) {
				// Apply back-walk only when no other conflicting input (e.g. reversal, High Jump, jump/sit/attack) is active
				const bool hasConflictingInput =
					(This->keyMap.verticalAxis != 0 ||
					 This->keyMap.a != 0 ||
					 This->keyMap.b != 0 ||
					 This->keyMap.c != 0 ||
					 This->keyMap.d != 0 ||
					 This->keyMap.changeCard != 0 ||
					 This->keyMap.spellcard != 0);
				if (!hasConflictingInput) {
					const int dir = (This->objectBase.direction >= 0) ? 1 : -1;
					This->keyMap.horizontalAxis = -dir;
					g_backWalkApplied = true;
				}
			}
		}
	}

	(This->*ogCharPostUpdate)();
}

void __fastcall HookedUpdateAirTech(SokuLib::CharacterManager *This)
{
	if (!isActivePracticeBattle() ||
		is2PControlActive() ||
		SokuLib::practiceSettings == nullptr ||
		SokuLib::practiceSettings->state == SokuLib::DUMMY_STATE_2P_CONTROL ||
		This != &SokuLib::getBattleMgr().rightCharacterManager) {
		(This->*ogUpdateAirTech)();
		return;
	}

	if (This->untech > 0) {
		g_airTechRolled = false;
		g_airTechDelayRemaining = 0;
		(This->*ogUpdateAirTech)();
		return;
	}

	if (!canAirTechThisFrame(This)) {
		(This->*ogUpdateAirTech)();
		return;
	}

	if (!g_airTechRolled) {
		g_airTechRolled = true;
		g_rolledAirTech = rollConfiguredAirTech();
		g_airTechDelayRemaining = getConfiguredAirTechDelay();
	}

	SokuLib::AirTechDir effectiveAirTech = g_rolledAirTech;
	if (g_rolledAirTech != SokuLib::AIRTECH_OFF && g_airTechDelayRemaining > 0) {
		--g_airTechDelayRemaining;
		effectiveAirTech = SokuLib::AIRTECH_OFF;
	}

	const SokuLib::AirTechDir savedAirTech = SokuLib::practiceSettings->airtech;
	SokuLib::practiceSettings->airtech = effectiveAirTech;
	(This->*ogUpdateAirTech)();
	SokuLib::practiceSettings->airtech = savedAirTech;

	if (This->objectBase.action == SokuLib::ACTION_FORWARD_AIRTECH ||
		This->objectBase.action == SokuLib::ACTION_BACKWARD_AIRTECH) {
		g_airTechRolled = false;
		g_airTechDelayRemaining = 0;
	}
}

void __fastcall HookedPracticeUpdate(SokuLib::PracticeSettings *This)
{
	if (!isPracticeBattleScene() || This == nullptr) {
		(This->*ogPracticeUpdate)();
		return;
	}

	auto &preMgr = SokuLib::getBattleMgr();
	auto &preP1 = preMgr.leftCharacterManager;
	auto &preP2 = preMgr.rightCharacterManager;
	const short savedP1Hp = preP1.objectBase.hp;
	const short savedP2Hp = preP2.objectBase.hp;
	const bool p1Neutral = (static_cast<int>(preP1.objectBase.action) < 50);
	const bool p2Neutral = (static_cast<int>(preP2.objectBase.action) < 50);

	struct SavedSpiritState {
		unsigned short currentSpirit;
		unsigned short maxSpirit;
		unsigned short spiritRegenDelay;
		unsigned short timeWithBrokenOrb;
	};
	auto captureSpirit = [](const SokuLib::CharacterManager &chr) -> SavedSpiritState {
		return {chr.currentSpirit, chr.maxSpirit, chr.spiritRegenDelay, chr.timeWithBrokenOrb};
	};
	auto restoreSpirit = [](SokuLib::CharacterManager &chr, const SavedSpiritState &s) {
		chr.currentSpirit = s.currentSpirit;
		chr.maxSpirit = s.maxSpirit;
		chr.spiritRegenDelay = s.spiritRegenDelay;
		chr.timeWithBrokenOrb = s.timeWithBrokenOrb;
	};

	const SavedSpiritState savedP1Spirit = captureSpirit(preP1);
	const SavedSpiritState savedP2Spirit = captureSpirit(preP2);

	if (!isActivePracticeBattle()) {
		(This->*ogPracticeUpdate)();
		if (!isAutoRecoverHpEnabled()) {
			preP1.objectBase.hp = savedP1Hp;
			preP2.objectBase.hp = savedP2Hp;
		}
		return;
	}

	const bool instantSpiritRecovery = isInstantSpiritRecoveryEnabled();
	(This->*ogPracticeUpdate)();

	auto &mgr = SokuLib::getBattleMgr();
	auto &p1 = mgr.leftCharacterManager;
	auto &p2 = mgr.rightCharacterManager;

	const bool autoRecoverHp = isAutoRecoverHpEnabled();
	auto applyPlayerHp = [&](SokuLib::CharacterManager &chr, int idx, short savedHp, bool wasNeutral) {
		const short targetHp = static_cast<short>(g_hpValues[idx]);
		if (g_hpNeedsApply[idx] || mgr.frameCount <= 1) {
			chr.objectBase.hp = targetHp;
			*reinterpret_cast<short *>(reinterpret_cast<char *>(&chr) + 0x498) = targetHp;
			g_hpNeedsApply[idx] = false;
		} else if (!autoRecoverHp) {
			chr.objectBase.hp = savedHp;
		} else if (wasNeutral) {
			chr.objectBase.hp = targetHp;
			*reinterpret_cast<short *>(reinterpret_cast<char *>(&chr) + 0x498) = targetHp;
		}
	};
	applyPlayerHp(p1, 0, savedP1Hp, p1Neutral);
	applyPlayerHp(p2, 1, savedP2Hp, p2Neutral);

	if (is2PControlActive())
		attachVirtual2PKeyManager(p1, p2);
	else if (p2.keyManager == reinterpret_cast<SokuLib::KeyManager *>(&g_virtual2PKeyMgr))
		p2.keyManager = nullptr;

	// Always undo vanilla Practice's instant 1P spirit refill on neutral so 1P follows our Spirit mode
	restoreSpirit(p1, savedP1Spirit);

	if (instantSpiritRecovery) {
		// Undo vanilla Practice's 2P spirit overwrite so 2P also snaps only when spirit recovery starts
		restoreSpirit(p2, savedP2Spirit);

		auto applyInstantSpiritRecovery = [](SokuLib::CharacterManager &chr, unsigned short target, bool clampMax) {
			const bool isCrushed =
				(chr.objectBase.action == SokuLib::ACTION_GROUND_CRUSHED ||
				 chr.objectBase.action == SokuLib::ACTION_AIR_CRUSHED);
			if (chr.spiritRegenDelay == 0 && !isCrushed && chr.timeStop == 0) {
				chr.maxSpirit = target;
				chr.currentSpirit = target;
				chr.timeWithBrokenOrb = 0;
			} else if (clampMax) {
				if (chr.maxSpirit > target)
					chr.maxSpirit = target;
				if (chr.currentSpirit > target)
					chr.currentSpirit = target;
			}
		};

		applyInstantSpiritRecovery(p1, 1000, false);
		const bool p2HasVanillaCap = (This->spirit <= 5);
		const unsigned short p2Target = p2HasVanillaCap ? static_cast<unsigned short>(This->spirit * 200) : 1000;
		applyInstantSpiritRecovery(p2, p2Target, p2HasVanillaCap);
	} else if (This->spirit > 5) {
		// In vanilla Normal (spirit == 6), keep 2P's broken-orb timer intact for normal recovery
		p2.timeWithBrokenOrb = savedP2Spirit.timeWithBrokenOrb;
	}

	refillInfiniteSpirit(p1);
	refillInfiniteSpirit(p2);
	applyCharacterSkillSettings(p1, 0);
	applyCharacterSkillSettings(p2, 1);
}

void triggerCardUseVisuals(SokuLib::CharacterManager *chr, int cardIndex, int cardNameTimer)
{
	if (!chr || chr->cardCount == 0)
		return;

	const auto &hand = chr->hand;
	if (!hand.handCardBase || hand.handCardMax <= 0 || hand.size == 0)
		return;

	const int offset = static_cast<int>(static_cast<signed char>(cardIndex));
	if (offset < 0 || static_cast<unsigned int>(offset) >= hand.size)
		return;

	unsigned int idx = static_cast<unsigned int>(hand.selectedCard + offset);
	const unsigned int mapSize = static_cast<unsigned int>(hand.handCardMax);
	if (idx >= mapSize)
		idx %= mapSize;

	const SokuLib::Card *card = hand.handCardBase[idx];
	if (!card)
		return;

	// Matches CharacterManager::consumeCards (0x00469D5D..0x00469DC1):
	// 1. Trigger character portrait cut-in for Spell Cards (id >= 0xC8) when timer > 0
	if (card->id >= 0xC8 && cardNameTimer > 0) {
		using TriggerCutinFn = void(__thiscall *)(void *);
		reinterpret_cast<TriggerCutinFn>(kAddrFnTriggerSpellCutin)(
			reinterpret_cast<char *>(chr) + 0x3EC);
	}

	// 2. Display card / spellcard name banner on HUD
	auto *infoMgr = *reinterpret_cast<char **>(kAddrInfoMgrPtr);
	if (infoMgr != nullptr) {
		const int teamId = static_cast<int>(*reinterpret_cast<const signed char *>(
			reinterpret_cast<const char *>(chr) + 0x350));
		void *bannerObj = infoMgr + 0x1D4 + teamId * 0x154;
		using ShowCardBannerFn = void(__thiscall *)(void *, int, int);
		reinterpret_cast<ShowCardBannerFn>(kAddrFnShowCardBanner)(
			bannerObj,
			static_cast<int>(static_cast<short>(card->id)),
			cardNameTimer);
	}
}

const SokuLib::Card *peekHandCard(const SokuLib::CharacterManager *chr, int cardIndex)
{
	if (!chr || chr->cardCount == 0)
		return nullptr;
	const auto &hand = chr->hand;
	if (!hand.handCardBase || hand.handCardMax <= 0 || hand.size == 0)
		return nullptr;
	const int offset = static_cast<int>(static_cast<signed char>(cardIndex));
	if (offset < 0 || static_cast<unsigned int>(offset) >= hand.size)
		return nullptr;
	unsigned int idx = static_cast<unsigned int>(hand.selectedCard + offset);
	const unsigned int mapSize = static_cast<unsigned int>(hand.handCardMax);
	if (idx >= mapSize)
		idx %= mapSize;
	return hand.handCardBase[idx];
}

void __fastcall HookedConsumeCards(SokuLib::CharacterManager *This, int, int cardIndex, int costOverride, int cardNameTimer)
{
	if (isActivePracticeBattle()) {
		const SokuLib::Card *card = peekHandCard(This, cardIndex);
		if (card != nullptr && card->id >= 0xC8)
			notifySpellcardUsed(This);
		if (isInfiniteCardsFor(This)) {
			triggerCardUseVisuals(This, cardIndex, cardNameTimer);
			return;
		}
	}
	(This->*ogConsumeCards)(cardIndex, costOverride, cardNameTimer);
}

void __fastcall HookedDrainCardGauge(SokuLib::CharacterManager *This, int, int amount)
{
	if (isActivePracticeBattle() && isInfiniteCardsFor(This))
		return;
	(This->*ogDrainCardGauge)(amount);
}

unsigned int __stdcall resolveSanaeOmikujiRoll(unsigned int maxVal, void *gameObj)
{
	const unsigned int vanillaRoll = ogSanaeOmikujiRand(maxVal);
	if (!isActivePracticeBattle() || !gameObj)
		return vanillaRoll;

	auto *owner = *reinterpret_cast<SokuLib::CharacterManager **>(
		reinterpret_cast<char *>(gameObj) + 0x398);
	if (!owner)
		return vanillaRoll;

	const auto &mgr = SokuLib::getBattleMgr();
	int playerIdx = -1;
	if (owner == &mgr.leftCharacterManager)
		playerIdx = 0;
	else if (owner == &mgr.rightCharacterManager)
		playerIdx = 1;
	if (playerIdx < 0)
		return vanillaRoll;

	// Sanae item 17 (index 16): 0=None, 1=Kichi, 2=Daikichi, 3=Kyou, 4=Daikyou
	// In th123 (0x007537DD..0x00753F18): 0..25=Daikyou, 26..50=Kyou, 51..75=Kichi, 76..99=Daikichi
	const int omikujiMode = getCharPageState(playerIdx, SokuLib::CHARACTER_SANAE).values[16];
	switch (omikujiMode) {
	case 1:  return 60; // Kichi (51..75)
	case 2:  return 80; // Daikichi (76..99)
	case 3:  return 30; // Kyou (26..50)
	case 4:  return 0;  // Daikyou (0..25)
	default: return vanillaRoll;
	}
}

__declspec(naked) unsigned int __cdecl HookedSanaeOmikujiRand(unsigned int maxVal)
{
	__asm {
		push esi
		push dword ptr [esp + 8]
		call resolveSanaeOmikujiRoll
		ret
	}
}

void applyYukariPillowCount(SokuLib::CharacterManager *chr)
{
	if (!isActivePracticeBattle() || !chr)
		return;

	const auto &mgr = SokuLib::getBattleMgr();
	int playerIdx = -1;
	if (chr == &mgr.leftCharacterManager)
		playerIdx = 0;
	else if (chr == &mgr.rightCharacterManager)
		playerIdx = 1;
	if (playerIdx < 0)
		return;

	// Yukari item 17 (index 16): 0..13
	const int val = getCharPageState(playerIdx, SokuLib::CHARACTER_YUKARI).values[16];
	if (val > 0)
		*reinterpret_cast<short *>(reinterpret_cast<char *>(chr) + 0x892) = static_cast<short>(val);
}

void *__fastcall HookedYukariPillowGround(
	SokuLib::CharacterManager *This, int, int actionId, float x, float y, int dir, int param, void *extra, int extraCount)
{
	applyYukariPillowCount(This);
	return (This->*ogYukariPillowCreateGround)(actionId, x, y, dir, param, extra, extraCount);
}

void *__fastcall HookedYukariPillowAir(
	SokuLib::CharacterManager *This, int, int actionId, float x, float y, int dir, int param, void *extra, int extraCount)
{
	applyYukariPillowCount(This);
	return (This->*ogYukariPillowCreateAir)(actionId, x, y, dir, param, extra, extraCount);
}

void *installInlineDetour(DWORD targetAddr, void *detourFn, size_t copyLen)
{
	auto *tramp = static_cast<unsigned char *>(
		::VirtualAlloc(nullptr, copyLen + 5, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
	if (!tramp)
		return nullptr;

	auto *src = reinterpret_cast<unsigned char *>(targetAddr);
	std::memcpy(tramp, src, copyLen);
	tramp[copyLen] = 0xE9;
	*reinterpret_cast<int *>(tramp + copyLen + 1) =
		static_cast<int>((targetAddr + copyLen) - (reinterpret_cast<DWORD>(tramp) + copyLen + 5));

	DWORD oldProtect = 0;
	::VirtualProtect(src, copyLen, PAGE_EXECUTE_READWRITE, &oldProtect);
	src[0] = 0xE9;
	*reinterpret_cast<int *>(src + 1) =
		static_cast<int>(reinterpret_cast<DWORD>(detourFn) - (targetAddr + 5));
	for (size_t i = 5; i < copyLen; ++i)
		src[i] = 0x90;
	::VirtualProtect(src, copyLen, oldProtect, &oldProtect);
	::FlushInstructionCache(GetCurrentProcess(), src, copyLen);
	::FlushInstructionCache(GetCurrentProcess(), tramp, copyLen + 5);
	return tramp;
}

int runCheckGuardWithDirection(
	SokuLib::CharacterManager *This,
	int attackFlags,
	int (SokuLib::CharacterManager::*origFn)(int),
	bool isPrimaryGuardCheck)
{
	const bool activePractice = isActivePracticeBattle();
	const bool isDummyP2 =
		activePractice &&
		!is2PControlActive() &&
		SokuLib::practiceSettings != nullptr &&
		SokuLib::practiceSettings->state != SokuLib::DUMMY_STATE_2P_CONTROL &&
		This == &SokuLib::getBattleMgr().rightCharacterManager;

	const bool randomGuardDir = isGuardDirRandomEnabled();
	const bool defaultCrouchGuard = isDefaultCrouchGuardEnabled();
	const bool timedGuardActive = isDummyP2 && (g_timedGuardFrames > 0 || g_chickenGuardActive);
	const bool effectiveGuardEnabled =
		isDummyP2 && (timedGuardActive || SokuLib::practiceSettings->guard != SokuLib::GUARD_OFF);
	const bool overrideGuardDir =
		isPrimaryGuardCheck && effectiveGuardEnabled && (randomGuardDir || defaultCrouchGuard);

	const auto preGuardAction = This->objectBase.action;
	const bool wasInGuard =
		(preGuardAction >= SokuLib::ACTION_RIGHTBLOCK_HIGH_SMALL_BLOCKSTUN &&
		 preGuardAction <= SokuLib::ACTION_RIGHTBLOCK_LOW_HUGE_BLOCKSTUN) ||
		(preGuardAction >= SokuLib::ACTION_WRONGBLOCK_HIGH_SMALL_BLOCKSTUN &&
		 preGuardAction <= SokuLib::ACTION_WRONGBLOCK_LOW_HUGE_BLOCKSTUN) ||
		(preGuardAction == SokuLib::ACTION_AIR_GUARD);

	int ret = 0;
	if (timedGuardActive || overrideGuardDir) {
		const SokuLib::GuardSetting savedGuard = SokuLib::practiceSettings->guard;
		auto *guardAcceptPtr = reinterpret_cast<int *>(reinterpret_cast<char *>(SokuLib::practiceSettings) + 0x0C);
		const int savedGuardAccept = *guardAcceptPtr;
		if (timedGuardActive)
			*guardAcceptPtr = 1;
		if (overrideGuardDir) {
			if (randomGuardDir) {
				// Random -> 50/50 Stand Guard or Crouch Guard per hit
				SokuLib::practiceSettings->guard = (g_rng() & 1) ? SokuLib::GUARD_HIGH : SokuLib::GUARD_LOW;
			} else {
				// Default Crouch Guard ON: Stand Guard only against mid attacks (bit 0x02 set, bit 0x04 clear);
				// Crouch Guard all other guardable attacks (high & low).
				const bool isMidAttack = ((attackFlags & 0x02) != 0) && ((attackFlags & 0x04) == 0);
				SokuLib::practiceSettings->guard = isMidAttack ? SokuLib::GUARD_HIGH : SokuLib::GUARD_LOW;
			}
		} else if (timedGuardActive &&
			(savedGuard == SokuLib::GUARD_OFF || savedGuard == SokuLib::GUARD_AFTER_1HIT)) {
			SokuLib::practiceSettings->guard = SokuLib::GUARD_ON;
		}
		ret = (This->*origFn)(attackFlags);
		SokuLib::practiceSettings->guard = savedGuard;
		*guardAcceptPtr = savedGuardAccept;
	} else {
		ret = (This->*origFn)(attackFlags);
	}

	if (activePractice) {
		refillInfiniteSpirit(*This);
		// Only count guarded hits on the primary checkGuard call (0x0047C5A9).
		// The secondary calls inside 0x0047BF90 (0x0047C0C7 / 0x0047C167) re-query checkGuard for
		// air-guard spirit damage when spiritDamage != 0 and would double-count hit 2+ of a blockstring.
		// ret == 1 (stand right-block), 2 (stand wrong-block), 3 (crouch right-block), 4 (crouch wrong-block), 5 (air guard)
		if (isPrimaryGuardCheck && isDummyP2 && ret >= 1 && ret <= 5) {
			if (!wasInGuard) {
				resetGuardReversalState();
				g_continuousGuardCount = 1;
			} else {
				++g_continuousGuardCount;
			}

			// Cancel any pre-recovery macro and re-arm pre-recovery tracking on a newly guarded hit.
			if (g_macroPlaying && g_macroPlayOrigin == MacroPlayOrigin::PreRecovery)
				stopMacroPlayback();
			if (ret == 5) {
				g_postAirGuardPreMacroCounting = false;
				g_postAirGuardPreMacroDelayRemaining = 0;
				g_postAirGuardPreFired = false;
			} else {
				g_postGuardPreCheckDone = false;
				g_postGuardPreRolled = false;
				g_postGuardPreRolledMode = AFTER_GUARD_NONE;
				g_postGuardPreMacroCounting = false;
				g_postGuardPreMacroDelayRemaining = 0;
				g_postGuardPreFired = false;
			}

			// When Action Overwrite is ON, re-arm guard reversal on follow-up guarded hits while still in blockstun.
			// When OFF (or after Zeni-Once has already triggered in this blockstring), keep the fired state.
			const int guardRevMode = getConfiguredGuardReversalMode();
			const int triggerCount = getConfiguredTriggerGuardCount();
			const bool countReached = (g_continuousGuardCount >= triggerCount);
			const bool allowOverwriteRearm =
				(ret == 5) || (guardRevMode != GUARD_REV_ZENI_ONCE) || !g_guardReversalZeniOnceDone;
			const int airRevMode = getConfiguredAirGuardReversalMode();
			const bool macroGuardSelected = (ret == 5)
				? (airRevMode == 3 || airRevMode == 4)
				: (guardRevMode == GUARD_REV_MACRO || guardRevMode == GUARD_REV_RANDOM_MACRO);
			const bool guardTypeOk = macroGuardSelected
				? (ret >= 1 && ret <= 5)
				: (ret == 1 || ret == 3 || ret == 5);
			if (countReached && isGuardReversalOverwriteEnabled() && allowOverwriteRearm &&
				guardTypeOk && g_guardReversalFired) {
				g_guardReversalActive = true;
				g_guardReversalFired = false;
				g_guardReversalDelayRemaining = getConfiguredGuardReversalDelay();
				*reinterpret_cast<unsigned char *>(reinterpret_cast<char *>(This) + 0x83C) = 0;
				if (g_macroPlaying && macroGuardSelected)
					stopMacroPlayback();
			}
		}
	}
	return ret;
}

int __fastcall CheckGuard_Proj1(SokuLib::CharacterManager *This, int, int attackFlags)
{
	return runCheckGuardWithDirection(This, attackFlags, ogCheckGuardProj1, false);
}

int __fastcall CheckGuard_Proj2(SokuLib::CharacterManager *This, int, int attackFlags)
{
	return runCheckGuardWithDirection(This, attackFlags, ogCheckGuardProj2, false);
}

int __fastcall CheckGuard_Melee(SokuLib::CharacterManager *This, int, int attackFlags)
{
	return runCheckGuardWithDirection(This, attackFlags, ogCheckGuardMelee, true);
}

void createDefaultIniFileIfMissing()
{
	if (g_iniPath[0] == '\0')
		return;
	if (::GetFileAttributesA(g_iniPath) != INVALID_FILE_ATTRIBUTES)
		return;

	static constexpr char kDefaultIniContent[] =
		"[Display]\r\n"
		"; Leave empty to auto-select bold Mincho matching Practice menu (HGPMinchoE -> HGPMinchoB -> MS PMincho)\r\n"
		"; Examples: HGPMinchoE, HGPMinchoB, MS PMincho, Yu Mincho Demibold\r\n"
		"FontName=HGPMinchoE\r\n"
		"FontSize=15\r\n"
		"\r\n"
		"[Control]\r\n"
		"; 0: Switch pages with Left/Right on rows without options (Resume / Char Select / Title)\r\n"
		"; 1: Switch pages with Left/Right on any row\r\n"
		"SwitchOnAnyRow=0\r\n"
		"PageLeftDevice=3\r\n"
		"PageLeftPad=0\r\n"
		"PageLeftCode=5\r\n"
		"PageRightDevice=3\r\n"
		"PageRightPad=0\r\n"
		"PageRightCode=6\r\n"
		"TimeStopDevice=1\r\n"
		"TimeStopPad=0\r\n"
		"TimeStopCode=87\r\n"
		"FrameStepDevice=1\r\n"
		"FrameStepPad=0\r\n"
		"FrameStepCode=88\r\n"
		"Record1PDevice=0\r\n"
		"Record1PPad=0\r\n"
		"Record1PCode=0\r\n"
		"Control2PDevice=0\r\n"
		"Control2PPad=0\r\n"
		"Control2PCode=0\r\n"
		"ResetPosDevice=0\r\n"
		"ResetPosPad=0\r\n"
		"ResetPosCode=0\r\n"
		"MacroPlay1PDevice=0\r\n"
		"MacroPlay1PPad=0\r\n"
		"MacroPlay1PCode=0\r\n"
		"MacroPlayDevice=0\r\n"
		"MacroPlayPad=0\r\n"
		"MacroPlayCode=0\r\n"
		"SaveSceneDevice=0\r\n"
		"SaveScenePad=0\r\n"
		"SaveSceneCode=0\r\n";

	HANDLE hFile = ::CreateFileA(
		g_iniPath,
		GENERIC_WRITE,
		FILE_SHARE_READ,
		nullptr,
		CREATE_NEW,
		FILE_ATTRIBUTE_NORMAL,
		nullptr);
	if (hFile == INVALID_HANDLE_VALUE)
		return;

	DWORD written = 0;
	::WriteFile(hFile, kDefaultIniContent, static_cast<DWORD>(sizeof(kDefaultIniContent) - 1), &written, nullptr);
	::CloseHandle(hFile);
}

void loadSettings(HMODULE hMyModule)
{
	if (GetModuleFileNameA(hMyModule, g_iniPath, 1024) == 0)
		return;

	PathRemoveFileSpecA(g_iniPath);
	PathAppendA(g_iniPath, "PracticeHard.ini");

	createDefaultIniFileIfMissing();

	GetPrivateProfileStringA("Display", "FontName", "", g_configuredFontName, static_cast<DWORD>(sizeof(g_configuredFontName)), g_iniPath);
	g_menuFontSize = static_cast<int>(GetPrivateProfileIntA("Display", "FontSize", 15, g_iniPath));
	if (g_menuFontSize < 12)
		g_menuFontSize = 12;
	if (g_menuFontSize > 28)
		g_menuFontSize = 28;
	g_switchOnAnyRow = GetPrivateProfileIntA("Control", "SwitchOnAnyRow", 0, g_iniPath) != 0;

	for (int slot = 0; slot < kConfigBindCount; ++slot) {
		const auto &iniSpec = kConfigBindIniTable[slot];
		const int dev = static_cast<int>(GetPrivateProfileIntA("Control", iniSpec.devKey, -1, g_iniPath));
		if (dev < 0) {
			g_configBinds[slot] = iniSpec.defaultBind;
			continue;
		}
		const int pad = static_cast<int>(GetPrivateProfileIntA("Control", iniSpec.padKey, 0, g_iniPath));
		const int code = static_cast<int>(GetPrivateProfileIntA("Control", iniSpec.codeKey, 0, g_iniPath));
		if (dev == static_cast<int>(BindDevice::Keyboard) && code > 0 && code < 256) {
			g_configBinds[slot] = {BindDevice::Keyboard, 0, code};
		} else if (dev == static_cast<int>(BindDevice::Gamepad) && pad >= 0 && pad < 8 && code >= 0 && code < 32) {
			g_configBinds[slot] = {BindDevice::Gamepad, pad, code};
		} else if (dev == static_cast<int>(BindDevice::GameButton) && (code >= 1 && code <= 6)) {
			g_configBinds[slot] = {BindDevice::GameButton, 0, code};
		} else {
			g_configBinds[slot] = KeyBind{};
		}
	}
}

std::wstring sjisToWide(const char *sjis)
{
	if (!sjis || sjis[0] == '\0')
		return {};
	const int len = ::MultiByteToWideChar(932, 0, sjis, -1, nullptr, 0);
	if (len <= 1)
		return {};
	std::wstring out(static_cast<size_t>(len - 1), L'\0');
	::MultiByteToWideChar(932, 0, sjis, -1, &out[0], len);
	return out;
}

std::string wideToSjis(const std::wstring &wide)
{
	if (wide.empty())
		return {};
	const int len = ::WideCharToMultiByte(932, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
	if (len <= 1)
		return {};
	std::string out(static_cast<size_t>(len - 1), '\0');
	::WideCharToMultiByte(932, 0, wide.c_str(), -1, &out[0], len, nullptr, nullptr);
	return out;
}

void refreshMacroFolderListForSlot(int slot)
{
	if (slot < 0 || slot >= kMacroFolderSlotCount)
		return;
	const bool isP2 = (slot == kMacroFolderSlot2P || slot == kMacroFolderSlot2PRandom);
	std::vector<RandomMacroFolderEntry> entries;
	entries.push_back({L"", isP2 ? kMacroFolder2PCharShiftJIS : kMacroFolder1PCharShiftJIS});

	if (!g_moduleDirW.empty()) {
		std::vector<std::wstring> charNamesW;
		charNamesW.reserve(20);
		for (size_t i = 0; i < 20 && i < kCharacterNamesShiftJIS.size(); ++i)
			charNamesW.push_back(sjisToWide(kCharacterNamesShiftJIS[i]));

		std::wstring pattern = g_moduleDirW;
		if (pattern.back() != L'\\' && pattern.back() != L'/')
			pattern.push_back(L'\\');
		pattern += L"*";

		std::vector<std::wstring> customDirs;
		std::array<bool, 20> hasCharDir{};

		WIN32_FIND_DATAW fd{};
		HANDLE hFind = ::FindFirstFileW(pattern.c_str(), &fd);
		if (hFind != INVALID_HANDLE_VALUE) {
			do {
				if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
					continue;
				const std::wstring name(fd.cFileName);
				if (name == L"." || name == L"..")
					continue;
				bool matchedChar = false;
				for (size_t i = 0; i < charNamesW.size(); ++i) {
					if (!charNamesW[i].empty() && _wcsicmp(name.c_str(), charNamesW[i].c_str()) == 0) {
						hasCharDir[i] = true;
						matchedChar = true;
						break;
					}
				}
				if (!matchedChar)
					customDirs.push_back(name);
			} while (::FindNextFileW(hFind, &fd) != FALSE);
			::FindClose(hFind);
		}

		std::sort(customDirs.begin(), customDirs.end());
		for (const auto &d : customDirs) {
			std::string sjis = wideToSjis(d);
			if (!sjis.empty())
				entries.push_back({d, std::move(sjis)});
		}

		for (size_t i = 0; i < charNamesW.size(); ++i) {
			if (hasCharDir[i])
				entries.push_back({charNamesW[i], kCharacterNamesShiftJIS[i]});
		}
	}

	g_macroFolders[slot] = std::move(entries);
	g_macroFolderIdx[slot] = 0;
	if (!g_selectedMacroFolderW[slot].empty()) {
		bool found = false;
		for (size_t i = 1; i < g_macroFolders[slot].size(); ++i) {
			if (_wcsicmp(g_macroFolders[slot][i].folderNameW.c_str(), g_selectedMacroFolderW[slot].c_str()) == 0) {
				g_macroFolderIdx[slot] = static_cast<int>(i);
				g_selectedMacroFolderW[slot] = g_macroFolders[slot][i].folderNameW;
				found = true;
				break;
			}
		}
		if (!found)
			g_selectedMacroFolderW[slot].clear();
	}
}

std::string getSelectedMacroFolderSjis(int slot)
{
	if (slot < 0 || slot >= kMacroFolderSlotCount)
		return kMacroFolder1PCharShiftJIS;
	const bool isP2 = (slot == kMacroFolderSlot2P || slot == kMacroFolderSlot2PRandom);
	if (g_macroFolders[slot].empty())
		refreshMacroFolderListForSlot(slot);
	if (g_macroFolderIdx[slot] >= 0 && static_cast<size_t>(g_macroFolderIdx[slot]) < g_macroFolders[slot].size())
		return g_macroFolders[slot][static_cast<size_t>(g_macroFolderIdx[slot])].labelSjis;
	return isP2 ? kMacroFolder2PCharShiftJIS : kMacroFolder1PCharShiftJIS;
}

void refreshActiveMacroFileListForPlayer(int playerIdx)
{
	const int pIdx = (playerIdx == 1) ? 1 : 0;
	const std::wstring dirPath = resolveMacroDirW(pIdx);
	std::vector<ActiveMacroFileEntry> entries;
	entries.push_back({L"", kAirTechNoneShiftJIS});

	if (!dirPath.empty()) {
		std::wstring pattern = dirPath;
		if (pattern.back() != L'\\' && pattern.back() != L'/')
			pattern.push_back(L'\\');
		pattern += L"*.mcr";

		std::vector<std::wstring> fileNames;
		WIN32_FIND_DATAW fd{};
		HANDLE hFind = ::FindFirstFileW(pattern.c_str(), &fd);
		if (hFind != INVALID_HANDLE_VALUE) {
			do {
				if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
					continue;
				std::wstring fname(fd.cFileName);
				if (hasMcrExtension(fname))
					fileNames.push_back(std::move(fname));
			} while (::FindNextFileW(hFind, &fd) != FALSE);
			::FindClose(hFind);
		}

		std::sort(fileNames.begin(), fileNames.end());
		for (const auto &fname : fileNames) {
			std::string sjis = wideToSjis(fname);
			if (!sjis.empty())
				entries.push_back({fname, std::move(sjis)});
		}
	}

	g_activeMacroListDirW[pIdx] = dirPath;
	g_activeMacroFiles[pIdx] = std::move(entries);
	g_activeMacroFileIdx[pIdx] = 0;
	if (!g_selectedActiveMacroFileW[pIdx].empty()) {
		bool found = false;
		for (size_t i = 1; i < g_activeMacroFiles[pIdx].size(); ++i) {
			if (_wcsicmp(g_activeMacroFiles[pIdx][i].fileNameW.c_str(), g_selectedActiveMacroFileW[pIdx].c_str()) == 0) {
				g_activeMacroFileIdx[pIdx] = static_cast<int>(i);
				g_selectedActiveMacroFileW[pIdx] = g_activeMacroFiles[pIdx][i].fileNameW;
				found = true;
				break;
			}
		}
		if (!found)
			g_selectedActiveMacroFileW[pIdx].clear();
	}
}

std::string getSelectedActiveMacroFileSjis(int playerIdx)
{
	const int pIdx = (playerIdx == 1) ? 1 : 0;
	if (g_activeMacroFiles[pIdx].empty() || g_activeMacroListDirW[pIdx] != resolveMacroDirW(pIdx))
		refreshActiveMacroFileListForPlayer(pIdx);
	if (g_activeMacroFileIdx[pIdx] >= 0 && static_cast<size_t>(g_activeMacroFileIdx[pIdx]) < g_activeMacroFiles[pIdx].size())
		return g_activeMacroFiles[pIdx][static_cast<size_t>(g_activeMacroFileIdx[pIdx])].labelSjis;
	return kAirTechNoneShiftJIS;
}

void ensureCharacterMacroFolders(HMODULE hMyModule)
{
	wchar_t modPath[1024 + MAX_PATH] = L"";
	if (::GetModuleFileNameW(hMyModule, modPath, 1024) == 0)
		return;
	::PathRemoveFileSpecW(modPath);
	g_moduleDirW = modPath;

	constexpr size_t kPlayableCharCount = 20;
	for (size_t i = 0; i < kPlayableCharCount && i < kCharacterNamesShiftJIS.size(); ++i) {
		const std::wstring charName = sjisToWide(kCharacterNamesShiftJIS[i]);
		if (charName.empty())
			continue;
		std::wstring dirPath = g_moduleDirW;
		if (!dirPath.empty() && dirPath.back() != L'\\' && dirPath.back() != L'/')
			dirPath.push_back(L'\\');
		dirPath += charName;

		const DWORD attrs = ::GetFileAttributesW(dirPath.c_str());
		if (attrs == INVALID_FILE_ATTRIBUTES) {
			::CreateDirectoryW(dirPath.c_str(), nullptr);
		}
	}

	for (int s = 0; s < kMacroFolderSlotCount; ++s)
		refreshMacroFolderListForSlot(s);
}

} // namespace

extern "C" __declspec(dllexport) bool CheckVersion(const BYTE hash[16])
{
	return std::memcmp(SokuLib::targetHash, hash, sizeof(SokuLib::targetHash)) == 0;
}

extern "C" __declspec(dllexport) bool Initialize(HMODULE hMyModule, HMODULE hParentModule)
{
	(void)hParentModule;
	initDefaultPageValues();
	loadSettings(hMyModule);
	ensureCharacterMacroFolders(hMyModule);
	seedRng();

	auto &vtablePracticeMenu = *reinterpret_cast<SokuLib::Menu_VTABLE<PracticeMenu> *>(kAddrVtblPracticeMenu);

	DWORD oldProtect = 0;
	::VirtualProtect(reinterpret_cast<PVOID>(RDATA_SECTION_OFFSET), RDATA_SECTION_SIZE, PAGE_EXECUTE_WRITECOPY, &oldProtect);
	ogPracticeMenuOnProcess = SokuLib::TamperDword(&vtablePracticeMenu.onProcess, PracticeMenu_OnProcess);
	ogPracticeMenuOnRender = SokuLib::TamperDword(&vtablePracticeMenu.onRender, PracticeMenu_OnRender);
	ogPracticeMenuOnDestruct = SokuLib::TamperDword(&vtablePracticeMenu.onDestruct, PracticeMenu_OnDestruct);
	ogBattleOnRender = SokuLib::TamperDword(&SokuLib::VTable_Battle.onRender, Battle_OnRender);
	ogBattleOnDestruct = SokuLib::TamperDword(&SokuLib::VTable_Battle.destructor, Battle_OnDestruct);
	ogBattleManagerOnProcess = SokuLib::TamperDword(&SokuLib::VTable_BattleManager.onProcess, BattleManager_OnProcess);
	::VirtualProtect(reinterpret_cast<PVOID>(RDATA_SECTION_OFFSET), RDATA_SECTION_SIZE, oldProtect, &oldProtect);

	::VirtualProtect(reinterpret_cast<PVOID>(TEXT_SECTION_OFFSET), TEXT_SECTION_SIZE, PAGE_EXECUTE_WRITECOPY, &oldProtect);
	ogKeymapManagerSetInputs = SokuLib::union_cast<void (SokuLib::KeymapManager::*)()>(
		SokuLib::TamperNearJmpOpr(kAddrCallKeymapSetInputs, reinterpret_cast<DWORD>(KeymapManager_SetInputs)));
	ogP1ReadInputs = SokuLib::union_cast<void (SokuLib::CharacterManager::*)()>(
		SokuLib::TamperNearJmpOpr(kAddrCallP1ReadInputs, reinterpret_cast<DWORD>(P1_ReadInputs)));
	ogP2ReadInputs = SokuLib::union_cast<void (SokuLib::CharacterManager::*)()>(
		SokuLib::TamperNearJmpOpr(kAddrCallP2ReadInputs, reinterpret_cast<DWORD>(P2_ReadInputs)));
	ogCheckGuardProj1 = SokuLib::union_cast<int (SokuLib::CharacterManager::*)(int)>(
		SokuLib::TamperNearJmpOpr(kAddrCallCheckGuardProj1, reinterpret_cast<DWORD>(CheckGuard_Proj1)));
	ogCheckGuardProj2 = SokuLib::union_cast<int (SokuLib::CharacterManager::*)(int)>(
		SokuLib::TamperNearJmpOpr(kAddrCallCheckGuardProj2, reinterpret_cast<DWORD>(CheckGuard_Proj2)));
	ogCheckGuardMelee = SokuLib::union_cast<int (SokuLib::CharacterManager::*)(int)>(
		SokuLib::TamperNearJmpOpr(kAddrCallCheckGuardMelee, reinterpret_cast<DWORD>(CheckGuard_Melee)));
	ogUpdateAirTech = SokuLib::union_cast<void (SokuLib::CharacterManager::*)()>(
		SokuLib::TamperNearJmpOpr(kAddrCallUpdateAirTech, reinterpret_cast<DWORD>(HookedUpdateAirTech)));
	ogCharPostUpdate = SokuLib::union_cast<void (SokuLib::CharacterManager::*)()>(
		SokuLib::TamperNearJmpOpr(kAddrCallCharPostUpdate, reinterpret_cast<DWORD>(HookedCharPostUpdate)));
	ogPracticeUpdate = SokuLib::union_cast<void (SokuLib::PracticeSettings::*)()>(
		SokuLib::TamperNearJmpOpr(kAddrCallPracticeUpdate, reinterpret_cast<DWORD>(HookedPracticeUpdate)));
	ogSanaeOmikujiRand = reinterpret_cast<unsigned int (__cdecl *)(unsigned int)>(
		SokuLib::TamperNearJmpOpr(kAddrCallSanaeOmikujiRand, reinterpret_cast<DWORD>(HookedSanaeOmikujiRand)));
	ogYukariPillowCreateGround = SokuLib::union_cast<void *(SokuLib::CharacterManager::*)(int, float, float, int, int, void *, int)>(
		SokuLib::TamperNearJmpOpr(kAddrCallYukariPillowGround, reinterpret_cast<DWORD>(HookedYukariPillowGround)));
	ogYukariPillowCreateAir = SokuLib::union_cast<void *(SokuLib::CharacterManager::*)(int, float, float, int, int, void *, int)>(
		SokuLib::TamperNearJmpOpr(kAddrCallYukariPillowAir, reinterpret_cast<DWORD>(HookedYukariPillowAir)));
	::VirtualProtect(reinterpret_cast<PVOID>(TEXT_SECTION_OFFSET), TEXT_SECTION_SIZE, oldProtect, &oldProtect);

	if (void *trampConsume = installInlineDetour(kAddrFnConsumeCards, reinterpret_cast<void *>(&HookedConsumeCards), 7))
		ogConsumeCards = SokuLib::union_cast<void (SokuLib::CharacterManager::*)(int, int, int)>(trampConsume);
	if (void *trampDrain = installInlineDetour(kAddrFnDrainCardGauge, reinterpret_cast<void *>(&HookedDrainCardGauge), 10))
		ogDrainCardGauge = SokuLib::union_cast<void (SokuLib::CharacterManager::*)(int)>(trampDrain);

	::FlushInstructionCache(GetCurrentProcess(), nullptr, 0);

	return true;
}

extern "C" int APIENTRY DllMain(HMODULE hModule, DWORD fdwReason, LPVOID lpReserved)
{
	(void)hModule;
	(void)fdwReason;
	(void)lpReserved;
	return TRUE;
}
