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
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"

namespace TirisfalGlades
{
enum Quests
{
    QUEST_EVER_SO_LONELY       = 24974,
    QUEST_DARKHOUND_POUNDING   = 24990,
    QUEST_ESCAPED_FROM_GILNEAS = 24992,
    QUEST_SEED_OF_FEAR         = 24999,
    QUEST_DAUGHTERS_EMBRACE    = 25046,
    QUEST_BEYOND_THE_GRAVES    = 25089,
    QUEST_RECRUITMENT          = 26800
};

enum Creatures
{
    NPC_DARNELL        = 49337,
    NPC_SCARLET_CORPSE = 49340,
    NPC_SEDRICK        = 38925,
    NPC_CAPTURE_CREDIT = 38923,
    NPC_RETURN_CREDIT  = 38887,
    NPC_LILIAN_VOSS    = 39038,
    NPC_VOSS_CREDIT    = 39098
};

enum Spells
{
    SPELL_SUMMON_DARNELL = 91938,
    SPELL_CORPSE_ARROW   = 92230,
    SPELL_RIDE_VEHICLE   = 46598,
    SPELL_ROPE_CHANNEL   = 82922,
    SPELL_FRIGHTENED     = 73133,
    SPELL_WORGEN_AMBUSH  = 73150,
    SPELL_SUMMON_LILIAN  = 73306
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

// 38923 and 39078 - Both murlocs use the same capture and return objectives.
struct npc_tirisfal_captured_vile_fin : ScriptedAI
{
    explicit npc_tirisfal_captured_vile_fin(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_EVER_SO_LONELY) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon();
            return;
        }

        _owner = player->GetGUID();
        me->SetPrivateObjectOwner(_owner);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->FollowTarget(player);
        player->KilledMonsterCredit(NPC_CAPTURE_CREDIT);
        player->CastSpell(me, SPELL_ROPE_CHANNEL, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 500;
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || player->GetQuestStatus(QUEST_EVER_SO_LONELY) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (Creature* sedrick = me->FindNearestCreature(NPC_SEDRICK, 6.f))
            if (player->IsWithinDistInMap(sedrick, 10.f))
            {
                player->KilledMonsterCredit(NPC_RETURN_CREDIT);
                me->DespawnOrUnsummon();
            }
    }

    ObjectGuid _owner;
    uint32 _timer = 500;
};

// 38937 - Do not give a bystander the credit for the third fear application.
struct npc_tirisfal_vile_fin_tadpole : ScriptedAI
{
    explicit npc_tirisfal_vile_fin_tadpole(Creature* creature) : ScriptedAI(creature) { }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_FRIGHTENED || !me->IsAlive())
            return;

        Player* player = caster->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_SEED_OF_FEAR) != QUEST_STATUS_INCOMPLETE)
            return;

        Aura const* fear = me->GetAura(SPELL_FRIGHTENED, player->GetGUID());
        if (!fear || fear->GetStackAmount() < 3)
            return;

        player->KilledMonsterCredit(me->GetEntry());
        me->KillSelf();
    }
};

// 1547, 1548 - A surviving wounded darkhound draws out the infiltrator.
// Keep both bites in SmartAI. Ratslin handles players who killed them outright.
struct npc_tirisfal_darkhound : SmartAI
{
    explicit npc_tirisfal_darkhound(Creature* creature) : SmartAI(creature) { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        SmartAI::DamageTaken(attacker, damage);
        if (!attacker || !damage || damage >= me->GetHealth() || !me->HealthBelowPctDamaged(50, damage) || me->GetZoneId() != 85)
            return;

        Player* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player || player->GetQuestStatus(QUEST_DARKHOUND_POUNDING) != QUEST_STATUS_INCOMPLETE)
            return;

        if (Quest const* quest = sObjectMgr->GetQuestTemplate(QUEST_ESCAPED_FROM_GILNEAS))
            if (player->CanTakeQuest(quest, false) && player->CanAddQuest(quest, false))
                player->CastSpell(player, SPELL_WORGEN_AMBUSH, true);
    }
};

// 39097 - Only the player who brought Lilian upstairs can start the confrontation.
// A guardian may be stuck on the stairs or lost on logout. Use the player's
// quest summon slot so that we never take over someone else's companion.
struct npc_tirisfal_high_priest_voss : ScriptedAI
{
    explicit npc_tirisfal_high_priest_voss(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _owner.Clear();
        _lilian.Clear();
        _timer = 500;
        _timeout = 0;
    }

    bool IsParticipant(Player const* player) const
    {
        return player && player->IsAlive() && player->GetQuestStatus(QUEST_DAUGHTERS_EMBRACE) == QUEST_STATUS_INCOMPLETE
            && me->IsWithinDistInMap(player, 25.f) && std::abs(player->GetPositionZ() - me->GetPositionZ()) < 5.f;
    }

    void JustDied(Unit* /*killer*/) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        // Passing the priest's GUID would substitute his entry for the event credit.
        if (IsParticipant(player))
            player->RewardPlayerAndGroupAtEvent(NPC_VOSS_CREDIT, player);
    }

    void UpdateAI(uint32 diff) override
    {
        _timeout = diff >= _timeout ? 0 : _timeout - diff;
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 500;

        if (_owner)
        {
            Creature* lilian = ObjectAccessor::GetCreature(*me, _lilian);
            if (lilian && lilian->IsAlive() && IsParticipant(ObjectAccessor::GetPlayer(*me, _owner)) && _timeout)
                return;

            if (lilian)
                lilian->DespawnOrUnsummon();
            Reset();
            return;
        }

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 18.f);
        for (Player* player : players)
        {
            if (!IsParticipant(player))
                continue;

            Creature* lilian = ObjectAccessor::GetCreature(*player, player->m_SummonSlot[SUMMON_SLOT_QUEST]);
            if (!lilian || lilian->GetEntry() != NPC_LILIAN_VOSS || !lilian->IsAlive() || !me->IsWithinDistInMap(lilian, 20.f)
                || std::abs(lilian->GetPositionZ() - me->GetPositionZ()) > 5.f)
            {
                player->CastSpell(player, SPELL_SUMMON_LILIAN, true);
                lilian = ObjectAccessor::GetCreature(*player, player->m_SummonSlot[SUMMON_SLOT_QUEST]);
            }
            if (!lilian || lilian->GetEntry() != NPC_LILIAN_VOSS || !lilian->IsAlive())
                continue;

            _owner = player->GetGUID();
            _lilian = lilian->GetGUID();
            _timeout = 70000; // Allow the 49-second sequence to finish before retrying.
            lilian->SetReactState(REACT_PASSIVE);
            lilian->CombatStop(true);
            lilian->GetMotionMaster()->Clear();
            lilian->AI()->SetData(1, 1);
            break;
        }
    }

    ObjectGuid _owner;
    ObjectGuid _lilian;
    uint32 _timer = 0;
    uint32 _timeout = 0;
};
}

void AddSC_tirisfal_glades()
{
    using namespace TirisfalGlades;
    RegisterCreatureAI(npc_deathknell_darnell);
    RegisterCreatureAI(npc_deathknell_scarlet_corpse);
    RegisterCreatureAI(npc_tirisfal_captured_vile_fin);
    RegisterCreatureAI(npc_tirisfal_vile_fin_tadpole);
    RegisterCreatureAI(npc_tirisfal_darkhound);
    RegisterCreatureAI(npc_tirisfal_high_priest_voss);
}
