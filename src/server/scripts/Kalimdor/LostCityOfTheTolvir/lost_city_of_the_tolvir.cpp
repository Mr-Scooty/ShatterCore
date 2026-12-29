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

#include "lost_city_of_the_tolvir.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "ScriptMgr.h"
#include "ObjectAccessor.h"

namespace LostCityOfTheTolvir
{
enum Texts
{
    SAY_AGGRO       = 0,
    SAY_SMOKE_BOMB  = 1
};

enum Events
{
    EVENT_SMOKE_BOMB = 1,
    EVENT_EJECT_ALL_PASSENGERS
};

enum Spells
{
    SPELL_SMOKE_BOMB                    = 84768,
    SPELL_GENERIC_EJECT_ALL_PASSENGERS  = 79737,
    SPELL_RIDE_VEHICLE                  = 93970,
    SPELL_SLIPSTREAM                    = 85016
};

class npc_lct_augh : public CreatureScript
{
    public:
        npc_lct_augh() : CreatureScript("npc_lct_augh") { }

        struct npc_lct_aughAI : public ScriptedAI
        {
            npc_lct_aughAI(Creature* creature) : ScriptedAI(creature)
            {
                Initialize();
            }

            void Initialize()
            {
                _finishedPreFight = false;
            }

            void JustEngagedWith(Unit* /*who*/) override
            {
                Talk(SAY_AGGRO);
            }

            void DamageTaken(Unit* /*attacker*/, uint32& damage) override
            {
                if (me->HealthBelowPctDamaged(50, damage) && !_finishedPreFight)
                {
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->RemoveAllAuras();
                    DoCastSelf(SPELL_SMOKE_BOMB, true);
                    Talk(SAY_SMOKE_BOMB);
                    _events.ScheduleEvent(EVENT_SMOKE_BOMB, Milliseconds(800));
                    _finishedPreFight = true;
                }

                // Do not allow Augh to die
                if (damage > me->GetHealth())
                    damage = me->GetHealth() - 1;
            }

            void UpdateAI(uint32 diff) override
            {
                if (!UpdateVictim() && !_finishedPreFight)
                    return;

                _events.Update(diff);

                while (uint32 eventId = _events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_SMOKE_BOMB:
                            DoCastSelf(SPELL_SMOKE_BOMB);
                            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                            me->DespawnOrUnsummon(Seconds(1) + Milliseconds(200));
                            break;
                        default:
                            break;
                    }
                }

                DoMeleeAttackIfReady();
            }

        private:
            EventMap _events;
            bool _finishedPreFight;
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return GetLostCityOfTheTolvirAI<npc_lct_aughAI>(creature);
        }
};

struct npc_lct_wind_tunnel_landing_zone : public ScriptedAI
{
    npc_lct_wind_tunnel_landing_zone(Creature* creature) : ScriptedAI(creature)
    {
        me->SetDisableGravity(true);
        me->SetExtraUnitMovementFlags(MOVEMENTFLAG2_NO_STRAFE | MOVEMENTFLAG2_NO_JUMPING);
    }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (!who)
            return;

        if (apply)
        {
            who->SetDisableGravity(true, true);
            if (IsHeroic())
                _events.ScheduleEvent(EVENT_EJECT_ALL_PASSENGERS, 1s + 500ms);
            else
                who->m_Events.AddEventAtOffset([who, landing = me->GetGUID()]
                {
                    if (Unit* vehicle = who->GetVehicleBase())
                        if (vehicle->GetGUID() == landing)
                            who->ExitVehicle();
                }, 1s + 500ms);
        }
        else
            who->SetDisableGravity(false, true);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_EJECT_ALL_PASSENGERS:
                    DoCast(me, SPELL_GENERIC_EJECT_ALL_PASSENGERS);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

class SlipstreamEvent : public BasicEvent
{
    public:
        SlipstreamEvent(Unit* owner, ObjectGuid windtunnelGuid) : _owner(owner), _windTunnelGUID(windtunnelGuid) { }

        bool Execute(uint64 /*time*/, uint32 /*diff*/) override
        {
            if (Creature* windtunnel = ObjectAccessor::GetCreature(*_owner, _windTunnelGUID))
                if (windtunnel->GetMap()->IsHeroic() || _owner->GetVehicleBase() == windtunnel)
                    windtunnel->CastSpell(_owner, SPELL_SLIPSTREAM);
            return true;
        }
    private:
        Unit* _owner;
        ObjectGuid _windTunnelGUID;
};

// Unit::_ExitVehicle launches a spline to the top of the model after
// PassengerBoarded. Correct only that exit, never an onward vehicle transfer.
void DismountAtGround(Unit* passenger, Position const& ground)
{
    passenger->m_Events.AddEventAtOffset([passenger, ground]
    {
        if (!passenger->IsAlive() || passenger->GetVehicle() || passenger->movespline->Finalized())
            return;

        auto dest = passenger->movespline->FinalDestination();
        if (ground.GetExactDist2d(dest.x, dest.y) > 3.0f || dest.z < ground.GetPositionZ() + 2.0f)
            return;

        Movement::MoveSplineInit exit(passenger);
        exit.MoveTo(ground.GetPositionX(), ground.GetPositionY(), ground.GetPositionZ(), false);
        exit.SetVelocity(6.0f);
        exit.SetTransportExit();
        passenger->GetMotionMaster()->LaunchMoveSpline(std::move(exit), EVENT_VEHICLE_EXIT, MOTION_SLOT_CONTROLLED);
    }, 1ms);
}

struct npc_lct_wind_tunnel : public ScriptedAI
{
    npc_lct_wind_tunnel(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (!who)
            return;

        if (apply)
        {
            who->SetDisableGravity(true, true);
            who->m_Events.AddEvent(new SlipstreamEvent(who, me->GetGUID()), who->m_Events.CalculateTime(500));
            // A missing destination or interrupted transfer must not strand
            // a rider in the first vehicle with gravity disabled.
            if (!IsHeroic())
                who->m_Events.AddEventAtOffset([who, source = me->GetGUID()]
                {
                    if (Unit* vehicle = who->GetVehicleBase())
                        if (vehicle->GetGUID() == source)
                            who->ExitVehicle();
                }, 5s);
        }
        else if (!IsHeroic())
        {
            who->RemoveAurasDueToSpell(SPELL_SLIPSTREAM, me->GetGUID());
            who->SetDisableGravity(false, true);

            DismountAtGround(who, me->GetPosition());
        }
    }
};
}

void AddSC_lost_city_of_the_tolvir()
{
    using namespace LostCityOfTheTolvir;
    new npc_lct_augh();
    RegisterCreatureAI(npc_lct_wind_tunnel_landing_zone);
    RegisterCreatureAI(npc_lct_wind_tunnel);
}
