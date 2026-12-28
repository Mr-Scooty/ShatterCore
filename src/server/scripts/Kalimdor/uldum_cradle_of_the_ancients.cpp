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
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptedGossip.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "uldum_scene.h"
#include <vector>

namespace Uldum::Cradle
{
enum CofferOfPromise
{
    QUEST_COFFER_TRACKING        = 28347,
    QUEST_COFFER_OF_PROMISE      = 28633,

    GOSSIP_BRANN                 = 12678,
    NPC_BRANN                    = 49472,
    NPC_HARRISON                 = 50651,
    NPC_TARGET                   = 51232,
    NPC_IMAGE                    = 50623,
    GO_COFFER                    = 207567,

    SPELL_CAMERA                 = 94572,
    SPELL_IMAGE                  = 93996,
    SPELL_SUMMON_BRANN           = 94575,
    SPELL_SUMMON_HARRISON        = 94576,
    SPELL_SUMMON_EMITTER_LEFT    = 94578,
    SPELL_SUMMON_EMITTER_RIGHT   = 94579,
    SPELL_SUMMON_TARGET          = 94581,
    SPELL_ACTIVATE               = 94503,
    SPELL_EYE_BEAM               = 94600,
    SPELL_YELLOW_GLOW            = 94602,
    SPELL_IMPACT                 = 94603,
    SPELL_SET_TRACKING           = 94599,
    SPELL_CLEAR_TRACKING         = 94605
};

Position const BrannAtCradle { -10808.7f, -336.41f, 4.84f, 5.61f };
Position const Chest { -10804.6f, -344.26f, 5.32f, 3.32f };

void OpenCoffer(Player* player)
{
    if (player->GetQuestStatus(QUEST_COFFER_OF_PROMISE) != QUEST_STATUS_INCOMPLETE)
        return;

    // An early vehicle exit can skip the camera's tracking spell.
    if (!player->GetQuestRewardStatus(QUEST_COFFER_TRACKING))
        player->SetRewardedQuest(QUEST_COFFER_TRACKING);
    PhasingHandler::OnConditionChange(player);
    player->NearTeleportTo(-10812.f, -338.f, 5.14f, 5.58f);
}

struct npc_uldum_brann_at_cradle : PassiveAI
{
    npc_uldum_brann_at_cradle(Creature* creature) : PassiveAI(creature) { }

    static void Activate(Player* player)
    {
        if (player->GetQuestStatus(QUEST_COFFER_OF_PROMISE) == QUEST_STATUS_INCOMPLETE &&
            !player->GetQuestRewardStatus(QUEST_COFFER_TRACKING) && !player->GetVehicle() && !player->HasAura(SPELL_CAMERA))
            player->CastSpell(player, SPELL_CAMERA, true);
    }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_COFFER_OF_PROMISE)
            Activate(player);
    }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != GOSSIP_BRANN || option != 0)
            return false;

        CloseGossipMenuFor(player);
        Activate(player);
        return true;
    }
};

struct npc_uldum_coffer_camera : SceneCameraAI
{
    npc_uldum_coffer_camera(Creature* creature) : SceneCameraAI(creature, QUEST_COFFER_OF_PROMISE, SPELL_CAMERA, OpenCoffer) { }

    void Start(Player* player) override
    {
        if (Creature* image = Spawn(NPC_IMAGE, player->GetPosition()))
        {
            player->CastSpell(image, SPELL_IMAGE, true);
            image->SetDisplayId(player->GetNativeDisplayId());
            image->SetFacingTo(5.58f);
        }
        SpawnAtSpell(SPELL_SUMMON_BRANN);
        if (Creature* harrison = SpawnAtSpell(SPELL_SUMMON_HARRISON))
            harrison->SetFacingTo(harrison->GetAngle(Chest));

        if (GameObject* coffer = me->SummonGameObject(GO_COFFER, Chest, QuaternionData::fromEulerAnglesZYX(Chest.GetOrientation(), 0.f, 0.f), 60))
            _coffer = coffer->GetGUID();

        // The eyes and the point just above the lid have separate destinations.
        for (uint32 spell : { SPELL_SUMMON_EMITTER_LEFT, SPELL_SUMMON_EMITTER_RIGHT })
            if (Creature* emitter = SpawnAtSpell(spell))
            {
                emitter->SetDisableGravity(true);
                _emitters.push_back(emitter->GetGUID());
            }
        if (Creature* target = SpawnAtSpell(SPELL_SUMMON_TARGET))
            target->SetDisableGravity(true);

        // Modes 175 and 176 share the opening view. The second one
        // follows the moving camera while looking at the guardian's eyes.
        me->NearTeleportTo(-10834.5f, -341.274f, 15.138f, 6.16f);
        At(500ms, [this](Player* player)
        {
            Speak(NPC_BRANN, 0, player);
            if (Creature* brann = Actor(NPC_BRANN))
                brann->SetWalk(true);
            Move(NPC_BRANN, { -10805.8f, -342.6f, 5.32f }, 2.2f);
        });
        At(4s, [this](Player*)
        {
            if (Creature* brann = Actor(NPC_BRANN))
            {
                brann->SetFacingTo(brann->GetAngle(Chest));
                brann->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_USE_STANDING);
            }
        });
        At(6500ms, [this](Player*)
        {
            if (Creature* target = Actor(NPC_TARGET))
                target->CastSpell(target, SPELL_ACTIVATE, true);
            if (Creature* brann = Actor(NPC_BRANN))
                brann->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
            Move(NPC_BRANN, BrannAtCradle, 4.f);
        });
        At(8s, [this](Player*)
        {
            if (Creature* target = Actor(NPC_TARGET))
            {
                target->CastSpell(target, SPELL_YELLOW_GLOW, true);
                for (ObjectGuid guid : _emitters)
                    if (Creature* emitter = ObjectAccessor::GetCreature(*me, guid))
                        emitter->CastSpell(target, SPELL_EYE_BEAM, true);
            }
        });
        At(9s, [this](Player* player)
        {
            if (Creature* brann = Actor(NPC_BRANN))
                brann->SetFacingTo(BrannAtCradle.GetOrientation());
            player->ChangeSeat(1);
            me->GetMotionMaster()->MovePoint(0, -10781.f, -346.f, 19.f, false, 12.f);
        });
        At(14s, [this](Player* player)
        {
            if (Creature* target = Actor(NPC_TARGET))
                target->CastSpell(target, SPELL_IMPACT, true);

            DoCastSelf(SPELL_SET_TRACKING, true);
            PhasingHandler::OnConditionChange(player);
            me->GetMotionMaster()->MovePoint(0, -10892.f, -336.f, 44.f, false, 14.f);
        });
        At(17s, [this](Player*)
        {
            if (Creature* target = Actor(NPC_TARGET))
            {
                target->RemoveAurasDueToSpell(SPELL_EYE_BEAM);
                target->RemoveAurasDueToSpell(SPELL_YELLOW_GLOW);
            }
        });
        EndAt(24s);
    }

    void ClearActors() override
    {
        if (GameObject* coffer = ObjectAccessor::GetGameObject(*me, _coffer))
            coffer->Delete();
        SceneCameraAI::ClearActors();
    }

private:
    ObjectGuid _coffer;
    std::vector<ObjectGuid> _emitters;
};

enum HeartOfTheMatter
{
    QUEST_HEART_OF_THE_MATTER = 28654,
    NPC_DEPARTING_BRANN       = 49468,
    POINT_HALLS               = 1
};

struct npc_uldum_brann_with_discs : PassiveAI
{
    npc_uldum_brann_with_discs(Creature* creature) : PassiveAI(creature) { }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        // Brann sets out even when the player accepts on a mount. There is
        // no escort objective to fail if they head straight for the Halls.
        if (quest->GetQuestId() == QUEST_HEART_OF_THE_MATTER)
            player->SummonCreature(NPC_DEPARTING_BRANN, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 1min, 0, player->GetGUID());
    }
};

struct npc_uldum_brann_departure : PassiveAI
{
    npc_uldum_brann_departure(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetFacingToObject(summoner);
        me->SetWalk(true);

        SayAt(500ms, 0);
        _scheduler.Schedule(2s, [this](TaskContext)
        {
            me->GetMotionMaster()->MovePoint(0, -10820.f, -352.f, 4.95f, true, 0.8f);
        });
        SayAt(4500ms, 1);
        SayAt(11s, 2);
        SayAt(17s, 3);
        _scheduler.Schedule(26s, [this](TaskContext)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
                me->SetFacingToObject(player);
            me->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH);
        });
        SayAt(28s, 4);
        SayAt(33s, 5);
        _scheduler.Schedule(37s, [this](TaskContext)
        {
            me->SetWalk(false);
            me->GetMotionMaster()->MovePoint(POINT_HALLS, -10858.f, -490.f, 27.36f, true, 14.f);
        });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_HALLS)
            me->DespawnOrUnsummon(1ms);
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || player->GetQuestStatus(QUEST_HEART_OF_THE_MATTER) == QUEST_STATUS_NONE)
        {
            me->DespawnOrUnsummon();
            return;
        }
        _scheduler.Update(diff);
    }

private:
    void SayAt(Milliseconds delay, uint8 line)
    {
        _scheduler.Schedule(delay, [this, line](TaskContext)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
                if (me->IsWithinDistInMap(player, 60.f))
                    sCreatureTextMgr->SendChat(me, line, player, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        });
    }

    TaskScheduler _scheduler;
    ObjectGuid _owner;
};

class player_uldum_cradle : public PlayerScript
{
public:
    player_uldum_cradle() : PlayerScript("player_uldum_cradle") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (!player->GetVehicle() && player->HasAura(SPELL_CAMERA))
        {
            player->RemoveAurasDueToSpell(SPELL_CAMERA);
            if (player->GetMapId() == 1)
                OpenCoffer(player);
        }
    }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        if (questId != QUEST_COFFER_OF_PROMISE || !player->IsInWorld())
            return;

        if (player->GetQuestStatus(questId) == QUEST_STATUS_NONE && player->GetQuestRewardStatus(QUEST_COFFER_TRACKING))
            player->CastSpell(player, SPELL_CLEAR_TRACKING, true);

        PhasingHandler::OnConditionChange(player);
    }
};
}

void AddSC_uldum_cradle_of_the_ancients()
{
    using namespace Uldum::Cradle;
    RegisterCreatureAI(npc_uldum_brann_at_cradle);
    RegisterCreatureAI(npc_uldum_coffer_camera);
    RegisterCreatureAI(npc_uldum_brann_with_discs);
    RegisterCreatureAI(npc_uldum_brann_departure);
    new player_uldum_cradle();
}
