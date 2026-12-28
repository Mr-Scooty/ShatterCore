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
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"

namespace Uldum::Landing
{
enum Gobbles
{
    QUEST_GOBBLES                 = 27950,
    NPC_COMMANDER_SCHNOTTZ        = 47159,
    NPC_RITUAL_SCHNOTTZ           = 47249,
    NPC_RITUAL_BELLOC             = 47251,
    NPC_RITUAL_GOBBLES            = 47255,
    SPELL_SUMMON_SCHNOTTZ         = 88108,
    SPELL_SUMMON_BELLOC           = 88109,
    SPELL_RITUAL_PHASE            = 88111,
    SPELL_SEE_IDOLS               = 88112
};

// 88107 - Both actors are personal summons. The existing SmartAI
// waypoints and action lists run the ritual once the player is phased.
class spell_gobbles_initialize : public SpellScript
{
    void HandleScript(SpellEffIndex /*index*/)
    {
        Player* player = GetHitPlayer();
        if (!player || player->GetQuestStatus(QUEST_GOBBLES) != QUEST_STATUS_INCOMPLETE ||
            player->HasAura(SPELL_RITUAL_PHASE) || !player->IsAlive())
            return;

        if (player->CastSpell(player, SPELL_SUMMON_SCHNOTTZ, true) == SPELL_CAST_OK)
        {
            player->CastSpell(player, SPELL_SUMMON_BELLOC, true);
            player->CastSpell(player, SPELL_RITUAL_PHASE, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gobbles_initialize::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 88108 - Begin at the quest giver's actual location.
class spell_summon_schnottz : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        if (Creature* schnottz = GetCaster()->FindNearestCreature(NPC_COMMANDER_SCHNOTTZ, 10.f))
            dest.Relocate(schnottz->GetPosition());
    }

    void Register() override
    {
        OnDestinationTargetSelect.Register(&spell_summon_schnottz::SetDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

// 88111 - The normal camp is conditional on the absence of this aura.
// Refresh that condition without requiring a subzone change.
class spell_uldum_gobbles_phase : public AuraScript
{
    void Refresh(AuraEffect const*, AuraEffectHandleModes)
    {
        if (GetTarget()->IsInWorld())
            PhasingHandler::OnConditionChange(GetTarget());
    }

    void Cleanup(AuraEffect const*, AuraEffectHandleModes)
    {
        Unit* owner = GetTarget();
        owner->RemoveAurasDueToSpell(SPELL_SEE_IDOLS);
        if (!owner->IsInWorld())
            return;

        // Stop outstanding timed actions before another attempt can start.
        for (uint32 entry : { NPC_RITUAL_SCHNOTTZ, NPC_RITUAL_BELLOC, NPC_RITUAL_GOBBLES })
        {
            std::list<Creature*> actors;
            owner->GetCreatureListWithEntryInGrid(actors, entry, 150.f);
            for (Creature* actor : actors)
                if (actor->GetPrivateObjectOwner() == owner->GetGUID())
                    actor->DespawnOrUnsummon(1ms);
        }
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_uldum_gobbles_phase::Refresh, EFFECT_0, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove.Register(&spell_uldum_gobbles_phase::Cleanup, EFFECT_0, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove.Register(&spell_uldum_gobbles_phase::Refresh, EFFECT_0, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
    }
};

class player_uldum_landing : public PlayerScript
{
public:
    player_uldum_landing() : PlayerScript("player_uldum_landing") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        player->RemoveAurasDueToSpell(SPELL_RITUAL_PHASE);
    }
};

enum Laborers
{
    QUEST_MAKE_YOURSELF_USEFUL  = 27969,
    NPC_WORKING_LABORER         = 47690,
    MENU_SLACKING_LABORER       = 12238,
    SPELL_DISMOUNTING_BLOW      = 14890,
    SPELL_SLEEPING              = 32951,
    SPELL_UNIFORM               = 88210,
    SPELL_MOTIVATE_CREDIT       = 88241,
    SAY_BACK_TO_WORK            = 0,
    SAY_REFUSE                  = 1,
    POINT_WORK                  = 1
};

struct npc_uldum_slacking_laborer : ScriptedAI
{
    npc_uldum_slacking_laborer(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->RestoreFaction();
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_DISABLE_TURN);
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
    }

    void WakeUp()
    {
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_DISABLE_TURN);
        me->RemoveAurasDueToSpell(SPELL_SLEEPING);
        me->SetStandState(UNIT_STAND_STATE_STAND);
    }

    void JustEngagedWith(Unit* who) override
    {
        WakeUp();
        DoCast(who, SPELL_DISMOUNTING_BLOW, true);
    }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != MENU_SLACKING_LABORER || option)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QUEST_MAKE_YOURSELF_USEFUL) != QUEST_STATUS_INCOMPLETE ||
            !player->HasAura(SPELL_UNIFORM) || !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) || me->IsEngaged())
            return true;

        WakeUp();
        me->SetFacingToObject(player);
        // Four grudging responses and five refusals in the original dialogue.
        if (urand(0, 8) < 4)
        {
            Talk(SAY_BACK_TO_WORK, player);
            me->SetReactState(REACT_PASSIVE);
            DoCast(player, SPELL_MOTIVATE_CREDIT, true);
            Position job = me->GetNearPosition(6.f, 0.f);
            if (Creature* worker = me->FindNearestCreature(NPC_WORKING_LABORER, 30.f))
                job = worker->GetNearPosition(2.f, worker->GetRelativeAngle(me));
            me->GetMotionMaster()->MovePoint(POINT_WORK, job);
            me->DespawnOrUnsummon(15s, 30s);
        }
        else
        {
            Talk(SAY_REFUSE, player);
            // The uniform makes the player neutral to faction 1065.
            me->SetFaction(FACTION_MONSTER);
            AttackStart(player);
        }
        return true;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_WORK)
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_WORK);
    }
};

enum MissedMe
{
    QUEST_MISSED_ME                = 28187,
    MENU_BURNING_COMMAND_POST      = 12354,
    SPELL_SEE_COMMAND_POST         = 89153,
    SPELL_SUMMON_ESCORT            = 89178,
    SPELL_ESCORT_CREDIT            = 89179,
    SPELL_UPDATE_SUMMONER          = 89180,
    POINT_OUTSIDE                  = 1,
    POINT_SAFETY                   = 2,
    SAY_FOLLOW_ME                  = 0,
    SAY_OUTRAGE                    = 1,
    SAY_BANDITS                    = 2,
    SAY_TREACHERY                  = 3,
    SAY_BIG_PLANS                  = 4,
    SAY_ASSASSINS                  = 5,
    SAY_TREMBLE                    = 6
};

struct npc_uldum_burning_command_post : PassiveAI
{
    npc_uldum_burning_command_post(Creature* creature) : PassiveAI(creature) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != MENU_BURNING_COMMAND_POST || option)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QUEST_MISSED_ME) == QUEST_STATUS_INCOMPLETE &&
            player->IsAlive() && player->HasAura(SPELL_SEE_COMMAND_POST))
            player->CastSpell(player, SPELL_SUMMON_ESCORT, true);
        return true;
    }
};

// 47957 - The player follows a private copy so that two visitors can
// start the walk at different times. The final quest giver is shared.
struct npc_uldum_schnottz_escort : PassiveAI
{
    npc_uldum_schnottz_escort(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_MISSED_ME) != QUEST_STATUS_INCOMPLETE ||
            !player->HasAura(SPELL_SEE_COMMAND_POST))
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        _owner = player->GetGUID();
        player->RemoveAurasDueToSpell(SPELL_SEE_COMMAND_POST);
        me->setActive(true);
        me->SetWalk(true);
        Talk(SAY_FOLLOW_ME, player);
        _scheduler.Schedule(1s, [this](TaskContext)
        {
            me->GetMotionMaster()->MovePoint(POINT_OUTSIDE, -10676.f, 946.f, 25.28f);
        });
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (point == POINT_OUTSIDE)
        {
            me->SetFacingTo(me->GetAngle(-10675.3f, 929.936f));
            Talk(SAY_OUTRAGE);
            _scheduler.Schedule(4s, [this](TaskContext)
            {
                me->GetMotionMaster()->MovePoint(POINT_SAFETY, -10638.f, 1047.f, 25.92f);
            });
            _scheduler.Schedule(6s, [this](TaskContext) { Talk(SAY_BANDITS); });
            _scheduler.Schedule(16s, [this](TaskContext) { Talk(SAY_TREACHERY); });
            _scheduler.Schedule(25s, [this](TaskContext) { Talk(SAY_BIG_PLANS); });
            _scheduler.Schedule(34s, [this](TaskContext) { Talk(SAY_ASSASSINS); });
            _scheduler.Schedule(43s, [this](TaskContext) { Talk(SAY_TREMBLE); });
        }
        else if (point == POINT_SAFETY)
            _arrived = true;
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        _elapsed += Milliseconds(diff);
        if (!player || !player->IsAlive() || player->GetSession()->PlayerLogout() ||
            player->GetQuestStatus(QUEST_MISSED_ME) != QUEST_STATUS_INCOMPLETE ||
            !me->IsWithinDistInMap(player, 80.f) || _elapsed > 2min)
        {
            if (player && !player->GetSession()->PlayerLogout())
                me->CastSpell(me, SPELL_UPDATE_SUMMONER, true);
            me->DespawnOrUnsummon();
            return;
        }

        _scheduler.Update(diff);
        if (_arrived && me->IsWithinDistInMap(player, 25.f))
        {
            me->CastSpell(me, SPELL_ESCORT_CREDIT, true);
            me->CastSpell(me, SPELL_UPDATE_SUMMONER, true);
            me->DespawnOrUnsummon();
        }
    }

private:
    ObjectGuid _owner;
    TaskScheduler _scheduler;
    Milliseconds _elapsed = 0ms;
    bool _arrived = false;
};

enum Lockdown
{
    QUEST_LOCKDOWN             = 28193,
    QUEST_GREAT_ESCAPE         = 28194,
    AREA_SCHNOTTZ_HOSTEL       = 5700,
    NPC_WRITER                 = 47984,
    NPC_SOCIALITE              = 47989,
    SPELL_GUEST_CREDIT         = 89193,
    SPELL_SEE_CAPTIVES         = 89216,
    SPELL_UNIFORM_POOF         = 89224,
    MODEL_WRITER_UNIFORM       = 35930,
    POINT_BACK_DOOR            = 1,
    SAY_ACT_NATURAL            = 0
};

struct npc_uldum_schnottz_guests : PassiveAI
{
    npc_uldum_schnottz_guests(Creature* creature) : PassiveAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
            if (player->GetAreaId() == AREA_SCHNOTTZ_HOSTEL && player->IsAlive() &&
                player->GetQuestStatus(QUEST_LOCKDOWN) == QUEST_STATUS_INCOMPLETE &&
                me->IsWithinDistInMap(player, 12.f) && me->GetDistanceZ(player) < 3.f)
                me->CastSpell(player, SPELL_GUEST_CREDIT, true);
    }
};

// 89225 - Keep the prisoners in the hostel for other visitors. The
// individual summon spells carry their own positions and private owner.
class spell_uldum_the_great_escape : public SpellScript
{
    void ReleaseGuests(SpellEffIndex /*index*/)
    {
        Player* player = GetHitPlayer();
        if (!player || !player->GetQuestRewardStatus(QUEST_GREAT_ESCAPE))
            return;

        for (uint32 spell : { 89218, 89219, 89220, 89221, 89222, 89223 })
            player->CastSpell(player, spell, true);
        player->RemoveAurasDueToSpell(SPELL_SEE_CAPTIVES);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_the_great_escape::ReleaseGuests, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

struct npc_uldum_escaping_guest : PassiveAI
{
    npc_uldum_escaping_guest(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        if (me->GetEntry() < NPC_WRITER || me->GetEntry() > NPC_SOCIALITE)
            return;

        // The six uniform displays are in the same order as the six
        // escaping guests. Each template also has a civilian display.
        uint32 index = me->GetEntry() - NPC_WRITER;
        static constexpr uint32 CivilianDisplays[] = { 35633, 35666, 35468, 35473, 35481, 35636 };
        me->SetDisplayId(CivilianDisplays[index]);
        _scheduler.Schedule(1s, [this, index](TaskContext)
        {
            me->CastSpell(me, SPELL_UNIFORM_POOF, true);
            me->SetDisplayId(MODEL_WRITER_UNIFORM + index);
        });
        if (me->GetEntry() == NPC_WRITER)
            _scheduler.Schedule(2s, [this](TaskContext) { Talk(SAY_ACT_NATURAL); });

        _scheduler.Schedule(5s + index * 700ms, [this](TaskContext)
        {
            me->SetWalk(true);
            me->GetMotionMaster()->MovePoint(POINT_BACK_DOOR, -10674.f, 1104.f, 24.3f);
        });
        me->DespawnOrUnsummon(30s);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == POINT_BACK_DOOR)
            me->DespawnOrUnsummon(500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};
}

void AddSC_uldum_schnottz_landing()
{
    using namespace Uldum::Landing;
    new player_uldum_landing();
    RegisterSpellScript(spell_gobbles_initialize);
    RegisterSpellScript(spell_summon_schnottz);
    RegisterSpellScript(spell_uldum_gobbles_phase);
    RegisterCreatureAI(npc_uldum_slacking_laborer);
    RegisterCreatureAI(npc_uldum_burning_command_post);
    RegisterCreatureAI(npc_uldum_schnottz_escort);
    RegisterCreatureAI(npc_uldum_schnottz_guests);
    RegisterSpellScript(spell_uldum_the_great_escape);
    RegisterCreatureAI(npc_uldum_escaping_guest);
}
