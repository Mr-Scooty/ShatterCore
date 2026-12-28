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
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "uldum_scene.h"

namespace Uldum::Temple
{
enum TempleOfUldum
{
    QUEST_TEMPLE                  = 28612,
    QUEST_THREE_IF_BY_AIR         = 28622,

    NPC_SHIELD                    = 49197,
    NPC_HARRISON                  = 49460,
    NPC_SCHNOTTZ                  = 49466,
    NPC_BALLOON                   = 50076,
    NPC_EMISSARY_LEFT             = 50077,
    NPC_EMISSARY_RIGHT            = 50078,
    NPC_IMAGE                     = 50626,
    NPC_BRANN                     = 51174,
    NPC_COFFER                    = 51187,
    NPC_SPARK                     = 32520,
    GO_COFFER                     = 207567,

    SPELL_TEMPLE_CAMERA           = 94270,
    SPELL_FIRST_VIEW              = 94279,
    SPELL_SECOND_VIEW             = 94287,
    SPELL_SUMMON_IMAGE            = 94273,
    SPELL_SUMMON_HARRISON         = 94276,
    SPELL_IMAGE                   = 93996,
    SPELL_AT_RUINS                = 94291,
    SPELL_FADE                    = 94053,
    SPELL_INVISIBLE_SHIELD        = 85096,
    SPELL_SUMMON_BALLOON          = 94332,
    SPELL_SUMMON_LEFT             = 94333,
    SPELL_SUMMON_RIGHT            = 94334,
    SPELL_SUMMON_SCHNOTTZ         = 94395,
    SPELL_SUMMON_BRANN            = 94352,
    SPELL_SUMMON_ORB              = 94363,
    SPELL_ORB                     = 94316,
    SPELL_COFFER_SPARKLE          = 94330,
    SPELL_COFFER_SPARKLE_LARGE    = 94329,
    SPELL_COFFER_BEAM             = 94392,
    SPELL_BEAM_DEATH              = 94426,
    SPELL_SKELETON                = 94433,
    SPELL_BRANN                   = 94434,
    SPELL_KILL_CREDIT             = 94534,
    SPELL_MEET_BRANN              = 91747
};

void MeetBrann(Player* player)
{
    if (player->GetQuestStatus(QUEST_TEMPLE) == QUEST_STATUS_INCOMPLETE)
        player->CastSpell(player, SPELL_KILL_CREDIT, true);

    PhasingHandler::OnConditionChange(player);
    if (SpellTargetPosition const* pos = sSpellMgr->GetSpellTargetPosition(SPELL_MEET_BRANN, EFFECT_0))
        if (player->GetMapId() == pos->target_mapId)
            player->NearTeleportTo(pos->target_X, pos->target_Y, pos->target_Z, pos->target_Orientation);
}

struct npc_uldum_jones_at_ruins : PassiveAI
{
    npc_uldum_jones_at_ruins(Creature* creature) : PassiveAI(creature) { }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_TEMPLE && !player->GetVehicle())
            player->CastSpell(player, SPELL_TEMPLE_CAMERA, true);
    }
};

struct npc_uldum_temple_camera : SceneCameraAI
{
    npc_uldum_temple_camera(Creature* creature) : SceneCameraAI(creature, QUEST_TEMPLE, SPELL_TEMPLE_CAMERA, MeetBrann) { }

    void Start(Player* player) override
    {
        DoCastSelf(SPELL_FIRST_VIEW, true);
        if (Creature* image = SpawnAtSpell(SPELL_SUMMON_IMAGE))
        {
            player->CastSpell(image, SPELL_IMAGE, true);
            image->SetDisplayId(player->GetNativeDisplayId());
        }

        SpawnAtSpell(SPELL_SUMMON_HARRISON);
        At(500ms, [this](Player*)
        {
            Focus(NPC_HARRISON);
            Move(NPC_HARRISON, { -8906.f, 352.f, 350.6f }, 7.f);
            Move(NPC_IMAGE, { -8901.f, 356.f, 350.6f }, 7.f);
            me->GetMotionMaster()->MovePoint(0, -8873.f, 381.f, 365.f, false, 6.f);
        });
        At(5s, [](Player* player) { player->CastSpell(player, SPELL_FADE, true); });
        At(7s, [this](Player* player) { Arrive(player); });
        At(7200ms, [this](Player*)
        {
            // Slide past the north parapet while the screen is still dark.
            me->GetMotionMaster()->MovePoint(0, -9265.f, 458.f, 265.f, false, 21.f);
        });
        At(10s, [this](Player* player) { Speak(NPC_HARRISON, 0, player); });
        At(11s, [this](Player*)
        {
            if (Creature* harrison = Actor(NPC_HARRISON))
                harrison->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
            Move(NPC_HARRISON, { -9296.f, 445.f, 242.82f }, 7.f);
            Move(NPC_IMAGE, { -9291.f, 443.f, 242.82f }, 7.f);
        });
        At(15s, [this](Player* player) { Reveal(player); });
        At(20s, [this](Player* player) { Speak(NPC_HARRISON, 1, player); });
        At(23s, [this](Player* player)
        {
            Speak(NPC_HARRISON, 2, player);
            if (Creature* harrison = Actor(NPC_HARRISON))
                if (Creature* image = Actor(NPC_IMAGE))
                    harrison->SetFacingToObject(image);
        });

        Balloon();
        Confrontation();
        OpenCoffer();
        EndAt(118s);
    }

    void Arrive(Player* player)
    {
        me->CastStop();
        DoCastSelf(SPELL_SECOND_VIEW, true);
        if (Creature* harrison = Actor(NPC_HARRISON))
        {
            harrison->CastSpell(harrison, SPELL_AT_RUINS, true);
            harrison->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_USE_STANDING);
        }
        if (Creature* image = Actor(NPC_IMAGE))
            image->NearTeleportTo(-9257.f, 404.f, 242.82f, 2.53f);

        // The permanent shield is in the hostile phase. This copy can
        // come down without revealing the chest in another player's scene.
        if (Creature* shield = Spawn(NPC_SHIELD, { -9300.68f, 463.76f, 230.273f, 0.f }))
            shield->RemoveAurasDueToSpell(SPELL_INVISIBLE_SHIELD);
        Focus(NPC_HARRISON);
        player->ChangeSeat(1);
    }

    void Reveal(Player* player)
    {
        if (Creature* shield = Actor(NPC_SHIELD))
            shield->DespawnOrUnsummon();

        Position pos { -9300.f, 464.f, 242.82f, 4.71f };
        if (GameObject* chest = me->SummonGameObject(GO_COFFER, pos, QuaternionData::fromEulerAnglesZYX(pos.GetOrientation(), 0.f, 0.f), 150))
        {
            chest->SetPrivateObjectOwner(player->GetGUID());
            _chest = chest->GetGUID();
        }

        player->ChangeSeat(0);
        me->GetMotionMaster()->MovePoint(0, -9287.f, 430.f, 248.f, false, 4.f);
    }

    void Balloon()
    {
        At(25s, [this](Player*)
        {
            for (uint32 spell : { SPELL_SUMMON_BALLOON, SPELL_SUMMON_SCHNOTTZ, SPELL_SUMMON_LEFT, SPELL_SUMMON_RIGHT })
                if (Creature* actor = SpawnAtSpell(spell))
                    actor->SetDisableGravity(true);

            if (Creature* commander = Actor(NPC_SCHNOTTZ))
                if (Creature* balloon = Actor(NPC_BALLOON))
                    commander->EnterVehicle(balloon, 0);

            Move(NPC_BALLOON, { -9308.f, 507.f, 272.f }, 11.f);
            Move(NPC_EMISSARY_LEFT, { -9340.f, 488.f, 266.f }, 7.f);
            Move(NPC_EMISSARY_RIGHT, { -9264.f, 488.f, 266.f }, 7.f);
        });

        At(31s, [this](Player*)
        {
            Focus(NPC_SCHNOTTZ);
            me->GetMotionMaster()->MovePoint(0, -9277.f, 461.f, 260.f, false, 5.f);
            for (uint32 entry : { NPC_HARRISON, NPC_IMAGE })
                if (Creature* actor = Actor(entry))
                    actor->SetFacingTo(1.7f);
        });

        At(33s, [this](Player* player)
        {
            // Seat two frames the balloon and the tip of the terrace.
            player->ChangeSeat(2);
            Speak(NPC_SCHNOTTZ, 0, player);
        });
        At(36s, [this](Player* player) { Speak(NPC_SCHNOTTZ, 1, player); });
        At(41s, [this](Player* player)
        {
            player->ChangeSeat(0);
            if (Creature* commander = Actor(NPC_SCHNOTTZ))
                commander->ExitVehicle();
        });
        At(41500ms, [this](Player*)
        {
            if (Creature* commander = Actor(NPC_SCHNOTTZ))
            {
                commander->SetDisableGravity(false);
                commander->GetMotionMaster()->MoveJump({ -9303.f, 452.f, 242.82f, 5.45f }, 23.f, 9.f, EVENT_JUMP, true);
            }
            me->GetMotionMaster()->MovePoint(0, -9282.f, 458.f, 247.f, false, 5.f);
            Move(NPC_BALLOON, { -9329.f, 560.f, 329.f }, 6.f);
        });
    }

    void Confrontation()
    {
        struct Line { Seconds delay; uint32 actor; uint8 group; };
        static Line const lines[] =
        {
            { 45s, NPC_SCHNOTTZ, 2 }, { 48s, NPC_SCHNOTTZ, 3 },
            { 54s, NPC_SCHNOTTZ, 4 }, { 56s, NPC_SCHNOTTZ, 5 },
            { 60s, NPC_HARRISON, 3 }, { 63s, NPC_SCHNOTTZ, 6 },
            { 68s, NPC_SCHNOTTZ, 7 }, { 74s, NPC_SCHNOTTZ, 8 },
            { 80s, NPC_BRANN, 0 },     { 83s, NPC_SCHNOTTZ, 9 },
            { 86s, NPC_SCHNOTTZ, 10 }, { 91s, NPC_HARRISON, 4 },
            { 95s, NPC_SCHNOTTZ, 11 }, { 99s, NPC_SCHNOTTZ, 12 }
        };
        for (Line const& line : lines)
            At(line.delay, [this, line](Player* player) { Speak(line.actor, line.group, player); });

        At(45s, [this](Player*)
        {
            if (Creature* commander = Actor(NPC_SCHNOTTZ))
                if (Creature* jones = Actor(NPC_HARRISON))
                {
                    commander->SetFacingToObject(jones);
                    jones->SetFacingToObject(commander);
                }
            me->GetMotionMaster()->MovePoint(0, -9288.f, 436.f, 248.f, false, 1.5f);
        });
        At(56s, [this](Player*)
        {
            if (Creature* commander = Actor(NPC_SCHNOTTZ))
                commander->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
        });
        At(59s, [this](Player*) { Focus(NPC_HARRISON); });
        At(63s, [this](Player*)
        {
            Focus(NPC_SCHNOTTZ);
            me->GetMotionMaster()->MovePoint(0, -9318.f, 439.f, 248.f, false, 2.f);
            if (Creature* commander = Actor(NPC_SCHNOTTZ))
                commander->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH);
        });
        At(78s, [this](Player*)
        {
            if (Creature* brann = SpawnAtSpell(SPELL_SUMMON_BRANN))
                brann->SetDisplayId(11686);

            if (Creature* orb = SpawnAtSpell(SPELL_SUMMON_ORB))
            {
                orb->SetDisableGravity(true);
                orb->SetObjectScale(0.35f);
                orb->CastSpell(orb, SPELL_ORB, true);
            }

            Sparkle(SPELL_COFFER_SPARKLE);
            Focus(NPC_COFFER);
        });
        At(83s, [this](Player*)
        {
            for (uint32 entry : { NPC_SCHNOTTZ, NPC_HARRISON, NPC_IMAGE })
                if (Creature* actor = Actor(entry))
                    if (Creature* orb = Actor(NPC_COFFER))
                        actor->SetFacingToObject(orb);

            Move(NPC_EMISSARY_LEFT, { -9327.f, 475.f, 255.f }, 4.f);
            Move(NPC_EMISSARY_RIGHT, { -9273.f, 475.f, 255.f }, 4.f);
            me->GetMotionMaster()->MovePoint(0, -9302.f, 426.f, 259.f, false, 4.f);
        });

        for (uint8 i = 1; i <= 12; ++i)
            At(85s + i * 1s, [this, i](Player*)
            {
                if (Creature* orb = Actor(NPC_COFFER))
                    orb->SetObjectScale(0.35f + 0.2f * i);
                if (i % 3 == 0)
                    Sparkle(SPELL_COFFER_SPARKLE_LARGE);
            });
    }

    void Sparkle(uint32 spell)
    {
        // Positions of the nine sparkle bunnies around the unphased shield.
        static Position const points[] =
        {
            { -9302.f, 461.f, 244.f }, { -9301.f, 465.f, 246.f }, { -9300.f, 461.f, 246.f },
            { -9301.f, 464.f, 244.f }, { -9298.f, 465.f, 244.f }, { -9301.f, 468.f, 246.f },
            { -9298.f, 461.f, 244.f }, { -9298.f, 467.f, 245.f }, { -9300.f, 465.f, 247.f }
        };

        for (Position const& point : points)
            if (Creature* spark = Spawn(NPC_SPARK, point))
            {
                spark->SetDisableGravity(true);
                spark->CastSpell(spark, spell, true);
                spark->DespawnOrUnsummon(3s);
            }
    }

    void OpenCoffer()
    {
        At(98s, [this](Player*)
        {
            // The DBC radius is 50,000 yards. Only search the terrace.
            if (Creature* orb = Actor(NPC_COFFER))
                orb->CastSpell(orb, SPELL_COFFER_BEAM, CastSpellExtraArgs(true).AddSpellMod(SPELLVALUE_RADIUS_MOD, 12));
        });
        At(100s, [this](Player*)
        {
            if (Creature* commander = Actor(NPC_SCHNOTTZ))
                commander->CastSpell(commander, SPELL_SKELETON, true);

            for (uint32 entry : { NPC_EMISSARY_LEFT, NPC_EMISSARY_RIGHT })
                if (Creature* drake = Actor(entry))
                {
                    drake->CastSpell(drake, SPELL_BEAM_DEATH, true);
                    drake->SetDisableGravity(false);
                    drake->GetMotionMaster()->MoveFall();
                    drake->DespawnOrUnsummon(3s);
                }
        });
        At(103s, [this](Player*)
        {
            if (Creature* commander = Actor(NPC_SCHNOTTZ))
            {
                commander->CastSpell(commander, SPELL_BEAM_DEATH, true);
                commander->DespawnOrUnsummon(1s);
            }
            if (Creature* orb = Actor(NPC_COFFER))
                orb->DespawnOrUnsummon(1s);
            me->GetMotionMaster()->MovePoint(0, -9280.f, 441.f, 250.f, false, 9.f);
        });
        At(105s, [this](Player*)
        {
            if (Creature* brann = Actor(NPC_BRANN))
            {
                brann->CastSpell(brann, SPELL_BRANN, true);
                brann->GetMotionMaster()->MoveJump({ -9300.f, 455.f, 242.82f, 4.71f }, 7.f, 10.f, EVENT_JUMP, true);
            }
            Focus(NPC_BRANN);
        });
        At(107s, [this](Player* player) { Speak(NPC_BRANN, 1, player); });
        At(109s, [this](Player*)
        {
            if (Creature* brann = Actor(NPC_BRANN))
            {
                brann->SetWalk(true);
                brann->GetMotionMaster()->MovePoint(0, -9298.f, 448.f, 242.82f);
            }
        });
        At(112s, [this](Player* player)
        {
            if (Creature* brann = Actor(NPC_BRANN))
                brann->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH);
            Speak(NPC_BRANN, 2, player);
        });
        At(116s, [](Player* player) { player->CastSpell(player, SPELL_FADE, true); });
    }

    void ClearActors() override
    {
        if (GameObject* chest = ObjectAccessor::GetGameObject(*me, _chest))
            chest->Delete();
        SceneCameraAI::ClearActors();
    }

private:
    ObjectGuid _chest;
};

class spell_uldum_coffer_beam : public SpellScript
{
    void Filter(std::list<WorldObject*>& targets)
    {
        ObjectGuid owner = GetCaster()->GetPrivateObjectOwner();
        targets.remove_if([owner](WorldObject* object)
        {
            return !owner || object->GetPrivateObjectOwner() != owner ||
                (object->GetEntry() != NPC_SCHNOTTZ && object->GetEntry() != NPC_EMISSARY_LEFT && object->GetEntry() != NPC_EMISSARY_RIGHT);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_uldum_coffer_beam::Filter, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

enum SignalFlares
{
    ITEM_SIGNAL_FLARES        = 64668,
    AREA_RUINS_OF_KHINTASET   = 5669,
    SPELL_SEE_COURTYARD       = 91952,
    SPELL_AIR_CAMERA          = 94536,
    SPELL_SUMMON_CHOPPER      = 94538,
    SPELL_NORTH_FLARE         = 94539,
    SPELL_WEST_FLARE          = 94540,
    SPELL_SOUTH_FLARE         = 94541,
    SPELL_JOCKS_SIGNAL        = 94544,
    SPELL_SMOKE               = 91946,
    SPELL_TO_CRADLE           = 94546,
    NPC_JOCK                  = 50072,
    NPC_CHOPPER               = 50686,
    NPC_SCENE_IMAGE           = 50625,
    NPC_SCENE_FLARE           = 49227
};

struct FlareSite
{
    uint32 PositionEntry;
    uint32 Objective;
    uint32 CreditSpell;
    uint32 SeePosition;
    uint32 SeeFlare;
};

constexpr FlareSite const Flares[] =
{
    { 49211, 49221, 91774, 91764, 91770 }, // North
    { 49215, 49222, 91784, 91765, 91781 }, // West
    { 49216, 49223, 91794, 91767, 91783 }  // South
};

void ShowFlareSites(Player* player, bool visible)
{
    // Each marker is a different detection pair. Rebuild this view
    // from saved objectives when a player returns to the ruins.
    bool placing = visible && player->GetQuestStatus(QUEST_THREE_IF_BY_AIR) == QUEST_STATUS_INCOMPLETE;
    for (FlareSite const& site : Flares)
    {
        bool placed = player->GetReqKillOrCastCurrentCount(QUEST_THREE_IF_BY_AIR, site.Objective) != 0;
        uint32 show = placed ? site.SeeFlare : site.SeePosition;
        uint32 hide = placed ? site.SeePosition : site.SeeFlare;
        player->RemoveAurasDueToSpell(hide);
        if (!placing)
            player->RemoveAurasDueToSpell(show);
        else if (!player->HasAura(show))
            player->CastSpell(player, show, true);
    }
}

// 91952 - See Quest Invis 5. The same area aura shows Jones and Brann.
class spell_uldum_see_flare_sites : public AuraScript
{
    void Apply(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            ShowFlareSites(player, true);
    }

    void Remove(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            ShowFlareSites(player, false);
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_uldum_see_flare_sites::Apply, EFFECT_0, SPELL_AURA_MOD_INVISIBILITY_DETECT, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove.Register(&spell_uldum_see_flare_sites::Remove, EFFECT_0, SPELL_AURA_MOD_INVISIBILITY_DETECT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 91957 - Harrison's Signal Flares, also cast by clicking a wireframe.
class spell_uldum_place_signal_flare : public SpellScript
{
    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_THREE_IF_BY_AIR) != QUEST_STATUS_INCOMPLETE ||
            !player->HasItemCount(ITEM_SIGNAL_FLARES) || !player->HasAura(SPELL_SEE_COURTYARD))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void PlaceFlare(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* marker = GetHitCreature();
        if (!player || !marker || !player->CanSeeOrDetect(marker) ||
            player->GetQuestStatus(QUEST_THREE_IF_BY_AIR) != QUEST_STATUS_INCOMPLETE)
            return;

        for (FlareSite const& site : Flares)
            if (marker->GetEntry() == site.PositionEntry && player->HasAura(site.SeePosition) &&
                !player->GetReqKillOrCastCurrentCount(QUEST_THREE_IF_BY_AIR, site.Objective))
            {
                player->CastSpell(player, site.CreditSpell, true);
                ShowFlareSites(player, true);
                break;
            }
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_uldum_place_signal_flare::CheckCast);
        OnEffectHitTarget.Register(&spell_uldum_place_signal_flare::PlaceFlare, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void ArriveAtCradle(Player* player)
{
    PhasingHandler::OnConditionChange(player);
    if (SpellTargetPosition const* pos = sSpellMgr->GetSpellTargetPosition(SPELL_TO_CRADLE, EFFECT_0))
        if (player->GetMapId() == pos->target_mapId)
            player->NearTeleportTo(pos->target_X, pos->target_Y, pos->target_Z, pos->target_Orientation);
}

struct npc_uldum_three_if_by_air : SceneCameraAI
{
    npc_uldum_three_if_by_air(Creature* creature) : SceneCameraAI(creature, QUEST_THREE_IF_BY_AIR, SPELL_AIR_CAMERA, ArriveAtCradle) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestStatus(QUEST_THREE_IF_BY_AIR) == QUEST_STATUS_COMPLETE;
    }

    void Start(Player* player) override
    {
        if (Creature* image = Spawn(NPC_SCENE_IMAGE, player->GetPosition()))
        {
            player->CastSpell(image, SPELL_IMAGE, true);
            image->SetDisplayId(player->GetNativeDisplayId());
        }

        Position chest { -9300.f, 464.f, 242.82f, 4.71f };
        if (GameObject* coffer = me->SummonGameObject(GO_COFFER, chest, QuaternionData::fromEulerAnglesZYX(chest.GetOrientation(), 0.f, 0.f), 60))
        {
            coffer->SetPrivateObjectOwner(player->GetGUID());
            _coffer = coffer->GetGUID();
        }

        // The first client camera mode looks across the three launchers.
        me->NearTeleportTo(-9347.05f, 494.786f, 250.592f, 5.72f);
        for (uint32 spell : { SPELL_NORTH_FLARE, SPELL_WEST_FLARE, SPELL_SOUTH_FLARE })
            if (Creature* emitter = SpawnAtSpell(spell))
            {
                Spawn(NPC_SCENE_FLARE, emitter->GetPosition());
                emitter->CastSpell(emitter, SPELL_SMOKE, true);
                emitter->CastSpell(emitter, SPELL_JOCKS_SIGNAL, true);
            }

        At(2s, [this](Player*)
        {
            if (Creature* chopper = SpawnAtSpell(SPELL_SUMMON_CHOPPER))
            {
                chopper->SetDisableGravity(true);
                chopper->NearTeleportTo(-9188.f, 464.f, 296.f, 3.14f);
                if (Creature* jock = Spawn(NPC_JOCK, chopper->GetPosition()))
                    jock->EnterVehicle(chopper, 0);
            }
        });
        At(2500ms, [this](Player*)
        {
            static Position const path[] =
            {
                { -9225.f, 465.f, 282.f }, { -9265.f, 468.f, 266.f },
                { -9291.f, 465.f, 257.f }, { -9300.f, 464.f, 251.f }
            };
            if (Creature* chopper = Actor(NPC_CHOPPER))
                chopper->GetMotionMaster()->MoveSmoothPath(0, path, std::size(path), false, true, 10.f);
            Focus(NPC_CHOPPER);
        });
        At(6s, [this](Player* player)
        {
            player->ChangeSeat(1);
            me->GetMotionMaster()->MovePoint(0, -9339.f, 468.f, 249.f, false, 3.f);
        });
        At(15s, [this](Player*)
        {
            if (Creature* chopper = Actor(NPC_CHOPPER))
                chopper->CastSpell(chopper, SPELL_COFFER_SPARKLE, true);
        });
        At(17s, [](Player* player) { player->CastSpell(player, SPELL_FADE, true); });
        EndAt(19s);
    }

    void ClearActors() override
    {
        if (GameObject* coffer = ObjectAccessor::GetGameObject(*me, _coffer))
            coffer->Delete();
        SceneCameraAI::ClearActors();
    }

private:
    ObjectGuid _coffer;
};

class player_uldum_temple : public PlayerScript
{
public:
    player_uldum_temple() : PlayerScript("player_uldum_temple") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (!player->GetVehicle() && player->HasAura(SPELL_AIR_CAMERA))
        {
            player->RemoveAurasDueToSpell(SPELL_AIR_CAMERA);
            if (player->GetQuestStatus(QUEST_THREE_IF_BY_AIR) == QUEST_STATUS_COMPLETE && player->GetMapId() == 1)
                ArriveAtCradle(player);
        }

        if (!player->GetVehicle() && player->HasAura(SPELL_TEMPLE_CAMERA))
        {
            player->RemoveAurasDueToSpell(SPELL_TEMPLE_CAMERA);
            if (player->GetQuestStatus(QUEST_TEMPLE) == QUEST_STATUS_INCOMPLETE && player->GetMapId() == 1)
                MeetBrann(player);
        }
    }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        if ((questId != QUEST_TEMPLE && questId != QUEST_THREE_IF_BY_AIR) || !player->IsInWorld() || player->GetZoneId() != 5034)
            return;

        PhasingHandler::OnConditionChange(player);
        if (questId == QUEST_THREE_IF_BY_AIR && player->GetAreaId() == AREA_RUINS_OF_KHINTASET)
        {
            ShowFlareSites(player, player->HasAura(SPELL_SEE_COURTYARD));
            if (player->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
                player->m_Events.AddEventAtOffset([player]()
                {
                    if (player->GetQuestStatus(QUEST_THREE_IF_BY_AIR) == QUEST_STATUS_COMPLETE && player->IsAlive() &&
                        !player->GetVehicle() && player->GetAreaId() == AREA_RUINS_OF_KHINTASET && !player->HasAura(SPELL_AIR_CAMERA))
                        player->CastSpell(player, SPELL_AIR_CAMERA, true);
                }, 250ms);
        }
    }
};
}

void AddSC_uldum_temple()
{
    using namespace Uldum::Temple;
    new player_uldum_temple();
    RegisterCreatureAI(npc_uldum_jones_at_ruins);
    RegisterCreatureAI(npc_uldum_temple_camera);
    RegisterSpellScript(spell_uldum_coffer_beam);
    RegisterSpellScript(spell_uldum_see_flare_sites);
    RegisterSpellScript(spell_uldum_place_signal_flare);
    RegisterCreatureAI(npc_uldum_three_if_by_air);
}
