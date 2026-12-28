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
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "uldum_scene.h"

namespace Uldum::Ramkahen
{
enum SendWordToPhaoris
{
    QUEST_SEND_WORD_TO_PHAORIS = 27628,
    SPELL_PALACE_RIDE          = 89082,
    SPELL_FADE_TO_BLACK        = 89404,
    NPC_PHAORIS                = 48978,
    NPC_NADUN                  = 48987
};

// 91377 - Send Word to Phaoris plays upon reward. Nadun offers the
// three council quests outside the palace when the player returns.
struct npc_uldum_post_orsis_camera : SceneCameraAI
{
    npc_uldum_post_orsis_camera(Creature* creature) : SceneCameraAI(creature, QUEST_SEND_WORD_TO_PHAORIS, SPELL_PALACE_RIDE) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestRewardStatus(QUEST_SEND_WORD_TO_PHAORIS);
    }

    void Start(Player*) override
    {
        At(1s, [this](Player*)
        {
            Spawn(NPC_PHAORIS, { -9380.08f, -958.96f, 113.85f, 3.23f });
            Spawn(NPC_NADUN, { -9391.f, -960.f, 113.85f, 0.10f });
            me->NearTeleportTo(-9392.f, -954.f, 117.f, 5.9f);
            Focus(NPC_PHAORIS);
        });
        At(3s, [this](Player* player)
        {
            Speak(NPC_PHAORIS, 0, player);
            Move(NPC_NADUN, { -9386.f, -959.5f, 113.85f }, 1.6f);
        });
        At(10s, [this](Player* player)
        {
            Focus(NPC_NADUN);
            Speak(NPC_NADUN, 0, player);
            me->GetMotionMaster()->MovePoint(0, -9382.f, -953.f, 116.f, false, 1.3f);
        });
        At(18s, [this](Player* player)
        {
            Focus(NPC_PHAORIS);
            Speak(NPC_PHAORIS, 1, player);
        });
        At(26s, [this](Player* player)
        {
            Focus(NPC_NADUN);
            Speak(NPC_NADUN, 1, player);
            me->GetMotionMaster()->MovePoint(0, -9387.f, -952.f, 116.f, false, 1.f);
        });
        At(33s, [this](Player* player)
        {
            Focus(NPC_PHAORIS);
            Speak(NPC_PHAORIS, 2, player);
        });
        At(41s, [this](Player* player)
        {
            Focus(NPC_NADUN);
            Speak(NPC_NADUN, 2, player);
        });
        At(48s, [this](Player*)
        {
            Move(NPC_NADUN, { -9399.f, -959.f, 113.85f }, 3.f);
            DoCastSelf(SPELL_FADE_TO_BLACK, true);
        });
        EndAt(49s);
    }

    void Complete(Player* player) override
    {
        player->NearTeleportTo(-9385.f, -959.f, 113.85f, 0.f);
    }
};
}

void AddSC_uldum_ramkahen()
{
    using namespace Uldum::Ramkahen;
    RegisterCreatureAI(npc_uldum_post_orsis_camera);
}
