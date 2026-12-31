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
#include "cache_of_madness.h"
#include "MotionMaster.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace ZulGurub::Renataki
{
enum Spells
{
    SPELL_VANISH          = 96639,
    SPELL_AMBUSH          = 96640,
    SPELL_THOUSAND_BLADES = 96646,
    SPELL_DEADLY_POISON   = 96648,
    SPELL_FRENZY          = 8269
};

enum Events
{
    EVENT_POISON = 1,
    EVENT_VANISH,
    EVENT_AMBUSH,
    EVENT_BLADES,
    EVENT_CHARGE,
    EVENT_END_BLADES
};

struct boss_renataki : public CacheOfMadnessAI
{
    boss_renataki(Creature* creature) : CacheOfMadnessAI(creature) { }

    void ScheduleTasks() override
    {
        _frenzied = false;
        events.ScheduleEvent(EVENT_POISON, 3s);
        events.ScheduleEvent(EVENT_VANISH, 15s);
        events.ScheduleEvent(EVENT_BLADES, 34s);
    }

    void DamageTaken(Unit*, uint32& damage) override
    {
        if (!_frenzied && me->HealthBelowPctDamaged(30, damage))
        {
            _frenzied = true;
            DoCastSelf(SPELL_FRENZY, true);
        }
    }

    void StopAttacking()
    {
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->GetMotionMaster()->MoveIdle();
    }

    void ExecuteEvent(uint32 id) override
    {
        switch (id)
        {
            case EVENT_POISON:
                if (me->GetVictim())
                    DoCastVictim(SPELL_DEADLY_POISON);
                events.Repeat(4s);
                break;
            case EVENT_VANISH:
                Talk(1);
                StopAttacking();
                DoCastAOE(SPELL_VANISH, true);
                events.Repeat(46500ms);
                events.ScheduleEvent(EVENT_AMBUSH, 2500ms);
                break;
            case EVENT_AMBUSH:
                me->RemoveAurasDueToSpell(SPELL_VANISH);
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    DoCast(target, SPELL_AMBUSH, true);
                me->SetReactState(REACT_AGGRESSIVE);
                break;
            case EVENT_BLADES:
                Talk(4);
                StopAttacking();
                DoCastSelf(SPELL_THOUSAND_BLADES);
                events.Repeat(45s);
                events.ScheduleEvent(EVENT_CHARGE, 3100ms);
                // The client aura has no expiry. Allow six ticks following the three second cast.
                events.ScheduleEvent(EVENT_END_BLADES, 9200ms);
                break;
            case EVENT_CHARGE:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    me->GetMotionMaster()->MoveCharge(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
                events.Repeat(2s);
                break;
            case EVENT_END_BLADES:
                events.CancelEvent(EVENT_CHARGE);
                me->RemoveAurasDueToSpell(SPELL_THOUSAND_BLADES);
                me->SetReactState(REACT_AGGRESSIVE);
                break;
        }
    }

private:
    bool _frenzied = false;
};

class spell_renataki_thousand_blades : public SpellScript
{
    void HandleDamage(SpellEffIndex)
    {
        float distance = GetCaster()->GetDistance(GetHitUnit());
        SetHitDamage(int32(GetHitDamage() * std::max(0.0f, 1.0f - distance / 50.0f)));
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_renataki_thousand_blades::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};
}

void AddSC_boss_renataki()
{
    using namespace ZulGurub;
    using namespace ZulGurub::Renataki;
    RegisterZulGurubCreatureAI(boss_renataki);
    RegisterSpellScript(spell_renataki_thousand_blades);
}
