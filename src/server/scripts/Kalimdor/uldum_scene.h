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

#ifndef SHATTERCORE_ULDUM_SCENE_H
#define SHATTERCORE_ULDUM_SCENE_H

#include "CreatureTextMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WorldSession.h"
#include <iterator>
#include <map>

namespace Uldum
{
// A camera owns one player's actors. Never pick an actor by proximity: several
// parties can be playing the same sequence in the same place.
class SceneCameraAI : public PassiveAI
{
public:
    using Completion = void (*)(Player*);
    SceneCameraAI(Creature* camera, uint32 quest, uint32 aura, Completion complete)
        : PassiveAI(camera), _quest(quest), _aura(aura), _complete(complete) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || !me->GetVehicleKit() || !CanStart(player))
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        _owner = player->GetGUID();
        _origin = player->GetPosition();
        me->SetPrivateObjectOwner(_owner);
        me->setActive(true);
        me->SetDisableGravity(true);
        // The other effects on the summon spell apply the phase and disguise.
        At(100ms, [this](Player* player)
        {
            PhasingHandler::InheritPhaseShift(me, player);
            player->RemoveAurasByType(SPELL_AURA_MOUNTED);
            if (!_boarded && !player->GetVehicle())
                Board(player);
        });
        At(3s, [this](Player* player)
        {
            if (!_boarded)
                Finish(player, false);
        });
    }

    bool GetPassengerSavePosition(Player const* passenger, Position& position) const override
    {
        // The camera does not survive logout. Save the rider at the start
        // of the scene so a disconnect cannot leave them suspended in air.
        if (passenger->GetGUID() != _owner)
            return false;

        position = _origin;
        return true;
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (_finished || passenger->GetGUID() != _owner || apply == _boarded)
            return;

        // A player-owned vehicle is unsummoned by Unit::_ExitVehicle on
        // the next tick. Clean up here and finish on the passenger's event
        // queue, after the vehicle pointer and ride aura have been cleared.
        if (!apply)
        {
            if (me->HasUnitTypeMask(UNIT_MASK_MINION))
            {
                _finished = true;
                ClearActors();
                Player* player = passenger->ToPlayer();
                if (player->IsAlive() && CanStart(player) && !player->GetSession()->PlayerLogout())
                    player->m_Events.AddEventAtOffset([player, complete = _complete]()
                    {
                        if (player->IsAlive() && !player->GetVehicle() && !player->IsBeingTeleported() && !player->GetSession()->PlayerLogout())
                            complete(player);
                    }, 100ms);
            }
            return;
        }

        _boarded = true;
        Start(passenger->ToPlayer());
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || player->GetSession()->PlayerLogout() || !CanStart(player))
        {
            Finish(player, false);
            return;
        }

        // An explicit exit skips the rest of the scene. Seat changes complete
        // asynchronously, so allow the new seat's join event to run first.
        if (_boarded && player->GetVehicleBase() != me)
        {
            if ((_unseated += Milliseconds(diff)) >= 500ms)
                Finish(player, !player->GetVehicle());
            return;
        }

        _unseated = 0ms;
        _scheduler.Update(diff);
    }

protected:
    virtual bool CanStart(Player const* player) const { return player->GetQuestStatus(_quest) == QUEST_STATUS_INCOMPLETE; }
    virtual void Board(Player* player) { player->EnterVehicle(me, 0); }
    virtual void Start(Player* player) = 0;

    template<class Action>
    void At(Milliseconds delay, Action action)
    {
        _scheduler.Schedule(delay, [this, action](TaskContext)
        {
            if (!_finished)
                if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
                    action(player);
        });
    }

    void EndAt(Milliseconds delay)
    {
        At(delay, [this](Player* player) { Finish(player, true); });
    }

    Creature* Actor(uint32 entry) const
    {
        // Address the most recent instance, but keep the entire cast for cleanup.
        auto range = _actors.equal_range(entry);
        return range.first == range.second ? nullptr : ObjectAccessor::GetCreature(*me, std::prev(range.second)->second);
    }

    Creature* Spawn(uint32 entry, Position const& pos)
    {
        Creature* actor = me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, 4min, 0, _owner);
        if (actor)
        {
            actor->SetReactState(REACT_PASSIVE);
            actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            // A camera can pan across several grids before the actor moves.
            actor->SetVisibilityDistanceOverride(VisibilityDistanceType::Gigantic);
            actor->setActive(true);
            _actors.emplace(entry, actor->GetGUID());
        }
        return actor;
    }

    // The summon destination is stored with the spell, even for actors which
    // the camera needs to move or speak through later in the scene.
    Creature* SpawnAtSpell(uint32 spellId)
    {
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId);
        SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(spellId, EFFECT_0);
        if (!spell || !dest || dest->target_mapId != me->GetMapId() || spell->Effects[0].Effect != SPELL_EFFECT_SUMMON)
            return nullptr;
        return Spawn(spell->Effects[0].MiscValue, { dest->target_X, dest->target_Y, dest->target_Z, dest->target_Orientation });
    }

    void Move(uint32 entry, Position const& pos, float speed)
    {
        if (Creature* actor = Actor(entry))
            actor->GetMotionMaster()->MovePoint(0, pos, false, speed);
    }

    void Speak(uint32 entry, uint8 line, Player* player)
    {
        // Camera paths can take the rider beyond normal say range.
        // Keep both dialogue and sound with the owner of this scene.
        if (Creature* actor = Actor(entry))
            sCreatureTextMgr->SendChat(actor, line, player, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }

    void Focus(uint32 entry)
    {
        if (Creature* actor = Actor(entry))
        {
            me->CastStop();
            me->SetFacingToObject(actor);
            me->CastSpell(actor, 86822, true); // Invisible Beam
        }
    }

    virtual void ClearActors()
    {
        me->CastStop();
        for (auto const& [entry, guid] : _actors)
            if (Creature* actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon();
        _actors.clear();
    }

private:
    void Finish(Player* player, bool success)
    {
        if (_finished)
            return;
        _finished = true;

        ClearActors();
        if (player)
        {
            if (player->GetVehicleBase() == me)
                player->ExitVehicle();
            if (_aura)
                player->RemoveAurasDueToSpell(_aura);

            if (success)
                _complete(player);
            else if (_boarded && !player->GetVehicle() && !player->IsBeingTeleported() && !player->GetSession()->PlayerLogout())
                player->NearTeleportTo(_origin);
        }
        me->DespawnOrUnsummon(100ms);
    }

    uint32 const _quest;
    uint32 const _aura;
    Completion const _complete;
    ObjectGuid _owner;
    Position _origin;
    TaskScheduler _scheduler;
    std::multimap<uint32, ObjectGuid> _actors;
    Milliseconds _unseated = 0ms;
    bool _boarded = false;
    bool _finished = false;
};
}

#endif
