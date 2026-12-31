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
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "zulaman.h"
#include "MotionMaster.h"
#include "Player.h"

namespace ZulAman::Nalorakk
{
enum Spells
{
    SPELL_BRUTAL_STRIKE    = 42384,
    SPELL_SURGE            = 42402,
    SPELL_SHAPE_OF_BEAR    = 42377,
    SPELL_LACERATING_SLASH = 42395,
    SPELL_REND_FLESH       = 42397,
    SPELL_DEAFENING_ROAR   = 42398,
    SPELL_BERSERK          = 45078
};

enum Events
{
    EVENT_BRUTAL_STRIKE = 1,
    EVENT_SURGE,
    EVENT_BEAR,
    EVENT_SLASH,
    EVENT_REND,
    EVENT_ROAR,
    EVENT_TROLL,
    EVENT_BERSERK
};

// Each rally point overlooks the next group of guards. The last is the fighting platform.
Position const RallyPoints[] =
{
    { -54.4f, 1419.1f, 27.3f, 0.0f },
    { -80.1f, 1374.3f, 40.8f, 1.57f },
    { -80.1f, 1313.3f, 41.4f, 1.57f },
    { -80.1f, 1293.6f, 48.5f, 1.57f }
};

struct boss_nalorakk : public BossAI
{
    boss_nalorakk(Creature* creature) : BossAI(creature, DATA_NALORAKK) { }

    void Reset() override
    {
        _Reset();
        me->RemoveAurasDueToSpell(SPELL_SHAPE_OF_BEAR);
        bool ready = _wave == std::size(RallyPoints);
        me->SetReactState(ready ? REACT_AGGRESSIVE : REACT_PASSIVE);
        me->SetImmuneToAll(!ready);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_wave == std::size(RallyPoints))
        {
            BossAI::UpdateAI(diff);
            return;
        }

        if (_check > diff)
        {
            _check -= diff;
            return;
        }
        _check = 500;

        if (_moving)
        {
            if (me->GetExactDist(RallyPoints[_wave]) > 2.0f)
            {
                if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                    me->GetMotionMaster()->MovePoint(_wave, RallyPoints[_wave]);
                return;
            }

            me->SetHomePosition(RallyPoints[_wave]);
            me->SetFacingTo(RallyPoints[_wave].GetOrientation());
            _moving = false;
            if (++_wave == std::size(RallyPoints))
            {
                me->SetImmuneToAll(false);
                me->SetReactState(REACT_AGGRESSIVE);
                me->setActive(false);
            }
            return;
        }

        Player* player = me->SelectNearestPlayer(_wave ? 28.0f : 38.0f);
        if (!player || player->IsGameMaster() || !player->IsAlive())
            return;

        Talk(_wave);
        for (uint32 entry : { 23542, 23580, 23581, 23582 })
        {
            std::list<Creature*> guards;
            me->GetCreatureListWithEntryInGrid(guards, entry, 15.0f);
            for (Creature* guard : guards)
                if (guard->IsAlive())
                    guard->EngageWithTarget(player);
        }

        _moving = true;
        me->setActive(true);
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(_wave, RallyPoints[_wave]);
    }

    void ScheduleTasks() override
    {
        Talk(4);
        ScheduleTroll();
        events.ScheduleEvent(EVENT_BERSERK, 10min);
    }

    void ScheduleTroll()
    {
        events.ScheduleEvent(EVENT_BRUTAL_STRIKE, 4s);
        events.ScheduleEvent(EVENT_SURGE, 8s);
        events.ScheduleEvent(EVENT_BEAR, 30s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_BRUTAL_STRIKE:
                DoCastVictim(SPELL_BRUTAL_STRIKE);
                events.Repeat(8s);
                break;
            case EVENT_SURGE:
                if (Unit* target = SelectTarget(SELECT_TARGET_MAXDISTANCE, 0, 0.0f, true))
                {
                    Talk(7, target);
                    DoCast(target, SPELL_SURGE);
                }
                events.Repeat(8s);
                break;
            case EVENT_BEAR:
                Talk(8);
                Talk(9);
                events.CancelEvent(EVENT_SURGE);
                events.CancelEvent(EVENT_BRUTAL_STRIKE);
                DoCastSelf(SPELL_SHAPE_OF_BEAR);
                events.ScheduleEvent(EVENT_SLASH, 2s);
                events.ScheduleEvent(EVENT_REND, 4s);
                events.ScheduleEvent(EVENT_ROAR, 8s);
                events.ScheduleEvent(EVENT_TROLL, 31s);
                break;
            case EVENT_SLASH:
                DoCastVictim(SPELL_LACERATING_SLASH);
                break;
            case EVENT_REND:
                DoCastVictim(SPELL_REND_FLESH);
                events.Repeat(10s);
                break;
            case EVENT_ROAR:
                DoCastAOE(SPELL_DEAFENING_ROAR);
                events.Repeat(12s);
                break;
            case EVENT_TROLL:
                Talk(10);
                events.CancelEvent(EVENT_REND);
                events.CancelEvent(EVENT_ROAR);
                ScheduleTroll();
                break;
            case EVENT_BERSERK:
                Talk(6);
                DoCastSelf(SPELL_BERSERK);
                break;
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(5);
    }

    void JustDied(Unit*) override
    {
        _JustDied();
        Talk(11);
    }

private:
    uint32 _check = 500;
    uint8 _wave = 0;
    bool _moving = false;
};
}

void AddSC_boss_nalorakk()
{
    using namespace ZulAman;
    using namespace ZulAman::Nalorakk;
    RegisterZulAamanCreatureAI(boss_nalorakk);
}
