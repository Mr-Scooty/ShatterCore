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
#include "Creature.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "Vehicle.h"

namespace
{
enum WinterVeil
{
    NPC_METZEN                      = 15664,
    NPC_GREENCH                     = 54499,
    NPC_WINTER_VEIL_TREE            = 54519,
    NPC_STRANGE_SNOWMAN             = 54523,
    NPC_ROTTEN_LITTLE_HELPER        = 55003,

    GO_STOLEN_TREATS_ALLIANCE       = 209497,
    GO_STOLEN_TREATS_HORDE          = 209506,

    SPELL_CLEAVE                    = 40504,
    SPELL_SHRINK_HEART              = 101873,
    SPELL_THROW_STRANGE_SNOWMAN     = 101910,
    SPELL_SNOW_CRASH                = 101907,
    SPELL_THROW_WINTER_VEIL_TREE    = 101938,
    SPELL_ABOMINABLE_CRUSH          = 101885
};

enum GreenchEvents
{
    EVENT_CLEAVE = 1,
    EVENT_SHRINK_HEART,
    EVENT_THROW_SNOWMAN,
    EVENT_THROW_TREE,
    EVENT_CHARGE_TREE
};

constexpr uint32 PointTree = 1;
constexpr Seconds RescueTime = 5min;
}

// 54499 - The Abominable Greench
struct npc_abominable_greench : public ScriptedAI
{
    explicit npc_abominable_greench(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _tree.Clear();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CLEAVE, 3s);
        _events.ScheduleEvent(EVENT_THROW_SNOWMAN, 5s);
        _events.ScheduleEvent(EVENT_THROW_TREE, 10s);
        _events.ScheduleEvent(EVENT_SHRINK_HEART, 15s);
    }

    void JustSummoned(Creature* summon) override
    {
        // The two passengers are permanent vehicle accessories.
        if (summon->GetEntry() != NPC_WINTER_VEIL_TREE && summon->GetEntry() != NPC_STRANGE_SNOWMAN)
            return;

        _summons.RemoveNotExisting();
        _summons.Summon(summon);
        if (summon->GetEntry() == NPC_WINTER_VEIL_TREE)
        {
            _tree = summon->GetGUID();
            _events.RescheduleEvent(EVENT_CHARGE_TREE, 3s);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == PointTree && me->IsEngaged())
            if (Creature* tree = ObjectAccessor::GetCreature(*me, _tree))
                me->CastSpell(tree->GetPosition(), SPELL_ABOMINABLE_CRUSH);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Reset();

        // Both objectives remain available to late arrivals, regardless of who tagged the Greench.
        if (Creature* metzen = me->FindNearestCreature(NPC_METZEN, 150.0f))
        {
            std::list<Creature*> guards;
            metzen->GetCreatureListWithEntryInGrid(guards, NPC_ROTTEN_LITTLE_HELPER, 10.0f);
            for (Creature* guard : guards)
                guard->DespawnOrUnsummon(0s, Seconds(me->GetRespawnDelay()));

            metzen->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            metzen->m_Events.AddEventAtOffset([metzen]()
            {
                metzen->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            }, RescueTime);

            metzen->SummonGameObject(GO_STOLEN_TREATS_ALLIANCE, { 227.42f, -294.53f, 151.52f, 0.0f }, QuaternionData(), RescueTime.count());
            metzen->SummonGameObject(GO_STOLEN_TREATS_HORDE, { 227.59f, -296.63f, 151.52f, 0.0f }, QuaternionData(), RescueTime.count());
        }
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
            case EVENT_CLEAVE:
                DoCastVictim(SPELL_CLEAVE);
                _events.Repeat(6s, 9s);
                break;
            case EVENT_SHRINK_HEART:
                DoCastSelf(SPELL_SHRINK_HEART);
                _events.Repeat(25s);
                break;
            case EVENT_THROW_SNOWMAN:
                Throw(0, SPELL_THROW_STRANGE_SNOWMAN);
                _events.Repeat(10s);
                break;
            case EVENT_THROW_TREE:
                Throw(1, SPELL_THROW_WINTER_VEIL_TREE);
                _events.Repeat(10s);
                break;
            case EVENT_CHARGE_TREE:
                if (Creature* tree = ObjectAccessor::GetCreature(*me, _tree))
                    me->GetMotionMaster()->MoveCharge(tree->GetPositionX(), tree->GetPositionY(), tree->GetPositionZ(), SPEED_CHARGE, PointTree);
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    void Throw(int8 seat, uint32 spell)
    {
        if (Vehicle* vehicle = me->GetVehicleKit())
            if (Unit* helper = vehicle->GetPassenger(seat))
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 60.0f, true))
                    helper->CastSpell(target, spell, true);
    }

    EventMap _events;
    SummonList _summons;
    ObjectGuid _tree;
};

// 54519, 54523 - Winter Veil Tree and Strange Snowman
struct npc_greench_throw : public ScriptedAI
{
    explicit npc_greench_throw(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(Unit* summoner) override
    {
        // Forward summons made by the mounted helpers so evading also cleans up their throws.
        if (Creature* vehicle = summoner->GetVehicleCreatureBase())
            if (vehicle->GetEntry() == NPC_GREENCH && vehicle->IsAIEnabled())
                vehicle->AI()->JustSummoned(me);

        if (me->GetEntry() == NPC_STRANGE_SNOWMAN)
            DoCastSelf(SPELL_SNOW_CRASH);
    }
};

void AddSC_event_winter_veil()
{
    RegisterCreatureAI(npc_abominable_greench);
    RegisterCreatureAI(npc_greench_throw);
}
