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
#include "SpellScript.h"

namespace ZulGurub::Wushoolay
{
enum Spells
{
    SPELL_LIGHTNING_RUSH   = 96697,
    SPELL_LIGHTNING_ROD    = 96698,
    SPELL_LIGHTNING_CLOUD  = 96710,
    SPELL_FORKED_LIGHTNING = 96712
};

enum Events
{
    EVENT_CLOUD = 1,
    EVENT_FORKED_LIGHTNING,
    EVENT_RUSH,
    EVENT_CHARGE,
    EVENT_ROD,
    EVENT_RESUME
};

struct boss_wushoolay : public CacheOfMadnessAI
{
    boss_wushoolay(Creature* creature) : CacheOfMadnessAI(creature) { }

    void ScheduleTasks() override
    {
        events.ScheduleEvent(EVENT_FORKED_LIGHTNING, 3s);
        events.ScheduleEvent(EVENT_CLOUD, 8s);
        events.ScheduleEvent(EVENT_RUSH, 15500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == EVENT_CHARGE && me->HasAura(SPELL_LIGHTNING_RUSH))
            events.RescheduleEvent(EVENT_ROD, 1ms);
    }

    void ExecuteEvent(uint32 id) override
    {
        switch (id)
        {
            case EVENT_CLOUD:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    me->CastSpell(target->GetPosition(), SPELL_LIGHTNING_CLOUD, false);
                events.Repeat(13s, 16s);
                break;
            case EVENT_FORKED_LIGHTNING:
                DoCastAOE(SPELL_FORKED_LIGHTNING);
                events.Repeat(6s, 8s);
                break;
            case EVENT_RUSH:
                Talk(1);
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                me->GetMotionMaster()->MoveIdle();
                DoCastSelf(SPELL_LIGHTNING_RUSH);
                events.DelayEvents(7s);
                events.ScheduleEvent(EVENT_RUSH, 25s);
                events.ScheduleEvent(EVENT_CHARGE, 2500ms);
                break;
            case EVENT_CHARGE:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    me->GetMotionMaster()->MoveCharge(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), 40.0f, EVENT_CHARGE);
                events.ScheduleEvent(EVENT_ROD, 2s);
                break;
            case EVENT_ROD:
                me->RemoveAurasDueToSpell(SPELL_LIGHTNING_RUSH);
                DoCastAOE(SPELL_LIGHTNING_ROD);
                events.ScheduleEvent(EVENT_RESUME, 3s);
                break;
            case EVENT_RESUME:
                me->SetReactState(REACT_AGGRESSIVE);
                break;
        }
    }
};

// Client build 15595 references a missing trigger (96696). The encounter
// performs the rush via MoveCharge once the transformation finishes.
class spell_wushoolay_lightning_rush : public SpellScript
{
    void HandleTrigger(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectLaunch.Register(&spell_wushoolay_lightning_rush::HandleTrigger, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget.Register(&spell_wushoolay_lightning_rush::HandleTrigger, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
    }
};
}

void AddSC_boss_wushoolay()
{
    using namespace ZulGurub;
    using namespace ZulGurub::Wushoolay;
    RegisterZulGurubCreatureAI(boss_wushoolay);
    RegisterSpellScript(spell_wushoolay_lightning_rush);
}
