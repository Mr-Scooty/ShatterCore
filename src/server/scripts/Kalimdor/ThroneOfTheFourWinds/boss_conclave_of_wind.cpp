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
#include "throne_of_the_four_winds.h"
#include "AreaBoundary.h"
#include "GameObject.h"
#include "ObjectMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "Spell.h"
#include "Player.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "MotionMaster.h"
#include "Map.h"

namespace ThroneOfTheFourWinds::ConclaveOfWind
{
enum Spells
{
    // Conclave of Wind
    SPELL_WINDS_PRE_EFFECT_WARNING      = 96508,
    SPELL_POWER_DRAIN                   = 89840,
    SPELL_WIND_DISTANCE_CHECKER         = 85763,
    SPELL_WIND_BOSSES_ALL_DEAD          = 88835,

    // Anshal
    SPELL_PRE_FIGHT_VISUAL_WEST         = 85537,
    SPELL_WITHERING_WINDS_DAMAGE        = 93168,
    SPELL_NURTURE                       = 85422,
    SPELL_SOOTHING_BREEZE               = 86205,
    SPELL_TELEPORT_TO_CENTER_WEST       = 89844,
    SPELL_ZEPHYR                        = 84638,
    SPELL_ZEPHYR_UNK                    = 89813, // todo: find purpose
    SPELL_TOXIC_SPORES                  = 86290,
    SPELL_TOXIC_SPORES_DAMAGE           = 86282,
    SPELL_SOOTHING_BREEZE_SILENCE       = 95217,

    // Nezir
    SPELL_PRE_FIGHT_VISUAL_NORTH        = 85532,
    SPELL_CHILLING_WINDS_DAMAGE         = 93163,
    SPELL_TELEPORT_TO_CENTER_NORTH      = 89843,
    SPELL_PERMAFROST                    = 86082,
    SPELL_ICE_PATCH                     = 86122,
    SPELL_ICE_PATCH_DAMAGE              = 86111,
    SPELL_SLEET_STORM                   = 84644,
    SPELL_STAY_CHILL_ACHIEVEMENT_CREDIT = 94119,

    // Rohash
    SPELL_PRE_FIGHT_VISUAL_EAST         = 85538,
    SPELL_DEAFENING_WINDS_DAMAGE        = 93166,
    SPELL_SLICING_GALE                  = 86182,
    SPELL_STORM_SHIELD                  = 93059,
    SPELL_SUMMON_TORNADOS               = 86192,
    SPELL_WIND_BLAST                    = 86193,
    SPELL_WIND_BLAST_TRIGGERED          = 85480,
    SPELL_HURRICANE                     = 84643,
    SPELL_HURRICANE_RIDE_VEHICLE        = 86481,

    // West Wind
    SPELL_WITHERING_WINDS_RESET_AURA    = 89137,

    // North Wind
    SPELL_CHILLING_WINDS_RESET_AURA     = 89135,

    // East Wind
    SPELL_DEAFENING_WINDS_RESET_AURA    = 89136,

    // Ravenous Creeper Trigger
    SPELL_NURTURE_VISUAL                = 85428,
    SPELL_NURTURE_SUMMON                = 85429
};

#define SPELL_DEAFENING_WINDS   RAID_MODE<uint32>(85573, 93190, 93191, 93192)
#define SPELL_CHILLING_WINDS    RAID_MODE<uint32>(85578, 93147, 93148, 93149)
#define SPELL_WITHERING_WINDS   RAID_MODE<uint32>(85576, 93181, 93182, 93183)
#define SPELL_GATHER_STRENGTH   RAID_MODE<uint32>(86307, 101444, 101445, 101446)
#define SPELL_WIND_CHILL        RAID_MODE<uint32>(84645, 93123, 93124, 93125)

enum Events
{
    // Conclave of Wind
    EVENT_TELEPORT_TO_CENTER = 1,
    EVENT_REENGAGE_PLAYERS,

    // Anshal
    EVENT_SOOTHING_BREEZE,
    EVENT_NURTURE,
    EVENT_TOXIC_SPORES,
    EVENT_ZEPHYR,

    // Nezir
    EVENT_WIND_CHILL,
    EVENT_PERMAFROST,
    EVENT_ICE_PATCH,
    EVENT_SLEET_STORM,

    // Rohash
    EVENT_SLICING_GALE,
    EVENT_SUMMON_TORNADOS,
    EVENT_WIND_BLAST,
    EVENT_HURRICANE,
    EVENT_FINISH_WIND_BLAST,

    // Ravenous Creeper Trigger
    EVENT_SUMMON_RAVENOUS_CREEPER,

    // Ravenous Creeper
    EVENT_ATTACK_PLAYERS
};

enum Actions
{
    ACTION_NO_NEARBY_PLAYER     = 1,
    ACTION_PLAYER_LEFT_PLATFORM = 2
};

enum Texts
{
    // Conclave of Wind
    SAY_AGGRO                           = 0,
    SAY_OUT_OF_RANGE                    = 1,
    SAY_GATHER_STRENGTH                 = 2,
    SAY_ANNOUNCE_GATHER_STRENGTH        = 3,
    SAY_SPECIAL_ABILITY                 = 4,
    SAY_SLAY                            = 5,

    // Rohash
    SAY_ANNOUNCE_WIND_BLAST             = 6,

    // World Trigger
    SAY_ANNOUNCE_NEAR_FULL_STRENGHTH    = 0
};

enum SpellVisualKits
{
    SPELL_VISUAL_STORM_SHIELD = 18812
};

enum Data
{
    DATA_WIND_BLAST_TRIGGER     = 0,
    DATA_IS_GATHERING_STRENGTH  = 1
};

#define MAX_HOME_POSITION_DISTANCE 65.0f

namespace ConclaveHandler
{
    bool IsTargetOnPlatform(Position const& center, Unit const* target)
    {
        return !target->GetVehicle() && !target->HasAura(SPELL_JET_STREAM_TRIGGERED) &&
            target->GetExactDist2d(center) < MAX_HOME_POSITION_DISTANCE;
    }

    // The first threat entry is often the player who pulled on another platform.
    // Keep the raid in combat even when the local platform is empty.
    void UpdatePlatformVictim(ScriptedAI& ai, Creature* creature, Position const& center)
    {
        Unit* target = creature->GetThreatManager().GetCurrentVictim();
        if (!target || !IsTargetOnPlatform(center, target))
            target = ai.SelectTarget(SELECT_TARGET_MAXTHREAT, 0, [&center](Unit const* unit)
            {
                return IsTargetOnPlatform(center, unit);
            });

        if (target && target != creature->GetVictim())
            ai.AttackStart(target);
        else if (!target && creature->GetVictim())
        {
            creature->AttackStop();
            creature->StopMoving();
        }
    }
}

struct ConclaveMemberAI : public BossAI
{
    ConclaveMemberAI(Creature* creature) : BossAI(creature, DATA_CONCLAVE_OF_WIND) { }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_POWER_DRAIN);
    }

    void Reset() override
    {
        _Reset();
        _isGatheringStrength = false;
        _platformCheck = 1000;
        me->SetReactState(REACT_PASSIVE);
    }

    void AttackStart(Unit* who) override
    {
        if (ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), who))
            BossAI::AttackStart(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        me->SetReactState(REACT_AGGRESSIVE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        if (ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), who))
            Talk(SAY_AGGRO);
    }

    void KilledUnit(Unit* killed) override
    {
        if (killed->IsPlayer())
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (!IsEngaged() || !_EnterEvadeMode(why))
            return;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        ClearPlatformEffects();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        for (uint32 id : { DATA_ANSHAL, DATA_NEZIR, DATA_ROHASH })
            if (Creature* member = instance->GetCreature(id))
                if (member != me && member->IsAlive())
                {
                    events.Reset();
                    summons.DespawnAll();
                    return;
                }

        // Check every raider before removing Wind Chill, including players on
        // another platform outside the normal group reward distance.
        bool stayChill = true;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (!player->IsGameMaster() && player->GetAuraCount(SPELL_WIND_CHILL) < 7)
                {
                    stayChill = false;
                    break;
                }

        if (stayChill)
            DoCastAOE(SPELL_STAY_CHILL_ACHIEVEMENT_CREDIT, true);

        DoCastAOE(SPELL_WIND_BOSSES_ALL_DEAD, true);
        instance->UpdateEncounterStateForSpellCast(SPELL_WIND_BOSSES_ALL_DEAD, me);
        ClearPlatformEffects();
        _JustDied();
    }

    void ClearPlatformEffects()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WIND_CHILL);
        if (IsHeroic())
            for (uint32 spell : { SPELL_SLICING_GALE, SPELL_TOXIC_SPORES_DAMAGE, SPELL_SOOTHING_BREEZE_SILENCE, SPELL_ICE_PATCH_DAMAGE })
                instance->DoRemoveAurasDueToSpellOnPlayers(sSpellMgr->GetSpellIdForDifficulty(spell, me));
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (_isGatheringStrength)
        {
            damage = 0;
            return;
        }

        if (!damage || !me->HealthBelowPctDamaged(1, damage))
            return;

        damage = me->GetHealth() - 1;
        _isGatheringStrength = true;
        Creature* members[] = { instance->GetCreature(DATA_ANSHAL), instance->GetCreature(DATA_NEZIR), instance->GetCreature(DATA_ROHASH) };
        if (std::all_of(std::begin(members), std::end(members), [](Creature* member)
            {
                return member && member->AI()->GetData(DATA_IS_GATHERING_STRENGTH);
            }))
        {
            // All three templates deliberately stop at one health. Finish on
            // the next update so DealDamage records the last hit and looter
            // before Unit::Kill runs, even if Nezir was brought down last.
            me->m_Events.AddEventAtOffset([last = me, killer = attacker ? attacker->GetGUID() : ObjectGuid::Empty]()
            {
                InstanceScript* raid = last->GetInstanceScript();
                if (!raid || raid->GetBossState(DATA_CONCLAVE_OF_WIND) != IN_PROGRESS)
                    return;

                Unit* source = ObjectAccessor::GetUnit(*last, killer);
                for (uint32 id : { DATA_ANSHAL, DATA_NEZIR, DATA_ROHASH })
                    if (Creature* member = raid->GetCreature(id))
                        if (member != last)
                            Unit::Kill(source, member);

                Unit::Kill(source, last);
            }, 1ms);
            return;
        }

        events.Reset();
        Talk(SAY_GATHER_STRENGTH);
        Talk(SAY_ANNOUNCE_GATHER_STRENGTH);
        me->InterruptNonMeleeSpells(true);
        me->AttackStop();
        me->StopMoving();
        me->SetReactState(REACT_PASSIVE);
        me->RemoveAurasDueToSpell(SPELL_WINDS_PRE_EFFECT_WARNING);
        me->RemoveAurasDueToSpell(WindsSpell());
        DoCastSelf(SPELL_GATHER_STRENGTH);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_IS_GATHERING_STRENGTH && _isGatheringStrength;
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_GATHER_STRENGTH)
        {
            _isGatheringStrength = false;
            events.ScheduleEvent(EVENT_REENGAGE_PLAYERS, 1ms);
        }
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_WIND_DISTANCE_CHECKER && target->IsPlayer() &&
            ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), target->ToPlayer()))
        {
            me->RemoveAurasDueToSpell(SPELL_WINDS_PRE_EFFECT_WARNING);
            me->RemoveAurasDueToSpell(WindsSpell());
        }
    }

    void UpdatePlatform(uint32 diff)
    {
        if (!me->IsInCombat() || me->HasReactState(REACT_PASSIVE))
        {
            UpdateVictim();
            return;
        }

        ConclaveHandler::UpdatePlatformVictim(*this, me, me->GetHomePosition());

        // Deaths, knockbacks and disconnects do not trigger the jet stream.
        if (_platformCheck > diff)
        {
            _platformCheck -= diff;
            return;
        }

        _platformCheck = 1000;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && !player->IsGameMaster() && ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), player))
                {
                    me->RemoveAurasDueToSpell(SPELL_WINDS_PRE_EFFECT_WARNING);
                    me->RemoveAurasDueToSpell(WindsSpell());
                    events.CancelEvent(EVENT_TELEPORT_TO_CENTER);
                    return;
                }

        if (!me->HasAura(SPELL_WINDS_PRE_EFFECT_WARNING) && !me->HasAura(WindsSpell()))
            DoCastSelf(SPELL_WINDS_PRE_EFFECT_WARNING, true);
    }

    uint32 WindsSpell() const
    {
        switch (me->GetEntry())
        {
            case BOSS_ANSHAL: return SPELL_WITHERING_WINDS;
            case BOSS_NEZIR:  return SPELL_CHILLING_WINDS;
            default:          return SPELL_DEAFENING_WINDS;
        }
    }

    bool _isGatheringStrength = false;
    uint32 _platformCheck = 1000;
};

Position const WesternPlatformCenterPosition    = { -48.081f,   1053.930f, 199.572f  };
Position const WindBlastTriggerPosition         = { -111.3979f, 594.4973f, 206.2773f };

struct boss_anshal : public ConclaveMemberAI
{
    using ConclaveMemberAI::ConclaveMemberAI;

    void JustEngagedWith(Unit* who) override
    {
        ConclaveMemberAI::JustEngagedWith(who);
        me->RemoveAurasDueToSpell(SPELL_PRE_FIGHT_VISUAL_WEST);
        events.ScheduleEvent(EVENT_SOOTHING_BREEZE, 15s + 500ms);
        events.ScheduleEvent(EVENT_NURTURE, 27s);
    }

    void Reset() override
    {
        ConclaveMemberAI::Reset();
        DoCastSelf(SPELL_PRE_FIGHT_VISUAL_WEST);
        _ravenousCreeperGUIDs.clear();
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_CONCLAVE_AT_FULL_STRENGTH && _isGatheringStrength)
            me->SetPower(POWER_MANA, 0);

        if (_isGatheringStrength)
            return;

        switch (action)
        {
            case ACTION_NO_NEARBY_PLAYER:
                if (!me->HasAura(SPELL_WITHERING_WINDS))
                {
                    Talk(SAY_OUT_OF_RANGE);
                    me->InterruptNonMeleeSpells(true);
                    DoCastSelf(SPELL_WITHERING_WINDS);
                    me->AttackStop();
                    me->StopMoving();
                    events.ScheduleEvent(EVENT_TELEPORT_TO_CENTER, 1s);
                }
                break;
            case ACTION_CONCLAVE_AT_FULL_STRENGTH:
                me->InterruptNonMeleeSpells(true);
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->RemoveAurasDueToSpell(SPELL_WINDS_PRE_EFFECT_WARNING);
                me->RemoveAurasDueToSpell(SPELL_WITHERING_WINDS);
                Talk(SAY_SPECIAL_ABILITY);
                DoCastSelf(SPELL_TELEPORT_TO_CENTER_WEST);
                events.Reset();
                events.ScheduleEvent(EVENT_ZEPHYR, 2s + 500ms);
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        if (summon->GetEntry() == NPC_RAVENOUS_CREEPER)
            _ravenousCreeperGUIDs.insert(summon->GetGUID());
    }

    void UpdateAI(uint32 diff) override
    {
        UpdatePlatform(diff);
        if (!IsEngaged())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TELEPORT_TO_CENTER:
                    DoCastSelf(SPELL_TELEPORT_TO_CENTER_WEST);
                    break;
                case EVENT_SOOTHING_BREEZE:
                {
                    Unit* target = me;
                    std::erase_if(_ravenousCreeperGUIDs, [this](ObjectGuid guid)
                    {
                        Creature* creeper = ObjectAccessor::GetCreature(*me, guid);
                        return !creeper || !creeper->IsAlive();
                    });

                    if (!_ravenousCreeperGUIDs.empty())
                        target = ObjectAccessor::GetCreature(*me, Trinity::Containers::SelectRandomContainerElement(_ravenousCreeperGUIDs));

                    // The first heroic Breeze precedes Nurture.
                    if (target && (target != me || IsHeroic()))
                        DoCast(target, SPELL_SOOTHING_BREEZE);

                    events.Repeat(31s, 33s);
                    break;
                }
                case EVENT_NURTURE:
                    me->StopMoving();
                    DoCastSelf(SPELL_NURTURE);
                    events.ScheduleEvent(EVENT_TOXIC_SPORES, 20s + 500ms);
                    break;
                case EVENT_TOXIC_SPORES:
                    DoCastAOE(SPELL_TOXIC_SPORES, true);
                    events.Repeat(20s);
                    break;
                case EVENT_ZEPHYR:
                    DoCastSelf(SPELL_ZEPHYR);
                    if (GameObject* effect = instance->GetGameObject(DATA_SKYWALL_DJIN_HEALING))
                        effect->SetGoState(GO_STATE_ACTIVE);
                    events.ScheduleEvent(EVENT_REENGAGE_PLAYERS, 15s);
                    break;
                case EVENT_REENGAGE_PLAYERS:
                    if (GameObject* effect = instance->GetGameObject(DATA_SKYWALL_DJIN_HEALING))
                        effect->SetGoState(GO_STATE_READY);
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_SOOTHING_BREEZE, 16s);
                    events.ScheduleEvent(EVENT_NURTURE, 35s);
                    break;
                default:
                    break;
            }
        }
        DoMeleeAttackIfReady();
    }

private:
    GuidSet _ravenousCreeperGUIDs;
};

struct boss_nezir : public ConclaveMemberAI
{
    using ConclaveMemberAI::ConclaveMemberAI;

    void JustEngagedWith(Unit* who) override
    {
        ConclaveMemberAI::JustEngagedWith(who);
        me->RemoveAurasDueToSpell(SPELL_PRE_FIGHT_VISUAL_NORTH);
        events.ScheduleEvent(EVENT_WIND_CHILL, 11s);
        events.ScheduleEvent(EVENT_PERMAFROST, 12s);
        events.ScheduleEvent(EVENT_ICE_PATCH, 14s);
    }

    void Reset() override
    {
        ConclaveMemberAI::Reset();
        DoCastSelf(SPELL_PRE_FIGHT_VISUAL_NORTH);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_CONCLAVE_AT_FULL_STRENGTH && _isGatheringStrength)
            me->SetPower(POWER_MANA, 0);

        if (_isGatheringStrength)
            return;

        switch (action)
        {
            case ACTION_NO_NEARBY_PLAYER:
                if (!me->HasAura(SPELL_CHILLING_WINDS))
                {
                    Talk(SAY_OUT_OF_RANGE);
                    me->InterruptNonMeleeSpells(true);
                    DoCastSelf(SPELL_CHILLING_WINDS);
                    me->AttackStop();
                    me->StopMoving();
                    events.ScheduleEvent(EVENT_TELEPORT_TO_CENTER, 1s);
                }
                break;
            case ACTION_CONCLAVE_AT_FULL_STRENGTH:
                me->InterruptNonMeleeSpells(true);
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->RemoveAurasDueToSpell(SPELL_WINDS_PRE_EFFECT_WARNING);
                me->RemoveAurasDueToSpell(SPELL_CHILLING_WINDS);
                Talk(SAY_SPECIAL_ABILITY);
                DoCastSelf(SPELL_TELEPORT_TO_CENTER_NORTH);
                events.Reset();
                events.ScheduleEvent(EVENT_SLEET_STORM, 2s + 500ms);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        UpdatePlatform(diff);
        if (!IsEngaged())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TELEPORT_TO_CENTER:
                    DoCastSelf(SPELL_TELEPORT_TO_CENTER_NORTH);
                    break;
                case EVENT_WIND_CHILL:
                    DoCastAOE(SPELL_WIND_CHILL);
                    events.Repeat(11s);
                    break;
                case EVENT_PERMAFROST:
                    if (Unit* target = me->GetVictim())
                    {
                        if (ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), target))
                        {
                            me->StopMoving();
                            DoCast(target, SPELL_PERMAFROST);
                        }
                    }
                    events.Repeat(12s);
                    break;
                case EVENT_ICE_PATCH:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, MAX_HOME_POSITION_DISTANCE, true))
                        if (ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), target))
                            DoCast(target, SPELL_ICE_PATCH);
                    events.Repeat(14s);
                    break;
                case EVENT_SLEET_STORM:
                    DoCastSelf(SPELL_SLEET_STORM);
                    if (GameObject* effect = instance->GetGameObject(DATA_SKYWALL_DJIN_FROST))
                        effect->SetGoState(GO_STATE_ACTIVE);
                    events.ScheduleEvent(EVENT_REENGAGE_PLAYERS, 15s);
                    break;
                case EVENT_REENGAGE_PLAYERS:
                    if (GameObject* effect = instance->GetGameObject(DATA_SKYWALL_DJIN_FROST))
                        effect->SetGoState(GO_STATE_READY);
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_WIND_CHILL, 11s);
                    events.ScheduleEvent(EVENT_PERMAFROST, 12s);
                    events.ScheduleEvent(EVENT_ICE_PATCH, 14s);
                    break;
                default:
                    break;
            }
        }
        DoMeleeAttackIfReady();
    }
};

struct boss_rohash : public ConclaveMemberAI
{
    using ConclaveMemberAI::ConclaveMemberAI;

    void JustEngagedWith(Unit* who) override
    {
        ConclaveMemberAI::JustEngagedWith(who);
        me->RemoveAurasDueToSpell(SPELL_PRE_FIGHT_VISUAL_EAST);
        events.ScheduleEvent(EVENT_SLICING_GALE, 1s);
        events.ScheduleEvent(EVENT_SUMMON_TORNADOS, 8s);
        events.ScheduleEvent(EVENT_WIND_BLAST, 32s + 500ms);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        ConclaveMemberAI::SpellHit(caster, spell);

        // Use actual wind energy, including subsequent cycles after Hurricane.
        // A Slicing Gale already in progress must not postpone the shield.
        if (spell->Id == SPELL_POWER_GAIN && IsHeroic() && !_isGatheringStrength && me->GetPower(POWER_MANA) == 30)
        {
            me->SendPlaySpellVisualKit(SPELL_VISUAL_STORM_SHIELD, 0, 0);
            DoCastSelf(SPELL_STORM_SHIELD, true);
        }
    }

    void Reset() override
    {
        ConclaveMemberAI::Reset();
        DoCastSelf(SPELL_PRE_FIGHT_VISUAL_EAST);
        if (Creature* dummy = DoSummon(NPC_WORLD_TRIGGER_IMMUNE_TO_PC, WindBlastTriggerPosition, 0, TEMPSUMMON_MANUAL_DESPAWN))
        {
            _windBlastTriggerGUID = dummy->GetGUID();
            dummy->CastSpell(dummy, SPELL_WIND_BLAST_SPEED_BUFF, true);
            dummy->GetMotionMaster()->MoveCirclePath(me->GetPositionX(), me->GetPositionY(), dummy->GetPositionZ(), dummy->GetExactDist2d(me), true, 19);
        }
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_CONCLAVE_AT_FULL_STRENGTH && _isGatheringStrength)
            me->SetPower(POWER_MANA, 0);

        if (_isGatheringStrength)
            return;

        switch (action)
        {
            case ACTION_NO_NEARBY_PLAYER:
                if (!me->HasAura(SPELL_DEAFENING_WINDS))
                {
                    Talk(SAY_OUT_OF_RANGE);
                    me->InterruptNonMeleeSpells(true);
                    DoCastSelf(SPELL_DEAFENING_WINDS);
                    me->AttackStop();
                }
                break;
            case ACTION_CONCLAVE_AT_FULL_STRENGTH:
                me->InterruptNonMeleeSpells(true);
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->RemoveAurasDueToSpell(SPELL_WINDS_PRE_EFFECT_WARNING);
                me->RemoveAurasDueToSpell(SPELL_DEAFENING_WINDS);
                Talk(SAY_SPECIAL_ABILITY);
                events.Reset();
                events.ScheduleEvent(EVENT_HURRICANE, 2s + 500ms);
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_TORNADO:
                summon->SetHomePosition(me->GetPosition());
                summon->GetMotionMaster()->MoveRandom(25.0f);
                break;
            default:
                break;
        }
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        if (type == DATA_WIND_BLAST_TRIGGER)
            return _windBlastTriggerGUID;

        return ObjectGuid::Empty;
    }

    void UpdateAI(uint32 diff) override
    {
        UpdatePlatform(diff);
        if (!IsEngaged())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SLICING_GALE:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, MAX_HOME_POSITION_DISTANCE, true))
                        DoCast(target, SPELL_SLICING_GALE);
                    events.Repeat(2s + 100ms);
                    break;
                case EVENT_SUMMON_TORNADOS:
                    DoCastSelf(SPELL_SUMMON_TORNADOS);
                    break;
                case EVENT_WIND_BLAST:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    DoCastAOE(SPELL_WIND_BLAST);
                    events.RescheduleEvent(EVENT_SLICING_GALE, 12s);
                    events.ScheduleEvent(EVENT_FINISH_WIND_BLAST, 11s);
                    events.Repeat(60s);
                    break;
                case EVENT_FINISH_WIND_BLAST:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_HURRICANE:
                    DoCastSelf(SPELL_HURRICANE);
                    if (GameObject* effect = instance->GetGameObject(DATA_SKYWALL_DJIN_TORNADO))
                        effect->SetGoState(GO_STATE_ACTIVE);
                    events.ScheduleEvent(EVENT_REENGAGE_PLAYERS, 15s);

                    for (ObjectGuid guid : summons)
                        if (Creature* creature = ObjectAccessor::GetCreature(*me, guid))
                            if (creature->GetEntry() == NPC_TORNADO)
                                creature->DespawnOrUnsummon(4s + 500ms);
                    break;
                case EVENT_REENGAGE_PLAYERS:
                    if (GameObject* effect = instance->GetGameObject(DATA_SKYWALL_DJIN_TORNADO))
                        effect->SetGoState(GO_STATE_READY);
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_SLICING_GALE, 1s);
                    events.ScheduleEvent(EVENT_WIND_BLAST, 5s);
                    events.ScheduleEvent(EVENT_SUMMON_TORNADOS, 17s);
                    break;
                default:
                    break;
            }
        }
    }
private:
    ObjectGuid _windBlastTriggerGUID;
};

struct npc_conclave_of_wind_ravenous_creeper_trigger : public ScriptedAI
{
    npc_conclave_of_wind_ravenous_creeper_trigger(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        DoCastSelf(SPELL_NURTURE_VISUAL);
        _events.ScheduleEvent(EVENT_SUMMON_RAVENOUS_CREEPER, 8s + 250ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SUMMON_RAVENOUS_CREEPER:
                    DoCastSelf(SPELL_NURTURE_SUMMON, true);
                    break;
                default:
                    break;
            }
        }
    }
private:
    EventMap _events;
};

CircleBoundary const anshalPlatformCircle(Position(-47.953f, 1053.439f), MAX_HOME_POSITION_DISTANCE);
CreatureBoundary const AnshalPlatformBoundary = { &anshalPlatformCircle };

struct npc_conclave_of_wind_ravenous_creeper : public ScriptedAI
{
    npc_conclave_of_wind_ravenous_creeper(Creature* creature) : ScriptedAI(creature)
    {
        Initialize();
    }

    void Initialize()
    {
        me->SetReactState(REACT_PASSIVE);
        SetBoundary(&AnshalPlatformBoundary);
    }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_ATTACK_PLAYERS, 1s + 500ms);
    }

    void AttackStart(Unit* who) override
    {
        if (ConclaveHandler::IsTargetOnPlatform(WesternPlatformCenterPosition, who))
            ScriptedAI::AttackStart(who);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->SetLastDamagedTime(0);
        me->SetCannotReachTarget(false);
        me->ResetSpellFocusInfo();
        me->GetMotionMaster()->MoveTargetedHome();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ATTACK_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    break;
                default:
                    break;
            }
        }

        if (!me->IsInCombat() || me->HasReactState(REACT_PASSIVE))
            return;

        ConclaveHandler::UpdatePlatformVictim(*this, me, WesternPlatformCenterPosition);
        DoMeleeAttackIfReady();
    }
private:
    EventMap _events;
};

class spell_conclave_of_wind_winds_pre_effect_warning : public AuraScript
{
    void OnAuraRemoveHandler(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired))
            if (Unit* caster = GetCaster())
                if (Creature* conclave = caster->ToCreature())
                    if (conclave->IsAIEnabled())
                        conclave->AI()->DoAction(ACTION_NO_NEARBY_PLAYER);
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_conclave_of_wind_winds_pre_effect_warning::OnAuraRemoveHandler, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_conclave_of_wind_teleport_to_center : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        if (Creature* creature = GetCaster()->ToCreature())
            dest.Relocate(creature->GetHomePosition());
    }

    void Register() override
    {
        OnDestinationTargetSelect.Register(&spell_conclave_of_wind_teleport_to_center::SetDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

class spell_conclave_of_wind_winds : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
            {
                SPELL_WITHERING_WINDS_DAMAGE,
                SPELL_CHILLING_WINDS_DAMAGE,
                SPELL_DEAFENING_WINDS_DAMAGE
            });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* owner = GetUnitOwner();
        uint8 tickNumber = aurEff->GetTickNumber();
        int32 damage = std::min<uint32>(1500 * tickNumber, 150000);
        uint32 spellId = 0;
        switch (owner->GetEntry())
        {
            case BOSS_ANSHAL:
                spellId = SPELL_WITHERING_WINDS_DAMAGE;
                break;
            case BOSS_NEZIR:
                spellId = SPELL_CHILLING_WINDS_DAMAGE;
                break;
            case BOSS_ROHASH:
                spellId = SPELL_DEAFENING_WINDS_DAMAGE;
                break;
            default:
                break;
        }

        if (spellId)
            owner->CastSpell(owner, spellId, CastSpellExtraArgs(true).AddSpellBP0(damage));
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_conclave_of_wind_winds::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class spell_conclave_of_wind_wind_blast : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (Creature* rohash = instance->GetCreature(DATA_ROHASH))
                if (Creature* trigger = ObjectAccessor::GetCreature(*GetCaster(), rohash->AI()->GetGUID(DATA_WIND_BLAST_TRIGGER)))
                    target = trigger;
    }

    void Register() override
    {
        OnObjectTargetSelect.Register(&spell_conclave_of_wind_wind_blast::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class spell_conclave_of_wind_wind_blast_AuraScript : public AuraScript
{
    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, GetSpellInfo()->Effects[EFFECT_0].TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_conclave_of_wind_wind_blast_AuraScript::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_conclave_of_wind_wind_blast_triggered : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (Creature* rohash = instance->GetCreature(DATA_ROHASH))
                if (Creature* trigger = ObjectAccessor::GetCreature(*GetCaster(), rohash->AI()->GetGUID(DATA_WIND_BLAST_TRIGGER)))
                    target = trigger;
    }

    void Register() override
    {
        OnObjectTargetSelect.Register(&spell_conclave_of_wind_wind_blast_triggered::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class spell_conclave_of_wind_wind_blast_effect : public SpellScript
{
    void CopyTargets(std::list<WorldObject*>& targets)
    {
        _targets = targets;
    }

    void StoreTargets(std::list<WorldObject*>& targets)
    {
        targets = _targets;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_conclave_of_wind_wind_blast_effect::CopyTargets, EFFECT_0, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
        OnObjectAreaTargetSelect.Register(&spell_conclave_of_wind_wind_blast_effect::StoreTargets, EFFECT_1, TARGET_UNIT_CONE_CASTER_TO_DEST_ENTRY);
    }

private:
    std::list<WorldObject*> _targets;
};

class spell_conclave_of_wind_hurricane : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HURRICANE_RIDE_VEHICLE });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_HURRICANE_RIDE_VEHICLE, true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_conclave_of_wind_hurricane::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_conclave_of_wind_hurricane_ride_vehicle : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (ObjectGuid guid = instance->GetGuidData(DATA_FREE_HURRICANE_VEHICLE))
                if (Creature* hurricane = ObjectAccessor::GetCreature(*GetCaster(), guid))
                    target = hurricane;
    }

    void Register() override
    {
        OnObjectTargetSelect.Register(&spell_conclave_of_wind_hurricane_ride_vehicle::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class spell_conclave_of_wind_toxic_spores : public SpellScript
{    // Handle the cast as non-triggered to inform the client and its addons properly
    void HandleCast(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->CastSpell(GetHitUnit(), GetSpellInfo()->Effects[effIndex].TriggerSpell);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_conclave_of_wind_toxic_spores::HandleCast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

class spell_conclave_of_wind_sleet_storm : public SpellScript
{
    bool Load() override
    {
        _targetCount = 0;
        return true;
    }

    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = targets.size();
    }

    void SplitDamage()
    {
        if (!_targetCount)
            return;

        SetHitDamage(GetHitDamage() / _targetCount);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_conclave_of_wind_sleet_storm::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnHit.Register(&spell_conclave_of_wind_sleet_storm::SplitDamage);
    }

private:
    uint32 _targetCount;
};
}

void AddSC_boss_conclave_of_wind()
{
    using namespace ThroneOfTheFourWinds;
    using namespace ThroneOfTheFourWinds::ConclaveOfWind;
    RegisterThroneOfTheFourWindsCreatureAI(boss_anshal);
    RegisterThroneOfTheFourWindsCreatureAI(boss_nezir);
    RegisterThroneOfTheFourWindsCreatureAI(boss_rohash);
    RegisterThroneOfTheFourWindsCreatureAI(npc_conclave_of_wind_ravenous_creeper_trigger);
    RegisterThroneOfTheFourWindsCreatureAI(npc_conclave_of_wind_ravenous_creeper);
    RegisterSpellScript(spell_conclave_of_wind_winds_pre_effect_warning);
    RegisterSpellScript(spell_conclave_of_wind_teleport_to_center);
    RegisterSpellScript(spell_conclave_of_wind_winds);
    RegisterSpellAndAuraScriptPair(spell_conclave_of_wind_wind_blast, spell_conclave_of_wind_wind_blast_AuraScript);
    RegisterSpellScript(spell_conclave_of_wind_wind_blast_triggered);
    RegisterSpellScript(spell_conclave_of_wind_wind_blast_effect);
    RegisterSpellScript(spell_conclave_of_wind_hurricane);
    RegisterSpellScript(spell_conclave_of_wind_hurricane_ride_vehicle);
    RegisterSpellScript(spell_conclave_of_wind_toxic_spores);
    RegisterSpellScript(spell_conclave_of_wind_sleet_storm);
}
