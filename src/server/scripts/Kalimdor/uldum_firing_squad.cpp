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
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "uldum_scene.h"

namespace Uldum::FiringSquad
{
enum FiringSquad
{
    QUEST_FIRING_SQUAD            = 28267,
    MENU_COMMANDER                = 12403,
    NPC_COMMANDER                 = 49467,
    NPC_CLONE                     = 50630,
    NPC_EMISSARY_LEFT             = 50642,
    NPC_EMISSARY_RIGHT            = 50639,
    NPC_HARRISON                  = 50652,
    NPC_ROPE_ANCHOR               = 50393,
    NPC_IMPACT                    = 51097,
    NPC_LANDING                   = 51100,
    SPELL_TELEPORT_PLAYER         = 92101,
    SPELL_SUMMON_CLONE            = 93976,
    SPELL_SUMMON_SCHNOTTZ         = 93979,
    SPELL_SUMMON_EMISSARY_LEFT    = 93980,
    SPELL_SUMMON_EMISSARY_RIGHT   = 93981,
    SPELL_SUMMON_CAMERA           = 93982,
    SPELL_INITIALIZE              = 93984,
    SPELL_MIRROR_IMAGE            = 93996,
    SPELL_DRAGON_SMOKE            = 94004,
    SPELL_DRAGON_FORM             = 94005,
    SPELL_DRAGON_TRANSFORMATION   = 94008,
    SPELL_SUMMON_HARRISON         = 94010,
    SPELL_THROW_ROPE              = 94020,
    SPELL_SWING_ROPE              = 94021,
    SPELL_HARRISON_IMPACT         = 94023,
    SPELL_DUST_EXPLOSION          = 94026,
    SPELL_SCHNOTTZ_LANDING        = 94031,
    SPELL_FADE_TO_BLACK           = 94044,
    SPELL_SEE_HARRISON            = 94050,
    SPELL_KILL_CREDIT             = 94671,
    SPELL_TRACK_TARGET            = 86520,
    ITEM_SCHNOTTZ_RIFLE           = 67434,
    VISUAL_THROW_GUN              = 19691,
    SAY_INTRO                     = 0,
    SAY_TRAIPSING                 = 1,
    SAY_INTERFERENCE              = 2,
    SAY_WORKERS                   = 3,
    YELL_SILENCE                  = 4,
    SAY_ASSASSINATION             = 5,
    SAY_FIRING_SQUAD              = 6,
    YELL_FAR_ENOUGH               = 7,
    SAY_FORTUNATE                 = 8,
    SAY_REPORT                    = 9,
    SAY_INTERRUPTION              = 10,
    SAY_WHERE_WERE_WE             = 11,
    SAY_LAST_WORDS                = 12,
    YELL_LAST_OF_ME               = 13,
    SAY_BUT                       = 0,
    YELL_DEATHWING                = 0,
    YELL_BEAT_IT                  = 0
};

// Players can watch the scene again until they turn the quest in.
static bool CanWatch(Player const* player)
{
    QuestStatus status = player->GetQuestStatus(QUEST_FIRING_SQUAD);
    return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
}

struct npc_uldum_schnottz_firing_squad : PassiveAI
{
    npc_uldum_schnottz_firing_squad(Creature* creature) : PassiveAI(creature) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != MENU_COMMANDER || option)
            return false;

        CloseGossipMenuFor(player);
        if (CanWatch(player) && !player->GetVehicle() && player->IsAlive())
            player->CastSpell(player, SPELL_INITIALIZE, true);
        return true;
    }
};

class spell_uldum_firing_squad : public SpellScript
{
    void Initialize(SpellEffIndex /*index*/)
    {
        if (Player* player = GetHitPlayer())
            if (CanWatch(player) && !player->GetVehicle())
            {
                player->RemoveAurasByType(SPELL_AURA_MOUNTED);
                player->CastSpell(player, SPELL_SUMMON_CAMERA, true);
            }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_firing_squad::Initialize, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

struct npc_uldum_firing_squad_camera : SceneCameraAI
{
    npc_uldum_firing_squad_camera(Creature* creature) : SceneCameraAI(creature, QUEST_FIRING_SQUAD, 0, Complete) { }

    bool CanStart(Player const* player) const override { return CanWatch(player); }

    static void Complete(Player* player)
    {
        if (!CanWatch(player))
            return;

        if (player->GetQuestStatus(QUEST_FIRING_SQUAD) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, SPELL_KILL_CREDIT, true);

        // 92101 is normally cast on the camera's summoner. An early exit
        // can already have removed the camera when this callback runs.
        if (SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(SPELL_TELEPORT_PLAYER, EFFECT_0))
            player->NearTeleportTo(dest->target_X, dest->target_Y, dest->target_Z, dest->target_Orientation);
        player->CastSpell(player, SPELL_SEE_HARRISON, true);
    }

    void Track(uint32 entry)
    {
        if (Creature* actor = Actor(entry))
        {
            me->CastStop();
            me->SetFacingToObject(actor);
            me->CastSpell(actor, SPELL_TRACK_TARGET, true);
        }
    }

    void March(uint32 entry, Position const& destination)
    {
        if (Creature* actor = Actor(entry))
        {
            actor->SetWalk(true);
            actor->GetMotionMaster()->MovePoint(0, destination, true, 2.45f);
        }
    }

    void Start(Player* player) override
    {
        // A replay starts with the quest already complete.
        player->RemoveAurasDueToSpell(SPELL_SEE_HARRISON);
        if (Creature* image = SpawnAtSpell(SPELL_SUMMON_CLONE))
        {
            player->CastSpell(image, SPELL_MIRROR_IMAGE, true);
            image->SetDisplayId(player->GetNativeDisplayId());
        }
        if (Creature* commander = SpawnAtSpell(SPELL_SUMMON_SCHNOTTZ))
        {
            commander->LoadEquipment();
            commander->SetSheath(SHEATH_STATE_RANGED);
            if (Creature* image = Actor(NPC_CLONE))
                commander->SetFacingToObject(image);
        }
        SpawnAtSpell(SPELL_SUMMON_EMISSARY_LEFT);
        SpawnAtSpell(SPELL_SUMMON_EMISSARY_RIGHT);
        SpawnAtSpell(SPELL_HARRISON_IMPACT);
        SpawnAtSpell(SPELL_SCHNOTTZ_LANDING);
        Track(NPC_COMMANDER);
        Speak(NPC_COMMANDER, SAY_INTRO, player);

        At(3s, [this](Player*)
        {
            // Follow the party up the road and circle behind the guards.
            static Position const CameraPath[] =
            {
                { -10591.f, 1004.f, 39.f }, { -10579.f, 996.f, 43.f },
                { -10577.f, 1010.f, 43.f }
            };
            me->GetMotionMaster()->MoveSmoothPath(0, CameraPath, std::size(CameraPath), false, true, 2.7f);
            if (Creature* impact = Actor(NPC_IMPACT))
                March(NPC_COMMANDER, impact->GetPosition());
            March(NPC_CLONE, { -10545.f, 979.4f, 40.9f });
            March(NPC_EMISSARY_LEFT, { -10546.f, 982.f, 40.87f });
            March(NPC_EMISSARY_RIGHT, { -10548.f, 977.f, 40.67f });
        });
        At(6s, [this](Player* player) { Speak(NPC_COMMANDER, SAY_TRAIPSING, player); });
        At(11s, [this](Player* player) { Speak(NPC_COMMANDER, SAY_INTERFERENCE, player); });
        At(15s, [this](Player* player) { Speak(NPC_COMMANDER, SAY_WORKERS, player); });
        At(19s, [this](Player* player)
        {
            Track(NPC_CLONE);
            Speak(NPC_CLONE, SAY_BUT, player);
        });
        At(20s, [this](Player* player)
        {
            Track(NPC_COMMANDER);
            Speak(NPC_COMMANDER, YELL_SILENCE, player);
            // Changing the channel target stops the old camera spline.
            // Continue with the speaker, keeping the party in say range.
            static Position const Approach[] =
            {
                { -10566.f, 1016.f, 44.f }, { -10552.f, 1007.f, 47.f },
                { -10539.f, 998.f, 48.f }, { -10543.f, 992.f, 46.f }
            };
            me->GetMotionMaster()->MoveSmoothPath(0, Approach, std::size(Approach), false, true, 3.25f);
        });
        At(25s, [this](Player* player) { Speak(NPC_COMMANDER, SAY_ASSASSINATION, player); });
        At(30s, [this](Player* player) { Speak(NPC_COMMANDER, SAY_FIRING_SQUAD, player); });
        At(37s, [this](Player*)
        {
            // The last navmesh polygon ends just short of the firing spot.
            if (Creature* impact = Actor(NPC_IMPACT))
                Move(NPC_COMMANDER, impact->GetPosition(), 3.f);
        });
        At(39s, [this](Player* player)
        {
            if (Creature* commander = Actor(NPC_COMMANDER))
                if (Creature* image = Actor(NPC_CLONE))
                {
                    commander->SetFacingToObject(image);
                    image->SetFacingToObject(commander);
                }
            Speak(NPC_COMMANDER, YELL_FAR_ENOUGH, player);
            March(NPC_EMISSARY_LEFT, { -10556.f, 975.f, 43.95f });
            March(NPC_EMISSARY_RIGHT, { -10552.f, 969.f, 43.7f });
        });
        At(41s, [this](Player* player) { Speak(NPC_COMMANDER, SAY_FORTUNATE, player); });
        At(46s, [this](Player* player)
        {
            player->ChangeSeat(1);
            Speak(NPC_COMMANDER, SAY_REPORT, player);
            Track(NPC_EMISSARY_LEFT);
            me->GetMotionMaster()->MovePoint(0, -10535.f, 972.f, 47.f, false, 4.f);
            for (uint32 entry : { NPC_EMISSARY_LEFT, NPC_EMISSARY_RIGHT })
                if (Creature* guard = Actor(entry))
                    if (Creature* commander = Actor(NPC_COMMANDER))
                        guard->SetFacingToObject(commander);
        });
        At(52s, [this](Player* player) { Speak(NPC_COMMANDER, SAY_INTERRUPTION, player); });
        At(55s, [this](Player*)
        {
            for (uint32 entry : { NPC_EMISSARY_LEFT, NPC_EMISSARY_RIGHT })
                if (Creature* guard = Actor(entry))
                {
                    guard->CastSpell(guard, SPELL_DRAGON_SMOKE, true);
                    guard->CastSpell(guard, SPELL_DRAGON_TRANSFORMATION, true);
                }
        });
        At(57s, [this](Player* player)
        {
            for (uint32 entry : { NPC_EMISSARY_LEFT, NPC_EMISSARY_RIGHT })
                if (Creature* guard = Actor(entry))
                    guard->CastSpell(guard, SPELL_DRAGON_FORM, true);
            Speak(NPC_EMISSARY_LEFT, YELL_DEATHWING, player);
        });
        At(61s, [this](Player*)
        {
            for (uint32 entry : { NPC_EMISSARY_LEFT, NPC_EMISSARY_RIGHT })
                if (Creature* guard = Actor(entry))
                {
                    guard->SetDisableGravity(true);
                    guard->SetCanFly(true);
                    guard->GetMotionMaster()->MoveTakeoff(0, { guard->GetPositionX(), guard->GetPositionY(), 56.f }, 8.f);
                }
        });
        At(63s, [this](Player* player)
        {
            Move(NPC_EMISSARY_LEFT, { -10632.f, 899.f, 110.f }, 22.f);
            Move(NPC_EMISSARY_RIGHT, { -10572.f, 853.f, 121.f }, 22.f);
            Track(NPC_COMMANDER);
            Speak(NPC_COMMANDER, SAY_WHERE_WERE_WE, player);
            me->GetMotionMaster()->MovePoint(0, -10545.f, 988.f, 44.f, false, 4.f);
        });
        At(67s, [this](Player* player)
        {
            Speak(NPC_COMMANDER, SAY_LAST_WORDS, player);
            if (Creature* commander = Actor(NPC_COMMANDER))
                commander->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY_RIFLE);
        });

        Rescue();
    }

    void Rescue()
    {
        At(69s, [this](Player*)
        {
            if (Creature* anchor = Spawn(NPC_ROPE_ANCHOR, { -10514.f, 986.f, 58.75f }))
                anchor->SetDisableGravity(true);
            if (Creature* harrison = SpawnAtSpell(SPELL_SUMMON_HARRISON))
                harrison->SetDisableGravity(true);
            Track(NPC_HARRISON);
            me->GetMotionMaster()->MovePoint(0, -10516.f, 1010.f, 57.f, false, 11.f);
        });
        At(71s, [this](Player*)
        {
            if (Creature* harrison = Actor(NPC_HARRISON))
                harrison->CastSpell(harrison, SPELL_THROW_ROPE, true);
        });
        At(72500ms, [this](Player*)
        {
            Creature* harrison = Actor(NPC_HARRISON);
            Creature* impact = Actor(NPC_IMPACT);
            if (!harrison || !impact)
                return;

            harrison->CastSpell(harrison, SPELL_SWING_ROPE, true);
            harrison->HandleEmoteCommand(EMOTE_ONESHOT_JUMPSTART);
            // Clear the crane, drop under the cable and swing into Schnottz.
            Position const swing[] =
            {
                { -10490.f, 1002.f, 66.f }, { -10496.f, 999.f, 57.f },
                { -10505.f, 995.f, 49.f }, { -10515.f, 990.f, 45.5f },
                { -10526.f, 987.f, 44.8f }, impact->GetPosition()
            };
            harrison->GetMotionMaster()->MoveSmoothPath(0, swing, std::size(swing), false, true, 14.f);
            me->GetMotionMaster()->MovePoint(0, -10533.f, 1000.f, 48.f, false, 5.5f);
        });
        At(76300ms, [this](Player*)
        {
            if (Creature* harrison = Actor(NPC_HARRISON))
                harrison->HandleEmoteCommand(EMOTE_ONESHOT_KICK);
        });
        At(77s, [this](Player* player)
        {
            player->ChangeSeat(2);
            if (Creature* harrison = Actor(NPC_HARRISON))
            {
                harrison->CastSpell(harrison, SPELL_DUST_EXPLOSION, true);
                harrison->SetDisableGravity(false);
            }
            if (Creature* commander = Actor(NPC_COMMANDER))
            {
                commander->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_STUN);
                commander->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + 2, 0);
                commander->SetSheath(SHEATH_STATE_UNARMED);
                // 94039 has an unrelated spell focus requirement. Send its
                // missile visual to this scene's image, without a focus.
                if (Creature* image = Actor(NPC_CLONE))
                    commander->SendPlaySpellVisual(VISUAL_THROW_GUN, image, {}, 12.f);
                if (Creature* landing = Actor(NPC_LANDING))
                    commander->GetMotionMaster()->MoveJump(landing->GetPosition(), 13.5f, 8.f);
            }
            Track(NPC_CLONE);
        });
        At(78s, [this](Player*)
        {
            if (Creature* image = Actor(NPC_CLONE))
            {
                image->HandleEmoteCommand(EMOTE_ONESHOT_KNEEL);
                image->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + 2, ITEM_SCHNOTTZ_RIFLE);
                image->SetSheath(SHEATH_STATE_RANGED);
            }
        });
        At(79500ms, [this](Player* player)
        {
            if (Creature* commander = Actor(NPC_COMMANDER))
                if (Creature* image = Actor(NPC_CLONE))
                {
                    image->SetFacingToObject(commander);
                    image->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY_RIFLE);
                    commander->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_COWER);
                    commander->SetFacingToObject(image);
                }
            Speak(NPC_HARRISON, YELL_BEAT_IT, player);
        });
        At(82s, [this](Player* player)
        {
            player->ChangeSeat(0);
            Track(NPC_COMMANDER);
            Speak(NPC_COMMANDER, YELL_LAST_OF_ME, player);
        });
        At(85s, [this](Player*)
        {
            if (Creature* commander = Actor(NPC_COMMANDER))
            {
                commander->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
                commander->SetWalk(false);
                commander->GetMotionMaster()->MovePoint(0, -10606.f, 956.f, 36.5f);
            }
            Track(NPC_HARRISON);
        });
        At(87s, [this](Player*) { DoCastSelf(SPELL_FADE_TO_BLACK, true); });
        EndAt(89s);
    }
};
}

void AddSC_uldum_firing_squad()
{
    using namespace Uldum::FiringSquad;
    RegisterCreatureAI(npc_uldum_schnottz_firing_squad);
    RegisterSpellScript(spell_uldum_firing_squad);
    RegisterCreatureAI(npc_uldum_firing_squad_camera);
}
