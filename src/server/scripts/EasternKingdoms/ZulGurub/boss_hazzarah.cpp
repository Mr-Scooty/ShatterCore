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
#include "Containers.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace ZulGurub::Hazzarah
{
enum Spells
{
    SPELL_WRATH        = 96651,
    SPELL_EARTH_SHOCK  = 96650,
    SPELL_SLEEP        = 96654,
    SPELL_CONSUME_SOUL = 96758
};

enum Events
{
    EVENT_WRATH = 1,
    EVENT_EARTH_SHOCK,
    EVENT_WAKE
};

struct boss_hazzarah : public CacheOfMadnessAI
{
    boss_hazzarah(Creature* creature) : CacheOfMadnessAI(creature) { }

    void Reset() override
    {
        CacheOfMadnessAI::Reset();
        _threshold = 66;
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SLEEP);
    }

    void ScheduleTasks() override
    {
        events.ScheduleEvent(EVENT_WRATH, 1s);
        events.ScheduleEvent(EVENT_EARTH_SHOCK, 8s);
    }

    void DamageTaken(Unit*, uint32& damage) override
    {
        if (!_threshold || me->GetReactState() == REACT_PASSIVE || !me->HealthBelowPctDamaged(_threshold, damage))
            return;

        _threshold -= 33;
        Talk(1);
        me->InterruptNonMeleeSpells(true);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->GetMotionMaster()->MoveIdle();
        events.DelayEvents(16s);
        events.ScheduleEvent(EVENT_WAKE, 16s);
        DoCastAOE(SPELL_SLEEP, true);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_SLEEP || !target->IsPlayer())
            return;

        // Start on the opposite side of the platform, on the central floor.
        Position pos = CacheCenter;
        float angle = target->GetAngle(&CacheCenter);
        pos.m_positionX += 19.0f * std::cos(angle);
        pos.m_positionY += 19.0f * std::sin(angle);
        if (Creature* illusion = me->SummonCreature(NPC_NIGHTMARE_ILLUSION, pos, TEMPSUMMON_TIMED_DESPAWN, 16s))
            illusion->AI()->SetGUID(target->GetGUID());
    }

    void ExecuteEvent(uint32 id) override
    {
        switch (id)
        {
            case EVENT_WRATH:
                DoCastVictim(SPELL_WRATH);
                events.Repeat(3s);
                break;
            case EVENT_EARTH_SHOCK:
                DoCastVictim(SPELL_EARTH_SHOCK);
                events.Repeat(10s, 14s);
                break;
            case EVENT_WAKE:
                me->SetReactState(REACT_AGGRESSIVE);
                break;
        }
    }

    void JustDied(Unit* killer) override
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SLEEP);
        CacheOfMadnessAI::JustDied(killer);
    }

private:
    uint8 _threshold = 66;
};

class spell_hazzarah_sleep : public SpellScript
{
    void SelectTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !target->IsPlayer() || !target->ToPlayer()->IsAlive(); });
        if (!targets.empty())
        {
            WorldObject* awake = Trinity::Containers::SelectRandomContainerElement(targets);
            targets.remove(awake);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_hazzarah_sleep::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

struct npc_hazzarah_nightmare_illusion : public PassiveAI
{
    npc_hazzarah_nightmare_illusion(Creature* creature) : PassiveAI(creature) { }

    void SetGUID(ObjectGuid const& guid, int32) override
    {
        _target = guid;
        if (Player* victim = ObjectAccessor::GetPlayer(*me, _target))
        {
            me->SetWalk(true);
            me->SetSpeed(MOVE_WALK, 2.0f);
            me->GetMotionMaster()->MovePoint(1, victim->GetPosition(), false);
        }
    }

    void JustDied(Unit*) override
    {
        if (Player* victim = ObjectAccessor::GetPlayer(*me, _target))
            victim->RemoveAurasDueToSpell(SPELL_SLEEP);
    }

    void UpdateAI(uint32) override
    {
        Player* victim = ObjectAccessor::GetPlayer(*me, _target);
        if (!victim || !victim->HasAura(SPELL_SLEEP))
            me->DespawnOrUnsummon();
        else if (me->GetExactDist2d(victim) < 1.5f)
        {
            DoCast(victim, SPELL_CONSUME_SOUL, true);
            me->DespawnOrUnsummon();
        }
    }

private:
    ObjectGuid _target;
};
}

void AddSC_boss_hazzarah()
{
    using namespace ZulGurub;
    using namespace ZulGurub::Hazzarah;
    RegisterZulGurubCreatureAI(boss_hazzarah);
    RegisterZulGurubCreatureAI(npc_hazzarah_nightmare_illusion);
    RegisterSpellScript(spell_hazzarah_sleep);
}
