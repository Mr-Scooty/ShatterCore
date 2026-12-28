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
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <array>
#include <cmath>

namespace Uldum::PilgrimsPrecipice
{
enum Artillery
{
    QUEST_FIRE_FROM_THE_SKY         = 28497,
    QUEST_FIRE_FROM_THE_SKY_DAILY   = 28736,
    NPC_SPOTTER_SEAT                = 48728,
    NPC_INFANTRYMAN                 = 48713,
    NPC_ELITE_INFANTRYMAN           = 48720,
    SPELL_KILL_CREDIT               = 91122,
    ACTION_INFANTRY_KILL            = 1,
    SPELL_ARTILLERY_SETUP           = 95785,
    SPELL_RIDE_ARTILLERY            = 90763,
    SPELL_TELEPORT_CAMERA           = 90802,
    SPELL_LEAVE_ARTILLERY           = 90812,
    AREA_PILGRIMS_PRECIPICE         = 5685
};

bool HasArtilleryQuest(Player const* player)
{
    return player->GetQuestStatus(QUEST_FIRE_FROM_THE_SKY) == QUEST_STATUS_INCOMPLETE ||
        player->GetQuestStatus(QUEST_FIRE_FROM_THE_SKY_DAILY) == QUEST_STATUS_INCOMPLETE;
}

void LeaveArtillery(Player* player)
{
    if (player->GetSession()->PlayerLogout())
        return;

    player->RemoveAurasDueToSpell(SPELL_RIDE_ARTILLERY);
    player->RemoveAurasDueToSpell(SPELL_ARTILLERY_SETUP);
    if (player->IsBeingTeleported() || player->GetVehicle())
        return;

    // The return spell normally targets the seat's summoner. On a manual
    // exit the vehicle can already be gone when the passenger is detached.
    if (SpellTargetPosition const* pos = sSpellMgr->GetSpellTargetPosition(SPELL_LEAVE_ARTILLERY, EFFECT_0))
        if (player->GetMapId() == pos->target_mapId)
            player->NearTeleportTo(pos->target_X, pos->target_Y, pos->target_Z, pos->target_Orientation);
}

class player_uldum_pilgrims_precipice : public PlayerScript
{
public:
    player_uldum_pilgrims_precipice() : PlayerScript("player_uldum_pilgrims_precipice") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->GetVehicle())
            return;

        // The seat is not restored on login. Its ride aura may already
        // have been removed while the passenger was being detached.
        SpellTargetPosition const* pos = sSpellMgr->GetSpellTargetPosition(SPELL_TELEPORT_CAMERA, EFFECT_0);
        if (player->HasAura(SPELL_RIDE_ARTILLERY) || (pos && HasArtilleryQuest(player) && player->GetMapId() == pos->target_mapId &&
            player->IsWithinDist3d(pos->target_X, pos->target_Y, pos->target_Z, 1.f)))
            LeaveArtillery(player);
    }
};

// The cannons are stationary. The passenger controls a separate vehicle
// over the battlefield, so several adventurers can use the same gun.
struct npc_uldum_artillery_spotter : PassiveAI
{
    npc_uldum_artillery_spotter(Creature* creature) : PassiveAI(creature) { }

    void OnCharmed(bool /*isNew*/) override { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || !me->GetVehicleKit() || !HasArtilleryQuest(player) || !player->IsAlive() ||
            player->GetVehicle() || player->HasAura(SPELL_ARTILLERY_SETUP) || player->GetAreaId() != AREA_PILGRIMS_PRECIPICE ||
            !me->IsWithinDistInMap(player, 15.f))
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        _owner = player->GetGUID();
        me->setActive(true);
        me->SetDisableGravity(true);
        me->SetControlled(true, UNIT_STATE_ROOT);
        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        player->CastSpell(player, SPELL_ARTILLERY_SETUP, true);
        player->CastSpell(me, SPELL_RIDE_ARTILLERY, true);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (passenger->GetGUID() != _owner)
            return;

        if (apply)
            _boarded = true;
        else
        {
            _finished = true;
            Player* player = passenger->ToPlayer();
            player->m_Events.AddEventAtOffset([player]() { LeaveArtillery(player); }, 100ms);
            me->DespawnOrUnsummon(200ms);
        }
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_INFANTRY_KILL || !_ready || _finished)
            return;
        if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
            if (player->GetVehicleBase() == me)
            {
                // 16175 starts its five-second timer on gaining aura 91122.
                // The spell is instant and has no persistent aura effect.
                if (_elapsed >= _nextAttempt)
                {
                    player->StartAchievementCriteria(AchievementCriteriaStartEvent::GainAura, SPELL_KILL_CREDIT);
                    _nextAttempt = _elapsed + 5s;
                }
                // The client spell targets passenger zero and grants group credit.
                me->CastSpell(player, SPELL_KILL_CREDIT, true);
            }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished || _owner.IsEmpty())
            return;

        _elapsed += Milliseconds(diff);
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || !HasArtilleryQuest(player) || (!_boarded && _elapsed > 4s))
        {
            if (player && player->GetVehicleBase() == me)
                player->ExitVehicle();
            else
            {
                if (player)
                    LeaveArtillery(player);
                me->DespawnOrUnsummon();
            }
            return;
        }

        if (_boarded && !_ready && _elapsed >= 2s)
        {
            _ready = true;
            DoCastSelf(SPELL_TELEPORT_CAMERA, true);
        }
    }

private:
    ObjectGuid _owner;
    Milliseconds _elapsed = 0ms;
    Milliseconds _nextAttempt = 0ms;
    bool _boarded = false;
    bool _ready = false;
    bool _finished = false;
};

// The live infantry on Maker's Ascent are separate from the bombardment
// targets. Each patrol is led by an elite with three ranks of infantry.
// The endpoints follow the staircases and landings used by the formations
// in the ordinary phase.
struct Patrol
{
    Position From;
    Position To;
};

Patrol const Patrols[] =
{
    { { -8582.f, -115.f, 214.7f }, { -8562.f, -134.f, 201.9f } },
    { { -8578.f,  -92.f, 216.3f }, { -8552.f,  -68.f, 232.7f } },
    { { -8516.f,  -56.f, 237.0f }, { -8506.f,  -18.f, 237.0f } },
    { { -8521.f,   -2.f, 245.3f }, { -8540.f,   16.f, 257.8f } },
    { { -8547.f,   42.f, 262.5f }, { -8543.f,   70.f, 275.7f } },
    { { -8577.f,   10.f, 289.8f }, { -8577.f,   43.f, 289.1f } },
    { { -8589.f,   10.f, 289.1f }, { -8586.f,   42.f, 289.1f } },
    { { -8626.f,   53.f, 294.9f }, { -8630.f,   99.f, 304.8f } }
};

// One battlefield serves all spotters. Keep the soldiers active while the
// spotters are looking at them from across the valley.
struct npc_uldum_artillery_field : PassiveAI
{
    npc_uldum_artillery_field(Creature* creature) : PassiveAI(creature) { }

    void JustAppeared() override
    {
        me->SetDisableGravity(true);
    }

    struct Formation
    {
        std::array<ObjectGuid, 10> Soldiers;
        Milliseconds Timer = 0ms;
        bool Reversed = false;
        bool Turning = false;
    };

    float Ground(float x, float y, float expected) const
    {
        float z = me->GetMap()->GetHeight(me->GetPhaseShift(), x, y, expected + 5.f, true, 12.f);
        return z > INVALID_HEIGHT ? z + 0.05f : expected;
    }

    Position Offset(Position const& center, float bearing, uint8 slot) const
    {
        float ahead = slot ? 2.f - 4.f * ((slot - 1) / 3) : 6.f;
        float side = slot ? 4.f * ((slot - 1) % 3 - 1) : 0.f;
        float x = center.GetPositionX() + std::cos(bearing) * ahead - std::sin(bearing) * side;
        float y = center.GetPositionY() + std::sin(bearing) * ahead + std::cos(bearing) * side;
        return { x, y, Ground(x, y, center.GetPositionZ()), bearing };
    }

    void March(Creature* soldier, Position const& dest, float duration)
    {
        // The ramps change slope at the landings. Project each rank onto
        // the steps along its own line, keeping the ten soldiers in time.
        std::array<Position, 6> path;
        float length = 0.f;
        Position last = soldier->GetPosition();
        for (size_t i = 0; i < path.size(); ++i)
        {
            float t = float(i + 1) / path.size();
            float x = std::lerp(soldier->GetPositionX(), dest.GetPositionX(), t);
            float y = std::lerp(soldier->GetPositionY(), dest.GetPositionY(), t);
            float z = std::lerp(soldier->GetPositionZ(), dest.GetPositionZ(), t);
            path[i] = { x, y, Ground(x, y, z) };
            length += path[i].GetExactDist(last);
            last = path[i];
        }
        soldier->GetMotionMaster()->MoveSmoothPath(0, path.data(), path.size(), true, false, length / duration);
    }

    void Advance(Formation& squad, Patrol const& route)
    {
        Position const& from = squad.Reversed ? route.To : route.From;
        Position const& to = squad.Reversed ? route.From : route.To;
        float bearing = from.GetAngle(to);
        // On the turn the ranks cross and briefly bunch together.
        float duration = squad.Turning ? 3.f : from.GetExactDist(to) / 2.5f;
        for (uint8 i = 0; i < squad.Soldiers.size(); ++i)
        {
            Creature* soldier = ObjectAccessor::GetCreature(*me, squad.Soldiers[i]);
            if (!soldier || !soldier->IsAlive())
            {
                Position pos = squad.Turning ? from : Offset(from, bearing, i);
                soldier = me->SummonCreature(i ? NPC_INFANTRYMAN : NPC_ELITE_INFANTRYMAN, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
                if (!soldier)
                    continue;

                soldier->SetReactState(REACT_PASSIVE);
                soldier->SetVisibilityDistanceOverride(VisibilityDistanceType::Gigantic);
                soldier->setActive(true);
                squad.Soldiers[i] = soldier->GetGUID();
            }

            Position dest = Offset(squad.Turning ? from : to, bearing, i);
            if (squad.Turning)
                soldier->GetMotionMaster()->MovePoint(0, dest, false, soldier->GetExactDist(dest) / duration);
            else
                March(soldier, dest, duration);
        }

        squad.Timer = Milliseconds(uint32(duration * 1000));
        if (!squad.Turning)
            squad.Reversed = !squad.Reversed;
        squad.Turning = !squad.Turning;
    }

    void Clear()
    {
        for (Formation& squad : _squads)
        {
            for (ObjectGuid const& guid : squad.Soldiers)
                if (Creature* soldier = ObjectAccessor::GetCreature(*me, guid))
                    soldier->DespawnOrUnsummon();
            squad = { };
        }
        me->setActive(false);
        _active = false;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_check <= diff)
        {
            _check = 1000;
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 20.f);
            players.remove_if([](Player* player)
            {
                Unit* vehicle = player->GetVehicleBase();
                return !vehicle || vehicle->GetEntry() != NPC_SPOTTER_SEAT;
            });
            if (players.empty())
            {
                if (_active)
                    Clear();
                return;
            }

            if (!_active)
            {
                me->setActive(true);
                _active = true;
                // Start alternating patrols in opposite directions.
                for (size_t i = 0; i < _squads.size(); ++i)
                    _squads[i].Reversed = (i % 2) != 0;
            }
            else
            {
                // New arrivals only search the ordinary sight radius on
                // phase change. Send the distant ranks already on patrol.
                for (Formation const& squad : _squads)
                    for (ObjectGuid const& guid : squad.Soldiers)
                        if (Creature* soldier = ObjectAccessor::GetCreature(*me, guid))
                            for (Player* player : players)
                                if (!player->HaveAtClient(soldier))
                                    player->UpdateVisibilityOf(soldier);
            }
        }
        else
            _check -= diff;

        if (!_active)
            return;

        for (size_t i = 0; i < _squads.size(); ++i)
        {
            Formation& squad = _squads[i];
            squad.Timer -= Milliseconds(diff);
            if (squad.Timer <= 0ms)
                Advance(squad, Patrols[i]);
        }
    }

private:
    std::array<Formation, std::size(Patrols)> _squads;
    uint32 _check = 1000;
    bool _active = false;
};

// 91108 - Artillery Impact. The first effect only knocks back units in
// the center. The outer, six-yard effect is the actual lethal radius.
class spell_uldum_artillery_impact : public SpellScript
{
    void HitSoldier(SpellEffIndex /*index*/)
    {
        Creature* seat = GetCaster()->ToCreature();
        Creature* soldier = GetHitCreature();
        if (!seat || seat->GetEntry() != NPC_SPOTTER_SEAT || !soldier || !soldier->IsAlive() ||
            (soldier->GetEntry() != NPC_INFANTRYMAN && soldier->GetEntry() != NPC_ELITE_INFANTRYMAN))
            return;

        Unit::Kill(soldier, soldier);
        seat->AI()->DoAction(ACTION_INFANTRY_KILL);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_artillery_impact::HitSoldier, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_uldum_pilgrims_precipice()
{
    using namespace Uldum::PilgrimsPrecipice;
    new player_uldum_pilgrims_precipice();
    RegisterCreatureAI(npc_uldum_artillery_spotter);
    RegisterCreatureAI(npc_uldum_artillery_field);
    RegisterSpellScript(spell_uldum_artillery_impact);
}
