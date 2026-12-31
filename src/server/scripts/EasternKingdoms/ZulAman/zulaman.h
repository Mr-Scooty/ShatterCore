/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef DEF_ZULAMAN_H
#define DEF_ZULAMAN_H

#include "CreatureAIImpl.h"

namespace ZulAman
{
uint32 const EncounterCount = 6;
#define ZulAmanScriptName "instance_zulaman"
constexpr char const* DataHeader = "ZA";

enum ZADataTypes
{
    // Bosses
    DATA_ALKILZON           = 0,
    DATA_NALORAKK           = 1,
    DATA_JANALAI            = 2,
    DATA_HALAZZI            = 3,
    DATA_HEXLORD_MALACRASS  = 4,
    DATA_DAAKARA            = 5,

    // Additional Data
    DATA_VOLJIN,
    DATA_HEXLORD_MALACRASS_TRIGGER,
    DATA_STRANGE_GONG,
    DATA_MASSIVE_GATE,
    DATA_ZULAMAN_SPEEDRUN_STATE,
    DATA_TRIGGER_AMANISHI_GUARDIANS,
    DATA_TRIGGER_AMANISHI_SAVAGES,
    DATA_RELEASE_SCOUT,
    DATA_REWARD_LOOTED,
    DATA_EAGLE_GAUNTLET,
    DATA_GAUNTLET_TEMPEST
};

enum ZACreatureIds
{
    // Bosses
    BOSS_AKILZON                    = 23574,
    BOSS_NALORAKK                   = 23576,
    BOSS_JANALAI                    = 23578,
    BOSS_HALAZZI                    = 23577,
    BOSS_HEXLORD_MALACRASS          = 24239,
    BOSS_DAAKARA                    = 23863,

    // Encounter related creatures
    /*Akil'zon*/
    NPC_SOARING_EAGLE               = 24858,

    /*Jan'alai*/
    NPC_FIRE_BOMB_ZULAMAN           = 23920,
    NPC_WORLD_TRIGGER_NOT_IMMUNE_PC = 21252,
    NPC_AMANISHI_HATCHER_1          = 23818,
    NPC_AMANISHI_HATCHER_2          = 24504,
    NPC_AMANI_DRAGONHAWK_HATCHLING  = 23598,
    NPC_DRAGONHAWK_EGG              = 23817,

    NPC_VOLJIN                      = 52924,
    NPC_HEXLORD_MALACRASS_TRIGGER   = 24363,
    NPC_AMANISHI_GUARDIAN           = 23597,
    NPC_AMANISHI_SAVAGE             = 23889,
    NPC_AMANISHI_TEMPEST           = 24549,
    NPC_AMANISHI_LOOKOUT           = 24175
};

enum ZAGameObjectIds
{
    GO_STRANGE_GONG             = 187359,
    GO_MASSIVE_GATE             = 186728,
    GO_DOODAD_ZULAMAN_WIND_DOOR = 186858,
    GO_FIRE_DOOR                = 186859,
    GO_LYNX_ENTRANCE            = 186304,
    GO_LYNX_EXIT                = 186303,
    GO_HEXLORD_ENTRANCE         = 186305,
    GO_WOODEN_DOOR              = 186306
};

// Indexed by the four animal encounters, independently of their kill order.
struct ScoutData
{
    uint32 Prisoner;
    uint32 Corpse;
    uint32 Cage;
    uint32 Reward;
    uint32 Torch;
    uint32 GossipText;
};

inline constexpr ScoutData Scouts[] =
{
    { 52941, 52942, 187378, 187021, 187035, 18002 }, // Bakkalzu
    { 52939, 52940, 187377, 186648, 186860, 18001 }, // Hazlek
    { 52943, 52944, 187379, 186667, 187036, 18004 }, // Norkani
    { 52945, 52946, 187380, 186672, 187037, 18006 }  // Kasha
};

enum ZAEvents
{
    EVENT_RIUAL_OF_POWER            = 15897,
    SPELL_BEAR_LY_MADE_IT          = 100938,
};

enum ZAActions
{
    ACTION_OPEN_MASSIVE_GATES       = 1,
    ACTION_ALERT_AMANISHI_GUARDIANS = 1
};

enum ZAWorldStates
{
    WORLD_STATE_ZULAMAN_TIMER_ENABLED   = 3104,
    WORLD_STATE_ZULAMAN_TIMER           = 3106,
};

template <class AI, class T>
inline AI* GetZulAmanAI(T* obj)
{
    return GetInstanceAI<AI>(obj, ZulAmanScriptName);
}

#define RegisterZulAamanCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetZulAmanAI)
}

#endif
