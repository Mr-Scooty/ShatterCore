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

#ifndef TRINITY_SCRIPTED_MOVEMENT_H
#define TRINITY_SCRIPTED_MOVEMENT_H

#include "Creature.h"
#include "MotionMaster.h"
#include "TaskScheduler.h"
#include <cmath>

// Chasing an airborne tank can fail pathfinding. When the tank lands
// back in melee, no new chase spline clears the failure and the boss can
// regenerate and evade. Pause only the current chase, never a scripted move.
// The scheduler must belong to the creature's AI.
inline void PauseChaseForKnockback(Creature* creature, WorldObject* target, TaskScheduler& scheduler)
{
    if (target != creature->GetVictim() || creature->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
        return;

    creature->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
    scheduler.Schedule(Milliseconds(500), [creature, guid = target->GetGUID()](TaskContext context)
    {
        Unit* victim = creature->GetVictim();
        if (!victim || victim->GetGUID() != guid || creature->HasReactState(REACT_PASSIVE))
            return;

        // Wait for the landing packet or server spline. Always let
        // pathfinding check a genuinely unreachable target again.
        if (context.GetRepeatCounter() < 20 && (victim->IsFalling() ||
            victim->GetMotionMaster()->GetCurrentMovementGeneratorType() == EFFECT_MOTION_TYPE ||
            std::abs(creature->GetPositionZ() - victim->GetPositionZ()) > 3.0f))
            context.Repeat(Milliseconds(200));
        else
            creature->GetMotionMaster()->MoveChase(victim);
    });
}

#endif
