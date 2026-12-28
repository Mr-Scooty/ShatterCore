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

#ifndef DEF_WAILING_CAVERNS_H
#define DEF_WAILING_CAVERNS_H

#include "CreatureAIImpl.h"

namespace WailingCaverns
{
    constexpr char const* DataHeader = "WC";
#define WCScriptName "instance_wailing_caverns"

enum Data
{
    // Preserve the four Fanglord slots in existing instance saves.
    DATA_KRESH                 = 0,
    DATA_LORD_COBRAHN          = 1,
    DATA_LORD_PYTHAS           = 2,
    DATA_LADY_ANACONDRA        = 3,
    DATA_LORD_SERPENTIS        = 4,
    DATA_SKUM                  = 5,
    DATA_VERDAN_THE_EVERLIVING = 6,
    DATA_MUTANUS_THE_DEVOURER  = 7,
    EncounterCount,

    DATA_NARALEX,
    DATA_MUYOH,
    DATA_FANGLORDS_DEFEATED
};

enum Creatures
{
    // Bosses
    NPC_LADY_ANACONDRA           = 3671,
    NPC_LORD_COBRAHN             = 3669,
    NPC_KRESH                    = 3653,
    NPC_LORD_PYTHAS              = 3670,
    NPC_SKUM                     = 3674,
    NPC_LORD_SERPENTIS           = 3673,
    NPC_VERDAN_THE_EVERLIVING    = 5775,
    NPC_MUTANUS_THE_DEVOURER     = 3654,
    NPC_MUYOH                    = 3678,
    NPC_NARALEX                  = 3679,

    // Adds
    NPC_DEVIATE_RAVAGER          = 3636,
    NPC_DEVIATE_VIPER            = 5755,
    NPC_DEVIATE_MOCCASIN         = 5762,
    NPC_NIGHTMARE_ECTOPLASM      = 5763,
    NPC_DRUID_OF_THE_FANG        = 3840,
};

template <class AI, class T>
inline AI* GetWailingCavernsAI(T* obj)
{
    return GetInstanceAI<AI>(obj, WCScriptName);
}
}

#endif // WAILING_CAVERNS_H
