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
#include "baradin_hold.h"
#include "InstanceScript.h"
#include "Map.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"

namespace BaradinHold::Argaloth
{
enum Texts
{
    SAY_ANNOUNCE_FEL_FIRESTORM = 0
};

enum Spells
{
    // Argaloth
    SPELL_FEL_FIRESTORM             = 88972,
    SPELL_FEL_FIRESTORM_TRIGGERED   = 88973,
    SPELL_BERSERK                   = 47008,
    SPELL_METEOR_SLASH_VISUAL       = 88949,

    // Fel Flames
    SPELL_FEL_FLAMES                = 88999
};

#define SPELL_METEOR_SLASH          RAID_MODE<uint32>(88942, 95172)
#define SPELL_CONSUMING_DARKNESS    RAID_MODE<uint32>(88954, 95173)

enum Events
{
    // Argaloth
    EVENT_METEOR_SLASH = 1,
    EVENT_CONSUMING_DARKNESS,
    EVENT_FEL_FIRESTORM,
    EVENT_END_FEL_FLAME_PHASE,

    // Fel Flames
    EVENT_FEL_FLAMES
};

struct boss_pit_lord_argaloth : public BossAI
{
    boss_pit_lord_argaloth(Creature* creature) : BossAI(creature, DATA_ARGALOTH) { }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_METEOR_SLASH, 10s + 800ms);
        events.ScheduleEvent(EVENT_CONSUMING_DARKNESS, 6s);
        _berserkTimer = 5min;
        _thresholdsReached = 0;
        _pendingFirestorms = 0;
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        summons.DespawnAll();
        RemoveAuras();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        RemoveAuras();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        if (damage >= me->GetHealth())
            return;

        // Queue both storms if a single hit crosses both thresholds. Do not
        // cancel the current storm's cleanup when the next one is due.
        uint32 health = me->GetHealth() - damage;
        while (_thresholdsReached < 2 && health <= me->CountPctFromMaxHealth(_thresholdsReached ? 33 : 66))
        {
            if (!_pendingFirestorms)
            {
                events.CancelEvent(EVENT_METEOR_SLASH);
                events.CancelEvent(EVENT_CONSUMING_DARKNESS);
                events.ScheduleEvent(EVENT_FEL_FIRESTORM, 1ms);
            }
            ++_thresholdsReached;
            ++_pendingFirestorms;
        }
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_FEL_FIRESTORM)
            DoCastSelf(SPELL_FEL_FIRESTORM_TRIGGERED, true);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (_berserkTimer > 0ms)
        {
            _berserkTimer -= Milliseconds(diff);
            if (_berserkTimer <= 0ms)
                DoCastSelf(SPELL_BERSERK, true);
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_METEOR_SLASH:
                    DoCastSelf(SPELL_METEOR_SLASH_VISUAL);
                    DoCastAOE(SPELL_METEOR_SLASH);
                    events.Repeat(17s);
                    break;
                case EVENT_CONSUMING_DARKNESS:
                    DoCastAOE(SPELL_CONSUMING_DARKNESS);
                    events.Repeat(22s, 24s);
                    break;
                case EVENT_FEL_FIRESTORM:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    Talk(SAY_ANNOUNCE_FEL_FIRESTORM);
                    DoCastAOE(SPELL_FEL_FIRESTORM);
                    // Three seconds to cast followed by the 15-second channel.
                    events.ScheduleEvent(EVENT_END_FEL_FLAME_PHASE, 18s);
                    break;
                case EVENT_END_FEL_FLAME_PHASE:
                    summons.DespawnAll();
                    if (--_pendingFirestorms)
                    {
                        events.ScheduleEvent(EVENT_FEL_FIRESTORM, 1ms);
                        break;
                    }

                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_CONSUMING_DARKNESS, 6s);
                    events.ScheduleEvent(EVENT_METEOR_SLASH, 9s);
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
    void RemoveAuras()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CONSUMING_DARKNESS);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_METEOR_SLASH);
    }

    Milliseconds _berserkTimer = 0ms;
    uint8 _thresholdsReached = 0;
    uint8 _pendingFirestorms = 0;
};

struct npc_argaloth_fel_flames : public NullCreatureAI
{
    npc_argaloth_fel_flames(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_FEL_FLAMES, 1s + 100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FEL_FLAMES:
                    DoCastSelf(SPELL_FEL_FLAMES);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 88954 / 95173 - Consuming Darkness
class spell_argaloth_consuming_darkness : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 8 : 3);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_argaloth_consuming_darkness::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_argaloth_consuming_darkness_AuraScript : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (AuraEffect* aurEff = GetEffect(EFFECT_0))
        {
            int32 damage = aurEff->GetAmount() + CalculatePct(aurEff->GetAmount(), 10);
            aurEff->SetAmount(damage);
        }
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_argaloth_consuming_darkness_AuraScript::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 88942 / 95172 - Meteor Slash
class spell_argaloth_meteor_slash : public SpellScript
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
        OnObjectAreaTargetSelect.Register(&spell_argaloth_meteor_slash::CountTargets, EFFECT_0, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
        BeforeHit.Register(&spell_argaloth_meteor_slash::SplitDamage);
    }

private:
    uint32 _targetCount;
};

// 88987 / 95176 - Fel Firestorm
class spell_argaloth_fel_firestorm : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 8 : 3);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_argaloth_fel_firestorm::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};
}

void AddSC_boss_pit_lord_argaloth()
{
    using namespace BaradinHold;
    using namespace BaradinHold::Argaloth;
    RegisterBaradinHoldCreatureAI(boss_pit_lord_argaloth);
    RegisterBaradinHoldCreatureAI(npc_argaloth_fel_flames);
    RegisterSpellAndAuraScriptPair(spell_argaloth_consuming_darkness, spell_argaloth_consuming_darkness_AuraScript);
    RegisterSpellScript(spell_argaloth_meteor_slash);
    RegisterSpellScript(spell_argaloth_fel_firestorm);
}
