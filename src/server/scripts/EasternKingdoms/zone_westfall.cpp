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

#include "Player.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "CombatAI.h"
#include "CreatureAIImpl.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SharedDefines.h"
#include "TemporarySummon.h"
#include "ObjectMgr.h"
#include "Group.h"

namespace Westfall
{
enum WestfallQuest
{
    QUEST_MURDER_WAS_THE_CASE_THAT_THEY_GAVE_ME = 26209,
    QUEST_LIVIN_THE_LIFE                       = 26228,
    QUEST_LOUS_PARTING_THOUGHTS                = 26232,
    QUEST_ITS_ALIVE                            = 26257,
    QUEST_FEEDING_THE_HUNGRY                   = 26271,
    QUEST_THE_DAWNING_OF_A_NEW_DAY             = 26297,
    QUEST_A_VISION_OF_THE_PAST                 = 26320,
    QUEST_RISE_OF_THE_BROTHERHOOD              = 26322
};

enum WestfallCreature
{
    NPC_HOMELESS_STORMWIND_CITIZEN_1  = 42386,
    NPC_HOMELESS_STORMWIND_CITIZEN_2  = 42384,
    NPC_WEST_PLAINS_DRIFTER           = 42391,
    NPC_TRANSIENT                     = 42383,
    NPC_THUG                          = 42387,
    NPC_LOUS_HOUSE                    = 42500,
    NPC_INACTIVE_HARVEST_GOLEM        = 42381,
    MPC_LOUS_PARTING_THOUGHTS_TRIGGER = 42562,
    NPC_SMALL_TIME_HUSTLER            = 42390,
    NPC_MERCENARY                     = 42656,
    NPC_AGENT_KEARNEN                 = 7024
};

enum WestfallSpell
{
    SPELL_HOBO_INFORMATION_1         = 79181,
    SPELL_HOBO_INFORMATION_2         = 79182,
    SPELL_HOBO_INFORMATION_3         = 79183,
    SPELL_HOBO_INFORMATION_4         = 79184,
    SPELL_SUMMON_RAGAMUFFIN_LOOTER   = 79169,
    SPELL_SUMMON_RAGAMUFFIN_LOOTER_1 = 79170,
    SPELL_SUMMON_RAGAMUFFIN_LOOTER_2 = 79171,
    SPELL_SUMMON_RAGAMUFFIN_LOOTER_3 = 79172,
    SPELL_SUMMON_RAGAMUFFIN_LOOTER_4 = 79173,
    SPELL_AGGRO_HOBO                 = 79168,
    SPELL_HOBO_INFORMATION           = 79184,
    SPELL_KILL_SHOT_TRIGGERED        = 79525
};

class spell_westfall_unbound_energy : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target)->bool
        {
            return caster == target;
        });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_westfall_unbound_energy::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

enum ItsAlive
{
    // Events
    EVENT_CHECK_AREA                = 1,
    EVENT_DESPAWN_HARVESTER         = 2,

    // Texts
    SAY_ANNOUNCE_OUT_OF_AREA        = 0,

    // Area Ids
    AREA_ID_THE_MOEST_FARM          = 918,

    // Creatures
    NPC_ENERGIZED_HARVEST_REAPER    = 42342,
    NPC_OVERLOADED_HARVEST_GOLEM    = 42601
};

struct npc_westfall_overloaded_harvest_golem : public VehicleAI
{
    npc_westfall_overloaded_harvest_golem(Creature* creature) : VehicleAI(creature) { }

    void JustAppeared() override
    {
        _events.ScheduleEvent(EVENT_CHECK_AREA, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHECK_AREA:
                    if (me->GetAreaId() != AREA_ID_THE_MOEST_FARM)
                    {
                        if (Unit* owner = me->GetCharmerOrOwner())
                            Talk(SAY_ANNOUNCE_OUT_OF_AREA, owner);
                        _events.ScheduleEvent(EVENT_DESPAWN_HARVESTER, 8s);
                    }
                    else
                        _events.Repeat(1s);
                    break;
                case EVENT_DESPAWN_HARVESTER:
                    if (me->GetAreaId() != AREA_ID_THE_MOEST_FARM)
                        me->DespawnOrUnsummon();
                    else
                        _events.ScheduleEvent(EVENT_CHECK_AREA, 1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

class spell_westfall_reaping_blows : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        if (Creature* reaper = GetTarget()->FindNearestCreature(NPC_ENERGIZED_HARVEST_REAPER, 5.f, true))
            GetTarget()->CastSpell(reaper, GetSpellInfo()->Effects[EFFECT_1].TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_westfall_reaping_blows::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_westfall_wake_harvest_golem : public SpellScript
{
    SpellCastResult CheckTarget()
    {
        Unit* target = GetExplTargetUnit();
        if (!target || target->GetEntry() != NPC_INACTIVE_HARVEST_GOLEM || !target->IsAlive())
            return SPELL_FAILED_BAD_TARGETS;

        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_ITS_ALIVE) != QUEST_STATUS_INCOMPLETE || player->GetVehicle())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->IsPlayer())
            return;

        if (Creature* target = GetHitCreature())
        {
            caster->ToPlayer()->KilledMonsterCredit(NPC_OVERLOADED_HARVEST_GOLEM);
            target->DespawnOrUnsummon(100ms);
        }
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_westfall_wake_harvest_golem::CheckTarget);
        OnEffectHitTarget.Register(&spell_westfall_wake_harvest_golem::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_westfall_quest_credit_jangolode_event : public SpellScript
{
    // TARGET_UNIT_MASTER looks up a charmer or owner. The figure's
    // summoner is the player who used the crate.
    void SelectPassenger(WorldObject*& target)
    {
        TempSummon* figure = GetCaster()->ToTempSummon();
        Unit* summoner = figure ? figure->GetSummoner() : nullptr;
        Player* player = summoner ? summoner->ToPlayer() : nullptr;
        Unit* house = player ? player->GetVehicleBase() : nullptr;
        target = house && house->GetEntry() == NPC_LOUS_HOUSE && player->GetQuestStatus(QUEST_LIVIN_THE_LIFE) == QUEST_STATUS_INCOMPLETE ? player : nullptr;
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->ExitVehicle();
    }

    void Register() override
    {
        OnObjectTargetSelect.Register(&spell_westfall_quest_credit_jangolode_event::SelectPassenger, EFFECT_0, TARGET_UNIT_MASTER);
        OnObjectTargetSelect.Register(&spell_westfall_quest_credit_jangolode_event::SelectPassenger, EFFECT_1, TARGET_UNIT_MASTER);
        OnEffectHitTarget.Register(&spell_westfall_quest_credit_jangolode_event::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

enum HoboGossip
{
    GOSSIP_MENU_ID_HOBO = 11635
};

enum HoboGossipOption
{
    OPTION_QUESTION = 0,
    OPTION_PAY      = 1,
};

enum HoboQuestObjective
{
    CLUE1 = 0,
    CLUE2 = 1,
    CLUE3 = 2,
    CLUE4 = 3
};

enum HoboText
{
    SAY_CLUE1          = 0,
    SAY_CLUE2          = 1,
    SAY_CLUE3          = 2,
    SAY_CLUE4          = 3,
    SAY_AGGRO_BRIBE    = 4,
    SAY_AGGRO_CONVINCE = 5,
    SAY_EVENT          = 6,
    SAY_JACKPOT_INTRO  = 7,
    SAY_JACKPOT_END    = 8,
    SAY_PROPERTY_RAGE  = 9,
    SAY_FLEE           = 10
};

enum HoboEvent
{
    EVENT_TALK           = 1,
    EVENT_JACKPOT_INTRO  = 2,
    EVENT_CRY            = 3,
    EVENT_PROPERTY_RAGE  = 4,
    EVENT_JACKPOT_MIDDLE = 5,
    EVENT_JACKPOT_END    = 6,
    EVENT_RESUME_MOVE    = 7,
    EVENT_GROUP_OOC      = 1
};

enum HoboAction
{
    ACTION_AGGRO_HOBO      = 1,
    ACTION_AGGRO_HOBO_DONE = 2
};

struct npc_westfall_hobo_witness : public ScriptedAI
{
    npc_westfall_hobo_witness(Creature* creature) : ScriptedAI(creature), _bribeFailed(false), _hoboRage(false), _flee(false) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        if (menuId != GOSSIP_MENU_ID_HOBO || player->GetQuestStatus(QUEST_MURDER_WAS_THE_CASE_THAT_THEY_GAVE_ME) != QUEST_STATUS_INCOMPLETE ||
            !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) || (gossipListId == OPTION_PAY && player->GetMoney() < 2))
            return true;

        uint8 clueGainChance = 0;
        switch (gossipListId)
        {
           case OPTION_QUESTION:
           {
               clueGainChance = 25;
               break;
           }
           case OPTION_PAY:
           {
               clueGainChance = 75;
               _bribeFailed = true;
               break;
           }
           default:
               return true;
        }

        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        CloseGossipMenuFor(player);
        if (roll_chance_i(clueGainChance))
            GiveClue(player);
        else
        {
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            AttackStart(player);
        }

        return false;
    }

    void GiveClue(Player* player)
    {
        if (!player)
            return;

        _events.CancelEventGroup(EVENT_GROUP_OOC);
        me->SetFacingToObject(player);

        uint16 slot = player->FindQuestSlot(QUEST_MURDER_WAS_THE_CASE_THAT_THEY_GAVE_ME);
        if (slot >= MAX_QUEST_LOG_SIZE)
            return;
        
        if (player->GetQuestSlotCounter(slot, CLUE1) == 0)
        {
            player->CastSpell(player, SPELL_HOBO_INFORMATION_1);
            Talk(SAY_CLUE1, player);
            me->DespawnOrUnsummon(12s);
            return;
        }
        
        if (player->GetQuestSlotCounter(slot, CLUE2) == 0)
        {
            player->CastSpell(player, SPELL_HOBO_INFORMATION_2);
            Talk(SAY_CLUE2, player);
            me->DespawnOrUnsummon(12s);
            return;
        }
        
        if (player->GetQuestSlotCounter(slot, CLUE3) == 0)
        {
            player->CastSpell(player, SPELL_HOBO_INFORMATION_3);
            Talk(SAY_CLUE3, player);
            me->DespawnOrUnsummon(12s);
            return;
        }
        
        if (player->GetQuestSlotCounter(slot, CLUE4) == 0)
        {
            player->CastSpell(player, SPELL_HOBO_INFORMATION_4);
            Talk(SAY_CLUE4, player);
            me->DespawnOrUnsummon(12s);
            return;
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        me->SetAIAnimKitId(0);
        _events.CancelEventGroup(EVENT_GROUP_OOC);

        if (!who->IsPlayer())
            return;

        Talk(_bribeFailed ? SAY_AGGRO_BRIBE : SAY_AGGRO_CONVINCE, who);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        if (!_flee && me->HealthBelowPctDamaged(20, damage))
        {
            _flee = true;
            me->DoFleeToGetAssistance();
            Talk(SAY_FLEE);
        }
    }

    void JustDied(Unit* who) override
    {
        if (who && who->IsCreature() && who->ToCreature()->IsAIEnabled())
            who->ToCreature()->AI()->DoAction(ACTION_AGGRO_HOBO_DONE);
        me->CastSpell(me, SPELL_SUMMON_RAGAMUFFIN_LOOTER);
    }
   
    void Reset() override
    {
        ScriptedAI::Reset();
        _events.Reset();
        _bribeFailed = false;
        _hoboRage = false;
        _flee = false;
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        _events.ScheduleEvent(EVENT_RESUME_MOVE, 0, EVENT_GROUP_OOC);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_AGGRO_HOBO:
                if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGUID))
                {
                    _hoboRage = true;
                    me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    me->PauseMovement();
                    me->SetFacingToObject(target);
                    AttackStart(target);
                }
                break;
            case ACTION_AGGRO_HOBO_DONE:
                _hoboRage = false;
                break;
            default:
                return;
        }
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _targetGUID = guid;
        DoAction(ACTION_AGGRO_HOBO);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK:
                    me->PauseMovement();
                    Talk(SAY_EVENT);
                    _events.ScheduleEvent(EVENT_RESUME_MOVE, 6s, EVENT_GROUP_OOC);
                    break;
                case EVENT_JACKPOT_INTRO:
                    me->PauseMovement();
                    Talk(SAY_JACKPOT_INTRO);
                    _events.ScheduleEvent(EVENT_JACKPOT_MIDDLE, 2s + 500ms, EVENT_GROUP_OOC);
                    break;
                case EVENT_JACKPOT_MIDDLE:
                    me->SetAIAnimKitId(648);
                    Talk(SAY_JACKPOT_END);
                    _events.ScheduleEvent(EVENT_JACKPOT_END, 6s, EVENT_GROUP_OOC);
                    break;
                case EVENT_JACKPOT_END:
                    me->SetAIAnimKitId(0);
                    _events.ScheduleEvent(EVENT_RESUME_MOVE, 4s, EVENT_GROUP_OOC);
                    break;
                case EVENT_CRY:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_CRY);
                    me->PauseMovement();
                    _events.ScheduleEvent(EVENT_RESUME_MOVE, 2s, EVENT_GROUP_OOC);
                    break;
                case EVENT_PROPERTY_RAGE:
                {
                    uint32 creatureId = RAND(NPC_HOMELESS_STORMWIND_CITIZEN_1, NPC_HOMELESS_STORMWIND_CITIZEN_2, NPC_WEST_PLAINS_DRIFTER, NPC_TRANSIENT);
                    if (Creature* creature = GetClosestCreatureWithEntry(me, creatureId, 25.0f))
                    {
                        if (!creature->IsAlive() || creature->IsInCombat())
                        {
                            _events.ScheduleEvent(EVENT_RESUME_MOVE, 0, EVENT_GROUP_OOC);
                            return;
                        }
                        _hoboRage = true;
                        Talk(SAY_PROPERTY_RAGE);
                        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        me->PauseMovement();
                        me->CastSpell(creature, SPELL_AGGRO_HOBO, true);
                        me->SetFacingToObject(creature);
                    }
                    else
                        _events.ScheduleEvent(EVENT_RESUME_MOVE, 0, EVENT_GROUP_OOC);
                    break;
                }
                case EVENT_RESUME_MOVE:
                    me->ResumeMovement();
                    if (roll_chance_i(50)) // prevent spam
                    {
                        if (roll_chance_i(70)) // chance to trigger simple talk event
                            _events.ScheduleEvent(EVENT_TALK, 30s, 80s, EVENT_GROUP_OOC);
                        else
                            _events.ScheduleEvent(urand(EVENT_JACKPOT_INTRO, EVENT_PROPERTY_RAGE), 30s, 80s, EVENT_GROUP_OOC);
                    }
                    else
                        _events.Repeat(30s, 80s);
                    break;
                default:
                    break;
            }
        }

        if (!_hoboRage)
            if (!UpdateVictim())
                return;

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    ObjectGuid _targetGUID;
    bool _bribeFailed;
    bool _hoboRage;
    bool _flee;
};

class spell_westfall_summon_ragamuffin_looter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
            {
                SPELL_SUMMON_RAGAMUFFIN_LOOTER_1,
                SPELL_SUMMON_RAGAMUFFIN_LOOTER_2,
                SPELL_SUMMON_RAGAMUFFIN_LOOTER_3,
                SPELL_SUMMON_RAGAMUFFIN_LOOTER_4
            });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_SUMMON_RAGAMUFFIN_LOOTER_1, true);
        caster->CastSpell(caster, SPELL_SUMMON_RAGAMUFFIN_LOOTER_2, true);
        caster->CastSpell(caster, SPELL_SUMMON_RAGAMUFFIN_LOOTER_3, true);
        caster->CastSpell(caster, SPELL_SUMMON_RAGAMUFFIN_LOOTER_4, true);
    }

    void Register() override
    {
        OnEffectLaunch.Register(&spell_westfall_summon_ragamuffin_looter::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_westfall_aggro_hobo : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* creature = GetHitCreature())
            if (creature->IsAIEnabled())
                creature->AI()->SetGUID(GetCaster()->GetGUID(), 0);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_westfall_aggro_hobo::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

enum BridgeRefugee
{
    // Events
    EVENT_START_MOVE = 1,
    EVENT_CRIME_SCENE_DRIFTER_TALK_0,
    EVENT_CRIME_SCENE_TALK_12,
    EVENT_CRIME_SCENE_DRIFTER_TALK_1,
    EVENT_CRIME_SCENE_TALK_13,
    EVENT_CRIME_SCENE_DRIFTER_TALK_2,
    EVENT_SENTINEL_HILL_GUARD1_TALK_1,
    EVENT_SENTINEL_HILL_TALK_14,
    EVENT_SENTINEL_HILL_TALK_3,
    EVENT_SENTINEL_HILL_GUARD2_TALK_2,
    EVENT_SENTINEL_HILL_GUARD2_TALK_3,
    EVENT_SENTINEL_HILL_TALK_4,
    EVENT_SENTINEL_HILL_TALK_5,
    EVENT_SENTINEL_HILL_TALK_15,
    EVENT_SENTINEL_HILL_TALK_16,
    EVENT_CANCEL,

    // Action
    ACTION_CRIME_SCENE          = 1,
    ACTION_SENTINEL_HILL_GATE_1 = 2,
    ACTION_SENTINEL_HILL_GATE_2 = 3,
    ACTION_SENTINEL_HILL_TALK_3 = 4,
    ACTION_SENTINEL_HILL_TALK_4 = 5,
    ACTION_SENTINEL_HILL_TALK_5 = 6,

    // MovePoints
    POINT_CRIME_SCENE        = 0,
    POINT_SENTINEL_HILL_GATE = 1,
    POINT_DESPAWN            = 2,

    // Text
    SAY_TRANSIENT_11 = 11,
    SAY_TRANSIENT_12 = 12,
    SAY_TRANSIENT_13 = 13,
    SAY_TRANSIENT_14 = 14,
    SAY_TRANSIENT_15 = 15,
    SAY_TRANSIENT_16 = 16,
    SAY_WEST_PLAINS_DRIFTER_0 = 0,
    SAY_WEST_PLAINS_DRIFTER_1 = 1,
    SAY_WEST_PLAINS_DRIFTER_2 = 2,
    SAY_WEST_PLAINS_DRIFTER_3 = 3,
    SAY_WEST_PLAINS_DRIFTER_4 = 4,
    SAY_WEST_PLAINS_DRIFTER_5 = 5,
    SAY_SENTINEL_HILL_GUARD_0 = 0,
    SAY_SENTINEL_HILL_GUARD_1 = 1,
    SAY_SENTINEL_HILL_GUARD_2 = 2,
    SAY_SENTINEL_HILL_GUARD_3 = 3,

    // DisplayID
    DISPLAY_HOBO_CART = 32849,

    // CreatureID
    NPC_HOBO_CART                    = 42399,
    NPC_WEST_PLAINS_DRIFTER_FOLLOWER = 42400,
    NPC_SENTINEL_HILL_GUARD          = 42407
};

Position const SentinelHillGuard1Pos = { -10341.4f, 978.075f, 31.2339f };
Position const SentinelHillGuard2Pos = { -10341.3f, 981.691f, 31.4328f };

struct npc_westfall_refugee_bridge_to_sentinelhill : public ScriptedAI
{
    npc_westfall_refugee_bridge_to_sentinelhill(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        _events.ScheduleEvent(EVENT_START_MOVE, 4s);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != WAYPOINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
        case POINT_CRIME_SCENE:
            Talk(SAY_TRANSIENT_11);
            _events.ScheduleEvent(EVENT_CRIME_SCENE_DRIFTER_TALK_0, 6s);
            break;
        case POINT_SENTINEL_HILL_GATE:
        {
            std::vector<Creature*> guardList;
            Creature* guard1 = nullptr;
            Creature* guard2 = nullptr;
            me->GetCreatureListWithEntryInGrid(guardList, NPC_SENTINEL_HILL_GUARD, 8.f);
            for (Creature* guard : guardList)
            {
                if (guard->GetHomePosition().GetExactDist2d(SentinelHillGuard1Pos) < 0.1f)
                    guard1 = guard;

                if (guard->GetHomePosition().GetExactDist2d(SentinelHillGuard2Pos) < 0.1f)
                    guard2 = guard;

                if (guard1 && guard2)
                    break;
            }

            if (guard1 && guard2 && !guard1->IsInCombat() && !guard2->IsInCombat())
            {
                if (guard1->IsAIEnabled())
                {
                    guard1->AI()->DoAction(ACTION_SENTINEL_HILL_GATE_1);
                    guard1->AI()->SetGUID(me->GetGUID(), 0);
                }

                if (guard2->IsAIEnabled())
                {
                    guard2->AI()->DoAction(ACTION_SENTINEL_HILL_GATE_2);
                    guard2->AI()->SetGUID(me->GetGUID(), 0);
                }

                Creature* creature = ObjectAccessor::GetCreature(*me, _westPlainsDrifter);

                if (roll_chance_i(50))
                    _events.ScheduleEvent(EVENT_SENTINEL_HILL_TALK_14, 10s);
                else
                {
                    if (creature)
                        if (creature->IsAIEnabled())
                            creature->AI()->DoAction(ACTION_SENTINEL_HILL_TALK_3);
                }

                if (roll_chance_i(50))
                    _events.ScheduleEvent(EVENT_SENTINEL_HILL_TALK_15, 32s + 500ms);
                else
                {
                    if (creature)
                        if (creature->IsAIEnabled())
                            creature->AI()->DoAction(ACTION_SENTINEL_HILL_TALK_4);
                }

                if (roll_chance_i(50))
                    _events.ScheduleEvent(EVENT_SENTINEL_HILL_TALK_15, 38s + 500ms);
                else
                {
                    if (creature)
                        if (creature->IsAIEnabled())
                            creature->AI()->DoAction(ACTION_SENTINEL_HILL_TALK_5);
                }
            }
            else
                _events.ScheduleEvent(EVENT_CANCEL, 5min);
            break;
        }
        case POINT_DESPAWN:
            _events.ScheduleEvent(EVENT_CANCEL, 0);
            break;
        default:
            break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_MOVE:
                    me->GetMotionMaster()->MovePath(me->GetEntry() * 100, false);
                    break;
                case EVENT_CRIME_SCENE_DRIFTER_TALK_0:
                    if (Creature* creature = me->FindNearestCreature(NPC_WEST_PLAINS_DRIFTER_FOLLOWER, 5.f))
                    {
                        if (creature->IsAIEnabled())
                            creature->AI()->DoAction(ACTION_CRIME_SCENE);
                        _westPlainsDrifter = creature->GetGUID();
                    }
                    _events.ScheduleEvent(EVENT_CRIME_SCENE_TALK_12, 6s);
                    break;
                case EVENT_CRIME_SCENE_TALK_12:
                    Talk(SAY_TRANSIENT_12);
                    _events.ScheduleEvent(EVENT_CRIME_SCENE_TALK_13, 12s);
                    break;
                case EVENT_CRIME_SCENE_TALK_13:
                    Talk(SAY_TRANSIENT_13);
                    break;
                case EVENT_SENTINEL_HILL_TALK_14:
                    Talk(SAY_TRANSIENT_14);
                    break;
                case EVENT_SENTINEL_HILL_TALK_15:
                    Talk(SAY_TRANSIENT_15);
                    break;
                case EVENT_SENTINEL_HILL_TALK_16:
                    Talk(SAY_TRANSIENT_16);
                    break;
                case EVENT_CANCEL:
                    if (Creature* creature = me->FindNearestCreature(NPC_WEST_PLAINS_DRIFTER_FOLLOWER, 5.f))
                        creature->DespawnOrUnsummon();
                    me->DespawnOrUnsummon();
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _westPlainsDrifter;
};

struct npc_westfall_west_plains_drifter_walk_to_sentinel : public ScriptedAI
{
    npc_westfall_west_plains_drifter_walk_to_sentinel(Creature* creature) : ScriptedAI(creature) { }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_HOBO_CART)
            summon->SetDisplayId(DISPLAY_HOBO_CART);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CRIME_SCENE:
                Talk(SAY_WEST_PLAINS_DRIFTER_0);
                _events.ScheduleEvent(EVENT_CRIME_SCENE_DRIFTER_TALK_1, 12s);
                break;
            case ACTION_SENTINEL_HILL_TALK_3:
                _events.ScheduleEvent(EVENT_SENTINEL_HILL_TALK_3, 10s);
                break;
            case ACTION_SENTINEL_HILL_TALK_4:
                _events.ScheduleEvent(EVENT_SENTINEL_HILL_TALK_4, 32s + 500ms);
                break;
            case ACTION_SENTINEL_HILL_TALK_5:
                _events.ScheduleEvent(EVENT_SENTINEL_HILL_TALK_5, 38s + 500ms);
                break;
            default:
                return;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CRIME_SCENE_DRIFTER_TALK_1:
                    Talk(SAY_WEST_PLAINS_DRIFTER_1);
                    _events.ScheduleEvent(EVENT_CRIME_SCENE_DRIFTER_TALK_2, 11s);
                    break;
                case EVENT_CRIME_SCENE_DRIFTER_TALK_2:
                    Talk(SAY_WEST_PLAINS_DRIFTER_2);
                    break;
                case EVENT_SENTINEL_HILL_TALK_3:
                    Talk(SAY_WEST_PLAINS_DRIFTER_3);
                    break;
                case EVENT_SENTINEL_HILL_TALK_4:
                    Talk(SAY_WEST_PLAINS_DRIFTER_4);
                    break;
                case EVENT_SENTINEL_HILL_TALK_5:
                    Talk(SAY_WEST_PLAINS_DRIFTER_5);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

struct npc_westfall_sentinel_hill_guard : public ScriptedAI
{
    npc_westfall_sentinel_hill_guard(Creature* creature) : ScriptedAI(creature) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_SENTINEL_HILL_GATE_1:
                Talk(SAY_SENTINEL_HILL_GUARD_0);
                _events.ScheduleEvent(EVENT_SENTINEL_HILL_GUARD1_TALK_1, 4s);
                break;
            case ACTION_SENTINEL_HILL_GATE_2:
                _events.ScheduleEvent(EVENT_SENTINEL_HILL_GUARD2_TALK_2, 17s);
                break;
            default:
                return;
        }
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _transientGuid = guid;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SENTINEL_HILL_GUARD1_TALK_1:
                    Talk(SAY_SENTINEL_HILL_GUARD_1);
                    break;
                case EVENT_SENTINEL_HILL_GUARD2_TALK_2:
                    Talk(SAY_SENTINEL_HILL_GUARD_2);
                    _events.ScheduleEvent(EVENT_SENTINEL_HILL_GUARD2_TALK_3, 6s);
                    break;
                case EVENT_SENTINEL_HILL_GUARD2_TALK_3:
                    Talk(SAY_SENTINEL_HILL_GUARD_3);
                    break;
                default:
                    break;
            }
        }

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    ObjectGuid _transientGuid;
};

enum ThugText
{
    SAY_THUG_0 = 0,
    SAY_THUG_1 = 1,
    SAY_THUG_2 = 2,
    SAY_THUG_3 = 3,
    SAY_THUG_4 = 4,
    SAY_THUG_5 = 5,
    SAY_THUG_6 = 6,
    SAY_WARNING = 0
};

enum ThugEvent
{
    EVENT_SUMMON_THUGS = 1,
    EVENT_THUG1_SAY_0  = 2,
    EVENT_THUG2_SAY_1  = 3,
    EVENT_THUG2_SAY_2  = 4,
    EVENT_THUG3_SAY_3  = 5,
    EVENT_THUG1_SAY_4  = 6,
    EVENT_THUG1_SAY_5  = 7,
    EVENT_THUG1_SAY_6  = 8,
    EVENT_THUG_CREDIT  = 9,
    EVENT_THUG_RESET   = 10,
    EVENT_THUG_SHOOT_1 = 11,
    EVENT_THUG_SHOOT_2 = 12,
    EVENT_THUG_SCREAM  = 13,
    EVENT_THUG_WARNING = 14
};

enum ThugAction
{
    ACTION_THUG_RESET        = 1
};

enum ThugData
{
    DATA_THUG_DEATH = 1
};

enum ThugMisc
{
    OBJECT_SOUND_SHOOTING = 15071,
    OBJECT_SOUND_SCREAM   = 17852
};

class at_westfall_two_shoed_lou_thugs : public AreaTriggerScript
{
public:
    at_westfall_two_shoed_lou_thugs() : AreaTriggerScript("at_westfall_two_shoed_lou_thugs") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*at*/) override
    {
        if (player->IsAlive())
            if (player->GetQuestStatus(QUEST_LOUS_PARTING_THOUGHTS) == QUEST_STATUS_INCOMPLETE)
                if (Creature* lousPartingThoughtsTrigger = player->FindNearestCreature(MPC_LOUS_PARTING_THOUGHTS_TRIGGER, 50.0f, true))
                    if (lousPartingThoughtsTrigger->IsAIEnabled())
                        lousPartingThoughtsTrigger->AI()->SetGUID(player->GetGUID());

        return true;
    }
};

struct npc_westfall_thug : public ScriptedAI
{
    npc_westfall_thug(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        ScriptedAI::Reset();
        _events.Reset();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (Unit* summon = me->ToTempSummon()->GetSummoner())
            if (Creature* creature = summon->ToCreature())
                if (creature->IsAIEnabled())
                    creature->AI()->DoAction(ACTION_THUG_RESET);

        me->DespawnOrUnsummon();
    }

    void JustDied(Unit* /*who*/) override
    {
        if (Unit* summon = me->ToTempSummon()->GetSummoner())
            if (Creature* creature = summon->ToCreature())
                if (creature->IsAIEnabled())
                    creature->AI()->SetData(0, DATA_THUG_DEATH);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

Position const ThugPos[4] =
{
    { -9859.36f, 1332.42f, 41.9859f, 2.49582f  },
    { -9862.52f, 1332.08f, 41.9859f, 0.855211f },
    { -9863.49f, 1335.49f, 41.9859f, 5.63741f  },
    { -9860.43f, 1335.46f, 41.9859f, 4.11898f  },
};

struct npc_westfall_lous_parting_thoughts_trigger : public ScriptedAI
{
    npc_westfall_lous_parting_thoughts_trigger(Creature* creature) : ScriptedAI(creature), _summons(), _thugDeathCount(0) { }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (_eventInvokerGUID || _resetting)
            return;

        _eventInvokerGUID = guid;

        _events.ScheduleEvent(EVENT_THUG1_SAY_0, 0s);
    }

    void SetData(uint32 /*type*/, uint32 data) override
    {
        if (data == DATA_THUG_DEATH)
        {
            _thugDeathCount++;

            if (_thugDeathCount == _summons.size())
            {
                _resetting = true;
                _events.ScheduleEvent(EVENT_THUG_CREDIT, 0s);
                _events.RescheduleEvent(EVENT_SUMMON_THUGS, 60s);
            }
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_THUG_RESET:
                // One evading thug resets the whole group. A separate
                // respawn timer per thug would duplicate the next wave.
                if (!_resetting)
                {
                    _resetting = true;
                    _events.ScheduleEvent(EVENT_THUG_RESET, 0s);
                }
                break;
        }
    }

    void JustAppeared() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SUMMON_THUGS, 0s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_eventInvokerGUID && !_resetting)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
            if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 75.0f) ||
                player->GetQuestStatus(QUEST_LOUS_PARTING_THOUGHTS) != QUEST_STATUS_INCOMPLETE)
                DoAction(ACTION_THUG_RESET);
        }

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_THUG_RESET:
                    _events.Reset();
                    _eventInvokerGUID.Clear();
                    for (ObjectGuid const& guid : _summons)
                        if (Creature* thug = ObjectAccessor::GetCreature(*me, guid))
                            thug->DespawnOrUnsummon();
                    _events.ScheduleEvent(EVENT_SUMMON_THUGS, 5s);
                    break;
                case EVENT_SUMMON_THUGS:
                    _resetting = false;
                    for (size_t i = 0; i < _summons.size(); ++i)
                    {
                        if (Creature* thug = me->SummonCreature(NPC_THUG, ThugPos[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60s))
                            _summons[i] = thug->GetGUID();
                        else
                            DoAction(ACTION_THUG_RESET);
                    }
                    _eventInvokerGUID = ObjectGuid::Empty;
                    _thugDeathCount = 0;
                    break;
                case EVENT_THUG1_SAY_0:
                {
                    Creature* thug1 = ObjectAccessor::GetCreature(*me, _summons[0]);
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker && thug1)
                        if (thug1->IsAIEnabled())
                            thug1->AI()->Talk(SAY_THUG_0, invoker);
                    _events.ScheduleEvent(EVENT_THUG2_SAY_1, 5s);
                    break;
                }
                case EVENT_THUG2_SAY_1:
                {
                    Creature* thug2 = ObjectAccessor::GetCreature(*me, _summons[1]);
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker && thug2)
                        if (thug2->IsAIEnabled())
                            thug2->AI()->Talk(SAY_THUG_1, invoker);
                    _events.ScheduleEvent(EVENT_THUG2_SAY_2, 5s);
                    break;
                }
                case EVENT_THUG2_SAY_2:
                {
                    Creature* thug2 = ObjectAccessor::GetCreature(*me, _summons[1]);
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker && thug2)
                        if (thug2->IsAIEnabled())
                            thug2->AI()->Talk(SAY_THUG_2, invoker);
                    _events.ScheduleEvent(EVENT_THUG3_SAY_3, 8s + 500ms);
                    break;
                }
                case EVENT_THUG3_SAY_3:
                {
                    Creature* thug3 = ObjectAccessor::GetCreature(*me, _summons[2]);
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker && thug3)
                        if (thug3->IsAIEnabled())
                            thug3->AI()->Talk(SAY_THUG_3, invoker);
                    _events.ScheduleEvent(EVENT_THUG1_SAY_4, 5s);
                    break;
                }
                case EVENT_THUG1_SAY_4:
                {
                    Creature* thug1 = ObjectAccessor::GetCreature(*me, _summons[0]);
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker && thug1)
                    {
                        if (thug1->IsAIEnabled())
                            thug1->AI()->Talk(SAY_THUG_4, invoker);

                        for (ObjectGuid const& guid : _summons)
                            if (Creature* thug = ObjectAccessor::GetCreature(*me, guid))
                                thug->SetFacingToObject(invoker);
                    }

                    _events.ScheduleEvent(EVENT_THUG1_SAY_5, 8s + 500ms);
                    break;
                }
                case EVENT_THUG1_SAY_5:
                {
                    Creature* thug1 = ObjectAccessor::GetCreature(*me, _summons[0]);
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker && thug1)
                        if (thug1->IsAIEnabled())
                            thug1->AI()->Talk(SAY_THUG_5, invoker);


                    _events.ScheduleEvent(EVENT_THUG1_SAY_6, 5s);
                    break;
                }
                case EVENT_THUG1_SAY_6:
                {
                    Creature* thug1 = ObjectAccessor::GetCreature(*me, _summons[0]);
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker && thug1)
                    {
                        if (thug1->IsAIEnabled())
                            thug1->AI()->Talk(SAY_THUG_6, invoker);

                        for (ObjectGuid const& guid : _summons)
                            if (Creature* thug = ObjectAccessor::GetCreature(*me, guid))
                            {
                                thug->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                                if (thug->IsAIEnabled())
                                    thug->AI()->AttackStart(invoker);
                            }
                    }
                    break;
                }
                case EVENT_THUG_CREDIT:
                {
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker)
                    {
                        invoker->CastSpell(invoker, SPELL_HOBO_INFORMATION, TriggerCastFlags(TRIGGERED_FULL_MASK));

                        if (Group* group = invoker->GetGroup())
                        {
                            for (GroupReference* itr = group->GetFirstMember(); itr != nullptr; itr = itr->next())
                            {
                                Player* groupMember = itr->GetSource();
                                if (groupMember && groupMember->IsInMap(invoker) && groupMember->GetQuestStatus(QUEST_LOUS_PARTING_THOUGHTS) == QUEST_STATUS_INCOMPLETE && groupMember->GetDistance(me) <= 75.f)
                                {
                                    groupMember->CastSpell(groupMember, SPELL_HOBO_INFORMATION, TriggerCastFlags(TRIGGERED_FULL_MASK));
                                }
                            }
                        }
                    }
                    _events.ScheduleEvent(EVENT_THUG_SHOOT_1, 1s + 500ms);
                    break;
                }
                case EVENT_THUG_SHOOT_1:
                {
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker)
                        me->PlayDistanceSound(OBJECT_SOUND_SHOOTING, invoker);

                    _events.ScheduleEvent(EVENT_THUG_SHOOT_2, 1s + 200ms);
                    break;
                }
                case EVENT_THUG_SHOOT_2:
                {
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker)
                        me->PlayDistanceSound(OBJECT_SOUND_SHOOTING, invoker);

                    _events.ScheduleEvent(EVENT_THUG_SCREAM, 1s + 200ms);
                    break;
                }
                case EVENT_THUG_SCREAM:
                {
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker)
                        me->PlayDistanceSound(OBJECT_SOUND_SCREAM, invoker);

                    _events.ScheduleEvent(EVENT_THUG_WARNING, 2s + 500ms);
                    break;
                }
                case EVENT_THUG_WARNING:
                {
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker)
                        Talk(SAY_WARNING, invoker);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _eventInvokerGUID;
    std::array<ObjectGuid, 4> _summons;
    uint32 _thugDeathCount;
    bool _resetting = true;
};

enum SmallTimeEvent
{
    EVENT_TALK_0 = 1,
    EVENT_TALK_1 = 2,
    EVENT_RESET  = 3
};

enum SmallTimeSay
{
    SAY_SMALL_TIME_0 = 0,
    SAY_SMALL_TIME_1 = 1
};

class at_westfall_small_time_hustler : public AreaTriggerScript
{
public:
    at_westfall_small_time_hustler() : AreaTriggerScript("at_westfall_small_time_hustler") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*at*/) override
    {
        if (player->IsAlive())
            if (Creature* lousPartingThoughtsTrigger = player->FindNearestCreature(NPC_SMALL_TIME_HUSTLER, 10.0f, true))
                if (lousPartingThoughtsTrigger->IsAIEnabled())
                    lousPartingThoughtsTrigger->AI()->SetGUID(player->GetGUID());

        return true;
    }
};

struct npc_westfall_small_time_hustler : public ScriptedAI
{
    npc_westfall_small_time_hustler(Creature* creature) : ScriptedAI(creature) { }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (!_eventInvokerGUID.IsEmpty())
            return;

        _eventInvokerGUID = guid;

        _events.ScheduleEvent(EVENT_TALK_0, 0s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_0:
                {
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker)
                    {
                        me->SetFacingToObject(invoker);
                        Talk(SAY_SMALL_TIME_0, invoker);
                        _events.ScheduleEvent(EVENT_TALK_1, 4s);
                    }
                    break;
                }
                case EVENT_TALK_1:
                {
                    Player* invoker = ObjectAccessor::GetPlayer(*me, _eventInvokerGUID);
                    if (invoker)
                    {
                        Talk(SAY_SMALL_TIME_1, invoker);
                        _events.ScheduleEvent(EVENT_RESET, 60s);
                    }
                    break;
                }
                case EVENT_RESET:
                {
                    _eventInvokerGUID = ObjectGuid::Empty;
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _eventInvokerGUID;
};

enum WestFallStewNpc
{
    NPC_WESTFALL_STEW = 42617
};

enum WestFallStewSpell
{
    SPELL_FULL_BELLY     = 79451,
    SPELL_COSMETIC_SLEEP = 78677
};

enum WestFallStewEvent
{
    EVENT_MOVE_TO_STEW = 1,
    EVENT_RETURN_TO_HOME
};

enum WestFallText
{
    SAY_NPC_HOMELESS_STORMWIND_CITIZEN_1 = 11,
    SAY_NPC_HOMELESS_STORMWIND_CITIZEN_2 = 12,
    SAY_NPC_TRANSIENT                    = 17,
    SAY_NPC_WEST_PLAINS_DRIFTER          = 11,
    SAY_NPC_WEST_PLAINS_DRIFTER_FOLLOWER = 6     
};

struct npc_westfall_westfall_stew : public ScriptedAI
{
    npc_westfall_westfall_stew(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (!summoner || !summoner->IsPlayer() || summoner->ToPlayer()->GetQuestStatus(QUEST_FEEDING_THE_HUNGRY) != QUEST_STATUS_INCOMPLETE)
            return;

        std::vector<Creature*> homelessCitizens;
        me->GetCreatureListWithEntryInGrid(homelessCitizens, NPC_HOMELESS_STORMWIND_CITIZEN_1, 8.f);
        me->GetCreatureListWithEntryInGrid(homelessCitizens, NPC_HOMELESS_STORMWIND_CITIZEN_2, 8.f);
        me->GetCreatureListWithEntryInGrid(homelessCitizens, NPC_TRANSIENT, 8.f);
        me->GetCreatureListWithEntryInGrid(homelessCitizens, NPC_WEST_PLAINS_DRIFTER, 8.f);
        me->GetCreatureListWithEntryInGrid(homelessCitizens, NPC_WEST_PLAINS_DRIFTER_FOLLOWER, 8.f);
        for (Creature* homelessCitizen : homelessCitizens)
        {
            if (homelessCitizen->IsAIEnabled())
                homelessCitizen->AI()->SetGUID(me->GetGUID());
        }
    }
};

struct npc_westfall_homless_stormwind_citizen : public ScriptedAI
{
    explicit npc_westfall_homless_stormwind_citizen(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _stew.Clear();
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (_stew || !me->IsAlive() || me->IsInCombat() || me->HasAura(SPELL_FULL_BELLY))
            return;

        _stew = guid;
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->RemoveAurasDueToSpell(SPELL_COSMETIC_SLEEP);
        _events.ScheduleEvent(EVENT_MOVE_TO_STEW, 2s);
        // Release the reservation even if movement to the bowl is interrupted.
        _events.ScheduleEvent(EVENT_RETURN_TO_HOME, 20s);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || pointId != EVENT_MOVE_TO_STEW || !_stew)
            return;

        Creature* bowl = ObjectAccessor::GetCreature(*me, _stew);
        _stew.Clear();
        _events.RescheduleEvent(EVENT_RETURN_TO_HOME, 5500ms);
        if (!bowl || !bowl->IsSummon() || !me->IsWithinDistInMap(bowl, 4.0f))
            return;

        me->CastSpell(me, SPELL_FULL_BELLY, true);
        if (Unit* summoner = bowl->ToTempSummon()->GetSummoner())
            if (Player* player = summoner->ToPlayer())
                if (player->GetQuestStatus(QUEST_FEEDING_THE_HUNGRY) == QUEST_STATUS_INCOMPLETE)
                    player->KilledMonsterCredit(NPC_WESTFALL_STEW);

        if (roll_chance_i(50))
        {
            switch (me->GetEntry())
            {
                case NPC_HOMELESS_STORMWIND_CITIZEN_1:
                    Talk(SAY_NPC_HOMELESS_STORMWIND_CITIZEN_1, bowl);
                    break;
                case NPC_HOMELESS_STORMWIND_CITIZEN_2:
                    Talk(SAY_NPC_HOMELESS_STORMWIND_CITIZEN_2, bowl);
                    break;
                case NPC_TRANSIENT:
                    Talk(SAY_NPC_TRANSIENT, bowl);
                    break;
                case NPC_WEST_PLAINS_DRIFTER:
                    Talk(SAY_NPC_WEST_PLAINS_DRIFTER, bowl);
                    break;
                case NPC_WEST_PLAINS_DRIFTER_FOLLOWER:
                    Talk(SAY_NPC_WEST_PLAINS_DRIFTER_FOLLOWER, bowl);
                    break;
                default:
                    break;
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_MOVE_TO_STEW)
            {
                if (Creature* bowl = ObjectAccessor::GetCreature(*me, _stew))
                {
                    float x, y, z;
                    bowl->GetContactPoint(me, x, y, z, 0.2f);
                    me->GetMotionMaster()->MovePoint(EVENT_MOVE_TO_STEW, x, y, z);
                    continue;
                }
            }

            Reset();
            if (!me->IsInCombat())
                me->GetMotionMaster()->MoveTargetedHome();
        }

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    ObjectGuid _stew;
};

struct npc_westfall_west_plains_drifter : public npc_westfall_homless_stormwind_citizen
{
    using npc_westfall_homless_stormwind_citizen::npc_westfall_homless_stormwind_citizen;

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_HOBO_CART)
            summon->SetDisplayId(DISPLAY_HOBO_CART);
    }
};

// Each scene belongs to the quest holder. Look the player up again between
// lines, including when they leave the map or abandon the quest.
struct WestfallScene : public PassiveAI
{
    WestfallScene(Creature* creature, uint32 quest) : PassiveAI(creature), _actors(creature), _quest(quest) { }

    static void PrepareActor(Creature* actor)
    {
        actor->SetReactState(REACT_PASSIVE);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE);
        actor->SetUInt32Value(UNIT_NPC_FLAGS, 0);
    }

    void IsSummonedBy(Unit* summoner) override
    {
        if (summoner && summoner->IsPlayer())
            _player = summoner->GetGUID();

        PrepareActor(me);
        me->setActive(true);
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _player);
        if (player && player->IsAlive() && player->GetQuestStatus(_quest) == QUEST_STATUS_INCOMPLETE && InScene(player))
        {
            if (!_step && !ReadyToStart(player))
                return;

            if (_delay > Milliseconds(diff))
            {
                _delay -= Milliseconds(diff);
                return;
            }

            _delay = Next(player, _step++);
            if (_delay > 0ms)
                return;
        }

        Finish(player);
        _actors.DespawnAll();
        me->DespawnOrUnsummon();
    }

    virtual bool InScene(Player* player) const { return me->IsWithinDistInMap(player, 45.0f); }
    virtual bool ReadyToStart(Player* /*player*/) const { return true; }
    virtual Milliseconds Next(Player* player, uint8 step) = 0;
    virtual void Finish(Player* player) = 0;

    Creature* Spawn(uint32 entry, Position const& position)
    {
        TempSummon* actor = me->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN, 150s, 0, _player);
        if (actor)
        {
            PrepareActor(actor);
            _actors.Summon(actor);
        }
        return actor;
    }

    Creature* Actor(uint32 entry) const
    {
        for (ObjectGuid const& guid : _actors)
            if (guid.GetEntry() == entry)
                return ObjectAccessor::GetCreature(*me, guid);

        return nullptr;
    }

    void Speak(uint32 entry, uint8 line, Player* player)
    {
        if (Creature* actor = Actor(entry))
            actor->AI()->Talk(line, player);
    }

    SummonList _actors;

private:
    ObjectGuid _player;
    uint32 const _quest;
    Milliseconds _delay = 500ms;
    uint8 _step = 0;
};

enum MoonbrookRally
{
    SPELL_SUMMON_SHADOWY_FIGURE = 79551,
    SPELL_BANNER_OF_THE_BROTHERHOOD = 79553
};

class at_westfall_moonbrook_rally : public AreaTriggerScript
{
public:
    at_westfall_moonbrook_rally() : AreaTriggerScript("at_westfall_moonbrook_rally") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        if (player->IsAlive() && player->GetQuestStatus(QUEST_THE_DAWNING_OF_A_NEW_DAY) == QUEST_STATUS_INCOMPLETE
            && !player->HasAura(SPELL_SUMMON_SHADOWY_FIGURE))
            player->CastSpell(player, SPELL_SUMMON_SHADOWY_FIGURE, true);

        return true;
    }
};

struct npc_westfall_moonbrook_rally : public WestfallScene
{
    npc_westfall_moonbrook_rally(Creature* creature) : WestfallScene(creature, QUEST_THE_DAWNING_OF_A_NEW_DAY) { }

    Milliseconds Next(Player* player, uint8 step) override
    {
        if (step <= 8)
        {
            Talk(step, player);
            return step == 5 ? 9s : 6s;
        }

        if (step == 9)
        {
            DoCastSelf(SPELL_BANNER_OF_THE_BROTHERHOOD, true);
            std::list<Creature*> crowd;
            for (uint32 entry : { NPC_HOMELESS_STORMWIND_CITIZEN_1, NPC_HOMELESS_STORMWIND_CITIZEN_2,
                NPC_WEST_PLAINS_DRIFTER, NPC_TRANSIENT, NPC_SMALL_TIME_HUSTLER })
                me->GetCreatureListWithEntryInGrid(crowd, entry, 25.0f);

            for (Creature* spectator : crowd)
                if (spectator->IsAlive() && !spectator->IsInCombat())
                    spectator->HandleEmoteCommand(EMOTE_ONESHOT_CHEER);

            return 4s;
        }

        player->KilledMonsterCredit(me->GetEntry());
        return 0ms;
    }

    void Finish(Player* player) override
    {
        if (player)
            player->RemoveAurasDueToSpell(SPELL_SUMMON_SHADOWY_FIGURE);
    }
};

enum VisionOfThePast
{
    NPC_VISION_CAMERA     = 42693,
    NPC_EDWIN_VANCLEEF    = 42697,
    NPC_DEFIAS_BLACKGUARD = 42698,
    NPC_ALLIANCE_WARRIOR  = 42699,
    NPC_ALLIANCE_ROGUE    = 42700,
    NPC_ALLIANCE_HUNTER   = 42701,
    NPC_ALLIANCE_MAGE     = 42702,
    NPC_ALLIANCE_PRIEST   = 42703,
    NPC_YOUNG_VANESSA     = 42371,

    SPELL_VISION_OF_THE_PAST = 79587,
    SPELL_VISION_CREDIT      = 79620,
    SPELL_BIND_SIGHT         = 6277
};

class spell_westfall_incense_burner : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VISION_OF_THE_PAST, SPELL_BIND_SIGHT, SPELL_VISION_CREDIT });
    }

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetMapId() != 36 || player->GetQuestStatus(QUEST_A_VISION_OF_THE_PAST) != QUEST_STATUS_INCOMPLETE
            || player->GetViewpoint() || player->GetVehicle() || player->IsInCombat())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void ShowVision(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetViewpoint())
            return;

        // Keep the character at the entrance. Use the screen and phase effects
        // of the ride aura without boarding a vehicle in the live encounter.
        Position const cameraPos = { -61.2f, -811.0f, 44.2f, 4.48f };
        player->GetMap()->LoadGrid(cameraPos.GetPositionX(), cameraPos.GetPositionY());
        if (!player->AddAura(sSpellMgr->GetSpellInfo(SPELL_VISION_OF_THE_PAST), (1 << EFFECT_1) | (1 << EFFECT_2), player))
            return;

        if (Creature* camera = player->SummonCreature(NPC_VISION_CAMERA, cameraPos, TEMPSUMMON_TIMED_DESPAWN, 120s, 0, player->GetGUID()))
        {
            camera->SetDisplayId(11686);
            if (player->AddAura(sSpellMgr->GetSpellInfo(SPELL_BIND_SIGHT), 1 << EFFECT_0, camera))
                return;

            camera->DespawnOrUnsummon();
        }

        player->RemoveAurasDueToSpell(SPELL_VISION_OF_THE_PAST);
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_westfall_incense_burner::CheckCast);
        OnEffectHit.Register(&spell_westfall_incense_burner::ShowVision, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

// Player::RemoveFromWorld stops bind sight before removing the player from
// the map. At the camera's next update the viewer may already be in Westfall.
class spell_westfall_vision_bind_sight : public AuraScript
{
    bool Load() override
    {
        return GetUnitOwner() && GetUnitOwner()->GetEntry() == NPC_VISION_CAMERA;
    }

    void OnRemove(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* viewer = GetCaster())
            if (viewer->GetGUID() == GetTarget()->GetPrivateObjectOwner())
                viewer->RemoveAurasDueToSpell(SPELL_VISION_OF_THE_PAST);
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_westfall_vision_bind_sight::OnRemove, EFFECT_0, SPELL_AURA_BIND_SIGHT, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_westfall_vision : public WestfallScene
{
    npc_westfall_vision(Creature* creature) : WestfallScene(creature, QUEST_A_VISION_OF_THE_PAST) { }

    bool InScene(Player* player) const override
    {
        return player->GetViewpoint() == me && player->HasAura(SPELL_VISION_OF_THE_PAST);
    }

    // The battle is a memory. Keep combat, loot, threat and boss states out of the dungeon.
    void Fight()
    {
        for (ObjectGuid const& guid : _actors)
            if (Creature* actor = ObjectAccessor::GetCreature(*me, guid))
            {
                if (actor->GetStandState() == UNIT_STAND_STATE_DEAD)
                    continue;

                switch (actor->GetEntry())
                {
                    case NPC_ALLIANCE_MAGE:
                    case NPC_ALLIANCE_PRIEST:
                        actor->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
                        break;
                    case NPC_ALLIANCE_HUNTER:
                        actor->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_BOW);
                        break;
                    default:
                        actor->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
                        break;
                }
            }
    }

    Milliseconds Next(Player* player, uint8 step) override
    {
        switch (step)
        {
            case 0:
                Spawn(NPC_EDWIN_VANCLEEF, { -64.2f, -823.0f, 41.2f, 1.4f });
                Spawn(NPC_ALLIANCE_WARRIOR, { -64.0f, -818.1f, 41.2f, 4.7f });
                Spawn(NPC_ALLIANCE_ROGUE, { -66.1f, -818.0f, 41.2f, 5.1f });
                Spawn(NPC_ALLIANCE_HUNTER, { -60.4f, -817.6f, 41.2f, 4.1f });
                Spawn(NPC_ALLIANCE_MAGE, { -67.0f, -816.4f, 41.2f, 5.1f });
                Spawn(NPC_ALLIANCE_PRIEST, { -62.3f, -816.5f, 41.2f, 4.4f });
                return 2s;
            case 1:
                Speak(NPC_ALLIANCE_WARRIOR, 0, player);
                return 5s;
            case 2:
                Speak(NPC_ALLIANCE_WARRIOR, 1, player);
                return 4s;
            case 3:
                Speak(NPC_EDWIN_VANCLEEF, 0, player);
                if (Creature* warrior = Actor(NPC_ALLIANCE_WARRIOR))
                    warrior->GetMotionMaster()->MovePoint(0, -64.0f, -821.4f, 41.2f, false);
                if (Creature* rogue = Actor(NPC_ALLIANCE_ROGUE))
                    rogue->GetMotionMaster()->MovePoint(0, -65.5f, -822.5f, 41.2f, false);
                return 1s;
            case 5:
                Speak(NPC_EDWIN_VANCLEEF, 1, player);
                break;
            case 7:
                Speak(NPC_EDWIN_VANCLEEF, 2, player);
                Spawn(NPC_DEFIAS_BLACKGUARD, { -66.7f, -822.0f, 41.2f, 6.0f });
                Spawn(NPC_DEFIAS_BLACKGUARD, { -62.4f, -821.6f, 41.2f, 3.1f });
                break;
            case 10:
                for (ObjectGuid const& guid : _actors)
                    if (guid.GetEntry() == NPC_DEFIAS_BLACKGUARD)
                        if (Creature* guard = ObjectAccessor::GetCreature(*me, guid))
                            guard->SetStandState(UNIT_STAND_STATE_DEAD);
                Speak(NPC_EDWIN_VANCLEEF, 3, player);
                break;
            case 13:
                Speak(NPC_EDWIN_VANCLEEF, 4, player);
                break;
            case 15:
                if (Creature* edwin = Actor(NPC_EDWIN_VANCLEEF))
                    edwin->SetStandState(UNIT_STAND_STATE_DEAD);
                return 2s;
            case 16:
                Speak(NPC_ALLIANCE_WARRIOR, 2, player);
                return 4s;
            case 17:
                Speak(NPC_ALLIANCE_WARRIOR, 3, player);
                return 5s;
            case 18:
                for (uint32 entry = NPC_ALLIANCE_WARRIOR; entry <= NPC_ALLIANCE_PRIEST; ++entry)
                    if (Creature* ally = Actor(entry))
                    {
                        ally->GetMotionMaster()->MovePoint(0, -61.5f, -811.0f, 41.2f, false);
                        ally->DespawnOrUnsummon(2s);
                    }
                return 3s;
            case 19:
                if (Creature* child = Spawn(NPC_YOUNG_VANESSA, { -65.5f, -829.3f, 41.2f, 1.4f }))
                    child->GetMotionMaster()->MovePoint(0, -64.0f, -824.2f, 41.2f, false);
                return 2s;
            case 20:
                Speak(NPC_YOUNG_VANESSA, 0, player);
                if (Creature* child = Actor(NPC_YOUNG_VANESSA))
                    child->HandleEmoteCommand(EMOTE_ONESHOT_CRY);
                return 5s;
            case 21:
                player->CastSpell(player, SPELL_VISION_CREDIT, true);
                return 0ms;
            default:
                break;
        }

        Fight();
        return 2s;
    }

    void Finish(Player* /*player*/) override
    {
        me->RemoveAurasDueToSpell(SPELL_BIND_SIGHT);
    }
};

enum RiseOfTheBrotherhood
{
    NPC_HORATIO_LAINE         = 42744,
    NPC_INVESTIGATOR          = 42745,
    NPC_RIPSNARL              = 42748,
    NPC_HOPE_SALDEAN          = 42749,
    NPC_DANUVIN               = 42751,
    NPC_GALIAAN               = 42752,
    NPC_HELIX                 = 42753,
    NPC_LUMBERING_OAF         = 42754,
    NPC_GLUBTOK               = 42755,
    NPC_BLACKGUARD            = 42769,
    NPC_SENTINEL_FIRE_TRIGGER = 42793,

    SPELL_SUMMON_GRYAN        = 79663,
    SPELL_SUMMON_HORATIO      = 79664,
    SPELL_SUMMON_HOPE         = 79665,
    SPELL_SUMMON_INVESTIGATOR_1 = 79666,
    SPELL_SUMMON_INVESTIGATOR_2 = 79667,
    SPELL_SUMMON_DANUVIN      = 79668,
    SPELL_SUMMON_GALIAAN      = 79669,
    SPELL_SUMMON_RIPSNARL     = 79670,
    SPELL_SPAWN_SMOKE         = 79705,
    SPELL_VANESSA_TRANSFORM   = 79709,
    SPELL_TIED_UP             = 79724,
    SPELL_RIPSNARL_TRANSFORM  = 79745,
    SPELL_ADMIRALS_HAT        = 79750,
    SPELL_SUMMON_GLUBTOK      = 79762,
    SPELL_SUMMON_HELIX        = 79763,
    SPELL_TOSS_TORCH          = 79778,
    SPELL_SENTINEL_HILL_SKYBOX = 80005
};

class spell_westfall_summon_gryan : public AuraScript
{
    void OnRemove(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        // The area aura expires on completion, abandonment or leaving Sentinel Hill.
        GetTarget()->RemoveAurasDueToSpell(SPELL_TIED_UP);
        PhasingHandler::OnConditionChange(GetTarget());
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_westfall_summon_gryan::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};
struct npc_westfall_rise_of_the_brotherhood : public WestfallScene
{
    npc_westfall_rise_of_the_brotherhood(Creature* creature) : WestfallScene(creature, QUEST_RISE_OF_THE_BROTHERHOOD) { }

    void IsSummonedBy(Unit* summoner) override
    {
        WestfallScene::IsSummonedBy(summoner);
        // The area spell can fire during quest acceptance, before the status hook.
        if (summoner)
        {
            PhasingHandler::OnConditionChange(summoner);
            PhasingHandler::InheritPhaseShift(me, summoner);
        }
    }

    bool InScene(Player* player) const override
    {
        return player->HasAura(SPELL_SUMMON_GRYAN) && player->GetAreaId() == 108;
    }

    // On re-entry the player can still be at the edge of the subzone.
    bool ReadyToStart(Player* player) const override
    {
        return me->IsWithinDistInMap(player, 30.0f);
    }

    // Use the original summon entries and positions, but keep all of the
    // temporary actors on the marshal's despawn list for interrupted scenes.
    Creature* SpawnFromSpell(uint32 spellId)
    {
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId);
        SpellTargetPosition const* pos = sSpellMgr->GetSpellTargetPosition(spellId, EFFECT_0);
        if (!spell || !pos || pos->target_mapId != me->GetMapId())
            return nullptr;

        return Spawn(spell->Effects[EFFECT_0].MiscValue, { pos->target_X, pos->target_Y, pos->target_Z, pos->target_Orientation });
    }

    Milliseconds Next(Player* player, uint8 step) override
    {
        switch (step)
        {
            case 0:
                SpawnFromSpell(SPELL_SUMMON_HORATIO);
                SpawnFromSpell(SPELL_SUMMON_HOPE);
                SpawnFromSpell(SPELL_SUMMON_INVESTIGATOR_1);
                SpawnFromSpell(SPELL_SUMMON_INVESTIGATOR_2);
                SpawnFromSpell(SPELL_SUMMON_DANUVIN);
                SpawnFromSpell(SPELL_SUMMON_GALIAAN);
                SpawnFromSpell(SPELL_SUMMON_RIPSNARL);
                me->SetFacingToObject(player);
                Talk(0, player);
                return 3s;
            case 1:
                if (Creature* hope = Actor(NPC_HOPE_SALDEAN))
                {
                    me->SetFacingToObject(hope);
                    hope->SetWalk(true);
                    hope->GetMotionMaster()->MovePoint(0, -10506.9f, 1040.7f, 60.6f, false);
                }
                return 9s;
            case 2:
                Speak(NPC_HOPE_SALDEAN, 0, player);
                return 3s;
            case 3:
                Talk(1, player);
                return 2s;
            case 4:
                Speak(NPC_HOPE_SALDEAN, 1, player);
                return 7s;
            case 5:
                Speak(NPC_HOPE_SALDEAN, 2, player);
                return 9s;
            case 6:
                if (Creature* hope = Actor(NPC_HOPE_SALDEAN))
                    hope->CastSpell(hope, SPELL_VANESSA_TRANSFORM, true);
                return 2s;
            case 7:
                Speak(NPC_HOPE_SALDEAN, 3, player);
                for (Position const& pos : GuardPositions)
                    if (Creature* guard = Spawn(NPC_BLACKGUARD, pos))
                        guard->CastSpell(guard, SPELL_SPAWN_SMOKE, true);
                return 4s;
            case 8:
                Speak(NPC_HOPE_SALDEAN, 4, player);
                DoCastSelf(SPELL_TIED_UP, true);
                player->CastSpell(player, SPELL_TIED_UP, true);
                for (ObjectGuid const& guid : _actors)
                    if (guid.GetEntry() == NPC_HORATIO_LAINE || guid.GetEntry() == NPC_INVESTIGATOR ||
                        guid.GetEntry() == NPC_DANUVIN || guid.GetEntry() == NPC_GALIAAN)
                        if (Creature* defender = ObjectAccessor::GetCreature(*me, guid))
                            defender->CastSpell(defender, SPELL_TIED_UP, true);
                return 3s;
            case 9:
                Speak(NPC_HOPE_SALDEAN, 5, player);
                if (Creature* ripsnarl = Actor(NPC_RIPSNARL))
                {
                    ripsnarl->CastSpell(ripsnarl, SPELL_RIPSNARL_TRANSFORM, true);
                    ripsnarl->CastSpell(ripsnarl, SPELL_ADMIRALS_HAT, true);
                }
                return 3s;
            case 10:
                Speak(NPC_RIPSNARL, 0, player);
                if (Creature* glubtok = SpawnFromSpell(SPELL_SUMMON_GLUBTOK))
                    glubtok->GetMotionMaster()->MovePoint(0, -10502.0f, 1047.0f, 60.6f, false);
                if (Creature* helix = SpawnFromSpell(SPELL_SUMMON_HELIX))
                {
                    if (Creature* oaf = Spawn(NPC_LUMBERING_OAF, helix->GetPosition()))
                        oaf->GetMotionMaster()->MovePoint(0, -10501.0f, 1044.0f, 60.6f, false);
                    helix->GetMotionMaster()->MovePoint(0, -10502.5f, 1044.5f, 60.6f, false);
                }
                return 4s;
            case 11:
                if (Creature* hope = Actor(NPC_HOPE_SALDEAN))
                    hope->SetFacingToObject(player);
                Speak(NPC_HOPE_SALDEAN, 6, player);
                return 10s;
            case 12:
                Speak(NPC_HORATIO_LAINE, 0, player);
                return 3s;
            case 13:
                Speak(NPC_HORATIO_LAINE, 1, player);
                return 4s;
            case 14:
                Speak(NPC_HOPE_SALDEAN, 7, player);
                return 10s;
            case 15:
                Speak(NPC_HOPE_SALDEAN, 8, player);
                return 3s;
            case 16:
                Speak(NPC_HOPE_SALDEAN, 9, player);
                if (Creature* fire = Spawn(NPC_SENTINEL_FIRE_TRIGGER, { -10505.0f, 1034.0f, 68.0f, 0.0f }))
                    fire->SetDisplayId(11686);
                for (ObjectGuid const& guid : _actors)
                    if (guid.GetEntry() == NPC_BLACKGUARD)
                        if (Creature* guard = ObjectAccessor::GetCreature(*me, guid))
                        {
                            guard->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
                            guard->CastSpell(guard, SPELL_TOSS_TORCH, true);
                        }
                return 4s;
            case 17:
                for (uint32 entry : { NPC_HOPE_SALDEAN, NPC_RIPSNARL, NPC_GLUBTOK, NPC_HELIX, NPC_LUMBERING_OAF })
                    if (Creature* villain = Actor(entry))
                    {
                        villain->SetWalk(false);
                        villain->GetMotionMaster()->MovePoint(0, -10516.0f, 1074.0f, 55.0f, false);
                    }
                Talk(2, player);
                return 5s;
            default:
                player->RemoveAurasDueToSpell(SPELL_TIED_UP);
                player->AreaExploredOrEventHappens(QUEST_RISE_OF_THE_BROTHERHOOD);
                // Quest area spells are cast before the previous phase aura is removed.
                if (player->GetQuestStatus(QUEST_RISE_OF_THE_BROTHERHOOD) == QUEST_STATUS_COMPLETE && !player->HasAura(SPELL_SENTINEL_HILL_SKYBOX))
                    player->CastSpell(player, SPELL_SENTINEL_HILL_SKYBOX, true);
                return 0ms;
        }
    }

    void Finish(Player* player) override
    {
        if (player)
        {
            player->RemoveAurasDueToSpell(SPELL_TIED_UP);
            player->RemoveAurasDueToSpell(SPELL_SUMMON_GRYAN);
        }
    }

    inline static Position const GuardPositions[] =
    {
        { -10512.0f, 1043.5f, 60.6f, 0.5f },
        { -10510.7f, 1047.2f, 60.6f, 5.6f },
        { -10504.0f, 1046.0f, 60.6f, 3.4f },
        { -10507.6f, 1049.3f, 60.6f, 4.5f }
    };
};

class spell_westfall_sniper_fire_proc : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        _target = (eventInfo.GetProcTarget() == GetTarget() ? eventInfo.GetActor() : eventInfo.GetProcTarget());
        return _target && _target->IsCreature() && _target->GetEntry() == NPC_MERCENARY;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(_target, GetSpellInfo()->Effects[aurEff->GetEffIndex()].TriggerSpell);

    }

    void Register() override
    {
        DoCheckProc.Register(&spell_westfall_sniper_fire_proc::CheckProc);
        OnEffectProc.Register(&spell_westfall_sniper_fire_proc::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }

private:
    Unit* _target = nullptr;
};

enum AgentKearnenText
{
    SAY_0 = 0
};

class spell_westfall_sniper_fire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_KILL_SHOT_TRIGGERED });
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        Unit* caster = GetCaster();
        if (caster && target)
            if (Creature* agent = caster->FindNearestCreature(NPC_AGENT_KEARNEN, 100.f))
            {
                agent->CastSpell(target, SPELL_KILL_SHOT_TRIGGERED); // 79525
                if (agent->IsAIEnabled())
                    agent->AI()->Talk(SAY_0, caster);
            }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_westfall_sniper_fire::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_westfall()
{
    using namespace Westfall;
    RegisterSpellScript(spell_westfall_unbound_energy);
    RegisterCreatureAI(npc_westfall_overloaded_harvest_golem);
    RegisterSpellScript(spell_westfall_reaping_blows);
    RegisterSpellScript(spell_westfall_wake_harvest_golem);
    RegisterSpellScript(spell_westfall_quest_credit_jangolode_event);
    RegisterCreatureAI(npc_westfall_hobo_witness);
    RegisterSpellScript(spell_westfall_summon_ragamuffin_looter);
    RegisterSpellScript(spell_westfall_aggro_hobo);
    RegisterCreatureAI(npc_westfall_refugee_bridge_to_sentinelhill);
    RegisterCreatureAI(npc_westfall_west_plains_drifter_walk_to_sentinel);
    RegisterCreatureAI(npc_westfall_sentinel_hill_guard);
    new at_westfall_two_shoed_lou_thugs();
    RegisterCreatureAI(npc_westfall_thug);
    RegisterCreatureAI(npc_westfall_lous_parting_thoughts_trigger);
    new at_westfall_small_time_hustler();
    RegisterCreatureAI(npc_westfall_small_time_hustler);
    RegisterCreatureAI(npc_westfall_westfall_stew);
    RegisterCreatureAI(npc_westfall_homless_stormwind_citizen);
    RegisterCreatureAI(npc_westfall_west_plains_drifter);
    RegisterSpellScript(spell_westfall_sniper_fire_proc);
    RegisterSpellScript(spell_westfall_sniper_fire);
    new at_westfall_moonbrook_rally();
    RegisterCreatureAI(npc_westfall_moonbrook_rally);
    RegisterSpellScript(spell_westfall_incense_burner);
    RegisterSpellScript(spell_westfall_vision_bind_sight);
    RegisterCreatureAI(npc_westfall_vision);
    RegisterCreatureAI(npc_westfall_rise_of_the_brotherhood);
    RegisterSpellScript(spell_westfall_summon_gryan);
}
