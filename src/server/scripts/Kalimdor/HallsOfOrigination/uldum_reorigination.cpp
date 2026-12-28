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
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "SpellAuras.h"
#include "TaskScheduler.h"
#include "halls_of_origination.h"
#include "../uldum_scene.h"
#include <set>

namespace HallsOfOrigination::Repository
{
enum RepositoryEvent
{
    QUEST_DOING_IT_THE_HARD_WAY    = 28753,
    NPC_GUARDIAN                   = 49951,
    NPC_BEAM                       = 50416,
    GO_CONSOLE                     = 207349,

    SPELL_LIGHTNING_IMPACT         = 93021,
    SPELL_COMPLETION_EVENT         = 93026,
    SPELL_SUMMON_CAMERA            = 93464,
    SPELL_TELEPORT_CAMERA          = 93475,
    SPELL_FOCUS                    = 93476,
    SPELL_FADE                     = 93481,
    SPELL_MECHANISM_EXPLOSION      = 93569,

    ACTION_REORIGINATE             = 1
};

// The building and its machinery are shared by every camera in the instance.
// Let them run to completion even if one of the viewers skips the flight.
struct npc_hoo_reorigination_device : PassiveAI
{
    npc_hoo_reorigination_device(Creature* creature) : PassiveAI(creature) { }

    void DoAction(int32 action) override
    {
        if (action != ACTION_REORIGINATE || _running)
            return;

        _running = true;
        me->setActive(true);
        me->SetFarVisible(true);
        SetBuilding(GO_DESTRUCTIBLE_INTACT);
        _scheduler.Schedule(3s, [this](TaskContext)
        {
            SetBuilding(GO_DESTRUCTIBLE_DAMAGED);
        });
        _scheduler.Schedule(6s, [this](TaskContext)
        {
            SetBuilding(GO_DESTRUCTIBLE_DESTROYED);
            SetMachinery(GO_STATE_ACTIVE);
        });
        _scheduler.Schedule(8500ms, [this](TaskContext)
        {
            DoCastSelf(SPELL_MECHANISM_EXPLOSION, true);
        });
        _scheduler.Schedule(15s, [this](TaskContext)
        {
            SetMachinery(GO_STATE_READY);
            SetBuilding(GO_DESTRUCTIBLE_INTACT);
            me->SetFarVisible(false);
            me->setActive(false);
            _running = false;
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    void SetBuilding(GameObjectDestructibleState state)
    {
        if (GameObject* pyramid = me->FindNearestGameObject(GO_ULDUM_TEMPLE, 35.f))
            pyramid->SetDestructibleState(state);
    }

    void SetMachinery(GOState state)
    {
        for (uint32 entry : { GO_REORIGINATION_MECHANISM_1, GO_REORIGINATION_MECHANISM_2,
            GO_REORIGINATION_MECHANISM_3, GO_REORIGINATION_MECHANISM_4, GO_REORIGINATION_MECHANISM_5 })
        {
            std::list<GameObject*> parts;
            me->GetGameObjectListWithEntryInGrid(parts, entry, 90.f);
            for (GameObject* part : parts)
                part->SetGoState(state);
        }
    }

    TaskScheduler _scheduler;
    bool _running = false;
};

void ReturnToRepository(Player* player)
{
    if (player->GetMapId() == 644)
        player->NearTeleportTo(-467.7f, 193.3f, 419.36f, 0.f);
}

struct npc_hoo_reorigination_camera : Uldum::SceneCameraAI
{
    npc_hoo_reorigination_camera(Creature* creature) : SceneCameraAI(creature, QUEST_DOING_IT_THE_HARD_WAY,
        SPELL_COMPLETION_EVENT, ReturnToRepository) { }

    bool CanStart(Player const* player) const override
    {
        // The flight is part of the reward sequence, after quest completion.
        return player->GetQuestRewardStatus(QUEST_DOING_IT_THE_HARD_WAY);
    }

    void Start(Player* player) override
    {
        if (Aura* aura = player->AddAura(SPELL_COMPLETION_EVENT, player))
            aura->SetDuration(60 * IN_MILLISECONDS);

        // The first view is above the Tomb of the Earthrager. Load the
        // remote peak before the camera tries to lock onto the mechanism.
        me->GetMap()->LoadGrid(-507.57f, -716.42f);
        DoCastSelf(SPELL_TELEPORT_CAMERA, true);
        At(300ms, [this](Player*)
        {
            if (Creature* beam = me->FindNearestCreature(NPC_BEAM, 550.f))
            {
                beam->AI()->DoAction(ACTION_REORIGINATE);
                me->SetFacingToObject(beam);
                DoCast(beam, SPELL_FOCUS, true);
            }

            static Position const path[] =
            {
                { -517.f, -328.f, 186.f }, { -543.f, -416.f, 251.f },
                { -584.f, -501.f, 323.f }, { -628.f, -585.f, 374.f },
                { -659.f, -659.f, 398.f }, { -651.f, -733.f, 405.f }
            };
            me->GetMotionMaster()->MoveSmoothPath(0, path, std::size(path), false, true, 50.f);
        });
        At(11s, [this](Player*) { DoCastSelf(SPELL_FADE, true); });
        EndAt(13500ms);
    }
};

class player_hoo_repository : public PlayerScript
{
public:
    player_hoo_repository() : PlayerScript("player_hoo_repository") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->HasAura(SPELL_COMPLETION_EVENT) && !player->GetVehicle())
        {
            player->RemoveAurasDueToSpell(SPELL_COMPLETION_EVENT);
            ReturnToRepository(player);
        }
    }
};

struct npc_hoo_brann_repository : PassiveAI
{
    npc_hoo_brann_repository(Creature* creature) : PassiveAI(creature) { }

    void QuestReward(Player* player, Quest const* quest, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() != QUEST_DOING_IT_THE_HARD_WAY)
            return;

        _waiting.insert(player->GetGUID());
        if (!_running)
            Start(player);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    void BrannAt(Milliseconds delay, uint8 line)
    {
        _scheduler.Schedule(delay, [this, line](TaskContext) { Talk(line); });
    }

    void GuardianAt(Milliseconds delay, uint8 line)
    {
        _scheduler.Schedule(delay, [this, line](TaskContext)
        {
            if (Creature* guardian = me->FindNearestCreature(NPC_GUARDIAN, 20.f))
                guardian->AI()->Talk(line);
        });
    }

    void Start(Player* player)
    {
        _running = true;
        me->setActive(true);
        me->SetFacingToObject(player);
        Talk(0, player);
        _scheduler.Schedule(2500ms, [this](TaskContext)
        {
            me->SetWalk(true);
            me->GetMotionMaster()->MovePoint(0, -460.3f, 192.7f, 419.36f);
        });
        _scheduler.Schedule(5500ms, [this](TaskContext)
        {
            me->SetFacingTo(0.f);
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_USE_STANDING);
            if (GameObject* console = me->FindNearestGameObject(GO_CONSOLE, 8.f))
                console->SetGoState(GO_STATE_ACTIVE);
        });

        GuardianAt(6s, 0);
        BrannAt(10s, 1);
        GuardianAt(14s, 1);
        BrannAt(18s, 2);
        GuardianAt(21s, 2);
        BrannAt(25s, 3);

        // The two warnings are thirty seconds apart. Brann picks a
        // color based on the faction of the player who started the event.
        GuardianAt(29s, 3);
        BrannAt(35s, 4);
        BrannAt(41s, 5);
        _scheduler.Schedule(44s, [this](TaskContext)
        {
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
        });
        _scheduler.Schedule(45s, [this](TaskContext)
        {
            if (Creature* guardian = me->FindNearestCreature(NPC_GUARDIAN, 8.f))
                guardian->CastSpell(guardian, SPELL_LIGHTNING_IMPACT, true);
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_USE_STANDING);
        });
        BrannAt(50s, 6);
        GuardianAt(59s, 4);
        BrannAt(62s, 7);
        BrannAt(65s, 8);
        BrannAt(69s, player->GetTeamId() == TEAM_HORDE ? 9 : 10);
        BrannAt(72s, 11);
        _scheduler.Schedule(74500ms, [this](TaskContext)
        {
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
            me->HandleEmoteCommand(EMOTE_ONESHOT_KICK);
        });
        _scheduler.Schedule(75s, [this](TaskContext)
        {
            if (Creature* guardian = me->FindNearestCreature(NPC_GUARDIAN, 8.f))
            {
                guardian->CastSpell(guardian, SPELL_LIGHTNING_IMPACT, true);
                guardian->CastSpell(guardian, SPELL_MECHANISM_EXPLOSION, true);
            }
            me->SetFacingTo(3.14f);
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_COWER);
        });
        _scheduler.Schedule(77s, [this](TaskContext)
        {
            // Several party members can turn in during a single countdown.
            // Keep players fighting elsewhere in the instance out of the flight.
            _viewers.swap(_waiting);
            for (ObjectGuid guid : _viewers)
                if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                    if (player->IsAlive() && !player->IsInCombat() && !player->GetVehicle() && me->IsWithinDistInMap(player, 30.f))
                        player->CastSpell(player, SPELL_SUMMON_CAMERA, true);
        });
        _scheduler.Schedule(87s, [this](TaskContext)
        {
            // The cameras are over 900 yards away from the console by now.
            if (Creature* guardian = me->FindNearestCreature(NPC_GUARDIAN, 8.f))
                for (ObjectGuid guid : _viewers)
                    if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                        sCreatureTextMgr->SendChat(guardian, 5, player, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        });
        _scheduler.Schedule(93s, [this](TaskContext)
        {
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
            me->HandleEmoteCommand(EMOTE_ONESHOT_CHEER);
            Talk(12);
        });
        BrannAt(96s, 13);
        _scheduler.Schedule(100s, [this](TaskContext)
        {
            if (GameObject* console = me->FindNearestGameObject(GO_CONSOLE, 8.f))
                console->SetGoState(GO_STATE_READY);
            me->GetMotionMaster()->MoveTargetedHome();
        });
        _scheduler.Schedule(104s, [this](TaskContext)
        {
            _viewers.clear();
            _running = false;
            // A late turn-in after launch can start a fresh sequence.
            for (ObjectGuid guid : _waiting)
                if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                    if (me->IsWithinDistInMap(player, 30.f))
                    {
                        Start(player);
                        return;
                    }
            _waiting.clear();
            me->setActive(false);
        });
    }

    TaskScheduler _scheduler;
    std::set<ObjectGuid> _waiting;
    std::set<ObjectGuid> _viewers;
    bool _running = false;
};
}

void AddSC_uldum_reorigination()
{
    using namespace HallsOfOrigination;
    using namespace HallsOfOrigination::Repository;
    RegisterHallsOfOriginationCreatureAI(npc_hoo_brann_repository);
    RegisterHallsOfOriginationCreatureAI(npc_hoo_reorigination_camera);
    RegisterHallsOfOriginationCreatureAI(npc_hoo_reorigination_device);
    new player_hoo_repository();
}
