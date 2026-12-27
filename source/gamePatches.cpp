#include "mod.h"
#include "gamePatches.h"
#include "assembly.h"
#include "patch.h"
#include "menuUtils.h"
#include "cheats.h"
#include "displays.h"
#include "memoryEditor.h"
#include "customState.h"
#include "evt_cmd.h"
#include "gc/types.h"
#include "gc/pad.h"
#include "gc/OSCache.h"
#include "gc/PPCArch.h"
#include "misc/utils.h"
#include "misc/functionHooks.h"
#include "ttyd/rel/bom.h"
#include "ttyd/rel/las.h"
#include "ttyd/rel/mri.h"
#include "ttyd/rel/tik.h"
#include "ttyd/rel/gor.h"
#include "ttyd/item_data.h"
#include "ttyd/mario_pouch.h"
#include "ttyd/memory.h"
#include "ttyd/party.h"
#include "ttyd/seq_mapchange.h"
#include "ttyd/seqdrv.h"
#include "ttyd/fontmgr.h"
#include "ttyd/system.h"
#include "ttyd/mario.h"
#include "ttyd/seq_title.h"
#include "ttyd/npcdrv.h"
#include "ttyd/swdrv.h"
#include "ttyd/mariost.h"
#include "ttyd/battle_event_cmd.h"
#include "ttyd/evtmgr.h"
#include "ttyd/evtmgr_cmd.h"
#include "ttyd/battle_sub.h"
#include "ttyd/battle_unit.h"
#include "menus/cheatsMenu.h"
#include "menus/warpsMenu.h"
#include "menus/battlesMenu.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cinttypes>
#include <bit>

PartyEntry *cFixEvtMapSetFlagCrash(PartyEntry *partyPtr, bool shouldSpawnPartner)
{
    // Bring out a partner/follower if no partner/follower is currently out
    if (partyPtr)
    {
        return partyPtr;
    }

    return partyGetPtr(spawnFailsafePartnerOrFollower(shouldSpawnPartner));
}

void cPreventDiaryTextboxOptionSelection(const char *currentText, int32_t *storeAddress, int32_t selectedOption)
{
    enum DiaryTextboxOption
    {
        FirstOption = 0,
        SecondOption,
        ThirdOption,
    };

    int32_t newOption = selectedOption;

    // Only need to check if trying to read the diary
    if (strcmp(currentText, "stg6_rsh_diary_01_yn") == 0)
    {
        // Prevent the first option from being selected, so that the game does not crash when reading the diary
        // Only needs to run when not on the train
        if (!compareStringToNextArea("rsh"))
        {
            if (selectedOption == DiaryTextboxOption::ThirdOption)
            {
                seqSetSeq(SeqIndex::kGameOver, nullptr, nullptr);
            }

            newOption = DiaryTextboxOption::SecondOption;
        }
    }

    // Restore the overwritten instruction
    *storeAddress = newOption;
}

bool cDisplayMegaBadgesInBattleMenu(bool checkJumpBadge, uint32_t bitfield)
{
    if (checkJumpBadge)
    {
        if (checkIfBadgeEquipped(ItemId::ITEM_MEGA_JUMP))
        {
            // Return false to make the branch be taken
            return false;
        }

        // Restore the original instruction
        return bitfield & 0x200;
    }
    else
    {
        if (checkIfBadgeEquipped(ItemId::ITEM_MEGA_SMASH) || checkIfBadgeEquipped(ItemId::ITEM_MEGA_QUAKE))
        {
            // Return false to make the branch be taken
            return false;
        }

        // Restore the original instruction
        return bitfield & 0x400;
    }
}

bool cFontDrawMessageMtxHandleCommand(const char *command, const char *commandValueString)
{
    if (strcmp(command, "col") == 0)
    {
        uint32_t color;
        sscanf(commandValueString, "%" PRIx32, &color);
        FontDrawColor(reinterpret_cast<uint8_t *>(&color));
    }
    else if (strcmp(command, "/col") == 0)
    {
        FontDrawColorIDX(0);
    }
    else
    {
        // Command not found
        return false;
    }

    // Command found
    return true;
}

#ifdef TTYD_JP
int32_t cCrashScreenDecrementYPos()
{
    static int32_t decrementCount = 0;
    int32_t tempDecrementCount = decrementCount;

    constexpr int32_t kPosYIncrementAmount = 50;
    int32_t textPosY = tempDecrementCount + kPosYIncrementAmount;

    if (--tempDecrementCount < -960)
    {
        // Simulate incrementing exactly once to match the US/PAL code
        decrementCount = -1;
        return kPosYIncrementAmount;
    }
    else
    {
        decrementCount = tempDecrementCount;
        return textPosY;
    }
}
#endif

uint32_t cArbitraryMemoryWriteDisableRandomFail(uint32_t flags)
{
    if (!gMod->flagIsSet(ModFlag::MOD_FLAG_PERFORMING_ARBITRARY_MEMORY_WRITE))
    {
        return flags;
    }

    // Return 0 to force the branch to always be taken, thus disabling the random chance for the trick to fail
    return 0;
}

uint32_t cArbitraryMemoryWriteGetProperPointer(uint32_t pointerRaw,
                                               uint32_t multipliedIndex,
                                               AMWCoordinateWriteAddressDisplay::FunctionCaller funcCaller)
{
    // Assume the original functionality is to add the pointer and offset together
    pointerRaw += multipliedIndex;

    if (gMod->flagIsSet(ModFlag::MOD_FLAG_PERFORMING_ARBITRARY_MEMORY_WRITE))
    {
        // Use the pointer value that would be used under vanilla scenarios
        // pointerRaw = multipliedIndex + AMWCoordinateWriteAddressDisplay::getAMWVanillaPtrRaw(funcCaller);

        // Successfully performed the trick, so initialize drawing the text for the coordinate and the address written to
        gDisplays->getAMWCoordinateWriteAddressDisplayPtr()->init(pointerRaw, funcCaller);

        // If the address written to is invalid, then return -1 to not allow the function to run, as otherwise it will result in
        // a crash
        if (!ptrIsValid(pointerRaw))
        {
            return static_cast<uint32_t>(-1);
        }
    }

    /*
    else
    {
        // Assume the original functionality is to add the pointer and offset together
        pointerRaw += multipliedIndex;
    }
    */

    return pointerRaw;
}

/*
bool cHandleTubeModeStorage()
{
    if (!gCheats->enabledFlagIsSet(CheatsEnabledFlag::CHEATS_ENABLED_FLAG_TUBE_MODE_STORAGE))
    {
        return false;
    }

    // Check if the analog stick is held in any direction
    if ((keyGetStickX(PadId::CONTROLLER_ONE) != 0) || (keyGetStickY(PadId::CONTROLLER_ONE) != 0))
    {
        return true;
    }

    return false;
}
*/

static void *fixPouchInitMemoryLeak(int32_t heap, uint32_t size)
{
    // Check if the memory has already been allocated or not
    PouchData *pouchPtr = pouchGetPtr();
    if (pouchPtr)
    {
        // The memory has already been allocated
        return pouchPtr;
    }
    else
    {
        // The memory has not been allocated, so allocate it
        return __memAlloc(heap, size);
    }
}

const char *getCustomMessage(const char *key)
{
    if (strcmp(key, "stg6_rsh_diary_01") == 0)
    {
        // Change the text asking if you want to read the diary
        // Only needs to change when not on the train
        if (!compareStringToNextArea("rsh"))
        {
            return "<system>\nThis is error text.\n<o>";
        }
    }
    else if (strcmp(key, "stg6_rsh_diary_01_yn") == 0)
    {
        // Change the yes/no text answers for the diary
        // Only needs to change when not on the train
        if (!compareStringToNextArea("rsh"))
        {
#ifdef TTYD_JP
            const char *message = "<select 0 0 300 40>Yes\nNo\nChoose this option";
#else
            const char *message = "<select 0 0 0 40>Yes\nNo\nChoose this option";
#endif
            return message;
        }
    }

    // Call the original function
    return g_msgSearch_trampoline(key);
}

int32_t pauseMenuPreventUnpause(void *pauseMenuPtr)
{
    // Prevent unpausing if L + Start is being held
    if (checkButtonComboEveryFrame(OPEN_CLOSE_MENU_BUTTON_COMBO))
    {
        // Prevent being able to close the menu if L + Start is being held
        return 0;
    }

    // Call the original function
    return g_winRootMain_trampoline(pauseMenuPtr);
}

int32_t fixMarioKeyOn()
{
    Player *playerPtr = marioGetPtr();

    // Make sure the key value is greater than 0
    if (playerPtr->wKey < 1)
    {
        playerPtr->wKey = 1;
    }

    // Call the original function
    return g_marioKeyOn_trampoline();
}

static EVT_DEFINE_USER_FUNC(franklyTutorialsUnequipBadges)
{
    // The args should already be set up for `btlevtcmd_GetUnitId`
    const int32_t ret = btlevtcmd_GetUnitId(evtPtr, isFirstCall);
    if (ret != 2)
    {
        return ret;
    }

    gMod->setFlag(ModFlag::MOD_FLAG_IN_FRANKLY_TUTORIAL);

    // Clear all of Mario's and the partner's currently-equipped badges
    constexpr uint32_t equippedBadgesSize = sizeof(BattleWorkUnit::badges_equipped);
    BadgesEquipped *equippedBadgesPtr;
    bool clearedCache = false;

    BattleWorkUnit *marioBattlePtr = getMarioBattlePtr();
    if (marioBattlePtr)
    {
        equippedBadgesPtr = &marioBattlePtr->badges_equipped;
        clearMemory(equippedBadgesPtr, equippedBadgesSize);
        DCFlushRangeNoSync(equippedBadgesPtr, equippedBadgesSize);
        clearedCache = true;
    }

    BattleWorkUnit *partnerBattlePtr = getPartnerBattlePtr();
    if (partnerBattlePtr)
    {
        equippedBadgesPtr = &partnerBattlePtr->badges_equipped;
        clearMemory(equippedBadgesPtr, equippedBadgesSize);
        DCFlushRangeNoSync(equippedBadgesPtr, equippedBadgesSize);
        clearedCache = true;
    }

    if (clearedCache)
    {
        // Manually call `sc` to get `sync` to run since `DCFlushRangeNoSync` was used
        PPCSync();
    }

    return 2;
}

static EVT_DEFINE_USER_FUNC(blooperCrashFix)
{
    // The args should already be set up for `btlevtcmd_GetUnitWork`
    const int32_t ret = btlevtcmd_GetUnitWork(evtPtr, isFirstCall);
    if (ret != 2)
    {
        return ret;
    }

    // Recreate the code from `btlevtcmd_GetUnitId`, in which `LW(3)` needs to be set to `-1` if Blooper's body no longer exists
    const int32_t scriptUnitId = evtGetValue(evtPtr, LW(3));
    const int32_t battleUnitId = BattleTransID(evtPtr, scriptUnitId);
    const BattleWorkUnit *actorPtr = getActorBattlePtr(static_cast<uint32_t>(battleUnitId));

    if (!actorPtr || (actorPtr->unit_flags & (1 << 31))) // Broken flag
    {
        // Assume that Blooper's body no longer exists
        evtSetValue(evtPtr, LW(3), -1);
    }

    return 2;
};

bool applyRelPatches(OSModuleInfo *module, void *bss)
{
    // Call the original function immediately, as the rel file should be linked before applying patches
    const bool ret = g_OSLink_trampoline(module, bss);

    // Make sure the linking process succeeded
    if (!ret)
    {
        return ret;
    }

#ifdef TTYD_US
    // bom
    constexpr uint32_t bom_01_minnnanokoe_evt_WaitMS_Index = 0x674 / sizeof(int32_t);

    // gor
    constexpr uint32_t gor_init_event_unit_lecture_christine_Replacement_Index = 0xF4 / sizeof(int32_t);
    constexpr uint32_t gor_init_event_unit_lecture_frankli_sac_Replacement_Index = 0x5C / sizeof(int32_t);

    // las
    constexpr uint32_t las_last_evt_3_2_Loop_Index = 0x224 / sizeof(int32_t);
    constexpr uint32_t las_last_evt_3_2_WaitMS_Index = 0x2D4 / sizeof(int32_t);

    // mri
    constexpr uint32_t mri_minnnanokoe_evt_WaitMS_Index = 0x968 / sizeof(int32_t);

    // tik
    constexpr uint32_t tik_gesso_arm_dead_event_Replacement_Index = 0x13C / sizeof(int32_t);
    constexpr uint32_t tik_Left_Damage_Event_Replacement_Index = 0x24 / sizeof(int32_t);
#elif defined TTYD_JP
    // bom
    constexpr uint32_t bom_01_minnnanokoe_evt_WaitMS_Index = 0x634 / sizeof(int32_t);

    // gor
    constexpr uint32_t gor_init_event_unit_lecture_christine_Replacement_Index = 0xF4 / sizeof(int32_t);
    constexpr uint32_t gor_init_event_unit_lecture_frankli_sac_Replacement_Index = 0x5C / sizeof(int32_t);

    // las
    constexpr uint32_t las_last_evt_3_2_Loop_Index = 0x218 / sizeof(int32_t);
    constexpr uint32_t las_last_evt_3_2_WaitMS_Index = 0x294 / sizeof(int32_t);

    // mri
    constexpr uint32_t mri_minnnanokoe_evt_WaitMS_Index = 0x968 / sizeof(int32_t);

    // tik
    constexpr uint32_t tik_gesso_arm_dead_event_Replacement_Index = 0x13C / sizeof(int32_t);
    constexpr uint32_t tik_Left_Damage_Event_Replacement_Index = 0x24 / sizeof(int32_t);
#elif defined TTYD_EU
    // bom
    constexpr uint32_t bom_01_minnnanokoe_evt_WaitMS_Index = 0x634 / sizeof(int32_t);

    // gor
    constexpr uint32_t gor_init_event_unit_lecture_christine_Replacement_Index = 0xF4 / sizeof(int32_t);
    constexpr uint32_t gor_init_event_unit_lecture_frankli_sac_Replacement_Index = 0x5C / sizeof(int32_t);

    // las
    constexpr uint32_t las_last_evt_3_2_Loop_Index = 0x224 / sizeof(int32_t);
    constexpr uint32_t las_last_evt_3_2_WaitMS_Index = 0x2D4 / sizeof(int32_t);

    // mri
    constexpr uint32_t mri_minnnanokoe_evt_WaitMS_Index = 0x968 / sizeof(int32_t);

    // tik
    constexpr uint32_t tik_gesso_arm_dead_event_Replacement_Index = 0x13C / sizeof(int32_t);
    constexpr uint32_t tik_Left_Damage_Event_Replacement_Index = 0x24 / sizeof(int32_t);
#endif

    switch (module->id)
    {
        case RelId::BOM:
        {
            // Shadow Queen cutscene fix, just before 2nd fight
            // Make changes to the script that spawns the textboxes, to prevent the standard heap from being corrupted
            // Wait 400ms instead of 300ms at the end of the loop
            // Use applyAssemblyPatch to apply the change and clear the cache, all in a single function call
            int32_t *scriptAddress = const_cast<int32_t *>(&bom_01_minnnanokoe_evt[bom_01_minnnanokoe_evt_WaitMS_Index]);
            applyAssemblyPatch(scriptAddress, 400);
            break;
        }
        case RelId::GOR:
        {
            // Frankly tutorials
            int32_t *scriptAddress;

            // Replace the `btlevtcmd_GetUnitId` call in `init_event` script in `unit_lecture_christine.c` with a call to
            // `franklyTutorialsUnequipBadges`, which does the `btlevtcmd_GetUnitWork` call and then handles clearing any
            // currently-equipped badges and prevents more from being equipped
            scriptAddress = const_cast<int32_t *>(
                &gor_init_event_unit_lecture_christine[gor_init_event_unit_lecture_christine_Replacement_Index]);

            applyAssemblyPatch(scriptAddress, reinterpret_cast<uint32_t>(franklyTutorialsUnequipBadges));

            // Replace the `btlevtcmd_GetUnitId` call in the `init_event` script in `unit_lecture_frankli_sac.c` with a call to
            // `franklyTutorialsUnequipBadges` like above
            scriptAddress = const_cast<int32_t *>(
                &gor_init_event_unit_lecture_frankli_sac[gor_init_event_unit_lecture_frankli_sac_Replacement_Index]);

            applyAssemblyPatch(scriptAddress, reinterpret_cast<uint32_t>(franklyTutorialsUnequipBadges));
            break;
        }
        case RelId::LAS:
        {
            // Shadow Queen cutscene fix, just before 2nd fight
            // Make changes to the script that spawns the textboxes, to prevent the standard heap from being corrupted
            int32_t *scriptAddress;

            // Change the loop count from 10 to 5
            // Use applyAssemblyPatch to apply the change and clear the cache, all in a single function call
            scriptAddress = const_cast<int32_t *>(&las_last_evt_3_2[las_last_evt_3_2_Loop_Index]);
            applyAssemblyPatch(scriptAddress, 5);

            // Wait 400ms instead of 200ms at the end of the loop
            // Use applyAssemblyPatch to apply the change and clear the cache, all in a single function call
            scriptAddress = const_cast<int32_t *>(&las_last_evt_3_2[las_last_evt_3_2_WaitMS_Index]);
            applyAssemblyPatch(scriptAddress, 400);
            break;
        }
        case RelId::MRI:
        {
            // Shadow Queen cutscene fix, just before 2nd fight
            // Make changes to the script that spawns the textboxes, to prevent the standard heap from being corrupted
            // Wait 400ms instead of 300ms at the end of the loop
            // Use applyAssemblyPatch to apply the changes and clear the cache, all in a single function call
            int32_t *scriptAddress = const_cast<int32_t *>(&mri_minnnanokoe_evt[mri_minnnanokoe_evt_WaitMS_Index]);
            applyAssemblyPatch(scriptAddress, 400);

#ifdef TTYD_JP
            // Bubble Room crash fix

            // In the function `puniModeWonder`, JP updates `puniDataPtr->effect` when creating the pop burst effect for the
            // bubbles, but this specific effect deletes itself after 30 frames, so this stale pointer ends up getting passed to
            // `__memFree` via `effDelete` later on. US changed this to simply not update `puniDataPtr->effect` when creating
            // this effect, so `nop` out the instruction that does the storing in JP.
            constexpr uint32_t nopInstructionValue = 0x60000000;
            const uint32_t puniModeWonderStoreAddress = reinterpret_cast<uint32_t>(mri_puniModeWonder) + 0xB8;
            applyAssemblyPatch(puniModeWonderStoreAddress, nopInstructionValue);

            // `puniModeWonder` is also inlined in `puniModeMain`, in which the same patch needs to be done
            const uint32_t puniModeMainStoreAddress = reinterpret_cast<uint32_t>(mri_puniModeMain) + 0x9C4;
            applyAssemblyPatch(puniModeMainStoreAddress, nopInstructionValue);
#endif
            break;
        }
        case RelId::TIK:
        {
            // Blooper crash fix

            // The game will crash if Blooper's left tentacle is defeated at roughly the same time as the body. The proper way
            // to check for this is to check if the body still exists after specific `btlevtcmd_GetUnitWork` calls in the
            // scripts `gesso_arm_dead_event` and the `damage_event` script in `unit_boss_gesso_left_arm.c`, and if not then set
            // `LW(3) to `-1`, as this prevents those scripts from trying to use a pointer to the body.)
            int32_t *scriptAddress;

            // Replace the `btlevtcmd_GetUnitId` call in `gesso_arm_dead_event` that comes just after the `WAIT_FRM(80)` with a
            // call to `blooperCrashFix`, which does the `btlevtcmd_GetUnitWork` call and then sets `LW(3) to `-1` if the body
            // no longer exists
            scriptAddress = const_cast<int32_t *>(&tik_gesso_arm_dead_event[tik_gesso_arm_dead_event_Replacement_Index]);
            applyAssemblyPatch(scriptAddress, reinterpret_cast<uint32_t>(blooperCrashFix));

            // Replace the `btlevtcmd_GetUnitId` call in the `damage_event` script in `unit_boss_gesso_left_arm.c` with a call
            // to `blooperCrashFix` like above
            scriptAddress =
                const_cast<int32_t *>(&tik_unit_boss_gesso_left_arm_damage_event[tik_Left_Damage_Event_Replacement_Index]);

            applyAssemblyPatch(scriptAddress, reinterpret_cast<uint32_t>(blooperCrashFix));
            break;
        }
        default:
        {
            break;
        }
    }

    return ret;
}

bool performPreBattleActions()
{
    // Make sure the Jump and Hammer upgrades have been properly checked
    recheckJumpAndHammerLevels();

    PouchData *pouchPtr = pouchGetPtr();
    bool clearedCache = false;
    Mod *modPtr = gMod;

    // Clear the cache for Mario's stats if they were changed manually
    if (modPtr->flagIsSet(ModFlag::MOD_FLAG_CLEAR_MARIO_STATS))
    {
        modPtr->clearFlag(ModFlag::MOD_FLAG_CLEAR_MARIO_STATS);

        constexpr uint32_t size = offsetof(PouchData, starPoints) - offsetof(PouchData, currentHp) + sizeof(int16_t);
        DCFlushRangeNoSync(&pouchPtr->currentHp, size);
        clearedCache = true;
    }

    // Clear the cache for the partners' stats if they were changed manually
    if (modPtr->flagIsSet(ModFlag::MOD_FLAG_CLEAR_PARTNER_STATS))
    {
        modPtr->clearFlag(ModFlag::MOD_FLAG_CLEAR_PARTNER_STATS);
        DCFlushRangeNoSync(pouchPtr->partyData, sizeof(PouchData::partyData));
        clearedCache = true;
    }

    if (clearedCache)
    {
        // Manually call `sc` to get `sync` to run since `DCFlushRangeNoSync` was used
        PPCSync();
    }

    // Call the original function
    return g_battle_init_trampoline();
}

void performBattleChecks()
{
    // Handle the Auto Action Commands cheat
    handleAutoActionCommands();

    // Prevent all buttons from being pressed when either the menu is open or the memory editor is open, except for R and X
    if (gMenu || memoryEditorIsOpen())
    {
        if (!checkButtonsEveryFrame(PadInput::PAD_R | PadInput::PAD_X))
        {
            // The menu is open and neither R nor X are being pressed, so prevent the original function from running
            return;
        }
    }

    // Call the original function
    return g_BattlePadManager_trampoline();
}

void battleEquipItem_Work(BattleWorkUnit *battleUnitPtr, uint32_t unkBits, ItemId item)
{
    // If the player is currently in one of Frankly's tutorials, then do not allow Mario and the partner to equip various badges
    // that cause issues, such as `Jumpman`, `Hammerman`, and `Zap Tap`
    if (gMod->flagIsSet(ModFlag::MOD_FLAG_IN_FRANKLY_TUTORIAL))
    {
        // Make sure the current flag is for either Mario or the partner
        constexpr uint32_t marioFlag = 1;
        constexpr uint32_t partnerFlag = 2;

        if (unkBits & ((1 << marioFlag) | (1 << partnerFlag)))
        {
            return;
        }
    }

    // Call the original function
    return g__EquipItem_trampoline(battleUnitPtr, unkBits, item);
}

void performPostBattleActions()
{
    // Call the original function immediately
    g_battle_exit_trampoline();

    // Clear the flag used to indicate that the player is currently in one of Frankly's tutorials
    gMod->clearFlag(ModFlag::MOD_FLAG_IN_FRANKLY_TUTORIAL);
}

NpcEntry *fbatHitCheck_Work(uint32_t flags, void *unk)
{
    // Call the original function immediately
    NpcEntry *ret = g_fbatHitCheck_trampoline(flags, unk);

    // Check for enemy encounters
    checkForEnemyEncounters(ret);

    // Check if battles should be disabled
    if (disableBattles())
    {
        return nullptr;
    }
    else
    {
        return ret;
    }
}

static void fixMapProblems() // Gets called in initStageEvents
{
    if (compareStringToNextMap("nok_00"))
    {
        // Prevent the game from crashing if the player enters the intro cutscene after interacting with an NPC that is past
        // slot 10
        // Check if the cutscene is going to play
        if (getSequencePosition() < 26)
        {
            // Clear the pointer used to check which animation Mario should use when greeting the Koopa
            fbatGetPointer()->wHitNpc = nullptr; // Mario will do no animation when the pointer is not set
        }
    }
    else if (compareStringToNextMap("rsh_05_a"))
    {
        // Prevent the game from crashing if the player enters rsh_05_a with the sequence past 338
        if (getSequencePosition() > 338)
        {
            // Set the sequence to 338 to prevent the crash
            setSequencePosition(338);
        }
    }
    else if (compareStringToNextMap("aji_13"))
    {
        // Prevent the game from crashing if the conveyor belt has not been activated
        // Set GW(11) to 0 upon entering the room to prevent the crash

        // Should avoid adjusting GW(11) if the AMW display is enabled, as GW(11) needs to be a specific value for the AMW to
        // work
        if (!gDisplays->enabledFlagIsSet(DisplaysEnabledFlag::DISPLAYS_ENABLED_FLAG_ABITRARY_MEMORY_WRITE))
        {
            setGW(11, 0);
        }
    }
    else if (compareStringToNextMap("las_08"))
    {
        // Prevent the game from crashing if the player entered las_08 with the sequence at 385 and GSW(1121) at 7
        if (getSequencePosition() == 385)
        {
            // Check if GSW(1121) is currently higher than 6
            if (swByteGet(1121) > 6)
            {
                // Lower the value to 6 to prevent the game from crashing
                swByteSet(1121, 6);
            }
        }
    }
}

static GlobalWork *initStageEvents()
{
    // CustomState *customStatePtr = &gCustomState;
    Mod *modPtr = gMod;

    /*
    // TODO: Add if check for custom states
    if (customStatePtr->stateWasSelected())
    {
        customStatePtr->clearInit();
        modPtr->clearFlag(ModFlag::MOD_FLAG_WARP_BY_EVENT_INIT); // Failsafe
        customStatePtr->loadState(customStatePtr->getSelectedState());
    }
    else */
    if (modPtr->flagIsSet(ModFlag::MOD_FLAG_WARP_BY_EVENT_INIT))
    {
        modPtr->clearFlag(ModFlag::MOD_FLAG_WARP_BY_EVENT_INIT);
        // customStatePtr->clearInit(); // Failsafe
        handleWarpByEvent();
    }

    // Override any flags set in this function if the previous flags were locked
    lockFlags(gCheats, modPtr);

    // Check to see if any fixes need to be applied to specific maps
    fixMapProblems();

    // The overwritten instruction sets r3 to the global work pointer, so return that
    return _globalWorkPtr;
}

void psndSFXOff_Work(int32_t flags)
{
    // Check if the AMW glitch is being performed
    // If the last byte of `flags` is 0xD8, then assume the glitch is being performed
    if ((flags & 0xFF) != 0xD8)
    {
        // Call the original function
        return g_psndSFXOff_trampoline(flags);
    }

    // Set the flag to indicate that the glitch is being performed
    Mod *modPtr = gMod;
    modPtr->setFlag(ModFlag::MOD_FLAG_PERFORMING_ARBITRARY_MEMORY_WRITE);

    // Call the original function
    g_psndSFXOff_trampoline(flags);

    // Clear the flag now that the glitch has been performed
    modPtr->clearFlag(ModFlag::MOD_FLAG_PERFORMING_ARBITRARY_MEMORY_WRITE);
}

bool sndRemoveEmitter_Work(void *em)
{
    // If the AMW glitch is being performed, then don't allow the original function to run, as certain coordinates may cause a
    // crash in this function that may not necessarily crash in the vanilla game
    if (gMod->flagIsSet(ModFlag::MOD_FLAG_PERFORMING_ARBITRARY_MEMORY_WRITE))
    {
        return false;
    }

    // Call the original function
    return g_sndRemoveEmitter_trampoline(em);
}

static void unloadEvtmgrReInit_Work()
{
    // Call the original function immediately
    evtmgrReInit();

    // If the flag for changing the evtID variable's value is set, then perform the change
    Mod *modPtr = gMod;

    if (modPtr->flagIsSet(ModFlag::MOD_FLAG_CHANGE_EVT_ID_VARIABLE))
    {
        modPtr->clearFlag(ModFlag::MOD_FLAG_CHANGE_EVT_ID_VARIABLE);
        evtID = static_cast<int32_t>(modPtr->getNewEvtIdValue());
    }
}

bool marioChkItemMotion_Work()
{
    // Prevent hammering if the menu is currently open
    if (menuIsOpen())
    {
        return false;
    }

    // Call the original function
    return g_marioChkItemMotion_trampoline();
}

bool marioChkJump_Work()
{
    // Prevent jumping if the menu is currently open
    if (menuIsOpen())
    {
        return false;
    }

    // Call the original function
    return g_marioChkJump_trampoline();
}

void applyGameFixes()
{
    // Fix a memory leak from occuring when starting a new file. The leak is that memory for the inventory is re-allocated
    // without checking if it's already allocated.
#ifdef TTYD_US
    constexpr uint32_t pouchInitMemoryLeakAddress = 0x800D59DC;
#elif defined TTYD_JP
    constexpr uint32_t pouchInitMemoryLeakAddress = 0x800D17A8;
#elif defined TTYD_EU
    constexpr uint32_t pouchInitMemoryLeakAddress = 0x800D67E4;
#endif

    writeBranchBL(pouchInitMemoryLeakAddress, fixPouchInitMemoryLeak);

    // Fix the game not properly allocating enough memory for text in textboxes. The vanilla code does not allocate memory for
    // the null terminator.
#ifdef TTYD_US
    constexpr uint32_t msgWindowMrAddress = 0x800816F4;
#elif defined TTYD_JP
    constexpr uint32_t msgWindowMrAddress = 0x80080B6C;
#elif defined TTYD_EU
    constexpr uint32_t msgWindowMrAddress = 0x800829B0;
#endif

    applyAssemblyPatch(msgWindowMrAddress, 0x38830001); // addi r4,r3,1

    // Fix crashes that can occur when evt_map_blend_set_flag is trying to apply effects to partners/followers when one is not
    // out
#ifdef TTYD_US
    constexpr uint32_t evtMapBlendSetFlagPartnerCrashAddress = 0x800389C4;
    constexpr uint32_t evtMapBlendSetFlagFollowerCrashAddress = 0x80038A0C;
#elif defined TTYD_JP
    constexpr uint32_t evtMapBlendSetFlagPartnerCrashAddress = 0x80038328;
    constexpr uint32_t evtMapBlendSetFlagFollowerCrashAddress = 0x80038370;
#elif defined TTYD_EU
    constexpr uint32_t evtMapBlendSetFlagPartnerCrashAddress = 0x80038AAC;
    constexpr uint32_t evtMapBlendSetFlagFollowerCrashAddress = 0x80038AF4;
#endif

    writeStandardBranches(evtMapBlendSetFlagPartnerCrashAddress,
                          asmFixEvtMapBlendSetFlagPartnerCrashStart,
                          asmFixEvtMapBlendSetFlagPartnerCrashBranchBack);

    writeStandardBranches(evtMapBlendSetFlagFollowerCrashAddress,
                          asmFixEvtMapBlendSetFlagFollowerCrashStart,
                          asmFixEvtMapBlendSetFlagFollowerCrashBranchBack);

#ifdef TTYD_JP
    // Fix `_fileAlloc` looping indefinitely if the entry that it is searching for has not finished being read/loaded yet. In US
    // this was fixed by calling `OSYieldThread` in the loop, which allows other threads to run including the dvdmgr thread,
    // which finishes reading/loading the entry. This issue is also likely the cause of the Glitzville block crash/freeze.
    constexpr uint32_t fileAllocLoopAddress = 0x801845E4;
    writeBranch(fileAllocLoopAddress, asmFixFileAllocLoopBug);
#endif
}

void applyVariousGamePatches()
{
    // Enable debug mode by default
    // Use applyAssemblyPatch to apply the change and clear the cache, all in a single function call
    applyAssemblyPatch(&seqTitleWorkPtr2->debug, static_cast<uint32_t>(-1));

    // The debug mode is reset whenever the title screen is reached, so adjust it to always enable debug mode instead
#ifdef TTYD_US
    constexpr uint32_t debugModeInitializeAddress = 0x80009B2C;
#elif defined TTYD_JP
    constexpr uint32_t debugModeInitializeAddress = 0x8000999C;
#elif defined TTYD_EU
    constexpr uint32_t debugModeInitializeAddress = 0x80009CF0;
#endif

    applyAssemblyPatch(debugModeInitializeAddress, 0x3800FFFF); // li r0,-1

    // Always show the build date on the title screen
#ifdef TTYD_US
    constexpr uint32_t debugModeShowBuildDateAddress = 0x80008FE8;
#elif defined TTYD_JP
    constexpr uint32_t debugModeShowBuildDateAddress = 0x80008EB8;
#elif defined TTYD_EU
    constexpr uint32_t debugModeShowBuildDateAddress = 0x800091B4;
#endif

    applyAssemblyPatch(debugModeShowBuildDateAddress, 0x60000000); // nop

    // Adjust the size of the text on the crash screen
#ifdef TTYD_US
    constexpr uint32_t crasheScreenTextSizeAddress = 0x80428BC0;
#elif defined TTYD_JP
    constexpr uint32_t crasheScreenTextSizeAddress = 0x80422618;
#elif defined TTYD_EU
    constexpr uint32_t crasheScreenTextSizeAddress = 0x804356C8;
#endif

    // Use applyAssemblyPatch to apply the change and clear the cache, all in a single function call
    // The float value will be initialized via lis and ori in the assembly when handled like this
#ifdef TTYD_JP
    constexpr float newTextSize = 0.7f;
#else
    constexpr float newTextSize = 0.66f;
#endif
    applyAssemblyPatch(crasheScreenTextSizeAddress, std::bit_cast<uint32_t>(newTextSize));

    // Make the crash screen scroll and loop back around once it has gone offscreen
#ifdef TTYD_US
    constexpr uint32_t crashScreenPPCHaltBranchAddress = 0x8025E4A4;
    constexpr uint32_t crashScreenEndBranchAddress = 0x8025E4A8;
#elif defined TTYD_JP
    constexpr uint32_t crashScreenPosYValueAddress = 0x802582F8;
#elif defined TTYD_EU
    constexpr uint32_t crashScreenPPCHaltBranchAddress = 0x8026207C;
    constexpr uint32_t crashScreenEndBranchAddress = 0x80262080;
#endif

#ifdef TTYD_JP
    writeStandardBranches(crashScreenPosYValueAddress, asmCrashScreenDecrementYPosStart, asmCrashScreenDecrementYPosBranchBack);
#else
    applyAssemblyPatch(crashScreenPPCHaltBranchAddress, 0x3B400000); // li r26,0
    applyAssemblyPatch(crashScreenEndBranchAddress, 0x4BFFFDD4);     // b -0x22C
#endif

    /*
        // Allow for running various init code that requires the game's heaps to already be created
    #ifdef TTYD_US
        constexpr uint32_t marioStInitAddress = 0x8006FE38;
    #elif defined TTYD_JP
        constexpr uint32_t marioStInitAddress = 0x8006EBD8;
    #elif defined TTYD_EU
        constexpr uint32_t marioStInitAddress = 0x800710F4;
    #endif

        writeBranchBL(marioStInitAddress, initAfterHeapsCreated);
    */

    // Prevent upgrade item cutscenes from occuring, and instead just give them like standard items. This is needed because the
    // upgrades could potentially be obtained in maps other than where they are intended to be obtained, which will cause a
    // crash since the data for their cutscenes will not be available.
#ifdef TTYD_US
    constexpr uint32_t preventUpgradeItemCutscenesAddress = 0x800ABD04;
#elif defined TTYD_JP
    constexpr uint32_t preventUpgradeItemCutscenesAddress = 0x800AA048;
#elif defined TTYD_EU
    constexpr uint32_t preventUpgradeItemCutscenesAddress = 0x800AD0D4;
#endif

    applyAssemblyPatch(preventUpgradeItemCutscenesAddress, 0x60000000); // nop

    // Prevent the game from crashing if the player tries to read the diary while not on the Excess Express
#ifdef TTYD_US
    constexpr uint32_t preventDiaryTextboxSelectionAddress = 0x800D214C;
#elif defined TTYD_JP
    constexpr uint32_t preventDiaryTextboxSelectionAddress = 0x800CE01C;
#elif defined TTYD_EU
    constexpr uint32_t preventDiaryTextboxSelectionAddress = 0x800D2F44;
#endif

    writeBranchBL(preventDiaryTextboxSelectionAddress, asmPreventDiaryTextboxSelection);

    // Always show the Mega Jump and Mega Hammer options in the battle menu if those badges are equipped, as normally they are
    // only present if the player has the Ultra Boots or Ultra Hammer respectively
#ifdef TTYD_US
    constexpr uint32_t battleMenuJumpAddress = 0x80122BA4;
    constexpr uint32_t battleMenuHammerAddress = 0x80122BB8;
#elif defined TTYD_JP
    constexpr uint32_t battleMenuJumpAddress = 0x8011D6DC;
    constexpr uint32_t battleMenuHammerAddress = 0x8011D6F0;
#elif defined TTYD_EU
    constexpr uint32_t battleMenuJumpAddress = 0x80123AE4;
    constexpr uint32_t battleMenuHammerAddress = 0x80123AF8;
#endif

    writeBranchBL(battleMenuJumpAddress, asmDisplayMegaJumpBadgeInBattleMenu);
    writeBranchBL(battleMenuHammerAddress, asmDisplayMegaHammerBadgesInBattleMenu);

    // Always show the partner menu, even if the sequence is below 7 and the player has no partners
    // Always show the badge menu, even if the sequence is below 20 and the player has no badges
#ifdef TTYD_US
    constexpr uint32_t pauseMenuPartnerMenuAddress = 0x801649A0;
    constexpr uint32_t pauseMenuBadgeMenuAddress = 0x80164A44;
#elif defined TTYD_JP
    constexpr uint32_t pauseMenuPartnerMenuAddress = 0x8015EFBC;
    constexpr uint32_t pauseMenuBadgeMenuAddress = 0x8015F060;
#elif defined TTYD_EU
    constexpr uint32_t pauseMenuPartnerMenuAddress = 0x80166490;
    constexpr uint32_t pauseMenuBadgeMenuAddress = 0x80166534;
#endif

    applyAssemblyPatch(pauseMenuPartnerMenuAddress, 0x60000000); // nop
    applyAssemblyPatch(pauseMenuBadgeMenuAddress, 0x60000000);   // nop

    // Allow FontDrawMessageMtx to handle more custom commands like FontDrawMessage can
#ifdef TTYD_US
    constexpr uint32_t fontDrawMessageMtxHandleCommandAddress = 0x800759E0;
#elif defined TTYD_JP
    constexpr uint32_t fontDrawMessageMtxHandleCommandAddress = 0x8007471C;
#elif defined TTYD_EU
    constexpr uint32_t fontDrawMessageMtxHandleCommandAddress = 0x80076C9C;
#endif

    writeStandardBranches(fontDrawMessageMtxHandleCommandAddress,
                          asmFontDrawMessageMtxHandleCommandStart,
                          asmFontDrawMessageMtxHandleCommandBranchBack);

    // In order for custom states and warping by event to work properly, they need to handle their main code at a specific point
    // during the screen transition, so hook a specific address for that. A function for checking for and fixing problems in
    // specific rooms will also run at this address, as that needs to run at this time as well.
#ifdef TTYD_US
    constexpr uint32_t initStageEventsAddress = 0x800080E4;
#elif defined TTYD_JP
    constexpr uint32_t initStageEventsAddress = 0x80008054;
#elif defined TTYD_EU
    constexpr uint32_t initStageEventsAddress = 0x800082BC;
#endif

    writeBranchBL(initStageEventsAddress, initStageEvents);

    // Disable the random fail chance for the Arbitrary Memory Write glitch
#ifdef TTYD_US
    constexpr uint32_t psndSFXOffAddress = 0x800D963C;
#elif defined TTYD_JP
    constexpr uint32_t psndSFXOffAddress = 0x800D5240;
#elif defined TTYD_EU
    constexpr uint32_t psndSFXOffAddress = 0x800DA438;
#endif

    writeBranchBL(psndSFXOffAddress, asmArbitraryMemoryWriteDisableRandomFail);

    // Get the proper pointer value that the vanilla game would use for the Arbitrary Memory Write glitch in the functions
    // `SoundEfxStop`, `SoundSSStopCh`, and `SoundSongStopCh`
#ifdef TTYD_US
    constexpr uint32_t SoundEfxStopAddress = 0x800E0C58;
    constexpr uint32_t SoundSSStopChAddress = 0x800DE01C;
    constexpr uint32_t SoundSongStopChAddress = 0x800E11A8;
#elif defined TTYD_JP
    constexpr uint32_t SoundEfxStopAddress = 0x800DC560;
    constexpr uint32_t SoundSSStopChAddress = 0x800D9954;
    constexpr uint32_t SoundSongStopChAddress = 0x800DCAB0;
#elif defined TTYD_EU
    constexpr uint32_t SoundEfxStopAddress = 0x800E1A54;
    constexpr uint32_t SoundSSStopChAddress = 0x800DEE18;
    constexpr uint32_t SoundSongStopChAddress = 0x800E1FA4;
#endif

    writeStandardBranches(SoundEfxStopAddress,
                          asmAMWGetProperPointerSoundEfxStopStart,
                          asmAMWGetProperPointerSoundEfxStopBranchBack);

    writeStandardBranches(SoundSSStopChAddress,
                          asmAMWGetProperPointerSoundSSStopChStart,
                          asmAMWGetProperPointerSoundSSStopChBranchBack);

    writeStandardBranches(SoundSongStopChAddress,
                          asmAMWGetProperPointerSoundSongStopChStart,
                          asmAMWGetProperPointerSoundSongStopChBranchBack);
}

void applyCheatAndDisplayInjects()
{
    // Allow running from all battles
#ifdef TTYD_US
    constexpr uint32_t allowRunningFromBattlesAddress = 0x80123CA4;
#elif defined TTYD_JP
    constexpr uint32_t allowRunningFromBattlesAddress = 0x8011E7DC;
#elif defined TTYD_EU
    constexpr uint32_t allowRunningFromBattlesAddress = 0x80124BE4;
#endif

    writeStandardBranches(allowRunningFromBattlesAddress,
                          asmAllowRunningFromBattlesStart,
                          asmAllowRunningFromBattlesBranchBack);

    // Force NPC Item Drop
#ifdef TTYD_US
    constexpr uint32_t forceNpcItemDropAddress = 0x8004EC10;
#elif defined TTYD_JP
    constexpr uint32_t forceNpcItemDropAddress = 0x8004DFB0;
#elif defined TTYD_EU
    constexpr uint32_t forceNpcItemDropAddress = 0x8004ECDC;
#endif

    writeBranchBL(forceNpcItemDropAddress, asmForceNpcItemDrop);

#ifdef TTYD_US
    constexpr uint32_t replaceJumpAnimAddress = 0x800411D0;
#elif defined TTYD_JP
    constexpr uint32_t replaceJumpAnimAddress = 0x80040B34;
#elif defined TTYD_EU
    constexpr uint32_t replaceJumpAnimAddress = 0x800412B8;
#endif

    writeBranchBL(replaceJumpAnimAddress, asmReplaceJumpFallAnim);

    // Fall Through Most Objects
#ifdef TTYD_US
    constexpr uint32_t fallThroughMostObjectsStandAddress = 0x8008E9DC;
    constexpr uint32_t fallThroughMostObjectsTubeAddress = 0x8008E1E8;
    constexpr uint32_t fallThroughMostObjectsBowserAddress = 0x8021A30C;
#elif defined TTYD_JP
    constexpr uint32_t fallThroughMostObjectsStandAddress = 0x8008D428;
    constexpr uint32_t fallThroughMostObjectsTubeAddress = 0x8008CC4C;
    constexpr uint32_t fallThroughMostObjectsBowserAddress = 0x80215668;
#elif defined TTYD_EU
    constexpr uint32_t fallThroughMostObjectsStandAddress = 0x8008FD38;
    constexpr uint32_t fallThroughMostObjectsTubeAddress = 0x8008F544;
    constexpr uint32_t fallThroughMostObjectsBowserAddress = 0x8021DD9C;
#endif

    writeBranchBL(fallThroughMostObjectsStandAddress, asmFallThroughMostObjectsStandard);
    writeBranchBL(fallThroughMostObjectsTubeAddress, asmFallThroughMostObjectsStandard);
    writeBranchBL(fallThroughMostObjectsBowserAddress, asmFallThroughMostObjectsBowser);

    // Auto Mash Through Text
#ifdef TTYD_US
    constexpr uint32_t autoMashThroughTextAddress1 = 0x80080FCC;
    constexpr uint32_t autoMashThroughTextAddress2 = 0x80080FF0;
    constexpr uint32_t autoMashThroughTextAddress3 = 0x80084268;
#elif defined TTYD_JP
    constexpr uint32_t autoMashThroughTextAddress1 = 0x8008047C;
    constexpr uint32_t autoMashThroughTextAddress2 = 0x800804A0;
    constexpr uint32_t autoMashThroughTextAddress3 = 0x80083390;
#elif defined TTYD_EU
    constexpr uint32_t autoMashThroughTextAddress1 = 0x80082288;
    constexpr uint32_t autoMashThroughTextAddress2 = 0x800822AC;
    constexpr uint32_t autoMashThroughTextAddress3 = 0x800855BC;
#endif

    writeBranchBL(autoMashThroughTextAddress1, autoMashText);
    writeBranchBL(autoMashThroughTextAddress2, autoMashText);
    writeBranchBL(autoMashThroughTextAddress3, autoMashText);

    // D-Pad Options GUI
#ifdef TTYD_US
    constexpr uint32_t disableDPadOptionsAddress = 0x8013D148;
#elif defined TTYD_JP
    constexpr uint32_t disableDPadOptionsAddress = 0x80137C1C;
#elif defined TTYD_EU
    constexpr uint32_t disableDPadOptionsAddress = 0x8013EC30;
#endif

    writeBranchBL(disableDPadOptionsAddress, asmDisableDPadOptionsDisplay);

    /*
    // Tube Mode Storage
#ifdef TTYD_US
    constexpr uint32_t tubeModeStorageAddress = 0x80092318;
#elif defined TTYD_JP
    constexpr uint32_t tubeModeStorageAddress = 0x80090D64;
#elif defined TTYD_EU
    constexpr uint32_t tubeModeStorageAddress = 0x80093674;
#endif

    writeBranchBL(tubeModeStorageAddress, asmHandleTubeModeStorage);
    */

    // evtID Variable - Hook `_unload` where `evtmgrReInit` is called so that the new `evtID` variable can be set there
#ifdef TTYD_US
    constexpr uint32_t unloadEvtmgrReInitAddress = 0x80007B3C;
#elif defined TTYD_JP
    constexpr uint32_t unloadEvtmgrReInitAddress = 0x80007AB8;
#elif defined TTYD_EU
    constexpr uint32_t unloadEvtmgrReInitAddress = 0x80007D08;
#endif

    writeBranchBL(unloadEvtmgrReInitAddress, unloadEvtmgrReInit_Work);

#ifdef TTYD_JP
    // Arbitrary Script Execution Trigger Checker
#ifdef TTYD_US
    constexpr uint32_t aseEvtDoorParamAddress = 0x80330930;
#elif defined TTYD_JP
    constexpr uint32_t aseEvtDoorParamAddress = 0x8032EDD0;
#elif defined TTYD_EU
    constexpr uint32_t aseEvtDoorParamAddress = 0x8033C6E8;
#endif

    applyAssemblyPatch(aseEvtDoorParamAddress, reinterpret_cast<uint32_t>(aseTriggerChecker));
#endif

#ifdef TTYD_EU
    // Allow jumping on water when the Bridge Skip display is enabled
    constexpr uint32_t jumpOnWaterAddress = 0x80093CF0;
    writeStandardBranches(jumpOnWaterAddress, asmJumpOnWaterStart, asmJumpOnWaterBranchBack);
#endif
}
