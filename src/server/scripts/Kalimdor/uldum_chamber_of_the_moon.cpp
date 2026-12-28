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
#include "SmartAI.h"
#include "uldum_scene.h"

namespace Uldum::ChamberOfTheMoon
{
enum Chamber
{
    QUEST_SCHNOTTZ_SO_FAST         = 28402,
    NPC_ANCESTRAL_GUARDIAN        = 48518,
    NPC_JONES_ARRIVAL             = 49462,
    SPELL_RIDE_CAMERA             = 94066,
    SPELL_TRACK_TARGET            = 86520,
    SPELL_SCHNOTTZ_SO_FAST        = 94189,
    SPELL_CAMERA_AT_CROSSROADS    = 94190,
    SPELL_SUMMON_JONES            = 94201,
    SPELL_FADE_TO_BLACK           = 94053
};

Position const Crossroads = { -8868.f, 199.f, -21.77f, 0.872665f };

// The chamber troopers have already been fighting for some time. The
// paired guardians are neutral and should never help a player kill one.
struct npc_uldum_chamber_trooper : SmartAI
{
    npc_uldum_chamber_trooper(Creature* creature) : SmartAI(creature) { }

    void JustAppeared() override
    {
        SmartAI::JustAppeared();
        me->ResetPlayerDamageReq();
    }

    void JustEngagedWith(Unit* enemy) override
    {
        SmartAI::JustEngagedWith(enemy);
        if (enemy->GetCharmerOrOwnerPlayerOrPlayerItself())
            FinishDuel();
    }

    void JustDied(Unit* killer) override
    {
        // A lethal opening hit can bypass JustEngagedWith.
        FinishDuel();
        SmartAI::JustDied(killer);
    }

    void FinishDuel()
    {
        if (Creature* guardian = me->FindNearestCreature(NPC_ANCESTRAL_GUARDIAN, 5.f, true))
            if (guardian->IsWithinDist3d(&me->GetHomePosition(), 5.f))
                Unit::Kill(me, guardian);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (me->IsEngaged() || me->IsInEvadeMode())
            return;

        if (_swing > diff)
        {
            _swing -= diff;
            return;
        }

        _swing = urand(900, 1500);
        if (Creature* guardian = me->FindNearestCreature(NPC_ANCESTRAL_GUARDIAN, 5.f, true))
            if (!guardian->IsEngaged())
            {
                if (_strike)
                    me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
                else
                    guardian->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
                _strike = !_strike;
            }
    }

private:
    uint32 _swing = urand(200, 1100);
    bool _strike = false;
};

class player_uldum_chamber_of_the_moon : public PlayerScript
{
public:
    player_uldum_chamber_of_the_moon() : PlayerScript("player_uldum_chamber_of_the_moon") { }

    void OnPlayerQuestStatusChange(Player* player, uint32 questId) override
    {
        if (questId != QUEST_SCHNOTTZ_SO_FAST || !player->IsInWorld() || player->GetZoneId() != 5034)
            return;

        if (player->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && player->IsAlive() &&
            !player->GetVehicle() && !player->HasAura(SPELL_SCHNOTTZ_SO_FAST))
            player->CastSpell(player, SPELL_SCHNOTTZ_SO_FAST, true);

        PhasingHandler::OnConditionChange(player);
    }
};

struct npc_uldum_jones_arrival : SceneCameraAI
{
    npc_uldum_jones_arrival(Creature* creature) : SceneCameraAI(creature, QUEST_SCHNOTTZ_SO_FAST, SPELL_SCHNOTTZ_SO_FAST, MeetHarrison) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestStatus(QUEST_SCHNOTTZ_SO_FAST) == QUEST_STATUS_COMPLETE;
    }

    void Board(Player* player) override
    {
        player->CastSpell(me, SPELL_RIDE_CAMERA, true);
    }

    static void MeetHarrison(Player* player)
    {
        PhasingHandler::OnConditionChange(player);
        player->NearTeleportTo(Crossroads);
    }

    void Start(Player* /*player*/) override
    {
        me->NearTeleportTo(-8818.f, 296.f, -6.f, 0.79f);
        if (Creature* jones = SpawnAtSpell(SPELL_SUMMON_JONES))
            jones->GetMotionMaster()->MoveJump({ -8806.f, 304.f, -21.77f }, 21.f, 19.f);

        At(300ms, [this](Player*)
        {
            if (Creature* jones = Actor(NPC_JONES_ARRIVAL))
                me->CastSpell(jones, SPELL_TRACK_TARGET, true);
        });
        At(3s, [this](Player*)
        {
            if (Creature* jones = Actor(NPC_JONES_ARRIVAL))
                jones->GetMotionMaster()->MovePoint(0, Crossroads, true, 7.5f);
        });
        At(6500ms, [this](Player*)
        {
            me->CastStop();
            me->CastSpell(me, SPELL_CAMERA_AT_CROSSROADS, true);
        });
        At(7s, [this](Player*)
        {
            if (Creature* jones = Actor(NPC_JONES_ARRIVAL))
            {
                me->SetFacingToObject(jones);
                me->CastSpell(jones, SPELL_TRACK_TARGET, true);
            }
        });
        At(20s, [](Player* player) { player->CastSpell(player, SPELL_FADE_TO_BLACK, true); });
        EndAt(22s);
    }
};
}

void AddSC_uldum_chamber_of_the_moon()
{
    using namespace Uldum::ChamberOfTheMoon;
    new player_uldum_chamber_of_the_moon();
    RegisterCreatureAI(npc_uldum_chamber_trooper);
    RegisterCreatureAI(npc_uldum_jones_arrival);
}
