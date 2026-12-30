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
#include "CreatureAIImpl.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "TemporarySummon.h"

namespace TirisfalGlades
{
enum Quests
{
    QUEST_BEYOND_THE_GRAVES = 25089,
    QUEST_RECRUITMENT       = 26800
};

enum Creatures
{
    NPC_DARNELL        = 49337,
    NPC_SCARLET_CORPSE = 49340
};

enum Spells
{
    SPELL_SUMMON_DARNELL = 91938,
    SPELL_CORPSE_ARROW   = 92230,
    SPELL_RIDE_VEHICLE   = 46598
};

// The same personal vehicle guides the player to Saltain and then collects
// the corpses the player points out. Keep the existing Deathknell path.
struct npc_deathknell_darnell : SmartAI
{
    explicit npc_deathknell_darnell(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        SmartAI::IsSummonedBy(summoner);
    }

    void Collect(Creature* corpse)
    {
        if (_corpse || corpse->IsSummon())
            return;

        _corpse = corpse->GetGUID();
        _timeout = 10000;
        me->GetMotionMaster()->MovePoint(1, corpse->GetPosition());
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive())
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (player->FindQuestSlot(QUEST_RECRUITMENT) == MAX_QUEST_LOG_SIZE)
        {
            if (player->FindQuestSlot(QUEST_BEYOND_THE_GRAVES) == MAX_QUEST_LOG_SIZE)
                me->DespawnOrUnsummon();
            return;
        }

        if (!_following && !_corpse)
        {
            _following = true;
            me->FollowTarget(player);
        }

        if (!_corpse)
            return;

        Creature* corpse = ObjectAccessor::GetCreature(*me, _corpse);
        if (corpse && corpse->IsInWorld() && _timeout > diff && player->GetQuestStatus(QUEST_RECRUITMENT) == QUEST_STATUS_INCOMPLETE)
        {
            _timeout -= diff;
            if (!me->IsWithinDistInMap(corpse, 3.f))
                return;

            if (player->IsWithinDistInMap(corpse, 30.f))
            {
                me->HandleEmoteCommand(EMOTE_ONESHOT_LOOT);
                // Use private passengers so a map spawn cannot leave its grid
                // on the back of a player-owned vehicle.
                if (TempSummon* passenger = me->SummonCreature(NPC_SCARLET_CORPSE, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 10min, 0, _owner))
                {
                    passenger->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    passenger->RemoveAurasDueToSpell(SPELL_CORPSE_ARROW);
                    passenger->CastSpell(me, SPELL_RIDE_VEHICLE, true);
                    corpse->DespawnOrUnsummon(0, 30s);
                    player->KilledMonsterCredit(NPC_SCARLET_CORPSE);
                }
            }
        }

        _corpse.Clear();
        _following = true;
        me->FollowTarget(player);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (!apply && passenger->IsCreature() && passenger->GetEntry() == NPC_SCARLET_CORPSE)
            passenger->ToCreature()->DespawnOrUnsummon();
    }

    ObjectGuid _owner;
    ObjectGuid _corpse;
    uint32 _timeout = 0;
    bool _following = false;
};

struct npc_deathknell_scarlet_corpse : ScriptedAI
{
    explicit npc_deathknell_scarlet_corpse(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!result || !player || me->IsSummon() || player->GetQuestStatus(QUEST_RECRUITMENT) != QUEST_STATUS_INCOMPLETE ||
            !player->IsWithinDistInMap(me, 10.f))
            return;

        Creature* darnell = ObjectAccessor::GetCreature(*player, player->m_SummonSlot[SUMMON_SLOT_QUEST]);
        if (!darnell)
        {
            player->CastSpell(player, SPELL_SUMMON_DARNELL, true);
            darnell = ObjectAccessor::GetCreature(*player, player->m_SummonSlot[SUMMON_SLOT_QUEST]);
        }

        if (darnell && darnell->GetEntry() == NPC_DARNELL)
            if (npc_deathknell_darnell* ai = CAST_AI(npc_deathknell_darnell, darnell->AI()))
            {
                player->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
                ai->Collect(me);
            }
    }
};
}

void AddSC_tirisfal_glades()
{
    using namespace TirisfalGlades;
    RegisterCreatureAI(npc_deathknell_darnell);
    RegisterCreatureAI(npc_deathknell_scarlet_corpse);
}
