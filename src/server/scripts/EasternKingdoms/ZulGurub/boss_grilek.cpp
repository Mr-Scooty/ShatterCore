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
#include "ThreatManager.h"

namespace ZulGurub::Grilek
{
enum Spells
{
    SPELL_AVATAR          = 96618,
    SPELL_RUPTURE_LINE    = 96619,
    SPELL_RUPTURE_MISSILE = 96620,
    SPELL_PURSUIT         = 96631,
    SPELL_ENTANGLING_ROOTS = 96633
};

enum Events
{
    EVENT_RUPTURE = 1,
    EVENT_PURSUIT,
    EVENT_ROOTS,
    EVENT_END_PURSUIT
};

struct boss_grilek : public CacheOfMadnessAI
{
    boss_grilek(Creature* creature) : CacheOfMadnessAI(creature) { }

    void Reset() override
    {
        CacheOfMadnessAI::Reset();
        SetPursuit(nullptr);
    }

    void SetPursuit(Unit* victim)
    {
        me->ApplySpellImmune(SPELL_PURSUIT, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, victim != nullptr);
        me->ApplySpellImmune(SPELL_PURSUIT, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, victim != nullptr);
        me->GetThreatManager().FixateTarget(victim);
        if (victim)
            AttackStart(victim);
    }

    void ScheduleTasks() override
    {
        events.ScheduleEvent(EVENT_RUPTURE, 6s);
        events.ScheduleEvent(EVENT_PURSUIT, 15s);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_PURSUIT && target->IsPlayer())
        {
            SetPursuit(target->ToUnit());
            events.ScheduleEvent(EVENT_ROOTS, 5s);
            events.ScheduleEvent(EVENT_END_PURSUIT, 15s);
        }
    }

    void ExecuteEvent(uint32 id) override
    {
        switch (id)
        {
            case EVENT_RUPTURE:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                {
                    DoCast(target, SPELL_RUPTURE_LINE, true);
                    // The missile carries both the ground warning and the delayed eruption.
                    float angle = me->GetAngle(target);
                    for (float distance = 2.0f; distance <= 45.0f; distance += 3.0f)
                    {
                        Position pos = me->GetPosition();
                        me->MovePosition(pos, distance, angle - me->GetOrientation());
                        me->CastSpell(pos, SPELL_RUPTURE_MISSILE, true);
                    }
                }
                events.Repeat(12s, 15s);
                break;
            case EVENT_PURSUIT:
                if (Unit* victim = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                {
                    Talk(1);
                    DoCastSelf(SPELL_AVATAR, true);
                    DoCast(victim, SPELL_PURSUIT);
                }
                events.Repeat(45s);
                break;
            case EVENT_ROOTS:
                if (Unit* victim = me->GetThreatManager().GetFixateTarget())
                {
                    Talk(4);
                    DoCast(victim, SPELL_ENTANGLING_ROOTS);
                }
                break;
            case EVENT_END_PURSUIT:
                SetPursuit(nullptr);
                break;
        }
    }
};
}

void AddSC_boss_grilek()
{
    using namespace ZulGurub;
    using namespace ZulGurub::Grilek;
    RegisterZulGurubCreatureAI(boss_grilek);
}
