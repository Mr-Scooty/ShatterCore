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
#include "Player.h"
#include "ScriptedCreature.h"
#include "TaskScheduler.h"

struct npc_eversong_partygoer : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    enum Party
    {
        GO_FIREWORK_LAUNCHER = 180771,
        SPELL_SMALL_YELLOW_ROCKET = 26295
    };

    void Reset() override
    {
        _scheduler.CancelAll();
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
        if (me->GetStandState() != UNIT_STAND_STATE_STAND)
            return;

        me->LoadEquipment(0);
        if (me->GetDefaultMovementType() == WAYPOINT_MOTION_TYPE)
            return;

        _scheduler.Schedule(1s, 20s, [this](TaskContext context)
        {
            Celebrate(false);
            context.Repeat(17s, 24s);
        });
    }

    void WaypointReached(uint32 /*nodeId*/, uint32 /*pathId*/) override
    {
        // The roaming guest stops to mingle at each table.
        if (!me->HasUnitState(UNIT_STATE_ROAMING_MOVE))
            _scheduler.Schedule(11s, 14s, [this](TaskContext) { Celebrate(true); });
    }

    void UpdateAI(uint32 diff) override
    {
        if (UpdateVictim())
            DoMeleeAttackIfReady();
        else
            _scheduler.Update(diff);
    }

private:
    void Celebrate(bool roaming)
    {
        switch (urand(1, roaming ? 5 : 6))
        {
            case 1:
                me->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
                break;
            case 2:
                me->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);
                break;
            case 3:
                me->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH);
                break;
            case 4:
                me->LoadEquipment(urand(1, 2));
                me->HandleEmoteCommand(EMOTE_ONESHOT_EAT_NO_SHEATHE);
                _scheduler.Schedule(4s, [this](TaskContext) { me->LoadEquipment(0); });
                break;
            case 5:
                me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_DANCE);
                _scheduler.Schedule(roaming ? 6s : Seconds(urand(8, 16)), [this](TaskContext)
                {
                    me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
                });
                break;
            case 6:
                if (GameObject* launcher = me->FindNearestGameObject(GO_FIREWORK_LAUNCHER, 20.0f))
                {
                    me->SetFacingToObject(launcher);
                    _scheduler.Schedule(1s, [this](TaskContext) { DoCastSelf(SPELL_SMALL_YELLOW_ROCKET); });
                    _scheduler.Schedule(4s, [this](TaskContext) { me->SetFacingTo(me->GetHomePosition().GetOrientation()); });
                }
                break;
        }
    }

    TaskScheduler _scheduler;
};

class at_duskwither_spire_orb : public AreaTriggerScript
{
public:
    at_duskwither_spire_orb() : AreaTriggerScript("at_duskwither_spire_orb") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        // Only ghosts need the automatic teleport. Everyone else clicks the orb.
        return !player->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST);
    }
};

void AddSC_eversong_woods()
{
    RegisterCreatureAI(npc_eversong_partygoer);
    new at_duskwither_spire_orb();
}
