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

#include "shadowfang_keep.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellScript.h"
#include "SpellAuras.h"
#include "SpellAuraEffects.h"
#include "Player.h"
#include "InstanceScript.h"
#include "Map.h"

namespace ShadowfangKeep::BaronAshbury
{
enum Spells
{
    // Baron Ashbury
    SPELL_ASPHYXIATE                = 93423,
    SPELL_ASPHYXIATE_ROOT           = 93422,
    SPELL_ASPHYXIATE_DAMAGE         = 93424,
    SPELL_PAIN_AND_SUFFERING_DUMMY  = 93605,
    SPELL_WRACKING_PAIN             = 93720,
    SPELL_DARK_ARCHANGEL_FORM       = 93757,
    SPELL_CALAMITY                  = 93812,
    SPELL_CALAMITY_DAMAGE           = 93810
};

#define SPELL_STAY_OF_EXECUTION DUNGEON_MODE<uint32>(93468, 93705)
#define SPELL_PAIN_AND_SUFFERING DUNGEON_MODE<uint32>(93581, 93712)

enum Texts
{
    // Baron Ashbury
    SAY_AGGRO                       = 1,
    SAY_ASPHYXIATE                  = 2,
    SAY_ANNOUNCE_STAY_OF_EXECUTION  = 3,
    SAY_STAY_OF_EXECUTION           = 4,
    SAY_ARCHANGEL_FORM              = 5,
    SAY_DEATH                       = 6
};

enum Events
{
    // Baron Ashbury
    EVENT_ASPHYXIATE = 1,
    EVENT_STAY_OF_EXECUTION,
    EVENT_PAIN_AND_SUFFERING,
    EVENT_WRACKING_PAIN,
    EVENT_DARK_ARCHANGEL_FORM
};

struct boss_baron_ashbury : public BossAI
{
    boss_baron_ashbury(Creature* creature) : BossAI(creature, DATA_BARON_ASHBURY)
    {
        Initialize();
    }

    void Initialize()
    {
        _phaseTwoTriggered = false;
        me->MakeInterruptable(false);
    }

    void Reset() override
    {
        _Reset();
        Initialize();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        instance->DoUpdateWorldState(WORLD_STATE_ID_PARDON_DENIED, 0);

        events.ScheduleEvent(EVENT_ASPHYXIATE, IsHeroic() ? 18s : 15500ms);
        events.ScheduleEvent(EVENT_PAIN_AND_SUFFERING, 6s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        ClearEncounterAuras();
        Talk(SAY_DEATH);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        summons.DespawnAll();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        ClearEncounterAuras();
        _DespawnAtEvade();
    }

    void ClearEncounterAuras()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ASPHYXIATE_ROOT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WRACKING_PAIN);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CALAMITY_DAMAGE);
    }

    void HealReceived(Unit* healer, uint32& heal) override
    {
        if (!IsHeroic() || healer != me || !heal || !me->HasAura(SPELL_STAY_OF_EXECUTION))
            return;

        if (!instance->instance->GetWorldStateValue(WORLD_STATE_ID_PARDON_DENIED))
            instance->DoUpdateWorldState(WORLD_STATE_ID_PARDON_DENIED, 1);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        if (!IsHeroic() || _phaseTwoTriggered || !damage || damage >= me->GetHealth()
            || me->GetHealth() - damage > me->CountPctFromMaxHealth(25))
            return;

        _phaseTwoTriggered = true;
        events.CancelEvent(EVENT_PAIN_AND_SUFFERING);
        events.CancelEvent(EVENT_WRACKING_PAIN);
        events.CancelEvent(EVENT_ASPHYXIATE);

        // Never strand the party at 1 HP by replacing the pending Stay of Execution with Calamity.
        if (!events.GetNextEventTime(EVENT_STAY_OF_EXECUTION))
            events.ScheduleEvent(EVENT_DARK_ARCHANGEL_FORM, 1ms);
    }

    void OnSpellCastFinished(SpellInfo const* spell, SpellFinishReason reason) override
    {
        if (spell->Id != SPELL_STAY_OF_EXECUTION && spell->Id != SPELL_PAIN_AND_SUFFERING)
            return;

        // Pain and Suffering and Heroic Stay of Execution are channeled spells and may not apply immunities on spell_go
        if (spell->IsChanneled() && reason == SPELL_FINISHED_SUCCESSFUL_CAST)
            return;

        me->MakeInterruptable(false);

        if (spell->Id == SPELL_STAY_OF_EXECUTION && !_phaseTwoTriggered)
        {
            me->SetReactState(REACT_AGGRESSIVE);
            me->resetAttackTimer();
            events.ScheduleEvent(EVENT_PAIN_AND_SUFFERING, 500ms);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ASPHYXIATE:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->StopMoving();
                    // Asphyxiate, Pain and Suffering and Wracking Pain share a cooldown.
                    // The category can still be locked on the tick a channel finishes.
                    if (DoCastSelf(SPELL_ASPHYXIATE) == SPELL_FAILED_NOT_READY)
                    {
                        events.Repeat(200ms);
                        return;
                    }
                    Talk(SAY_ASPHYXIATE);
                    events.CancelEvent(EVENT_PAIN_AND_SUFFERING);
                    events.ScheduleEvent(EVENT_STAY_OF_EXECUTION, IsHeroic() ? 6100ms : 7s);
                    events.Repeat(IsHeroic() ? 45s : 47s);
                    break;
                case EVENT_STAY_OF_EXECUTION:
                    me->MakeInterruptable(true);
                    if (DoCastSelf(SPELL_STAY_OF_EXECUTION) != SPELL_CAST_OK)
                    {
                        me->MakeInterruptable(false);
                        events.Repeat(200ms);
                        break;
                    }
                    Talk(SAY_STAY_OF_EXECUTION);
                    Talk(SAY_ANNOUNCE_STAY_OF_EXECUTION);
                    if (_phaseTwoTriggered)
                        events.ScheduleEvent(EVENT_DARK_ARCHANGEL_FORM, 1ms);
                    break;
                case EVENT_PAIN_AND_SUFFERING:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 50.0f, true))
                    {
                        me->MakeInterruptable(true);
                        SpellCastResult result = DoCast(target, SPELL_PAIN_AND_SUFFERING);
                        if (result != SPELL_CAST_OK)
                            me->MakeInterruptable(false);
                        if (result == SPELL_FAILED_NOT_READY)
                        {
                            events.Repeat(500ms);
                            break;
                        }
                    }

                    if (IsHeroic() && events.GetTimeUntilEvent(EVENT_ASPHYXIATE) > 15 * IN_MILLISECONDS)
                        events.ScheduleEvent(EVENT_WRACKING_PAIN, 8s + 100ms);
                    events.Repeat(23s);
                    break;
                case EVENT_WRACKING_PAIN:
                    if (DoCastAOE(SPELL_WRACKING_PAIN) == SPELL_FAILED_NOT_READY)
                        events.Repeat(500ms);
                    break;
                case EVENT_DARK_ARCHANGEL_FORM:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->MakeInterruptable(false);
                    Talk(SAY_ARCHANGEL_FORM);
                    DoCastAOE(SPELL_DARK_ARCHANGEL_FORM);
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
    bool _phaseTwoTriggered;
};

class spell_ashbury_asphyxiate : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ASPHYXIATE_ROOT, SPELL_ASPHYXIATE_DAMAGE });
    }

    void HandleTriggerSpell(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        uint32 ticks = aurEff->GetTotalTicks();
        if (!caster || !target->IsAlive() || !ticks)
            return;

        if (aurEff->GetTickNumber() == 1)
            target->CastSpell(target, SPELL_ASPHYXIATE_ROOT, true);

        // Round up so a health total not divisible by six also reaches one on the last tick.
        uint32 damage = std::min((target->GetMaxHealth() + ticks - 1) / ticks, target->GetHealth() - 1);
        if (damage)
            target->CastSpell(target, SPELL_ASPHYXIATE_DAMAGE, CastSpellExtraArgs(aurEff).SetOriginalCaster(caster->GetGUID()).AddSpellBP0(damage));
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_ashbury_asphyxiate::HandleTriggerSpell, EFFECT_2, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_ashbury_pain_and_suffering : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PAIN_AND_SUFFERING_DUMMY });
    }

    void OnPeriodic(AuraEffect const* aurEff)
    {
        if (Unit* owner = GetTarget())
            if (Unit* caster = GetCaster())
               owner->CastSpell(caster, SPELL_PAIN_AND_SUFFERING_DUMMY, true);

        uint64 damage = aurEff->GetBaseAmount() * aurEff->GetTickNumber();
        GetEffect(EFFECT_0)->ChangeAmount(damage);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_ashbury_pain_and_suffering::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

class spell_ashbury_dark_archangel_form : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CALAMITY });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* target = GetTarget())
        {
            target->CastSpell(target, GetSpellInfo()->Effects[EFFECT_0].BasePoints, true);
            target->CastSpell(target, SPELL_CALAMITY, true);
        }
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_ashbury_dark_archangel_form::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};
}

void AddSC_boss_baron_ashbury()
{
    using namespace ShadowfangKeep;
    using namespace ShadowfangKeep::BaronAshbury;
    RegisterShadowfangKeepCreatureAI(boss_baron_ashbury);
    RegisterSpellScript(spell_ashbury_asphyxiate);
    RegisterSpellScript(spell_ashbury_pain_and_suffering);
    RegisterSpellScript(spell_ashbury_dark_archangel_form);
}
