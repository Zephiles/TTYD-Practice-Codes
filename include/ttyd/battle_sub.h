#ifndef TTYD_BATTLE_SUB_H
#define TTYD_BATTLE_SUB_H

#include "evtmgr.h"

#include <cstdint>

extern "C"
{
    // btlsubResetMoveColorLvAll
    int32_t BattleTransID(EvtEntry *evtPtr, int32_t scriptUnitId);
    // BtlCompForwardLv
    // intpl_sub
    // btlMovePos
    // atan2f_safety
    // cosfd
    // sinfd
}

#endif
