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
#include "TemporarySummon.h"

namespace Uldum::Virsar
{
enum Oasis
{
    QUEST_MEET_ME_IN_VIRSAR = 28269,
    NPC_HARRISON_DEPARTURE  = 48167,
    SPELL_SEE_HARRISON      = 94050
};

struct npc_uldum_harrison_rescue : PassiveAI
{
    npc_uldum_harrison_rescue(Creature* creature) : PassiveAI(creature) { }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_MEET_ME_IN_VIRSAR)
            return;

        player->RemoveAurasDueToSpell(SPELL_SEE_HARRISON);
        if (Creature* harrison = me->SummonCreature(NPC_HARRISON_DEPARTURE, me->GetPosition(),
            TEMPSUMMON_TIMED_DESPAWN, 9s, 0, player->GetGUID()))
        {
            harrison->SetFacingToObject(player);
            harrison->AI()->Talk(0, player);
            harrison->HandleEmoteCommand(EMOTE_ONESHOT_WAVE);
            harrison->m_Events.AddEventAtOffset([harrison]()
            {
                harrison->GetMotionMaster()->MovePoint(0, -10475.f, 984.f, 42.63f);
            }, 2s);
        }
    }
};
}

void AddSC_uldum_virsar()
{
    using namespace Uldum::Virsar;
    RegisterCreatureAI(npc_uldum_harrison_rescue);
}
