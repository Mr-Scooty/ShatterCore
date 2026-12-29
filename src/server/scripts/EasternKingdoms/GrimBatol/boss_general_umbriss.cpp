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

#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedMovement.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "Player.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "grim_batol.h"

namespace GrimBatol::GeneralUmbriss
{
enum Spells
{
    // General Umbriss
    SPELL_BLEEDING_WOUND                = 74846,
    SPELL_BLITZ_SUMMON_TRIGGER          = 74668,
    SPELL_BLITZ                         = 74670,
    SPELL_BLITZ_DAMAGE                  = 74675,
    SPELL_GROUND_SIEGE_SUMMON_TRIGGER   = 74640,
    SPELL_GROUND_SIEGE                  = 74634,
    SPELL_SUMMON_SKARDYN                = 74859,
    SPELL_FRENZY                        = 74853,

    // Troggs
    SPELL_CLAW_PUNCTURE                 = 76507,
    SPELL_MODGUDS_MALADY                = 74837,
    SPELL_MODGUDS_MALICE                = 74699,
    SPELL_MODGUDS_MALICE_HC             = 90169,
    SPELL_MODGUDS_MALICE_SPREAD         = 90170,

    // Battered Dragon
    SPELL_ENGULFING_FLAMES              = 74040,
    SPELL_ENGULFING_FLAMES_HC           = 90904,
};

enum Events
{
    // General Umbriss
    EVENT_BLEEDING_WOUND = 1,
    EVENT_BLITZ,
    EVENT_GROUND_SIEGE,
    EVENT_SUMMON_SKARDYN,

    // Skardyn
    EVENT_ATTACK_PLAYER,
    EVENT_CLAW_PUNCTURE,
};

enum Texts
{
    SAY_BOMBARDMENT             = 0,
    SAY_AGGRO                   = 1,
    SAY_SUMMON_SKARDYN          = 2,
    SAY_SLAY                    = 3,
    SAY_ANNOUNCE_BLITZ          = 4,
    SAY_ANNOUNCE_GROUND_SIEGE   = 5,
    SAY_ANNOUNCE_FRENZY         = 6,
};

enum MovementPoints
{
    POINT_SKARDYN_SUMMON = 1
};

Position const MalignantTroggSummonPosition = { -705.4689f, -485.3758f, 281.0951f, 1.265874f };
Position const MalignantTroggMovePosition = { -691.993f, -456.1111f, 268.7674f };

Position const TroggDwellerSummonPositions[3] =
{
    { -723.0738f, -488.2023f, 292.2519f, 1.432476f  },
    { -749.5168f, -469.0633f, 309.0818f, 0.5629198f },
    { -697.3342f, -486.9066f, 281.0173f, 1.33856f   }
};

Position const TroggDwellerMovePositions[3] =
{
    { -718.5313f, -443.1129f, 268.7674f },
    { -729.0295f, -443.5573f, 268.7674f },
    { -693.0521f, -458.2517f, 268.7674f }
};

struct boss_general_umbriss : public BossAI
{
    boss_general_umbriss(Creature* creature) : BossAI(creature, DATA_GENERAL_UMBRISS)
    {
        Initialize();
    }

    void Reset() override
    {
        _Reset();
        Initialize();
        me->ApplySpellImmune(0, IMMUNITY_ID, !IsHeroic() ? SPELL_ENGULFING_FLAMES : SPELL_ENGULFING_FLAMES_HC, true);
    }

    void Initialize()
    {
        _frenzyCasted = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_SUMMON_SKARDYN, Seconds(6));
        events.ScheduleEvent(EVENT_BLEEDING_WOUND, Seconds(11));
        events.ScheduleEvent(EVENT_GROUND_SIEGE, Seconds(25) + Milliseconds(500));
        events.ScheduleEvent(EVENT_BLITZ, Seconds(16));
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        summons.DespawnAll();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        summons.DespawnAll();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _DespawnAtEvade();
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_BLITZ_STALKER:
                me->StopMoving();
                me->SetFacingToObject(summon);
                DoCast(summon, SPELL_BLITZ);
                break;
            case NPC_GROUND_SIEGE_STALKER:
                me->SetFacingToObject(summon);
                DoCast(summon, SPELL_GROUND_SIEGE);
                Talk(SAY_ANNOUNCE_GROUND_SIEGE);
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        bool frenzy = IsHeroic() ? me->HealthBelowPct(30) : int64(me->GetHealth()) - damage <= me->CountPctFromMaxHealth(30);
        if (!_frenzyCasted && frenzy)
        {
            _frenzyCasted = true;
            if (!IsHeroic())
                events.CancelEvent(EVENT_SUMMON_SKARDYN);

            DoCastSelf(SPELL_FRENZY, true);
        }
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_FRENZY)
            Talk(SAY_ANNOUNCE_FRENZY);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spell) override
    {
        if (!IsHeroic() && spell->Id == SPELL_BLITZ_DAMAGE)
            PauseChaseForKnockback(me, target, scheduler);
    }

    // A Blitz across the landing can put the usual chase destination
    // (one combat reach from the tank) on the edge of a blocked polygon.
    // Follow a complete path to the tank, stopping at melee range. Keep
    // the original chase underneath so it resumes if the tank moves.
    void MovementInform(uint32 type, uint32 id) override
    {
        if (IsHeroic() || type != POINT_MOTION_TYPE || id != EVENT_CHARGE)
            return;

        // Wait for the charge movement generator to finish before
        // starting the return trip, ahead of the next chase update.
        scheduler.Schedule(Milliseconds(1), [this](TaskContext)
        {
            ReturnToTank();
        });
    }

    void ReturnToTank()
    {
        Unit* victim = me->GetVictim();
        if (!victim || me->GetMotionMaster()->GetCurrentMovementGeneratorType() != CHASE_MOTION_TYPE ||
            victim->IsFalling() || std::abs(me->GetPositionZ() - victim->GetPositionZ()) > 2.0f ||
            !victim->isInAccessiblePlaceFor(me) || !me->IsWithinLOSInMap(victim))
            return;

        if (!me->IsWithinMeleeRange(victim))
        {
            PathGenerator path(me);
            if (!path.CalculatePath(me->GetPosition(), victim->GetPosition()) ||
                path.GetPathType() != PATHFIND_NORMAL || path.GetPath().size() < 2)
                return;

            path.ShortenPathUntilDist(path.GetEndPosition(), me->GetCombatReach() + victim->GetCombatReach());
            Movement::MoveSplineInit move(me);
            move.MovebyPath(path.GetPath());
            move.SetWalk(false);
            move.SetFacing(victim);
            me->GetMotionMaster()->LaunchMoveSpline(std::move(move), 0, MOTION_SLOT_CONTROLLED);
        }

        me->SetCannotReachTarget(false);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        scheduler.Update(diff);
        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BLEEDING_WOUND:
                    DoCastVictim(SPELL_BLEEDING_WOUND);
                    events.Repeat(IsHeroic() ? Seconds(10) + Milliseconds(500) : Seconds(25));
                    break;
                case EVENT_BLITZ:
                    DoCastAOE(SPELL_BLITZ_SUMMON_TRIGGER, true);
                    events.Repeat(Seconds(23));
                    break;
                case EVENT_GROUND_SIEGE:
                    DoCastAOE(SPELL_GROUND_SIEGE_SUMMON_TRIGGER, true);
                    events.Repeat(Seconds(23));
                    break;
                case EVENT_SUMMON_SKARDYN:
                    summons.RemoveNotExisting();
                    if (!IsHeroic() || (!summons.HasEntry(NPC_MALIGNANT_TROGG) && !summons.HasEntry(NPC_TROGG_DWELLER)))
                    {
                        Talk(SAY_SUMMON_SKARDYN);
                        DoCastAOE(SPELL_SUMMON_SKARDYN); // sends a event but since event_scripts does not support multiple spawns...
                        // Keeping the Malignant Trogg under control prevents a second
                        // one spawning, but the three dwellers still join each wave.
                        if (IsHeroic() || !HasLivingMalignantTrogg())
                            SummonTrogg(NPC_MALIGNANT_TROGG, MalignantTroggSummonPosition, MalignantTroggMovePosition);
                        for (uint8 i = 0; i < 3; ++i)
                            SummonTrogg(NPC_TROGG_DWELLER, TroggDwellerSummonPositions[i], TroggDwellerMovePositions[i]);
                    }
                    events.Repeat(Seconds(23));
                    break;
                default:
                    break;
            }
        }
        DoMeleeAttackIfReady();
    }

private:
    bool HasLivingMalignantTrogg() const
    {
        for (ObjectGuid guid : summons)
            if (Creature* trogg = me->GetMap()->GetCreature(guid))
                if (trogg->GetEntry() == NPC_MALIGNANT_TROGG && trogg->IsAlive())
                    return true;

        return false;
    }

    void SummonTrogg(uint32 entry, Position const& ledge, Position const& landing)
    {
        Creature* trogg = DoSummon(entry, ledge, 5000);
        if (!trogg)
            return;

        if (IsHeroic())
            trogg->GetMotionMaster()->MovePoint(POINT_SKARDYN_SUMMON, landing, false);
        else
        {
            trogg->SetReactState(REACT_PASSIVE);
            trogg->GetMotionMaster()->MoveJumpWithGravity(landing, 19.0f, 19.29f, POINT_SKARDYN_SUMMON);
        }
    }

    bool _frenzyCasted;
};

struct npc_umbriss_skardyn : public ScriptedAI
{
    npc_umbriss_skardyn(Creature* creature) : ScriptedAI(creature)
    {
        _infected = false;
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (pointId == POINT_SKARDYN_SUMMON && (type == POINT_MOTION_TYPE || (!IsHeroic() && type == EFFECT_MOTION_TYPE)))
            _events.ScheduleEvent(EVENT_ATTACK_PLAYER, Milliseconds(1));
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_MODGUDS_MALICE || spell->Id == SPELL_MODGUDS_MALICE_HC)
            _infected = true;
    }

    void JustEngagedWith(Unit* /*victim*/) override
    {
        _events.ScheduleEvent(EVENT_CLAW_PUNCTURE, Seconds(6), Seconds(7));
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (_infected || me->GetEntry() == NPC_MALIGNANT_TROGG)
        {
            DoCastAOE(SPELL_MODGUDS_MALADY, true);
            if (IsHeroic())
                DoCastAOE(SPELL_MODGUDS_MALICE_SPREAD, true);
        }
        me->DespawnOrUnsummon(Seconds(5));
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->IsInCombat() && !UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ATTACK_PLAYER:
                    if (!IsHeroic())
                        me->SetReactState(REACT_AGGRESSIVE);
                    if (Player* player = me->SelectNearestPlayer(100.0f))
                        me->AI()->AttackStart(player);
                    break;
                case EVENT_CLAW_PUNCTURE:
                    if (Unit* victim = me->GetVictim())
                        DoCast(victim, SPELL_CLAW_PUNCTURE);
                    _events.Repeat(Seconds(6), Seconds(7));
                    break;
                default:
                    break;
            }
        }
        DoMeleeAttackIfReady();
    }
private:
    EventMap _events;
    bool _infected;
};

// The force casts have a map-wide radius. Select a player in range of
// the corresponding attack before making that player summon the marker.
static void FilterAttackTargets(Unit* caster, std::list<WorldObject*>& targets, float range)
{
    if (caster->GetMap()->IsHeroic())
        return;

    targets.remove_if([caster, range](WorldObject* target)
    {
        Player* player = target->ToPlayer();
        return !player || !player->IsAlive() || !caster->IsEngagedBy(player) || caster->GetExactDist2d(player) > range;
    });
}

class spell_umbriss_summon_blitz_trigger : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        FilterAttackTargets(GetCaster(), targets, 55.0f);
        if (targets.empty())
            return;

        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* target = GetHitUnit();
        target->CastSpell(target, GetSpellInfo()->Effects[effIndex].TriggerSpell, true);

        if (Creature* umbriss = GetCaster()->ToCreature())
            umbriss->AI()->Talk(SAY_ANNOUNCE_BLITZ, target);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_umbriss_summon_blitz_trigger::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget.Register(&spell_umbriss_summon_blitz_trigger::HandleSummon, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

class spell_umbriss_summon_ground_siege_trigger : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        FilterAttackTargets(GetCaster(), targets, 20.0f);
        if (targets.empty())
            return;

        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->CastSpell(GetHitUnit(), GetSpellInfo()->Effects[effIndex].TriggerSpell, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_umbriss_summon_ground_siege_trigger::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget.Register(&spell_umbriss_summon_ground_siege_trigger::HandleSummon, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

class spell_umbriss_bleeding_wound : public AuraScript
{
    void HandleRemoval(AuraEffect const* aurEff)
    {
        Unit* owner = GetUnitOwner();
        if (!owner)
            return;

        bool const heroic = owner->GetMap()->IsHeroic();
        if (heroic ? owner->GetHealthPct() >= 90.0f : owner->HealthAbovePct(90))
        {
            // Removing the aura stops future ticks. The current tick still
            // deals damage unless its default action is also cancelled.
            if (!heroic)
                PreventDefaultAction();
            aurEff->GetBase()->Remove();
        }
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_umbriss_bleeding_wound::HandleRemoval, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
    }
};
}

void AddSC_boss_general_umbriss()
{
    using namespace GrimBatol;
    using namespace GrimBatol::GeneralUmbriss;
    RegisterGrimBatolCreatureAI(boss_general_umbriss);
    RegisterGrimBatolCreatureAI(npc_umbriss_skardyn);
    RegisterSpellScript(spell_umbriss_summon_blitz_trigger);
    RegisterSpellScript(spell_umbriss_summon_ground_siege_trigger);
    RegisterSpellScript(spell_umbriss_bleeding_wound);
}
