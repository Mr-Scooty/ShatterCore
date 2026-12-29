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

#include "grim_batol.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

namespace GrimBatol::Trash
{
template<class AI>
AI* GetNormalAI(Creature* creature)
{
    return creature->GetMap()->IsHeroic() ? nullptr : GetGrimBatolAI<AI>(creature);
}

enum TwilightSpells
{
    SPELL_BLAZING_TWILIGHT_SHIELD = 76314,
    SPELL_CORRUPTED_FLAME         = 76332,
    SPELL_TWISTED_ARCANE          = 76340,
    SPELL_TWILIGHT_BOLT           = 76369,
    SPELL_WARPED_TWILIGHT         = 76370,
    SPELL_MEAT_GRINDER            = 76411,
    SPELL_DIZZY                   = 76415,
    SPELL_SHADOW_BOLT             = 76416,
    SPELL_MORTAL_STRIKE           = 76727,
    SPELL_FLURRY_OF_BLOWS         = 76729,
    SPELL_FIRE_ENCHANT            = 76822,
    SPELL_ICE_ENCHANT             = 76823,
    SPELL_POLYMORPH               = 76826,
    SPELL_TWISTED_ARCANE_PERIODIC = 79446,
    SPELL_SHADOW_WEAVE            = 90678
};

enum TwilightEvents
{
    EVENT_BLAZING_TWILIGHT_SHIELD = 1,
    EVENT_CORRUPTED_FLAME,
    EVENT_MEAT_GRINDER,
    EVENT_SHADOW_BOLT,
    EVENT_SHADOW_WEAVE,
    EVENT_MORTAL_STRIKE,
    EVENT_FLURRY_OF_BLOWS
};

struct npc_gb_crimsonborne_seer : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void AttackStart(Unit* victim) override
    {
        AttackStartCaster(victim, 22.0f);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_CORRUPTED_FLAME, 1s, 3s);
        _events.ScheduleEvent(EVENT_BLAZING_TWILIGHT_SHIELD, 5s, 7s);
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
            case EVENT_CORRUPTED_FLAME:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 30.0f, true, true, -SPELL_CORRUPTED_FLAME))
                    DoCast(target, SPELL_CORRUPTED_FLAME);
                _events.Repeat(7s, 10s);
                break;
            case EVENT_BLAZING_TWILIGHT_SHIELD:
                if (Unit* ally = DoSelectLowestHpFriendly(40.0f))
                {
                    if (!ally->HasAura(SPELL_BLAZING_TWILIGHT_SHIELD) && DoCast(ally, SPELL_BLAZING_TWILIGHT_SHIELD) == SPELL_CAST_OK)
                    {
                        _events.Repeat(14s, 17s);
                        break;
                    }
                }
                _events.Repeat(2s);
                break;
            default:
                DoMeleeAttackIfReady();
                break;
        }
    }

private:
    EventMap _events;
};

struct npc_gb_azureborne_seer : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustReachedHome() override
    {
        // Returning home restores the template auras, including the periodic reapplication.
        me->RemoveAurasDueToSpell(SPELL_TWISTED_ARCANE_PERIODIC);
        me->RemoveAurasDueToSpell(SPELL_TWISTED_ARCANE);
    }

    void AttackStart(Unit* victim) override
    {
        AttackStartCaster(victim, 25.0f);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _bolt = 2s;
        _empowered = false;
        _warped = false;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _bolt -= Milliseconds(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (!_empowered && !me->HealthAbovePct(40))
        {
            _empowered = true;
            DoCastSelf(SPELL_TWISTED_ARCANE, true);
        }

        // A burst through both thresholds must not cancel the interruptible cast.
        if (!_warped && !me->HealthAbovePct(20))
        {
            _warped = DoCastAOE(SPELL_WARPED_TWILIGHT) == SPELL_CAST_OK;
            return;
        }

        if (_bolt <= 0ms)
        {
            _bolt = DoCastVictim(SPELL_TWILIGHT_BOLT) == SPELL_CAST_OK ? 9s : 1s;
            return;
        }

        DoMeleeAttackIfReady();
    }

private:
    Milliseconds _bolt = 0ms;
    bool _empowered = false;
    bool _warped = false;
};

class spell_gb_warped_twilight : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        SetHitDamage(CalculatePct(GetHitUnit()->GetMaxHealth(), GetEffectValue()));
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gb_warped_twilight::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

struct npc_gb_twilight_shadow_weaver : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void AttackStart(Unit* victim) override
    {
        AttackStartCaster(victim, 12.0f);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHADOW_BOLT, 1ms);
        _events.ScheduleEvent(EVENT_SHADOW_WEAVE, 6s, 9s);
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
            case EVENT_SHADOW_BOLT:
                DoCastVictim(SPELL_SHADOW_BOLT);
                _events.Repeat(3s, 4s);
                break;
            case EVENT_SHADOW_WEAVE:
                me->SetFacingToObject(me->GetVictim());
                DoCastAOE(SPELL_SHADOW_WEAVE);
                _events.Repeat(13s, 16s);
                break;
            default:
                DoMeleeAttackIfReady();
                break;
        }
    }

private:
    EventMap _events;
};

struct npc_gb_twilight_war_mage : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoCastSelf(urand(0, 1) ? SPELL_FIRE_ENCHANT : SPELL_ICE_ENCHANT, true);
        _polymorph = 4s;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _polymorph -= Milliseconds(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_polymorph <= 0ms)
        {
            if (Unit* player = SelectTarget(SELECT_TARGET_RANDOM, 0, 30.0f, true, false, -SPELL_POLYMORPH))
                DoCast(player, SPELL_POLYMORPH);
            _polymorph = 16s;
        }

        DoMeleeAttackIfReady();
    }

private:
    Milliseconds _polymorph = 0ms;
};

// Only the unscripted variants use this AI. The other entries keep their SmartAI.
struct npc_gb_twilight_soldier : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustAppeared() override
    {
        if (me->GetEntry() == NPC_TWILIGHT_ENFORCER)
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED | UNIT_FLAG_UNK_29);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.Reset();
        if (me->GetEntry() == NPC_TWILIGHT_ENFORCER)
            _events.ScheduleEvent(EVENT_MEAT_GRINDER, 1ms);
        else
        {
            _events.ScheduleEvent(EVENT_MORTAL_STRIKE, 1ms);
            _events.ScheduleEvent(EVENT_FLURRY_OF_BLOWS, 5s, 7s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING) || !me->IsWithinMeleeRange(me->GetVictim()))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_MEAT_GRINDER:
                DoCastSelf(SPELL_MEAT_GRINDER);
                _events.Repeat(15s, 16s);
                break;
            case EVENT_MORTAL_STRIKE:
                DoCastVictim(SPELL_MORTAL_STRIKE);
                _events.Repeat(8s, 11s);
                break;
            case EVENT_FLURRY_OF_BLOWS:
                DoCastVictim(SPELL_FLURRY_OF_BLOWS);
                _events.Repeat(15s, 18s);
                break;
            default:
                DoMeleeAttackIfReady();
                break;
        }
    }

private:
    static constexpr uint32 NPC_TWILIGHT_ENFORCER = 40448;
    EventMap _events;
};

class spell_gb_meat_grinder : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DIZZY });
    }

    void AfterSpin(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired))
            GetTarget()->CastSpell(GetTarget(), SPELL_DIZZY, true);
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_gb_meat_grinder::AfterSpin, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

enum WarlordSpells
{
    SPELL_AZURE_BLAST             = 76620,
    SPELL_CONJURE_TWISTED_VISAGE  = 76626,
    SPELL_DISARMING_BLAZE         = 76679,
    SPELL_EMPOWERING_TWILIGHT     = 76685,
    SPELL_EMPOWERING_FLAMES       = 76692,
    SPELL_CALL_TWILIGHT_DRAKE     = 76802,
    SPELL_FEED_PET                = 76816,
    SPELL_TWILIGHT_BREATH         = 76817
};

enum WarlordCreatures
{
    NPC_AZUREBORNE_WARLORD  = 39909,
    NPC_TWISTED_VISAGE      = 41040,
    NPC_EMPOWERING_FLAMES   = 41045,
    NPC_TWILIGHT_DRAKE      = 41095
};

struct npc_gb_dragonspawn_warlord : public ScriptedAI
{
    explicit npc_gb_dragonspawn_warlord(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _summons.DespawnAll();
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        if (summon->GetEntry() == NPC_EMPOWERING_FLAMES)
        {
            summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            summon->CastSpell(summon, SPELL_EMPOWERING_FLAMES, true);
        }
        else if (summon->GetEntry() == NPC_TWISTED_VISAGE)
        {
            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 40.0f, true))
                summon->AI()->AttackStart(target);
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _strike = 5s;
        _summon = 10s;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _strike -= Milliseconds(diff);
        _summon -= Milliseconds(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        bool const azure = me->GetEntry() == NPC_AZUREBORNE_WARLORD;
        if (_summon <= 0ms)
        {
            DoCastSelf(azure ? SPELL_CONJURE_TWISTED_VISAGE : SPELL_EMPOWERING_TWILIGHT);
            _summon = 22s;
            return;
        }

        if (_strike <= 0ms && me->IsWithinMeleeRange(me->GetVictim()))
        {
            if (azure)
                DoCastAOE(SPELL_AZURE_BLAST);
            else
                DoCastVictim(SPELL_DISARMING_BLAZE);

            _strike = 14s;
            return;
        }

        DoMeleeAttackIfReady();
    }

private:
    SummonList _summons;
    Milliseconds _strike = 0ms;
    Milliseconds _summon = 0ms;
};

struct npc_gb_twilight_wyrmcaller : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        if (Creature* drake = ObjectAccessor::GetCreature(*me, _drakeGUID))
            drake->DespawnOrUnsummon();
        _drakeGUID.Clear();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _feed = 6s;
        DoCastSelf(SPELL_CALL_TWILIGHT_DRAKE);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_TWILIGHT_DRAKE)
            return;

        _drakeGUID = summon->GetGUID();
        if (Unit* target = me->GetVictim())
            summon->AI()->AttackStart(target);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _feed -= Milliseconds(diff);
        if (_feed <= 0ms && !_drakeGUID.IsEmpty())
        {
            Creature* drake = ObjectAccessor::GetCreature(*me, _drakeGUID);
            if (!drake || !drake->IsAlive())
                _drakeGUID.Clear();
            else if (me->IsWithinDistInMap(drake, 25.0f) && DoCast(drake, SPELL_FEED_PET) == SPELL_CAST_OK)
                _feed = 16s;
            else
                _feed = 1s;
        }

        DoMeleeAttackIfReady();
    }

private:
    ObjectGuid _drakeGUID;
    Milliseconds _feed = 0ms;
};

struct npc_gb_twilight_drake : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustEngagedWith(Unit* /*who*/) override
    {
        _breath = 4s;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _breath -= Milliseconds(diff);
        if (_breath <= 0ms)
        {
            me->SetFacingToObject(me->GetVictim());
            DoCastAOE(SPELL_TWILIGHT_BREATH);
            _breath = 12s;
        }

        DoMeleeAttackIfReady();
    }

private:
    Milliseconds _breath = 0ms;
};

enum ElementalistSpells
{
    SPELL_SUMMON_BURNING_EMBER    = 74551,
    SPELL_SUMMON_THUNDER_SPIRIT   = 75096,
    SPELL_CHAIN_LIGHTNING         = 76578,
    SPELL_OVERCHARGE              = 76579,
    SPELL_MOLTEN_BLAST            = 76765,
    SPELL_FLAME_CONDUIT           = 76766,
    SPELL_FLAME_CONDUIT_DAMAGE    = 76768,
    SPELL_WATER_EXPLOSION         = 90524
};

// An absorbed or slain elemental can still occupy the pet slot at reset.
static void RemoveDeadElemental(Creature* summoner)
{
    if (Creature* pet = ObjectAccessor::GetCreature(*summoner, summoner->GetPetGUID()))
        if (!pet->IsAlive())
            pet->DespawnOrUnsummon();
}

struct npc_gb_earthshaper_stormbreaker : public SmartAI
{
    using SmartAI::SmartAI;

    void JustReachedHome() override
    {
        RemoveDeadElemental(me);
        SmartAI::JustReachedHome();
    }
};

struct npc_gb_twilight_elementalist : public ScriptedAI
{
    explicit npc_gb_twilight_elementalist(Creature* creature) : ScriptedAI(creature), _fire(creature->GetEntry() == NPC_TWILIGHT_FIRECATCHER) { }

    void Reset() override
    {
        RemoveDeadElemental(me);
        _summon = 3s;
    }

    void AttackStart(Unit* victim) override
    {
        AttackStartCaster(victim, 20.0f);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _summon = 0ms;
        _bolt = 1s;
        _special = 5s;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!IsEngaged() && _summon > 0ms && !me->IsInEvadeMode())
        {
            _summon -= Milliseconds(diff);
            if (_summon <= 0ms && me->GetPetGUID().IsEmpty())
                DoCastSelf(_fire ? SPELL_SUMMON_BURNING_EMBER : SPELL_SUMMON_THUNDER_SPIRIT);
            return;
        }

        if (!UpdateVictim())
            return;

        _bolt -= Milliseconds(diff);
        _special -= Milliseconds(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_special <= 0ms)
        {
            if (_fire)
            {
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 25.0f, true, true, -SPELL_FLAME_CONDUIT))
                    DoCast(target, SPELL_FLAME_CONDUIT);
                _special = 15s;
            }
            else
            {
                DoCastVictim(SPELL_OVERCHARGE);
                _special = 7s;
            }
            return;
        }

        if (_bolt <= 0ms)
        {
            DoCastVictim(_fire ? SPELL_MOLTEN_BLAST : SPELL_CHAIN_LIGHTNING);
            _bolt = _fire ? 3s : 5s;
            return;
        }

        DoMeleeAttackIfReady();
    }

private:
    static constexpr uint32 NPC_TWILIGHT_FIRECATCHER = 39870;
    bool const _fire;
    Milliseconds _summon = 0ms;
    Milliseconds _bolt = 0ms;
    Milliseconds _special = 0ms;
};

class spell_gb_flame_conduit : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_FLAME_CONDUIT_DAMAGE });
    }

    void Pulse(AuraEffect const* aurEff)
    {
        // The ally search is relative to the rooted player, not the channeler.
        PreventDefaultAction();
        GetTarget()->CastSpell(nullptr, SPELL_FLAME_CONDUIT_DAMAGE, CastSpellExtraArgs(aurEff).SetOriginalCaster(GetCasterGUID()));
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_gb_flame_conduit::Pulse, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_gb_electric_blast : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_OVERCHARGE });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (Aura const* charge = GetCaster()->GetAura(SPELL_OVERCHARGE))
            SetHitDamage(GetHitDamage() * charge->GetStackAmount());
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gb_electric_blast::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

class spell_gb_water_shell : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_WATER_EXPLOSION });
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        // Expiry, dispel and evade are not damage breaking the shell.
        if (!GetTarget()->GetMap()->IsHeroic() && aurEff->GetAmount() == 0 && GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::ByEnemySpell))
            GetTarget()->CastSpell(nullptr, SPELL_WATER_EXPLOSION, true);
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_gb_water_shell::AfterRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

enum AscendedCreatures
{
    NPC_ASCENDED_WINDWALKER    = 39414,
    NPC_ASCENDED_FLAMESEEKER   = 39415,
    NPC_ENSLAVED_BURNING_EMBER = 39892,
    NPC_ENSLAVED_ROCK          = 39900,
    NPC_ENSLAVED_WATER         = 39961,
    NPC_ENSLAVED_THUNDER       = 40269,
    NPC_ASCENDED_ROCKBREAKER   = 40272,
    NPC_ASCENDED_WATERLASHER   = 40273,
    NPC_FISSURE                = 41091
};

enum AscendedSpells
{
    SPELL_RIDE_FLAMESEEKER       = 43671,
    SPELL_ABSORB_EARTH           = 76004,
    SPELL_SHRINK_EARTH           = 76005,
    SPELL_JAGGED_ROCK_SHIELD     = 76014,
    SPELL_JAGGED_ROCKS           = 76022,
    SPELL_ABSORB_WATER           = 76029,
    SPELL_ABSORB_FIRE            = 76068,
    SPELL_ABSORB_THUNDER         = 76095,
    SPELL_CONFOUNDING_FLAMES     = 76514,
    SPELL_ERUPTING_FIRE          = 76517,
    SPELL_ALPHA_STRIKE           = 76523,
    SPELL_WINDWALK               = 76557,
    SPELL_ROCK_SMASH             = 76779,
    SPELL_FISSURE                = 76785,
    SPELL_PETRIFIED_SKIN         = 76792,
    SPELL_WATER_SPOUT            = 76794,
    SPELL_FOCUSED_GEYSER         = 76797
};

enum AscendedEvents
{
    EVENT_ABSORB_ELEMENTAL = 1,
    EVENT_WINDWALK,
    EVENT_CONFOUNDING_FLAMES,
    EVENT_ERUPTING_FIRE,
    EVENT_ROCK_SMASH,
    EVENT_PETRIFIED_SKIN,
    EVENT_WATER_SPOUT,
    EVENT_FOCUSED_GEYSER
};

struct npc_gb_ascended : public ScriptedAI
{
    explicit npc_gb_ascended(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _windwalkTargets.clear();
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_FISSURE)
        {
            _summons.Summon(summon);
            summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            summon->CastSpell(summon, SPELL_FISSURE, true);
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        switch (me->GetEntry())
        {
            case NPC_ASCENDED_WINDWALKER:
                _events.ScheduleEvent(EVENT_WINDWALK, 3s, 5s);
                break;
            case NPC_ASCENDED_FLAMESEEKER:
                _events.ScheduleEvent(EVENT_ERUPTING_FIRE, 2s, 4s);
                _events.ScheduleEvent(EVENT_CONFOUNDING_FLAMES, 5s, 7s);
                break;
            case NPC_ASCENDED_ROCKBREAKER:
                _events.ScheduleEvent(EVENT_PETRIFIED_SKIN, 3s, 5s);
                _events.ScheduleEvent(EVENT_ROCK_SMASH, 6s, 9s);
                break;
            case NPC_ASCENDED_WATERLASHER:
                _events.ScheduleEvent(EVENT_WATER_SPOUT, 1s, 3s);
                break;
        }

        _events.ScheduleEvent(EVENT_ABSORB_ELEMENTAL, 12s, 16s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (me->HasAura(SPELL_WINDWALK))
        {
            _strike -= Milliseconds(diff);
            if (_strike <= 0ms && !_windwalkTargets.empty())
            {
                ObjectGuid guid = _windwalkTargets.back();
                _windwalkTargets.pop_back();
                if (Player* target = ObjectAccessor::GetPlayer(*me, guid))
                    if (target->IsAlive() && me->IsInCombatWith(target) && me->IsWithinLOSInMap(target))
                        DoCast(target, SPELL_ALPHA_STRIKE, true);
                _strike = 400ms;
            }
            return;
        }

        switch (_events.ExecuteEvent())
        {
            case EVENT_ABSORB_ELEMENTAL:
                Absorb();
                break;
            case EVENT_WINDWALK:
            {
                std::list<Unit*> targets;
                SelectTargetList(targets, 5, SELECT_TARGET_RANDOM, 0, 40.0f, true);
                _windwalkTargets.clear();
                for (Unit* target : targets)
                    _windwalkTargets.push_back(target->GetGUID());
                _strike = 0ms;
                DoCastAOE(SPELL_WINDWALK);
                _events.Repeat(16s, 20s);
                break;
            }
            case EVENT_ERUPTING_FIRE:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 40.0f, true))
                    DoCast(target, SPELL_ERUPTING_FIRE);
                _events.Repeat(7s, 9s);
                break;
            case EVENT_CONFOUNDING_FLAMES:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 20.0f, true))
                    DoCast(target, SPELL_CONFOUNDING_FLAMES);
                _events.Repeat(17s, 20s);
                break;
            case EVENT_ROCK_SMASH:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 15.0f, true))
                    DoCast(target, SPELL_ROCK_SMASH);
                _events.Repeat(14s, 17s);
                break;
            case EVENT_PETRIFIED_SKIN:
                DoCastVictim(SPELL_PETRIFIED_SKIN);
                _events.Repeat(12s, 15s);
                break;
            case EVENT_WATER_SPOUT:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 40.0f, true))
                    DoCast(target, SPELL_WATER_SPOUT);
                _events.ScheduleEvent(EVENT_FOCUSED_GEYSER, 9s);
                break;
            case EVENT_FOCUSED_GEYSER:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 25.0f, true))
                {
                    me->SetFacingToObject(target);
                    DoCast(target, SPELL_FOCUSED_GEYSER);
                }
                _events.ScheduleEvent(EVENT_WATER_SPOUT, 9s);
                break;
            default:
                DoMeleeAttackIfReady();
                break;
        }
    }

private:
    void Absorb()
    {
        switch (me->GetEntry())
        {
            case NPC_ASCENDED_WINDWALKER:
                TryAbsorb(NPC_ENSLAVED_WATER, SPELL_ABSORB_WATER, 15.0f);
                break;
            case NPC_ASCENDED_FLAMESEEKER:
                TryAbsorb(NPC_ENSLAVED_ROCK, SPELL_ABSORB_EARTH, 15.0f);
                break;
            case NPC_ASCENDED_ROCKBREAKER:
                TryAbsorb(NPC_ENSLAVED_BURNING_EMBER, SPELL_ABSORB_FIRE, 15.0f);
                break;
            case NPC_ASCENDED_WATERLASHER:
                TryAbsorb(NPC_ENSLAVED_THUNDER, SPELL_ABSORB_THUNDER, 20.0f);
                break;
        }
    }

    void TryAbsorb(uint32 entry, uint32 spellId, float range)
    {
        if (Creature* pet = me->FindNearestCreature(entry, range))
            if (me->IsWithinLOSInMap(pet))
            {
                DoCast(pet, spellId);
                return;
            }

        _events.Repeat(5s);
    }

    EventMap _events;
    SummonList _summons;
    std::vector<ObjectGuid> _windwalkTargets;
    Milliseconds _strike = 0ms;
};

class spell_gb_absorb_earth : public AuraScript
{
    bool Load() override
    {
        return !GetUnitOwner()->GetMap()->IsHeroic();
    }

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_RIDE_FLAMESEEKER, SPELL_SHRINK_EARTH, SPELL_JAGGED_ROCK_SHIELD });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            GetTarget()->CastSpell(caster, SPELL_RIDE_FLAMESEEKER, true);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* rock = GetTarget();
        rock->RemoveAurasDueToSpell(SPELL_SHRINK_EARTH);
        Unit* caster = rock->GetVehicleBase();
        if (!rock->IsAlive() || !caster || caster->GetGUID() != GetCasterGUID())
            return;

        // The shield spell targets the vehicle, so it must land before dismount.
        bool absorbed = caster->IsAlive() && GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired);
        if (absorbed)
            rock->CastSpell(caster, SPELL_JAGGED_ROCK_SHIELD, true);
        rock->ExitVehicle();
        if (absorbed)
            Unit::Kill(caster, rock);
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_gb_absorb_earth::AfterApply, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove.Register(&spell_gb_absorb_earth::AfterRemove, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_gb_jagged_rock_shield : public AuraScript
{
    bool Load() override
    {
        return !GetUnitOwner()->GetMap()->IsHeroic();
    }

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_JAGGED_ROCKS });
    }

    bool CanReflect(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetActor() && eventInfo.GetActor() != GetTarget() && eventInfo.GetDamageInfo() &&
            eventInfo.GetDamageInfo()->GetDamage() > 0 && (!eventInfo.GetSpellInfo() || eventInfo.GetSpellInfo()->Id != SPELL_JAGGED_ROCKS);
    }

    void Reflect(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* attacker = eventInfo.GetActor();
        attacker->CastSpell(attacker, SPELL_JAGGED_ROCKS, CastSpellExtraArgs(aurEff)
            .SetOriginalCaster(GetTarget()->GetGUID()).AddSpellBP0(eventInfo.GetDamageInfo()->GetDamage() / 2));
    }

    void Register() override
    {
        DoCheckProc.Register(&spell_gb_jagged_rock_shield::CanReflect);
        OnEffectProc.Register(&spell_gb_jagged_rock_shield::Reflect, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

enum CorruptorSpells
{
    SPELL_TWILIGHT_CORRUPTION = 75569,
    SPELL_SIPHON_ESSENCE     = 75755,
    SPELL_UMBRAL_MENDING     = 79467
};

// These patrols use a cosmetic channel and self-heal. The adds summoned
// during Erudax use the damaging egg corruption and heal their master.
struct npc_gb_faceless_corruptor : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        _corruption = 3s;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->InterruptNonMeleeSpells(false, SPELL_TWILIGHT_CORRUPTION);
        _siphon = 5s;
        _mending = 1s;
    }

    void WaypointReached(uint32 /*nodeId*/, uint32 /*pathId*/) override
    {
        if (IsEngaged() || _corruption > 0ms || me->GetInstanceScript()->GetBossState(DATA_ERUDAX) != NOT_STARTED)
            return;

        if (Creature* egg = me->FindNearestCreature(NPC_ALEXSTRASZAS_EGG, 10.0f))
            if (DoCast(egg, SPELL_TWILIGHT_CORRUPTION) == SPELL_CAST_OK)
            {
                me->PauseMovement(0, MOTION_SLOT_IDLE);
                _corruption = 30s;
            }
    }

    void OnSpellCastFinished(SpellInfo const* spell, SpellFinishReason reason) override
    {
        // Resume at the next waypoint only after the channel releases its focus.
        if (spell->Id == SPELL_TWILIGHT_CORRUPTION && reason != SPELL_FINISHED_SUCCESSFUL_CAST)
            me->ResumeMovement(1, MOTION_SLOT_IDLE);
    }

    void UpdateAI(uint32 diff) override
    {
        _corruption -= Milliseconds(diff);
        if (!UpdateVictim())
            return;

        _siphon -= Milliseconds(diff);
        _mending -= Milliseconds(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_mending <= 0ms && me->HealthBelowPct(60))
        {
            DoCastSelf(SPELL_UMBRAL_MENDING);
            _mending = 18s;
            return;
        }

        if (_siphon <= 0ms)
        {
            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 20.0f, true))
                DoCast(target, SPELL_SIPHON_ESSENCE);
            _siphon = 15s;
            return;
        }

        DoMeleeAttackIfReady();
    }

private:
    Milliseconds _corruption = 0ms;
    Milliseconds _siphon = 0ms;
    Milliseconds _mending = 0ms;
};
}

void AddSC_grim_batol_trash()
{
    using namespace GrimBatol::Trash;

    RegisterCreatureAIWithFactory(npc_gb_crimsonborne_seer, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_azureborne_seer, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_twilight_shadow_weaver, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_twilight_war_mage, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_twilight_soldier, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_dragonspawn_warlord, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_twilight_wyrmcaller, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_twilight_drake, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_earthshaper_stormbreaker, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_twilight_elementalist, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_ascended, GetNormalAI);
    RegisterCreatureAIWithFactory(npc_gb_faceless_corruptor, GetNormalAI);
    RegisterSpellScript(spell_gb_warped_twilight);
    RegisterSpellScript(spell_gb_meat_grinder);
    RegisterSpellScript(spell_gb_flame_conduit);
    RegisterSpellScript(spell_gb_electric_blast);
    RegisterSpellScript(spell_gb_water_shell);
    RegisterSpellScript(spell_gb_absorb_earth);
    RegisterSpellScript(spell_gb_jagged_rock_shield);
}
