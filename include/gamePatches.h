#ifndef GAMEPATCHES_H
#define GAMEPATCHES_H

#include "gc/OSModule.h"
#include "ttyd/npcdrv.h"
#include "ttyd/battle_unit.h"
#include "ttyd/item_data.h"

#include <cstdint>

const char *getCustomMessage(const char *key);
int32_t pauseMenuPreventUnpause(void *pauseMenuPtr);
int32_t fixMarioKeyOn();
bool applyRelPatches(OSModuleInfo *module, void *bss);
bool performPreBattleActions();
void performBattleChecks();
NpcEntry *fbatHitCheck_Work(uint32_t flags, void *unk);
void battleEquipItem_Work(BattleWorkUnit *battleUnitPtr, uint32_t unkBits, ItemId item);
void performPostBattleActions();
void psndSFXOff_Work(int32_t flags);
bool sndRemoveEmitter_Work(void *em);
bool marioChkJump_Work();
bool marioChkItemMotion_Work();

void applyGameFixes();
void applyVariousGamePatches();
void applyCheatAndDisplayInjects();

#endif
