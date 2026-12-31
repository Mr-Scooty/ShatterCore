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

#ifndef DEF_ZULGURUB_CACHE_OF_MADNESS_H
#define DEF_ZULGURUB_CACHE_OF_MADNESS_H

#include "ScriptedCreature.h"
#include "InstanceScript.h"
#include "zulgurub.h"

namespace ZulGurub
{
struct CacheOfMadnessAI : public BossAI
{
    explicit CacheOfMadnessAI(Creature* creature) : BossAI(creature, DATA_CACHE_OF_MADNESS) { }

    void Reset() override
    {
        _Reset();
        me->SetReactState(REACT_AGGRESSIVE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(0);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(2);
    }

    void JustDied(Unit*) override
    {
        Talk(3);
        // Client encounter 1188 has one kill criterion for the shared slot.
        if (me->GetEntry() != NPC_HAZZARAH)
            instance->UpdateEncounterStateForKilledCreature(NPC_HAZZARAH, me);
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }
};
}

#endif
