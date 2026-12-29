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

#include "halls_of_origination.h"
#include "ScriptMgr.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

namespace HallsOfOrigination::Trash
{
template<class AI>
AI* GetNormalAI(Creature* creature)
{
    return creature->GetMap()->IsHeroic() ? nullptr : GetHallsOfOriginationAI<AI>(creature);
}

enum VaultSpells
{
    SPELL_CLOBBER       = 77373,
    SPELL_STONE_THROW   = 77389
};

struct npc_hoo_stone_trogg : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void AttackStart(Unit* target) override
    {
        if (me->GetEntry() == NPC_STONE_TROGG_ROCK_FLINGER)
            AttackStartCaster(target, 28.0f);
        else
            ScriptedAI::AttackStart(target);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _timer = me->GetEntry() == NPC_STONE_TROGG_BRUTE ? 4s : 1s;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _timer -= Milliseconds(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_timer <= 0ms)
        {
            if (me->GetEntry() == NPC_STONE_TROGG_ROCK_FLINGER)
            {
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 40.0f, true))
                    DoCast(target, SPELL_STONE_THROW);
                _timer = 4s;
                return;
            }

            _timer = DoCastVictim(SPELL_CLOBBER) == SPELL_CAST_OK ? 6s : 1s;
        }

        DoMeleeAttackIfReady();
    }

private:
    Milliseconds _timer = 0ms;
};

enum MagicSpells
{
    SPELL_CHANNEL_FLUX          = 74697,
    SPELL_ENERGY_FLUX           = 82382,
    SPELL_ENERGY_FLUX_TRIGGER   = 82377,
    SPELL_ENERGY_FLUX_PERIODIC  = 74044,
    SPELL_STAR_SHOCK            = 74791,
    SPELL_ARCANE_BARRAGE        = 81013,
    SPELL_ARCANE_ENERGY         = 74881,
    SPELL_ARCANE_BURST          = 74888
};

struct npc_hoo_spatial_flux : public ScriptedAI
{
    explicit npc_hoo_spatial_flux(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _timer = 5s;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _timer -= Milliseconds(diff);
        if (_timer <= 0ms)
        {
            DoCastSelf(SPELL_ENERGY_FLUX);
            _timer = 12s;
        }
    }

private:
    Milliseconds _timer = 0ms;
};

// The beam endpoint is a six-second summon made by the selected player.
struct npc_hoo_energy_flux : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void IsSummonedBy(Unit* summoner) override
    {
        _target = summoner->GetGUID();
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetSpeedRate(MOVE_RUN, 0.6f);
        DoCastSelf(SPELL_ENERGY_FLUX_TRIGGER, true);
        DoCastSelf(SPELL_ENERGY_FLUX_PERIODIC, true);
    }

    void UpdateAI(uint32 diff) override
    {
        _timer -= Milliseconds(diff);
        if (_timer > 0ms)
            return;
        _timer = 400ms;
        if (Player* player = ObjectAccessor::GetPlayer(*me, _target))
        {
            if (player->IsAlive() && player->IsInCombat())
            {
                if (me->GetExactDist2d(player) > 0.5f)
                    me->GetMotionMaster()->MovePoint(0, player->GetPosition());
                return;
            }
        }
        me->DespawnOrUnsummon();
    }

private:
    ObjectGuid _target;
    Milliseconds _timer = 0ms;
};

struct npc_hoo_flux_animator : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        _timer = 1s;
    }

    void AttackStart(Unit* target) override
    {
        AttackStartCaster(target, 30.0f);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->InterruptNonMeleeSpells(true, SPELL_CHANNEL_FLUX);
        _timer = 2s;
    }

    void UpdateAI(uint32 diff) override
    {
        _timer -= Milliseconds(diff);
        if (_timer > 0ms || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (!IsEngaged() && me->IsAlive())
        {
            if (Creature* flux = me->FindNearestCreature(NPC_SPATIAL_FLUX_TRASH, 30.0f))
                DoCast(flux, SPELL_CHANNEL_FLUX);
            _timer = 3s;
            return;
        }

        if (UpdateVictim())
        {
            DoCastSelf(SPELL_ARCANE_BARRAGE);
            _timer = 4s;
        }
    }

private:
    Milliseconds _timer = 0ms;
};

struct npc_hoo_star_shard : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustEngagedWith(Unit* /*who*/) override { _timer = 2s; }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _timer -= Milliseconds(diff);
        if (_timer <= 0ms)
        {
            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 10.0f, true))
                DoCast(target, SPELL_STAR_SHOCK);
            _timer = 3s;
        }
        DoMeleeAttackIfReady();
    }

private:
    Milliseconds _timer = 0ms;
};

struct npc_hoo_spatial_anomaly : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        me->SetPower(POWER_ENERGY, 0);
        me->RemoveAurasDueToSpell(SPELL_ARCANE_ENERGY);
    }

    void OnSpellCastFinished(SpellInfo const* spell, SpellFinishReason reason) override
    {
        if (spell->Id == SPELL_ARCANE_BURST && reason == SPELL_FINISHED_SUCCESSFUL_CAST)
        {
            me->RemoveAurasDueToSpell(SPELL_ARCANE_ENERGY);
            me->SetPower(POWER_ENERGY, 0);
        }
    }
};

// 74880 - Arcane Energy. The first effect procs the ten-stack growth on
// melee hits. The second is a periodic check with no trigger spell in 15595.
class spell_hoo_arcane_energy : public AuraScript
{
    bool Load() override
    {
        return GetUnitOwner()->GetMapId() == 644 && !GetUnitOwner()->GetMap()->IsHeroic();
    }

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_ARCANE_ENERGY, SPELL_ARCANE_BURST });
    }

    void CheckEnergy(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        uint32 stacks = target->GetAuraCount(SPELL_ARCANE_ENERGY);
        target->SetPower(POWER_ENERGY, stacks * 10);
        if (stacks >= 10 && target->IsInCombat() && !target->HasUnitState(UNIT_STATE_CASTING))
            target->CastSpell(target, SPELL_ARCANE_BURST);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_hoo_arcane_energy::CheckEnergy, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 81013 - Arcane Barrage, 82382 - Energy Flux
class spell_hoo_random_player : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetMapId() == 644 && !GetCaster()->GetMap()->IsHeroic();
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !target->IsPlayer(); });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_hoo_random_player::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

enum LifeSpells
{
    SPELL_SHOOT             = 75958,
    SPELL_ENTANGLING_SHOT   = 75961,
    SPELL_TRANQUILITY       = 75940,
    SPELL_SQUEEZE           = 76026,
    SPELL_SQUEEZE_RIDE      = 76038,
    SPELL_FLOURISH          = 75994
};

enum LifeEvents
{
    EVENT_SHOOT = 1,
    EVENT_ENTANGLING_SHOT,
    EVENT_TRANQUILITY
};

struct npc_hoo_lifewarden_nymph : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void AttackStart(Unit* target) override
    {
        AttackStartCaster(target, 30.0f);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->MakeInterruptable(true);
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHOOT, 500ms);
        _events.ScheduleEvent(EVENT_ENTANGLING_SHOT, 4s, 6s);
        _events.ScheduleEvent(EVENT_TRANQUILITY, 12s, 15s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_SHOOT:
                DoCastVictim(SPELL_SHOOT);
                _events.Repeat(2500ms);
                break;
            case EVENT_ENTANGLING_SHOT:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, [inRange = SpellTargetSelector(me, SPELL_ENTANGLING_SHOT)](Unit* unit)
                    {
                        return unit->IsPlayer() && inRange(unit);
                    }))
                    DoCast(target, SPELL_ENTANGLING_SHOT);
                _events.Repeat(11s, 14s);
                break;
            case EVENT_TRANQUILITY:
                DoCastSelf(SPELL_TRANQUILITY);
                _events.Repeat(28s, 32s);
                break;
        }
    }

private:
    EventMap _events;
};

struct npc_hoo_living_vine : public ScriptedAI
{
    explicit npc_hoo_living_vine(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _timer = 5s;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _timer -= Milliseconds(diff);
        if (_timer <= 0ms)
        {
            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, [](Unit* unit)
                {
                    return unit->IsPlayer() && !unit->GetVehicle() && !unit->HasAura(SPELL_SQUEEZE);
                }))
                DoCast(target, SPELL_SQUEEZE);
            _timer = 15s;
        }
    }

private:
    Milliseconds _timer = 0ms;
};

// 76026 - Squeeze. A player boards the vine for the stun's duration.
// Removing the stun early must release the player as well.
class spell_hoo_squeeze : public AuraScript
{
    bool Load() override
    {
        return GetUnitOwner()->GetMapId() == 644 && !GetUnitOwner()->GetMap()->IsHeroic();
    }

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_SQUEEZE_RIDE });
    }

    void Grab(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* vine = GetCaster())
            if (!GetTarget()->GetVehicle())
                GetTarget()->CastSpell(vine, SPELL_SQUEEZE_RIDE, true);
    }

    void Release(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* vine = GetCaster())
            vine->RemoveAurasDueToSpell(SPELL_SQUEEZE_RIDE, GetTarget()->GetGUID());
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_hoo_squeeze::Grab, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove.Register(&spell_hoo_squeeze::Release, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_hoo_seedling_pod : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_FLOURISH, true);
    }
};

enum VoidSpells
{
    SPELL_DARKNESS_STATE        = 77458,
    SPELL_VOID_INFUSION         = 77470,
    SPELL_VOID_INFUSION_VISUAL  = 77591,
    SPELL_GROW                  = 77466,
    SPELL_VOID_BURST            = 77475,
    SPELL_SHADOW_BOLT_VOLLEY    = 76146,
    SPELL_ANTI_MAGIC_PRISON     = 76903
};

enum VoidEvents
{
    EVENT_VOID_BURST = 1,
    EVENT_SHADOW_BOLT_VOLLEY,
    EVENT_ANTI_MAGIC_PRISON
};

struct npc_hoo_void_lord : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        // The template applies all three auras at spawn. Infusion's 30-second
        // growth belongs to the pull, even if the players arrive much later.
        me->RemoveAurasDueToSpell(SPELL_VOID_INFUSION);
        me->RemoveAurasDueToSpell(SPELL_VOID_INFUSION_VISUAL);
        me->RemoveAurasDueToSpell(SPELL_GROW);
        _events.Reset();
    }

    void JustReachedHome() override
    {
        // HomeMovementGenerator reapplies the template auras on arrival.
        Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoCastSelf(SPELL_VOID_INFUSION, true);
        _events.ScheduleEvent(EVENT_VOID_BURST, 30s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_VOID_BURST:
                me->RemoveAurasDueToSpell(SPELL_DARKNESS_STATE);
                me->RemoveAurasDueToSpell(SPELL_ANTI_MAGIC_PRISON);
                DoCastSelf(SPELL_VOID_BURST);
                _events.ScheduleEvent(EVENT_SHADOW_BOLT_VOLLEY, 5s);
                break;
            case EVENT_SHADOW_BOLT_VOLLEY:
                DoCastAOE(SPELL_SHADOW_BOLT_VOLLEY);
                _events.Repeat(8s, 10s);
                break;
        }

        if (!me->HasAura(SPELL_DARKNESS_STATE))
            DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

struct npc_hoo_void_seeker : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_ANTI_MAGIC_PRISON, 1s);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->InterruptNonMeleeSpells(true, SPELL_ANTI_MAGIC_PRISON);
        me->MakeInterruptable(true);
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHADOW_BOLT_VOLLEY, 2s, 4s);
        _events.ScheduleEvent(EVENT_ANTI_MAGIC_PRISON, 7s, 10s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsAlive() || (IsEngaged() && !UpdateVictim()))
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_SHADOW_BOLT_VOLLEY:
                DoCastAOE(SPELL_SHADOW_BOLT_VOLLEY);
                _events.Repeat(8s, 10s);
                break;
            case EVENT_ANTI_MAGIC_PRISON:
                if (!IsEngaged())
                {
                    // Only the pre-pull channel is allowed to target a friendly
                    // creature. It must not consume the combat cooldown.
                    if (Creature* lord = me->FindNearestCreature(41364, 20.0f))
                        if (!lord->IsInCombat())
                            DoCast(lord, SPELL_ANTI_MAGIC_PRISON, TRIGGERED_IGNORE_TARGET_CHECK | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD);
                    _events.Repeat(2s);
                }
                else
                {
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 20.0f, true, true, -SPELL_ANTI_MAGIC_PRISON))
                        DoCast(target, SPELL_ANTI_MAGIC_PRISON);
                    _events.Repeat(30s);
                }
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};
}

void AddSC_halls_of_origination_trash()
{
    using namespace HallsOfOrigination::Trash;
    RegisterCreatureAIWithFactory(npc_hoo_stone_trogg, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_hoo_spatial_flux, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_hoo_energy_flux, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_hoo_flux_animator, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_hoo_star_shard, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_hoo_spatial_anomaly, GetNormalAI);
    RegisterSpellScript(spell_hoo_arcane_energy);
    RegisterSpellScript(spell_hoo_random_player);
    RegisterCreatureAIWithFactory(npc_hoo_lifewarden_nymph, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_hoo_living_vine, GetNormalAI);
    RegisterSpellScript(spell_hoo_squeeze);
    RegisterCreatureAIWithFactory(npc_hoo_seedling_pod, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_hoo_void_lord, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_hoo_void_seeker, GetNormalAI);
}
