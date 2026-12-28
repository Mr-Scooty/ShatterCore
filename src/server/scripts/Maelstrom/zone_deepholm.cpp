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
#include "ScriptedCreature.h"
#include "SpellPackets.h"
#include "SpellScript.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "Player.h"
#include "Vehicle.h"
#include <cmath>

namespace Deepholm
{
enum VehicleSeatIds
{
    SEAT_1 = 0,
    SEAT_2 = 1
};

enum MastersGate
{
    QUEST_FLY_OVER_ALLIANCE             = 27006,
    QUEST_FLY_OVER_HORDE                = 27008,
    QUEST_FIGHT_FIRE_ALLIANCE           = 27042,
    QUEST_FIGHT_FIRE_HORDE              = 27043,
    QUEST_WRONG_SEQUENCE_ALLIANCE       = 27058,
    QUEST_WRONG_SEQUENCE_HORDE          = 27059,

    NPC_WAYGATE_TRIGGER                 = 24110,
    NPC_BOUND_AIR_ELEMENTAL             = 44885,
    NPC_BOUND_WATER_ELEMENTAL           = 44886,
    NPC_BOUND_FIRE_ELEMENTAL            = 44887,

    SPELL_LIGHTNING_BOLT                = 22414,
    SPELL_STORM_CLOUD                   = 83004,
    SPELL_WATER_BOLT                    = 32011,
    SPELL_WATER_SPOUT                   = 39207,
    SPELL_FLAME_SHOCK                   = 13729,
    SPELL_RUSH_OF_FLAME                 = 75025,
    SPELL_RUSH_TRAIL                    = 75024,
    SPELL_FIRE_WARD                     = 83744,
    SPELL_WATER_WARD                    = 83745,
    SPELL_AIR_WARD                      = 83746,
    SPELL_AIRBOLT                       = 83791,
    SPELL_FIREBOLT                      = 83794,
    SPELL_WATERBOLT                     = 83795,
    SPELL_EARTHBOLT                     = 83799,
    SPELL_CURSE_OF_AGONY                = 18266,
    SPELL_SLOW                          = 79880,
    SPELL_WATERBOLT_DEFLECTED           = 83820,
    SPELL_FIREBOLT_DEFLECTED            = 83821,
    SPELL_AIRBOLT_DEFLECTED             = 83822
};

struct npc_deepholm_masters_gate : PassiveAI
{
    using PassiveAI::PassiveAI;

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || !me->IsWithinDistInMap(player, 40.0f))
            return;

        if (player->GetQuestStatus(QUEST_FLY_OVER_ALLIANCE) == QUEST_STATUS_INCOMPLETE ||
            player->GetQuestStatus(QUEST_FLY_OVER_HORDE) == QUEST_STATUS_INCOMPLETE)
        {
            Talk(0, player);
            player->KilledMonsterCredit(me->GetEntry());
        }
    }
};

struct npc_deepholm_bound_elemental : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    enum Events
    {
        EVENT_BOLT = 1,
        EVENT_STORM_CLOUD,
        EVENT_WATER_SPOUT,
        EVENT_FLAME_SHOCK,
        EVENT_RUSH_OF_FLAME
    };

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.Reset();
        switch (me->GetEntry())
        {
            case NPC_BOUND_AIR_ELEMENTAL:
                if (!me->HasAura(SPELL_STORM_CLOUD))
                    DoCastSelf(SPELL_STORM_CLOUD, true);
                _events.ScheduleEvent(EVENT_BOLT, 1s);
                _events.ScheduleEvent(EVENT_STORM_CLOUD, 60s);
                break;
            case NPC_BOUND_WATER_ELEMENTAL:
                _events.ScheduleEvent(EVENT_BOLT, 1s);
                _events.ScheduleEvent(EVENT_WATER_SPOUT, 6s, 8s);
                break;
            case NPC_BOUND_FIRE_ELEMENTAL:
                _events.ScheduleEvent(EVENT_FLAME_SHOCK, 1s);
                _events.ScheduleEvent(EVENT_RUSH_OF_FLAME, 4s, 6s);
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BOLT:
                    DoCastVictim(me->GetEntry() == NPC_BOUND_AIR_ELEMENTAL ? SPELL_LIGHTNING_BOLT : SPELL_WATER_BOLT);
                    _events.Repeat(3s, 5s);
                    break;
                case EVENT_STORM_CLOUD:
                    DoCastSelf(SPELL_STORM_CLOUD);
                    _events.Repeat(60s);
                    break;
                case EVENT_WATER_SPOUT:
                case EVENT_FLAME_SHOCK:
                    DoCastVictim(eventId == EVENT_WATER_SPOUT ? SPELL_WATER_SPOUT : SPELL_FLAME_SHOCK);
                    _events.Repeat(12s, 15s);
                    break;
                case EVENT_RUSH_OF_FLAME:
                    me->SetFacingToObject(me->GetVictim());
                    if (DoCastSelf(SPELL_RUSH_OF_FLAME) == SPELL_CAST_OK)
                    {
                        // The charge's script effect specifies five patches.
                        // Follow the actual charge so the trail stops at walls.
                        for (uint32 i = 1; i <= 5; ++i)
                            me->m_Events.AddEventAtOffset([elemental = me]()
                            {
                                if (elemental->IsAlive() && elemental->IsInCombat())
                                    elemental->CastSpell(elemental->GetPosition(), SPELL_RUSH_TRAIL, true);
                            }, Milliseconds(i * 100));
                    }
                    _events.Repeat(15s, 18s);
                    break;
            }
        }

        DoMeleeAttackIfReady();
    }

    void JustDied(Unit* killer) override
    {
        Player* owner = me->GetLootRecipient();
        if (!owner && killer)
            owner = killer->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!owner)
            return;

        // Leaving Deepholm removes the auras, but retains quest progress.
        // Breaking another binding restores previously earned wards as well.
        static constexpr struct Binding
        {
            uint32 Elemental;
            uint32 Credit;
            uint32 Ward;
        } const bindings[] =
        {
            { NPC_BOUND_AIR_ELEMENTAL,   44890, SPELL_AIR_WARD   },
            { NPC_BOUND_WATER_ELEMENTAL, 44888, SPELL_WATER_WARD },
            { NPC_BOUND_FIRE_ELEMENTAL,  44889, SPELL_FIRE_WARD  }
        };

        std::list<Unit*> party;
        owner->GetPartyMembers(party);
        for (Unit* member : party)
        {
            Player* player = member->ToPlayer();
            if (!player || !player->IsAtGroupRewardDistance(me))
                continue;

            uint32 questId;
            if (player->GetQuestStatus(QUEST_FIGHT_FIRE_ALLIANCE) == QUEST_STATUS_INCOMPLETE)
                questId = QUEST_FIGHT_FIRE_ALLIANCE;
            else if (player->GetQuestStatus(QUEST_FIGHT_FIRE_HORDE) == QUEST_STATUS_INCOMPLETE)
                questId = QUEST_FIGHT_FIRE_HORDE;
            else
                continue;

            // Effect 1 of each ward awards the corresponding objective.
            for (Binding const& binding : bindings)
                if ((me->GetEntry() == binding.Elemental || player->GetReqKillOrCastCurrentCount(questId, binding.Credit)) &&
                    !player->HasAura(binding.Ward))
                    player->CastSpell(player, binding.Ward, true);
        }
    }

private:
    EventMap _events;
};

struct npc_deepholm_haethen_kaul : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    enum Events
    {
        EVENT_BOLT = 1,
        EVENT_CURSE_OF_AGONY,
        EVENT_SLOW
    };

    void JustEngagedWith(Unit* /*who*/) override
    {
        Talk(0);
        _bolt = 0;
        _events.Reset();
        _events.ScheduleEvent(EVENT_BOLT, 1s);
        _events.ScheduleEvent(EVENT_CURSE_OF_AGONY, 9s);
        _events.ScheduleEvent(EVENT_SLOW, 14s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
        {
            _idleTimer -= Milliseconds(diff);
            if (_idleTimer <= 0ms)
            {
                Talk(4);
                _idleTimer = Seconds(urand(45, 75));
            }
            return;
        }

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        uint32 eventId = _events.ExecuteEvent();
        if (eventId == EVENT_CURSE_OF_AGONY || eventId == EVENT_SLOW)
        {
            DoCastVictim(eventId == EVENT_CURSE_OF_AGONY ? SPELL_CURSE_OF_AGONY : SPELL_SLOW);
            _events.Repeat(16s, 20s);
        }
        else if (eventId == EVENT_BOLT)
        {
            static constexpr struct Bolt
            {
                uint32 Spell;
                uint32 Ward;
                uint32 Deflected;
            } const bolts[] =
            {
                { SPELL_AIRBOLT,   SPELL_AIR_WARD,   SPELL_AIRBOLT_DEFLECTED   },
                { SPELL_FIREBOLT,  SPELL_FIRE_WARD,  SPELL_FIREBOLT_DEFLECTED  },
                { SPELL_WATERBOLT, SPELL_WATER_WARD, SPELL_WATERBOLT_DEFLECTED }
            };

            if (_bolt < std::size(bolts))
            {
                Bolt const& bolt = bolts[_bolt++];
                bool deflected = me->GetVictim()->HasAura(bolt.Ward);
                if (deflected)
                    Talk(_bolt);
                DoCastVictim(deflected ? bolt.Deflected : bolt.Spell);
            }
            else
                DoCastVictim(SPELL_EARTHBOLT);

            _events.Repeat(2500ms);
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    Milliseconds _idleTimer = 40s;
    uint8 _bolt = 0;
};

// The Wrong Sequence. The normal goober interaction credits nearby party
// members too. Only show the collapse to players who received that credit.
class player_deepholm_waygate : public PlayerScript
{
public:
    player_deepholm_waygate() : PlayerScript("player_deepholm_waygate") { }

    void OnPlayerQuestStatusChange(Player* player, uint32 questId) override
    {
        if ((questId != QUEST_WRONG_SEQUENCE_ALLIANCE && questId != QUEST_WRONG_SEQUENCE_HORDE) ||
            !player->IsInWorld() || player->GetMapId() != 646 || player->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE)
            return;

        // Three columns of six existing triggers run from the base of the
        // gate to its crown. Play the impact visuals of 83880/83881 in waves.
        static Position const base = { 266.2f, 1073.4f, 60.9f };
        std::list<Creature*> triggers;
        player->GetCreatureListWithEntryInGrid(triggers, NPC_WAYGATE_TRIGGER, 150.0f);
        for (Creature* trigger : triggers)
        {
            if (!trigger->IsWithinDist3d(&base, 47.0f))
                continue;

            Position pos = trigger->GetPosition();
            Milliseconds delay(250 + int32(std::abs(pos.GetPositionZ() - base.GetPositionZ()) * 40));
            player->m_Events.AddEventAtOffset([player, questId, pos]()
            {
                if (!player->IsInWorld() || player->GetMapId() != 646 || player->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE)
                    return;

                for (int32 visual : { 14572, 10929 })
                {
                    WorldPackets::Spells::PlaySpellVisual impact;
                    impact.Source = player->GetGUID();
                    impact.TargetPosition = pos;
                    impact.SpellVisualID = visual;
                    player->SendDirectMessage(impact.Write());
                }
            }, delay);
        }
    }
};

enum Xariona
{
    // Events
    EVENT_FURY_OF_THE_TWILIGHT_FLIGHT = 1,
    EVENT_TWILIGHT_BREATH,
    EVENT_TWILIGHT_BUFFET,
    EVENT_UNLEASHED_MAGIC,
    EVENT_TWILIGHT_FISSURE,
    EVENT_TWILIGHT_ZONE,

    // Spells
    SPELL_ZERO_POWER                        = 87239,
    SPELL_ROGUE_CLASS_CRIT_DODGE_DEBUFF     = 73059,
    SPELL_FURY_OF_THE_TWILIGHT_FLIGHT       = 93554,
    SPELL_TWILIGHT_BREATH                   = 93544,
    SPELL_TWILIGHT_BUFFET_TARGETING         = 95385,
    SPELL_UNLEASHED_MAGIC                   = 93556,
    SPELL_TWILIGHT_FISSURE                  = 93546,
    SPELL_VOID_BLAST                        = 93545,
    SPELL_TWILIGHT_ZONE                     = 93553,

    // Creatures
    NPC_TWILIGHT_FISSURE                    = 50431,
};

struct npc_deepholm_xariona : public ScriptedAI
{
    npc_deepholm_xariona(Creature* creature) : ScriptedAI(creature), _furyOfTheTwilightFlightCount(0)
    {
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
    }

    void JustEnteredCombat(Unit* /*who*/) override
    {
        me->SetHomePosition(me->GetPosition());
    }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_ZERO_POWER);
        DoCastSelf(SPELL_ROGUE_CLASS_CRIT_DODGE_DEBUFF);
    }

    void JustEngagedWith(Unit* /*who`*/) override
    {
        _events.ScheduleEvent(EVENT_FURY_OF_THE_TWILIGHT_FLIGHT, 1s);
        _events.ScheduleEvent(EVENT_TWILIGHT_BREATH, 14s);
        _events.ScheduleEvent(EVENT_TWILIGHT_BUFFET, 13s);
        _events.ScheduleEvent(EVENT_TWILIGHT_FISSURE, 29s);
        _events.ScheduleEvent(EVENT_TWILIGHT_ZONE, 31s);
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            case NPC_TWILIGHT_FISSURE:
                summon->m_Events.AddEventAtOffset([summon]()
                {
                    summon->CastSpell(summon, SPELL_VOID_BLAST);
                    summon->DespawnOrUnsummon(4s);
                }, 4s); // Tooltip states 5 seconds but sniffs say 4
                break;
            default:
                break;
        }
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->DespawnOrUnsummon(0s, 30s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FURY_OF_THE_TWILIGHT_FLIGHT:
                    DoCastSelf(SPELL_FURY_OF_THE_TWILIGHT_FLIGHT);
                    ++_furyOfTheTwilightFlightCount;
                    if (_furyOfTheTwilightFlightCount < 2)
                        _events.Repeat(30s + 500ms);
                    else
                        _events.ScheduleEvent(EVENT_UNLEASHED_MAGIC, 32s);
                    break;
                case EVENT_TWILIGHT_BREATH:
                    DoCastVictim(SPELL_TWILIGHT_BREATH);
                    _events.Repeat(18s, 20s);
                    break;
                case EVENT_TWILIGHT_BUFFET:
                    DoCastAOE(SPELL_TWILIGHT_BUFFET_TARGETING, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                    _events.Repeat(23s, 25s);
                    break;
                case EVENT_UNLEASHED_MAGIC:
                    DoCastAOE(SPELL_UNLEASHED_MAGIC);
                    _furyOfTheTwilightFlightCount = 0;
                    _events.DelayEvents(5s);
                    _events.ScheduleEvent(EVENT_FURY_OF_THE_TWILIGHT_FLIGHT, 1ms);
                    break;
                case EVENT_TWILIGHT_FISSURE:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 45.f, true))
                        DoCast(target, SPELL_TWILIGHT_FISSURE);
                    _events.Repeat(29s);
                    break;
                case EVENT_TWILIGHT_ZONE:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 55.f, true))
                        DoCast(target, SPELL_TWILIGHT_ZONE);
                    _events.Repeat(31s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    uint8 _furyOfTheTwilightFlightCount;
};

enum DeepholmTheRealmOfEarth
{
    // Spells
    SPELL_CAMERA_1                      = 84364,
    SPELL_FORCECAST_AGGRA_PING          = 96123,
    SPELL_FORCECAST_TELEPORT            = 84093,
    SPELL_EJECT_PASSENGER_2             = 62539,

    // Events
    EVENT_PING_AGGRA                    = 1,
    EVENT_APPROACH_MAELSTROM,

    // Move Points
    POINT_ID_INTRO_FLIGHT = 0,
    POINT_ID_LEAVE_PLAYER,

    // Creature
    NPC_WYVERN_TEMPLE_OF_EARTH          = 45024
};

struct npc_deepholm_wyvern : public NullCreatureAI
{
    npc_deepholm_wyvern(Creature* creature) : NullCreatureAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 seatId, bool apply) override
    {
        if (!passenger || !passenger->IsPlayer())
            return;

        if (apply && seatId == SEAT_2)
        {
            if (me->GetEntry() != NPC_WYVERN_TEMPLE_OF_EARTH)
                DoCastSelf(SPELL_CAMERA_1);
            else
                me->GetMotionMaster()->MovePath(me->GetEntry() * 100, false);

            _events.ScheduleEvent(EVENT_PING_AGGRA, 400ms);
        }
    }

    void MovementInform(uint32 motionType, uint32 pointId) override
    {
        if (motionType != WAYPOINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_ID_INTRO_FLIGHT:
                if (me->GetEntry() != NPC_WYVERN_TEMPLE_OF_EARTH)
                    DoCastSelf(SPELL_FORCECAST_TELEPORT);
                else
                    DoCastSelf(SPELL_EJECT_PASSENGER_2);
                break;
            case POINT_ID_LEAVE_PLAYER:
                me->DespawnOrUnsummon(3s);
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
                case EVENT_PING_AGGRA:
                    if (Vehicle const* vehicle = me->GetVehicleKit())
                        if (Unit* aggra = vehicle->GetPassenger(SEAT_1))
                            DoCast(aggra, SPELL_FORCECAST_AGGRA_PING);

                    if (me->GetEntry() != NPC_WYVERN_TEMPLE_OF_EARTH)
                        _events.ScheduleEvent(EVENT_APPROACH_MAELSTROM, 800ms);
                    break;
                case EVENT_APPROACH_MAELSTROM:
                    me->GetMotionMaster()->MovePath(me->GetEntry() * 100, false);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 95385 - Twilight Buffet Targeting
class spell_deepholm_twilight_buffet_targeting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        // Xariona never hits her current victim with Twilight Buffed
        targets.remove_if([&](WorldObject* target)
        {
            return GetCaster()->GetVictim() == target;
        });
    }

    void HandleDummyEffect(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetHitUnit(), GetSpellInfo()->Effects[effIndex].BasePoints, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_deepholm_twilight_buffet_targeting::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget.Register(&spell_deepholm_twilight_buffet_targeting::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_deepholm()
{
    using namespace Deepholm;
    RegisterCreatureAI(npc_deepholm_masters_gate);
    RegisterCreatureAI(npc_deepholm_bound_elemental);
    RegisterCreatureAI(npc_deepholm_haethen_kaul);
    new player_deepholm_waygate();
    RegisterCreatureAI(npc_deepholm_xariona);
    RegisterCreatureAI(npc_deepholm_wyvern);
    RegisterSpellScript(spell_deepholm_twilight_buffet_targeting);
}
