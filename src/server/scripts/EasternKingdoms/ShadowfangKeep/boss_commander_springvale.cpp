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
#include "SpellAuras.h"
#include "SpellScript.h"
#include "Player.h"
#include "InstanceScript.h"
#include "CreatureAIImpl.h"
#include "Map.h"
#include "TemporarySummon.h"

namespace ShadowfangKeep::CommanderSpringvale
{
enum Spells
{
    // Commander Springvale
    SPELL_MALEFIC_STRIKE                    = 93685,
    SPELL_UNHOLY_POWER                      = 93686,
    SPELL_UNHOLY_POWER_HC                   = 93735,
    SPELL_SHIELD_OF_THE_PERFIDIOUS_DUMMY    = 93716,
    SPELL_SHIELD_OF_THE_PERFIDIOUS          = 93693,
    SPELL_DESECRATION                       = 93687,
    SPELL_WORD_OF_SHAME                     = 93852,
    SPELL_SEPARATION_ANXIETY                = 96272,

    // Wailing Guardsman
    SPELL_UNHOLY_EMPOWERMENT                = 93844,
    SPELL_SCREAMS_OF_THE_PAST               = 7074,
    SPELL_MORTAL_STRIKE                     = 91801,

    // Tormented Officer
    SPELL_FORSAKEN_ABILITY                  = 7054,
    SPELL_FORSAKEN_ABILITY_DAMAGE           = 7038,
    SPELL_FORSAKEN_ABILITY_ARMOR            = 7039,
    SPELL_FORSAKEN_ABILITY_HEAL             = 7041,
    SPELL_FORSAKEN_ABILITY_SPEED            = 7042,
    SPELL_FORSAKEN_ABILITY_HEALTH           = 7040,
    SPELL_SHIELD_WALL                       = 91463
};

enum Texts
{
    SAY_AGGRO   = 0,
    SAY_ADDS    = 1,
    SAY_SLAY    = 2,
    SAY_DEATH   = 3
};

enum Events
{
    // Commander Springvale
    EVENT_MALEFIC_STRIKE = 1,
    EVENT_SPEND_UNHOLY_POWER,
    EVENT_DESECRATION,
    EVENT_SUMMON_ADDS,

    // Wailing Guardsman
    EVENT_UNHOLY_EMPOWERMENT,
    EVENT_SCREAMS_OF_THE_PAST,
    EVENT_MORTAL_STRIKE,

    // Tormented Officer
    EVENT_FORSAKEN_ABILITY
};

enum Actions
{
    ACTION_UNHOLY_POWER = 1
};

// Heroic additional adds
Position const OfficerPos = {-229.681f, 2260.03f, 102.84f, 3.45575f};
Position const GuardsmanPos = {-228.33f, 2254.39f, 102.84f, 3.36848f};

// Encounter spawn positions
Position const SpawnPos[] =
{
    {-235.5069f, 2230.76f, 93.70721f, 0.0f}, // Wailing Guardsman
    {-266.2257f, 2270.207f, 96.51828f, 0.0f} // Tormented Officer
};

struct boss_commander_springvale : public BossAI
{
    explicit boss_commander_springvale(Creature* creature) : BossAI(creature, DATA_COMMANDER_SPRINGVALE) { }

    void Reset() override
    {
        _Reset();
        if (IsHeroic())
        {
            DoSummon(NPC_WAILING_GUARDSMAN, GuardsmanPos, 4000, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
            DoSummon(NPC_TORMENTED_OFFICER, OfficerPos, 4000, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_MALEFIC_STRIKE, 5s);
        events.ScheduleEvent(EVENT_DESECRATION, 9500ms);
        if (IsHeroic())
        {
            instance->DoUpdateWorldState(WORLD_STATE_ID_TO_THE_GROUND, 0);
            summons.DoZoneInCombat();
            events.ScheduleEvent(EVENT_SUMMON_ADDS, 40s);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WORD_OF_SHAME);
    }

    void KilledUnit(Unit* target) override
    {
        if (target->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        summons.DespawnAll();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WORD_OF_SHAME);
        _DespawnAtEvade();
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        switch (summon->GetEntry())
        {
            case NPC_TORMENTED_OFFICER:
            case NPC_WAILING_GUARDSMAN:
                if (me->IsEngaged())
                    DoZoneInCombat(summon);
                break;
            case NPC_SHIELD_FOCUS:
                // Keep the focus through the last half-second pulse of the three-second channel.
                if (TempSummon* focus = summon->ToTempSummon())
                {
                    focus->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
                    focus->DespawnOrUnsummon(4s);
                }
                me->StopMoving();
                me->SetFacingToObject(summon);
                DoCast(summon, SPELL_SHIELD_OF_THE_PERFIDIOUS);
                break;
            default:
                break;
        }
    }

    // On heroic, leaving the hall enrages Springvale instead of resetting the encounter.
    bool CanAIAttack(Unit const* target) const override
    {
        return IsHeroic() || BossAI::CanAIAttack(target);
    }

    bool CheckInRoom() override
    {
        if (!IsHeroic())
            return BossAI::CheckInRoom();

        if (!CheckBoundary() && !me->HasAura(SPELL_SEPARATION_ANXIETY))
            DoCastSelf(SPELL_SEPARATION_ANXIETY, true);
        return true;
    }

    void DoAction(int32 action) override
    {
        // Two simultaneous Empowerments can both hit at the stack cap.
        if (action == ACTION_UNHOLY_POWER && !events.GetNextEventTime(EVENT_SPEND_UNHOLY_POWER))
            events.ScheduleEvent(EVENT_SPEND_UNHOLY_POWER, 1s);
    }

    void SpendUnholyPower()
    {
        uint32 power = IsHeroic() ? SPELL_UNHOLY_POWER_HC : SPELL_UNHOLY_POWER;
        if (me->GetAuraCount(power) < 3)
            return;

        me->RemoveAurasDueToSpell(power);
        if (IsHeroic() && urand(0, 1))
        {
            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true, true, -SPELL_WORD_OF_SHAME))
            {
                DoCast(target, SPELL_WORD_OF_SHAME, true);
                return;
            }
        }

        DoCastSelf(SPELL_SHIELD_OF_THE_PERFIDIOUS_DUMMY);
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
                case EVENT_MALEFIC_STRIKE:
                    DoCastVictim(SPELL_MALEFIC_STRIKE);
                    events.Repeat(5s, 6s);
                    break;
                case EVENT_SPEND_UNHOLY_POWER:
                    SpendUnholyPower();
                    break;
                case EVENT_DESECRATION:
                    DoCastSelf(SPELL_DESECRATION);
                    events.Repeat(28s);
                    break;
                case EVENT_SUMMON_ADDS:
                    Talk(SAY_ADDS);
                    DoSummon(NPC_WAILING_GUARDSMAN, SpawnPos[0], 4000, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                    DoSummon(NPC_TORMENTED_OFFICER, SpawnPos[1], 4000, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                    events.Repeat(40s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }

        DoMeleeAttackIfReady();
    }
};

// Both reinforcements engage with Springvale, even when the party pulls one of the guards first.
struct npc_sfk_springvale_guard : public ScriptedAI
{
    explicit npc_sfk_springvale_guard(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        _shielded = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        if (Creature* springvale = _instance->GetCreature(DATA_COMMANDER_SPRINGVALE))
            if (!springvale->IsEngaged())
                springvale->EngageWithTarget(who);

        if (me->GetEntry() == NPC_WAILING_GUARDSMAN)
        {
            _events.ScheduleEvent(EVENT_MORTAL_STRIKE, 11s);
            _events.ScheduleEvent(EVENT_SCREAMS_OF_THE_PAST, 14s);
        }
        else
            _events.ScheduleEvent(EVENT_FORSAKEN_ABILITY, 17s);

        _events.ScheduleEvent(EVENT_UNHOLY_EMPOWERMENT, 28s, 30s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        if (me->GetEntry() == NPC_TORMENTED_OFFICER && !_shielded && damage < me->GetHealth() && me->HealthBelowPctDamaged(20, damage))
        {
            DoCastSelf(SPELL_SHIELD_WALL, true);
            _shielded = true;
        }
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
                case EVENT_MORTAL_STRIKE:
                    DoCastVictim(SPELL_MORTAL_STRIKE);
                    _events.Repeat(12s);
                    break;
                case EVENT_SCREAMS_OF_THE_PAST:
                    DoCastAOE(SPELL_SCREAMS_OF_THE_PAST);
                    _events.Repeat(14s);
                    break;
                case EVENT_FORSAKEN_ABILITY:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 5.0f, true))
                        DoCast(target, SPELL_FORSAKEN_ABILITY);
                    _events.Repeat(30s);
                    break;
                case EVENT_UNHOLY_EMPOWERMENT:
                    if (Creature* springvale = _instance->GetCreature(DATA_COMMANDER_SPRINGVALE))
                        DoCast(springvale, SPELL_UNHOLY_EMPOWERMENT);
                    _events.Repeat(28s, 30s);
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
    InstanceScript* _instance;
    EventMap _events;
    bool _shielded = false;
};

struct npc_wailing_guardsman : public npc_sfk_springvale_guard
{
    using npc_sfk_springvale_guard::npc_sfk_springvale_guard;
};

struct npc_tormented_officer : public npc_sfk_springvale_guard
{
    using npc_sfk_springvale_guard::npc_sfk_springvale_guard;
};

class spell_sfk_forsaken_ability : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FORSAKEN_ABILITY_DAMAGE, SPELL_FORSAKEN_ABILITY_ARMOR,
            SPELL_FORSAKEN_ABILITY_SPEED, SPELL_FORSAKEN_ABILITY_HEAL, SPELL_FORSAKEN_ABILITY_HEALTH });
    }

    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, RAND(SPELL_FORSAKEN_ABILITY_DAMAGE, SPELL_FORSAKEN_ABILITY_ARMOR,
            SPELL_FORSAKEN_ABILITY_SPEED, SPELL_FORSAKEN_ABILITY_HEAL, SPELL_FORSAKEN_ABILITY_HEALTH), true);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_sfk_forsaken_ability::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class spell_sfk_unholy_power : public SpellScript
{
    void HandleStacks()
    {
        if (Creature* target = GetHitCreature())
            if (target->GetEntry() == BOSS_COMMANDER_SPRINGVALE && target->IsAIEnabled())
                if (Aura const* aura = target->GetAura(GetSpellInfo()->Id))
                    if (aura->GetStackAmount() == 3)
                        target->AI()->DoAction(ACTION_UNHOLY_POWER);
    }

    void Register() override
    {
        AfterHit.Register(&spell_sfk_unholy_power::HandleStacks);
    }
};

// Empowerment already triggers Unholy Power. Only a successful hit fails To the Ground!
class spell_sfk_unholy_empowerment : public SpellScript
{
    void HandleEmpowerment()
    {
        if (Creature* target = GetHitCreature())
            if (target->GetEntry() == BOSS_COMMANDER_SPRINGVALE && target->GetMap()->IsHeroic())
                if (InstanceScript* instance = target->GetInstanceScript())
                    if (instance->GetBossState(DATA_COMMANDER_SPRINGVALE) == IN_PROGRESS)
                        instance->DoUpdateWorldState(WORLD_STATE_ID_TO_THE_GROUND, 1);
    }

    void Register() override
    {
        AfterHit.Register(&spell_sfk_unholy_empowerment::HandleEmpowerment);
    }
};
}

void AddSC_boss_commander_springvale()
{
    using namespace ShadowfangKeep;
    using namespace ShadowfangKeep::CommanderSpringvale;
    RegisterShadowfangKeepCreatureAI(boss_commander_springvale);
    RegisterShadowfangKeepCreatureAI(npc_wailing_guardsman);
    RegisterShadowfangKeepCreatureAI(npc_tormented_officer);
    RegisterSpellScript(spell_sfk_forsaken_ability);
    RegisterSpellScript(spell_sfk_unholy_power);
    RegisterSpellScript(spell_sfk_unholy_empowerment);
}
