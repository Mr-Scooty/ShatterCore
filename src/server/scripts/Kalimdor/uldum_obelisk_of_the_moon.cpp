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
#include "uldum_scene.h"

namespace Uldum::ObeliskOfTheMoon
{
enum Moon
{
    QUEST_REDUCED_PRODUCTIVITY    = 28271,
    QUEST_MISSING_PIECES          = 28272,
    NPC_EXCAVATOR                 = 48204,
    NPC_OVERSEER                  = 50661,
    NPC_IMAGE                     = 50629,
    NPC_MYZERIAN_VISAGE           = 50663,
    NPC_TROOPER                   = 50673,
    SPELL_PERMANENT_FEIGN_DEATH   = 29266,
    SPELL_TRACK_TARGET            = 86520,
    SPELL_MIRROR_IMAGE            = 93996,
    SPELL_SECURITY_ALERT          = 94052,
    SPELL_FADE_TO_BLACK           = 94053,
    SPELL_SUMMON_IMAGE            = 94055,
    SPELL_TELEPORT_CAMERA         = 94056,
    SPELL_SUMMON_RUN_TARGET       = 94059,
    SPELL_SUMMON_OVERSEER         = 94060,
    SPELL_RIDE_CAMERA             = 94066,
    SPELL_SUMMON_TROOPER          = 94071,
    SPELL_SUMMON_MYZERIAN         = 94080,
    SPELL_DRAGON_TRANSFORM        = 94094,
    SPELL_TELEPORT_TO_TROOPERS    = 94096,
    DISPLAY_BLACK_DRAGON          = 12869
};

bool Finished(Player const* player, uint32 quest)
{
    QuestStatus status = player->GetQuestStatus(quest);
    return status == QUEST_STATUS_COMPLETE || status == QUEST_STATUS_REWARDED;
}

bool SecurityAlert(Player const* player)
{
    return Finished(player, QUEST_REDUCED_PRODUCTIVITY) && Finished(player, QUEST_MISSING_PIECES) &&
        (player->IsActiveQuest(QUEST_REDUCED_PRODUCTIVITY) || player->IsActiveQuest(QUEST_MISSING_PIECES));
}

class player_uldum_obelisk_of_the_moon : public PlayerScript
{
public:
    player_uldum_obelisk_of_the_moon() : PlayerScript("player_uldum_obelisk_of_the_moon") { }

    void OnPlayerQuestStatusChange(Player* player, uint32 questId) override
    {
        if (!player->IsInWorld() || player->GetZoneId() != 5034 || (questId != QUEST_REDUCED_PRODUCTIVITY && questId != QUEST_MISSING_PIECES))
            return;

        // One of the assignments may already have been handed in. Start
        // the alert on completion of the other, never on its reward.
        if (player->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && SecurityAlert(player) &&
            player->IsAlive() && !player->GetVehicle() && !player->HasAura(SPELL_SECURITY_ALERT))
            player->CastSpell(player, SPELL_SECURITY_ALERT, true);

        PhasingHandler::OnConditionChange(player);
    }
};

// The camera and its cast travel independently of the living workers.
// This also lets two players finish the objectives in different orders.
struct npc_uldum_moon_camera : SceneCameraAI
{
    npc_uldum_moon_camera(Creature* creature) : SceneCameraAI(creature, QUEST_REDUCED_PRODUCTIVITY, SPELL_SECURITY_ALERT, ReturnToHarrison) { }

    bool CanStart(Player const* player) const override { return SecurityAlert(player); }

    void Board(Player* player) override
    {
        player->CastSpell(me, SPELL_RIDE_CAMERA, true);
    }

    static void ReturnToHarrison(Player* player)
    {
        PhasingHandler::OnConditionChange(player);
        player->NearTeleportTo(-8340.f, 764.5f, 152.7f, 1.95f);
    }

    void Track(Creature* actor)
    {
        if (actor)
        {
            me->CastStop();
            me->SetFacingToObject(actor);
            me->CastSpell(actor, SPELL_TRACK_TARGET, true);
        }
    }

    void Start(Player* player) override
    {
        me->CastSpell(me, SPELL_TELEPORT_CAMERA, true);
        if (Creature* copy = SpawnAtSpell(SPELL_SUMMON_IMAGE))
        {
            player->CastSpell(copy, SPELL_MIRROR_IMAGE, true);
            copy->SetDisplayId(player->GetNativeDisplayId());
            if (Creature* target = SpawnAtSpell(SPELL_SUMMON_RUN_TARGET))
                copy->GetMotionMaster()->MovePoint(0, target->GetPosition(), true, 7.f);
        }

        At(300ms, [this](Player*) { Track(Actor(NPC_IMAGE)); });
        At(5s, [this](Player*)
        {
            me->CastStop();
            Position const road[] =
            {
                { -8807.f, -42.f, 170.f }, { -8832.f, -10.f, 161.f }, { -8852.f, 6.f, 148.f }
            };
            me->GetMotionMaster()->MoveSmoothPath(0, road, std::size(road), false, true, 14.f);
            PrepareAlert();
        });

        At(11s, [this](Player*)
        {
            if (Creature* overseer = Actor(NPC_OVERSEER))
            {
                Track(overseer);
                overseer->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);
            }
        });
        At(13s, [this](Player* player) { Speak(NPC_OVERSEER, 0, player); });
        At(16s, [this](Player*) { SendTroopers(); });
        At(22s, [this](Player*)
        {
            me->CastStop();
            me->GetMotionMaster()->MovePoint(0, -8992.f, 84.f, 147.f, false, 15.f);
            SpawnAtSpell(SPELL_SUMMON_MYZERIAN);
        });
        At(27500ms, [this](Player*)
        {
            if (Creature* dragon = Actor(NPC_MYZERIAN_VISAGE))
            {
                Track(dragon);
                dragon->CastSpell(dragon, SPELL_DRAGON_TRANSFORM, true);
            }
        });
        At(29500ms, [this](Player*)
        {
            if (Creature* dragon = Actor(NPC_MYZERIAN_VISAGE))
            {
                dragon->SetDisplayId(DISPLAY_BLACK_DRAGON);
                dragon->SetCanFly(true);
                dragon->SetDisableGravity(true);
                Position const flight[] =
                {
                    { -9025.f, 71.f, 158.f }, { -9006.f, 98.f, 174.f }, { -8955.f, 104.f, 180.f }
                };
                dragon->GetMotionMaster()->MoveSmoothPath(0, flight, std::size(flight), false, true, 14.f);
            }
        });
        At(36s, [](Player* player) { player->CastSpell(player, SPELL_FADE_TO_BLACK, true); });
        EndAt(38s);
    }

    void PrepareAlert()
    {
        static Position const fallen[] =
        {
            { -8848.f, 18.f, 141.05f, 1.4f }, { -8840.f, 14.f, 141.05f, 0.3f },
            { -8851.f, 12.f, 141.05f, 5.1f }, { -8855.f, 21.f, 141.05f, 3.4f },
            { -8845.f, 9.f, 141.05f, 2.8f }, { -8838.f, 26.f, 141.05f, 0.9f }
        };
        for (Position const& pos : fallen)
            if (Creature* worker = Spawn(NPC_EXCAVATOR, pos))
                worker->CastSpell(worker, SPELL_PERMANENT_FEIGN_DEATH, true);

        if (Creature* overseer = SpawnAtSpell(SPELL_SUMMON_OVERSEER))
        {
            overseer->SetWalk(true);
            overseer->GetMotionMaster()->MovePoint(0, -8849.f, 16.f, 141.05f, true, 2.f);
        }
    }

    void SendTroopers()
    {
        me->CastStop();
        me->CastSpell(me, SPELL_TELEPORT_TO_TROOPERS, true);
        if (Creature* leader = SpawnAtSpell(SPELL_SUMMON_TROOPER))
        {
            Position origin = leader->GetPosition();
            Track(leader);
            for (int i = 0; i < 8; ++i)
            {
                Position pos = origin;
                pos.m_positionX += (i % 3) * 2.5f;
                pos.m_positionY += (i / 3) * 2.5f;
                if (Creature* soldier = i ? Spawn(NPC_TROOPER, pos) : leader)
                    soldier->GetMotionMaster()->MovePoint(0, -8893.f + (i % 3) * 5.f, 110.f + (i / 3) * 5.f, 141.05f, true, 7.f);
            }
        }
    }
};
}

void AddSC_uldum_obelisk_of_the_moon()
{
    using namespace Uldum::ObeliskOfTheMoon;
    new player_uldum_obelisk_of_the_moon();
    RegisterCreatureAI(npc_uldum_moon_camera);
}
