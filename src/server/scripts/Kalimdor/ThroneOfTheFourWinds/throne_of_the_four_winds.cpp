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

#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "GameObject.h"
#include "DBCStores.h"
#include "Map.h"
#include "Player.h"
#include "Vehicle.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "MotionMaster.h"
#include "throne_of_the_four_winds.h"

namespace ThroneOfTheFourWinds
{
enum ToTFWSpells
{
    SPELL_JET_STREAM                = 84576,
    SPELL_CATCH_FALL                = 85268,
    SPELL_CATCH_FALL_SUMMON         = 85269,

    SPELL_EJECT_ALL_PASSENGERS      = 68576,
    SPELL_CATCH_FALL_REMOVAL        = 85274,

    SPELL_SLIPSTREAM_SAFE_FALL      = 87740,
};

enum ToTFWEvents
{
    EVENT_EJECT_ALL_PASSENGERS      = 1,
    EVENT_THROW_PASSENGER           = 2
};

class at_totfw_jet_stream : public AreaTriggerScript
{
    public:
        at_totfw_jet_stream() : AreaTriggerScript("at_totfw_jet_stream") { }

        bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
        {
            InstanceScript* instance = player->GetInstanceScript();
            if (instance && !instance->GetData(DATA_JET_STREAMS_DISABLED) && player->IsAlive() &&
                !player->HasAura(SPELL_JET_STREAM_TRIGGERED) && !player->GetVehicle())
                if (Creature* trigger = player->FindNearestCreature(NPC_WORLD_TRIGGER, 500.0f, true))
                    trigger->CastSpell(player, SPELL_JET_STREAM, true);

            return true;
        }
};

class at_totfw_catch_fall : public AreaTriggerScript
{
    public:
        at_totfw_catch_fall() : AreaTriggerScript("at_totfw_catch_fall") { }

        bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
        {
            InstanceScript* instance = player->GetInstanceScript();
            if (!instance)
                return true;

            if (!player->IsAlive() || player->GetVehicle() || player->HasAura(SPELL_EYE_OF_THE_STORM) || player->HasAura(SPELL_SERENITY))
                return true;

            if (!player->GetMap()->IsHeroic() || !instance->IsEncounterInProgress())
            {
                if (Creature* trigger = player->FindNearestCreature(NPC_WORLD_TRIGGER, 500.0f, true))
                    trigger->CastSpell(player, SPELL_CATCH_FALL, true);
            }
            else
            {
                player->SetFlag(PLAYER_FLAGS, PLAYER_FLAGS_IS_OUT_OF_BOUNDS);
                player->KillSelf();
            }

            return true;
        }
};

// Aim for the outer half of the central platform. A single server spline
// avoids issuing a jump while the client still owes a teleport acknowledgement.
static void JumpToCentralPlatform(Unit* passenger, Creature* alakir)
{
    float angle = alakir->GetAngle(passenger);
    float x = alakir->GetPositionX() + std::cos(angle) * 50.0f;
    float y = alakir->GetPositionY() + std::sin(angle) * 50.0f;
    passenger->GetMotionMaster()->MoveJump(x, y, alakir->GetHomePosition().GetPositionZ(), 0.0f, 40.0f, 50.0f);
}

class npc_totfw_fall_catcher : public CreatureScript
{
    public:
        npc_totfw_fall_catcher() : CreatureScript("npc_totfw_fall_catcher") { }

        struct npc_totfw_fall_catcherAI : public ScriptedAI
        {
            npc_totfw_fall_catcherAI(Creature* creature) : ScriptedAI(creature) { }

            void IsSummonedBy(Unit* /*summoner*/) override
            {
                _events.ScheduleEvent(EVENT_EJECT_ALL_PASSENGERS, Seconds(10) + Milliseconds(400));
            }

            void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
            {
                if (!passenger)
                    return;

                passenger->SetDisableGravity(apply, true);

                if (!apply)
                {
                    _guid = passenger->GetGUID();
                    _events.ScheduleEvent(EVENT_THROW_PASSENGER, Milliseconds(100));
                }
            }

            void UpdateAI(uint32 diff) override
            {
                _events.Update(diff);

                while (uint32 eventId = _events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_EJECT_ALL_PASSENGERS:
                            DoCastSelf(SPELL_EJECT_ALL_PASSENGERS, true);
                            break;
                        case EVENT_THROW_PASSENGER:
                            if (Unit* target = ObjectAccessor::GetUnit(*me, _guid))
                            {
                                // The original return spell only knows the four
                                // outer wind markers. Keep Al'Akir's raid inside.
                                InstanceScript* instance = me->GetInstanceScript();
                                if (instance && instance->GetBossState(DATA_ALAKIR) == IN_PROGRESS)
                                {
                                    target->RemoveAurasDueToSpell(SPELL_CATCH_FALL_SUMMON);
                                    if (Creature* alakir = instance->GetCreature(DATA_ALAKIR))
                                        if (target->IsAlive() && !target->HasAura(SPELL_EYE_OF_THE_STORM))
                                            JumpToCentralPlatform(target, alakir);
                                }
                                else
                                    DoCast(target, SPELL_CATCH_FALL_REMOVAL);
                            }
                            break;
                        default:
                            break;
                    }
                }
            }
        private:
            EventMap _events;
            ObjectGuid _guid;
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return GetThroneOfTheFourWindsAI<npc_totfw_fall_catcherAI>(creature);
        }
};

class spell_totfw_jet_stream : public SpellScriptLoader
{
    public:
        spell_totfw_jet_stream() : SpellScriptLoader("spell_totfw_jet_stream") { }

        class spell_totfw_jet_stream_SpellScript : public SpellScript
        {
            void HandleForcecast(SpellEffIndex effIndex)
            {
                PreventHitDefaultEffect(effIndex);
                GetHitUnit()->CastSpell(GetHitUnit(), GetSpellInfo()->Effects[effIndex].TriggerSpell, true);
            }

            void Register() override
            {
                OnEffectHitTarget.Register(&spell_totfw_jet_stream_SpellScript::HandleForcecast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_totfw_jet_stream_SpellScript();
        }
};

// 84610 normally knocks away from the nearest wind marker. At the
// edge of a launch pad that can miss the next platform entirely, and
// socketless players have no client to integrate the knockback.
class spell_totfw_jet_stream_jump : public SpellScript
{
    void HandleJump(SpellEffIndex effIndex)
    {
        Player* player = GetHitPlayer();
        if (!player || player->GetMapId() != 754 || player->GetMap()->IsHeroic())
            return;

        // Each adjacent pair is a two-way connection in AreaTrigger.dbc.
        static constexpr uint32 Pads[] = { 6274, 6275, 6276, 6277, 6278, 6279, 6280, 6290 };
        for (size_t i = 0; i < std::size(Pads); ++i)
        {
            AreaTriggerEntry const* from = sAreaTriggerStore.LookupEntry(Pads[i]);
            if (!from || player->GetExactDist2d(from->Pos.X, from->Pos.Y) > 30.0f)
                continue;

            AreaTriggerEntry const* to = sAreaTriggerStore.LookupEntry(Pads[i ^ 1]);
            if (!to)
                return;

            PreventHitDefaultEffect(effIndex);
            // Continue past the receiving pad so the landing cannot retrigger it.
            float angle = std::atan2(to->Pos.Y - from->Pos.Y, to->Pos.X - from->Pos.X);
            float x = to->Pos.X + 22.0f * std::cos(angle);
            float y = to->Pos.Y + 22.0f * std::sin(angle);
            player->GetMotionMaster()->MoveJump(x, y, 199.57f, angle, 50.0f, 41.0f);
            return;
        }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_totfw_jet_stream_jump::HandleJump, EFFECT_0, SPELL_EFFECT_KNOCK_BACK_DEST);
    }
};

class spell_totfw_catch_fall_summon : public SpellScriptLoader
{
    public:
        spell_totfw_catch_fall_summon() : SpellScriptLoader("spell_totfw_catch_fall_summon") { }

        class spell_totfw_catch_fall_summon_SpellScript : public SpellScript
        {
            void SetDestPosition(SpellEffIndex /*effIndex*/)
            {
                if (WorldLocation* dest = GetHitDest())
                    dest->m_positionZ += 30.0f;
            }

            void Register()
            {
                OnEffectLaunch.Register(&spell_totfw_catch_fall_summon_SpellScript::SetDestPosition, EFFECT_0, SPELL_EFFECT_SUMMON);
            }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_totfw_catch_fall_summon_SpellScript();
        }
};

struct npc_totfw_slipstream : public ScriptedAI
{
    npc_totfw_slipstream(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger)
            return;

        passenger->SetDisableGravity(apply, true);

        if (apply)
        {
            DoCast(passenger, SPELL_SLIPSTREAM_SAFE_FALL, true);
            return;
        }

        passenger->m_Events.AddEventAtOffset([passenger, source = me->GetGUID()]
        {
            if (!passenger->IsInWorld() || !passenger->IsAlive() || passenger->GetVehicle() ||
                !passenger->HasAura(SPELL_SLIPSTREAM_SAFE_FALL) || !ObjectAccessor::GetCreature(*passenger, source))
                return;

            if (InstanceScript* instance = passenger->GetInstanceScript())
                if (Creature* alakir = instance->GetCreature(DATA_ALAKIR))
                    JumpToCentralPlatform(passenger, alakir);
        }, 100ms);
    }
};
}

void AddSC_throne_of_the_four_winds()
{
    using namespace ThroneOfTheFourWinds;
    new at_totfw_jet_stream();
    new at_totfw_catch_fall();
    new npc_totfw_fall_catcher();
    new spell_totfw_jet_stream();
    RegisterSpellScript(spell_totfw_jet_stream_jump);
    new spell_totfw_catch_fall_summon();
    RegisterThroneOfTheFourWindsCreatureAI(npc_totfw_slipstream);
}
