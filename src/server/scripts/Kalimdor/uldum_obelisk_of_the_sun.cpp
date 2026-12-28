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

#include "ScriptMgr.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TaskScheduler.h"

namespace Uldum::Sun
{
enum Airfield
{
    NPC_BURLY_SEA_TROOPER  = 46980
};

// The fight is still in progress when the player returns from the
// chamber. Harrison must remain available to talk to between punches.
struct npc_uldum_airfield_brawl : PassiveAI
{
    npc_uldum_airfield_brawl(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_swing > diff)
        {
            _swing -= diff;
            return;
        }

        _swing = 1500;
        if (Creature* opponent = me->FindNearestCreature(NPC_BURLY_SEA_TROOPER, 4.f))
        {
            me->SetFacingToObject(opponent);
            opponent->SetFacingToObject(me);
            me->HandleEmoteCommand(_attack ? EMOTE_ONESHOT_ATTACK_UNARMED : EMOTE_ONESHOT_PARRY_UNARMED);
            opponent->HandleEmoteCommand(_attack ? EMOTE_ONESHOT_PARRY_UNARMED : EMOTE_ONESHOT_ATTACK_UNARMED);
            _attack = !_attack;
        }
    }

private:
    uint32 _swing = 1000;
    bool _attack = true;
};
}

void AddSC_uldum_obelisk_of_the_sun()
{
    using namespace Uldum::Sun;
    RegisterCreatureAI(npc_uldum_airfield_brawl);
}
