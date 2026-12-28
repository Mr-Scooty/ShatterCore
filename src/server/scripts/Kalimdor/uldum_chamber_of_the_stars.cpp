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
#include "DBCStructure.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "uldum_scene.h"

namespace Uldum::Stars
{
enum Exploration
{
    QUEST_THE_THRILL_OF_DISCOVERY   = 27511,
    QUEST_LESSONS_FROM_THE_PAST     = 27541,

    AT_ANCIENT_MECHANISM            = 6284,
    AT_SOUTH_EAST                   = 6286,
    AT_NORTH_WEST                   = 6287,
    AT_NORTH_EAST                   = 6288,
    AT_SOUTH_WEST                   = 6289,

    SPELL_ANCIENT_MECHANISM         = 85362,
    SPELL_SOUTHERN_HIEROGLYPHS      = 85364,
    SPELL_NORTHERN_HIEROGLYPHS      = 85366,
    SPELL_CREATE_SCOUTS_JOURNAL     = 85796,
    SPELL_CREATE_BROKEN_SPECTACLES  = 85798,

    GOSSIP_MENU_SCHNOTTZ_SCOUT      = 12058,
    ITEM_SCOUTS_JOURNAL             = 61930,
    ITEM_BROKEN_SPECTACLES          = 61929
};

class at_uldum_chamber_of_the_stars : public AreaTriggerScript
{
public:
    at_uldum_chamber_of_the_stars() : AreaTriggerScript("at_uldum_chamber_of_the_stars") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger) override
    {
        if (!player->IsAlive() || player->GetQuestStatus(QUEST_THE_THRILL_OF_DISCOVERY) != QUEST_STATUS_INCOMPLETE)
            return false;

        switch (trigger->ID)
        {
            case AT_ANCIENT_MECHANISM:
                player->CastSpell(player, SPELL_ANCIENT_MECHANISM, true);
                break;
            case AT_SOUTH_EAST:
            case AT_SOUTH_WEST:
                player->CastSpell(player, SPELL_SOUTHERN_HIEROGLYPHS, true);
                break;
            case AT_NORTH_EAST:
            case AT_NORTH_WEST:
                player->CastSpell(player, SPELL_NORTHERN_HIEROGLYPHS, true);
                break;
            default:
                return false;
        }
        return true;
    }
};

struct npc_uldum_schnottz_scout : PassiveAI
{
    npc_uldum_schnottz_scout(Creature* creature) : PassiveAI(creature) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != GOSSIP_MENU_SCHNOTTZ_SCOUT || option > 1)
            return false;

        CloseGossipMenuFor(player);
        QuestStatus status = player->GetQuestStatus(QUEST_LESSONS_FROM_THE_PAST);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            return true;

        // The journal is optional and can still be taken after the spectacles.
        if (option == 0 && !player->HasItemCount(ITEM_SCOUTS_JOURNAL, 1, true))
            player->CastSpell(player, SPELL_CREATE_SCOUTS_JOURNAL, true);
        if (option == 1 && !player->HasItemCount(ITEM_BROKEN_SPECTACLES, 1, true))
            player->CastSpell(player, SPELL_CREATE_BROKEN_SPECTACLES, true);
        return true;
    }
};

enum LightOfTheStars
{
    QUEST_BY_THE_LIGHT_OF_THE_STARS = 27549,
    NPC_INDENTURED_PROTECTOR        = 45949,
    SPELL_SAPPHIRE_SIGHT            = 85697
};

// 85688 - Linked trap on Suspended Starlight. Picking up the loot
// removes this aura (92028), so alert the sentries when the chest opens.
class spell_uldum_aggro_protectors : public AuraScript
{
    void Alert(AuraEffect const*, AuraEffectHandleModes)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_BY_THE_LIGHT_OF_THE_STARS) != QUEST_STATUS_INCOMPLETE ||
            !player->HasAura(SPELL_SAPPHIRE_SIGHT))
            return;

        std::list<Creature*> sentries;
        player->GetCreatureListWithEntryInGrid(sentries, NPC_INDENTURED_PROTECTOR, 30.f);
        for (Creature* sentry : sentries)
        {
            if (!sentry->IsAlive() || sentry->IsInCombat() || !sentry->IsWithinLOSInMap(player) || !player->CanSeeOrDetect(sentry))
                continue;

            sentry->AI()->Talk(0, player);
            sentry->AI()->AttackStart(player);
        }
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_uldum_aggro_protectors::Alert, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

enum ChamberScenes
{
    QUEST_TIPPING_THE_BALANCE     = 27431,
    QUEST_DO_THE_HONORS           = 27669,

    NPC_HARRISON_THROW            = 45275,
    NPC_STAFF_TARGET              = 45281,
    NPC_HARRISON_STAFF            = 45299,
    NPC_NORTH_WEST_WATCHER        = 45507,
    NPC_NORTH_EAST_WATCHER        = 46097,
    NPC_SOUTH_EAST_WATCHER        = 46110,
    NPC_SOUTH_WEST_WATCHER        = 46115,

    SPELL_THROW_STAFF             = 84602,
    SPELL_SUMMON_STAFF_TARGET     = 84624,
    SPELL_STAFF_IMPACT            = 84639,
    SPELL_MOONBEAM                = 84660,
    SPELL_SUMMON_STAFF_CAMERA     = 84672,
    SPELL_CHAMBER_PHASE           = 84676,
    SPELL_WATCHER_BEAM            = 84750,
    SPELL_STATUE_ANIM_KIT         = 83702
};

struct Watcher
{
    uint32 Entry;
    uint32 SummonSpell;
    float Facing;
};

static constexpr Watcher Watchers[] =
{
    { NPC_NORTH_WEST_WATCHER, 85019, 3.83972f },
    { NPC_NORTH_EAST_WATCHER, 85885, 2.40855f },
    { NPC_SOUTH_EAST_WATCHER, 85895, 0.69813f },
    { NPC_SOUTH_WEST_WATCHER, 85907, 5.55015f }
};

static void StartChamberScene(Player* player, uint32 spell)
{
    if (player->GetVehicle() || player->HasAura(SPELL_CHAMBER_PHASE))
        return;

    player->CastSpell(player, SPELL_CHAMBER_PHASE, true);
    if (player->CastSpell(player, spell, true) != SPELL_CAST_OK)
        player->RemoveAurasDueToSpell(SPELL_CHAMBER_PHASE);
}

// 84625 - Reward spell of By the Light of the Stars.
class spell_uldum_reveal_watchers : public SpellScript
{
    void Start(SpellEffIndex /*index*/)
    {
        if (Player* player = GetHitPlayer())
            if (player->GetQuestStatus(QUEST_BY_THE_LIGHT_OF_THE_STARS) == QUEST_STATUS_REWARDED)
                StartChamberScene(player, SPELL_SUMMON_STAFF_CAMERA);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_reveal_watchers::Start, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

struct ChamberCameraAI : SceneCameraAI
{
    using SceneCameraAI::SceneCameraAI;

    void SpawnWatchers()
    {
        for (Watcher const& watcher : Watchers)
            if (Creature* actor = SpawnAtSpell(watcher.SummonSpell))
            {
                actor->SetFacingTo(watcher.Facing);
                actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                actor->CastSpell(actor, SPELL_STATUE_ANIM_KIT, true);
            }
    }

    void LightStaff()
    {
        if (Creature* staff = Actor(NPC_HARRISON_STAFF))
        {
            staff->CastSpell(staff, SPELL_STAFF_IMPACT, true);
            staff->CastSpell(staff, SPELL_MOONBEAM, true);
            for (Watcher const& watcher : Watchers)
                if (Creature* actor = Actor(watcher.Entry))
                    actor->CastSpell(staff, SPELL_WATCHER_BEAM, true);
        }
    }
};

struct npc_uldum_staff_camera : ChamberCameraAI
{
    npc_uldum_staff_camera(Creature* creature) : ChamberCameraAI(creature, QUEST_BY_THE_LIGHT_OF_THE_STARS, SPELL_CHAMBER_PHASE, Complete) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestStatus(QUEST_BY_THE_LIGHT_OF_THE_STARS) == QUEST_STATUS_REWARDED;
    }

    void Start(Player* player) override
    {
        SpawnWatchers();
        if (Creature* target = SpawnAtSpell(SPELL_SUMMON_STAFF_TARGET))
            target->SetDisableGravity(true);
        Spawn(NPC_HARRISON_THROW, { -9186.f, -1554.f, -172.56f, 3.14f });
        Speak(NPC_HARRISON_THROW, 0, player);
        Focus(NPC_HARRISON_THROW);
        At(1500ms, [this](Player*)
        {
            Move(NPC_HARRISON_THROW, { -9208.82f, -1554.2f, -169.26f }, 5.f);
            me->GetMotionMaster()->MovePoint(0, -9196.f, -1566.f, -161.f, false, 6.f);
        });
        At(6500ms, [this](Player*)
        {
            if (Creature* harrison = Actor(NPC_HARRISON_THROW))
            {
                harrison->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
                harrison->CastSpell(harrison, SPELL_THROW_STAFF, true);
            }
            Focus(NPC_STAFF_TARGET);
        });
        At(7500ms, [this](Player* player)
        {
            player->ChangeSeat(1);
            me->GetMotionMaster()->MovePoint(0, -9217.f, -1551.f, -144.f, false, 18.f);
            if (Creature* target = Actor(NPC_STAFF_TARGET))
                if (Creature* staff = Spawn(NPC_HARRISON_STAFF, target->GetPosition()))
                    staff->SetDisableGravity(true);
        });
        At(10s, [this](Player*)
        {
            LightStaff();
            Focus(NPC_HARRISON_STAFF);
        });
        At(13s, [this](Player* player)
        {
            player->ChangeSeat(2);
            Focus(NPC_NORTH_WEST_WATCHER);
        });
        At(16s, [this](Player*) { Focus(NPC_HARRISON_STAFF); });
        EndAt(19s);
    }

    static void Complete(Player* player)
    {
        player->NearTeleportTo(-9184.f, -1550.f, -172.56f, 3.18f);
    }
};

enum TippingTheBalance
{
    MENU_HARRISON_IN_CHAMBER    = 12037,
    NPC_HARRISON_CLIMB          = 45505,
    NPC_CLONED_IMAGE            = 46120,
    NPC_CHEST_TARGET            = 45742,
    SPELL_SUMMON_CAMERA         = 85330,
    SPELL_CLONE_ME              = 45204,
    SPELL_PRE_TIPPING           = 85923,
    SPELL_ROPE_TO_HAND          = 85051,
    SPELL_ROPE_TO_CHEST         = 85316,
    SPELL_ROPE_SWING            = 85323,
    SPELL_DUST_EXPLOSION        = 85238,
    SPELL_EXECUTION             = 85944,
    SPELL_RATTLED               = 85953
};

static Position const ShelteredPosition = { -9145.f, -1520.f, -170.91f, 6.1f };

struct npc_uldum_harrison_chamber : PassiveAI
{
    npc_uldum_harrison_chamber(Creature* creature) : PassiveAI(creature) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != MENU_HARRISON_IN_CHAMBER || option != 0)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QUEST_TIPPING_THE_BALANCE) == QUEST_STATUS_INCOMPLETE)
            StartChamberScene(player, SPELL_SUMMON_CAMERA);
        return true;
    }
};

struct npc_uldum_tipping_camera : ChamberCameraAI
{
    npc_uldum_tipping_camera(Creature* creature) : ChamberCameraAI(creature, QUEST_TIPPING_THE_BALANCE, SPELL_CHAMBER_PHASE, Complete) { }

    // The original seat summon spells give the successive footholds
    // on the statue. Use the same destinations for Harrison's jumps.
    void Climb(uint32 spellId, float seconds, uint32 sound)
    {
        if (Creature* harrison = Actor(NPC_HARRISON_CLIMB))
            if (SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(spellId, EFFECT_0))
            {
                Position pos { dest->target_X, dest->target_Y, dest->target_Z };
                // A point movement left active would resume after each jump.
                harrison->GetMotionMaster()->Clear();
                harrison->HandleEmoteCommand(EMOTE_ONESHOT_JUMPSTART);
                harrison->GetMotionMaster()->MoveJumpWithGravity(pos, harrison->GetExactDist(pos) / seconds, 19.29f);
                DoCastSelf(sound, true);
            }
    }

    void Debris(uint32 spellId)
    {
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId);
        SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(spellId, EFFECT_0);
        if (!spell || !dest)
            return;

        Position pos { dest->target_X, dest->target_Y, dest->target_Z, dest->target_Orientation };
        QuaternionData rotation = QuaternionData::fromEulerAnglesZYX(pos.GetOrientation(), 0.f, 0.f);
        if (GameObject* rubble = me->SummonGameObject(spell->Effects[0].MiscValue, pos, rotation, 20))
            rubble->SetPrivateObjectOwner(me->GetPrivateObjectOwner());
    }

    void Fall(uint32 entry, uint32 sound, std::initializer_list<uint32> impacts)
    {
        if (Creature* watcher = Actor(entry))
        {
            Focus(entry);
            watcher->RemoveAurasDueToSpell(SPELL_PRE_TIPPING);
            watcher->CastSpell(watcher, SPELL_EXECUTION, true);
            if (watcher->IsAlive())
                watcher->KillSelf();
        }
        DoCastSelf(sound, true);
        for (uint32 spell : impacts)
            if (SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(spell, EFFECT_0))
                if (Creature* dust = me->SummonCreature(45686, { dest->target_X, dest->target_Y, dest->target_Z },
                    TEMPSUMMON_TIMED_DESPAWN, 3s, 0, me->GetPrivateObjectOwner()))
                    dust->CastSpell(dust, SPELL_DUST_EXPLOSION, true);
    }

    void Start(Player* player) override
    {
        SpawnWatchers();
        for (Watcher const& watcher : Watchers)
            if (Creature* actor = Actor(watcher.Entry))
                actor->CastSpell(actor, SPELL_PRE_TIPPING, true);

        if (Creature* staff = SpawnAtSpell(SPELL_SUMMON_STAFF_TARGET))
        {
            staff->SetDisableGravity(true);
            if (Creature* image = Spawn(NPC_HARRISON_STAFF, staff->GetPosition()))
                image->SetDisableGravity(true);
        }
        LightStaff();
        if (Creature* harrison = Spawn(NPC_HARRISON_CLIMB, { -9186.f, -1554.f, -172.56f, 1.2f }))
            harrison->SetDisableGravity(true);
        if (Creature* image = Spawn(NPC_CLONED_IMAGE, player->GetPosition()))
        {
            player->CastSpell(image, SPELL_CLONE_ME, true);
            image->SetDisplayId(player->GetNativeDisplayId());
        }
        for (uint32 spell : { 85302, 85338 }) // Hand and chest rope targets
            if (Creature* target = SpawnAtSpell(spell))
                target->SetDisableGravity(true);
        Speak(NPC_HARRISON_CLIMB, 0, player);
        Focus(NPC_HARRISON_CLIMB);
        At(2s, [this](Player*)
        {
            Move(NPC_CLONED_IMAGE, ShelteredPosition, 8.f);
            Move(NPC_HARRISON_CLIMB, { -9155.f, -1470.f, -170.91f }, 12.f);
            me->GetMotionMaster()->MovePoint(0, -9172.f, -1482.f, -163.f, false, 7.f);
        });
        At(10s, [this](Player*)
        {
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
                image->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_COWER);
            Focus(NPC_HARRISON_CLIMB);
            Climb(85296, 1.1f, 87302);
        });
        At(11500ms, [this](Player*)
        {
            Climb(85300, 1.3f, 87304);
            me->GetMotionMaster()->MovePoint(0, -9178.f, -1486.f, -130.f, false, 6.f);
        });
        At(13500ms, [this](Player*)
        {
            if (Creature* harrison = Actor(NPC_HARRISON_CLIMB))
                harrison->CastSpell(harrison, SPELL_ROPE_TO_HAND, true);
            DoCastSelf(87345, true);
        });
        At(14500ms, [this](Player*) { Climb(85302, 2.f, 87307); });
        At(17s, [this](Player*) { Climb(85304, 1.2f, 87311); });
        At(19s, [this](Player*)
        {
            Climb(85306, 1.3f, 87312);
            Debris(85115);
            me->GetMotionMaster()->MovePoint(0, -9177.f, -1446.f, -108.f, false, 9.f);
        });
        At(21s, [this](Player*) { Climb(85312, 1.4f, 87313); });
        At(23s, [this](Player*)
        {
            if (Creature* harrison = Actor(NPC_HARRISON_CLIMB))
            {
                harrison->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
                harrison->CastSpell(harrison, SPELL_ROPE_TO_CHEST, true);
            }
            DoCastSelf(87331, true);
            Focus(NPC_CHEST_TARGET);
        });
        At(27s, [](Player* player) { player->ChangeSeat(1); });
        At(27500ms, [this](Player*)
        {
            me->CastStop();
            me->NearTeleportTo(-9197.f, -1499.f, -145.f, 0.7f);
        });
        At(28s, [this](Player*)
        {
            Focus(NPC_HARRISON_CLIMB);
            if (Creature* harrison = Actor(NPC_HARRISON_CLIMB))
            {
                // Swing out below the hand, then let go above the jump seat.
                Position const swing[] =
                {
                    { -9157.f, -1465.f, -118.f }, { -9156.f, -1472.f, -141.f },
                    { -9155.f, -1485.f, -156.f }, { -9156.f, -1497.f, -160.f },
                    { -9163.73f, -1511.16f, -156.f }
                };
                harrison->CastSpell(harrison, SPELL_ROPE_SWING, true);
                harrison->GetMotionMaster()->MoveSmoothPath(0, swing, std::size(swing), false, true, 15.f);
            }
            DoCastSelf(87340, true);
        });
        At(34s, [this](Player*)
        {
            if (Creature* harrison = Actor(NPC_HARRISON_CLIMB))
            {
                harrison->RemoveAurasDueToSpell(SPELL_ROPE_SWING);
                harrison->GetMotionMaster()->MoveJumpWithGravity({ -9175.f, -1523.f, -172.56f }, 12.f, 19.29f);
            }
            Debris(85930);
            Debris(85935);
            Debris(85936);
        });
        At(36s, [this](Player*) { Fall(NPC_NORTH_WEST_WATCHER, 87319, { 85239, 85346, 85348 }); });
        At(39s, [this](Player*)
        {
            me->NearTeleportTo(-9217.f, -1551.f, -144.f, 4.f);
            me->CastStop();
        });
        At(40s, [this](Player*) { Fall(NPC_NORTH_EAST_WATCHER, 87348, { 85937, 85938 }); });
        At(43s, [this](Player*) { Fall(NPC_SOUTH_EAST_WATCHER, 87349, { 85939, 85940, 85941 }); });
        At(46s, [this](Player*) { Fall(NPC_SOUTH_WEST_WATCHER, 87350, { 85942, 85943 }); });
        At(49s, [this](Player*)
        {
            me->NearTeleportTo(-9156.f, -1528.f, -166.f, 0.62f);
            me->CastStop();
        });
        At(50s, [this](Player*)
        {
            Focus(NPC_CLONED_IMAGE);
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
                image->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_STUN);
        });
        EndAt(53s);
    }

    void ClearActors() override
    {
        me->RemoveAllGameObjects();
        SceneCameraAI::ClearActors();
    }

    static void Complete(Player* player)
    {
        player->KilledMonsterCredit(NPC_CHEST_TARGET);
        player->NearTeleportTo(ShelteredPosition);
        player->CastSpell(player, SPELL_RATTLED, true);
    }
};

enum DoTheHonors
{
    NPC_MORNING_STAR         = 46195,
    NPC_EVENING_STAR         = 46196,
    NPC_SHOOTING_STAR        = 46197,
    NPC_NORTH_STAR           = 46198,
    NPC_OBELISK_CREDIT       = 46283,
    NPC_ORBS_CLONE           = 46287,

    GO_OBELISK_BEAM          = 206040,
    SPELL_SUMMON_ORBS_CLONE  = 86266,
    SPELL_SUMMON_ORBS_CAMERA = 86268,
    SPELL_CLONE_APPEARANCE   = 86270,
    SPELL_STAR_POWER         = 87397,
    SPELL_COLLAPSING_STAR    = 87405,
    SPELL_SIPHON_STARS       = 89317,
    SPELL_FADE_TO_BLACK      = 89321,
    SPELL_OBELISK_CAMERA     = 89322,
    SPELL_TELEPORT_PLAYER    = 89349,
    SPELL_LANDING_CAMERA     = 89351
};

// 89314 - The item spell checks proximity to the Ancient Mechanism.
class spell_uldum_orbs_of_the_stars : public AuraScript
{
    void Activate(AuraEffect const*, AuraEffectHandleModes)
    {
        if (!GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired))
            return;

        if (Player* player = GetTarget()->ToPlayer())
            if (player->IsAlive() && player->GetQuestStatus(QUEST_DO_THE_HONORS) == QUEST_STATUS_INCOMPLETE)
                StartChamberScene(player, SPELL_SUMMON_ORBS_CAMERA);
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_uldum_orbs_of_the_stars::Activate, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_uldum_orbs_camera : ChamberCameraAI
{
    npc_uldum_orbs_camera(Creature* creature) : ChamberCameraAI(creature, QUEST_DO_THE_HONORS, SPELL_CHAMBER_PHASE, Complete) { }

    void Start(Player* player) override
    {
        if (Creature* image = SpawnAtSpell(SPELL_SUMMON_ORBS_CLONE))
        {
            player->CastSpell(image, SPELL_CLONE_APPEARANCE, true);
            image->SetDisplayId(player->GetNativeDisplayId());
            image->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST_OMNI);
        }
        if (Creature* center = SpawnAtSpell(SPELL_SUMMON_STAFF_TARGET))
            center->SetDisableGravity(true);
        Focus(NPC_ORBS_CLONE);

        // Follow the sockets around the mechanism in the order in
        // which the orbs are released from the player's hands.
        struct Socket
        {
            uint32 Entry;
            Position Pos;
        };
        static Socket const sockets[] =
        {
            { NPC_MORNING_STAR,  { -9222.12f, -1585.54f, -151.63f } },
            { NPC_EVENING_STAR,  { -9221.30f, -1519.86f, -151.63f } },
            { NPC_SHOOTING_STAR, { -9300.03f, -1519.07f, -151.63f } },
            { NPC_NORTH_STAR,    { -9300.80f, -1584.73f, -151.63f } }
        };
        Milliseconds delay = 1800ms;
        for (Socket const& socket : sockets)
        {
            At(delay, [this, socket](Player*)
            {
                if (Creature* image = Actor(NPC_ORBS_CLONE))
                {
                    image->SetFacingTo(image->GetAngle(socket.Pos));
                    image->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
                    Position origin = image->GetPosition();
                    origin.m_positionZ += 1.6f;
                    if (Creature* star = Spawn(socket.Entry, origin))
                    {
                        star->SetDisableGravity(true);
                        star->SetDisplayId(31105); // Titan orb
                        star->GetMotionMaster()->MoveJumpWithGravity(socket.Pos, star->GetExactDist(socket.Pos) / 2.f, 19.29f);
                    }
                }
            });
            delay += 1200ms;
        }
        At(4s, [this](Player*)
        {
            me->GetMotionMaster()->MovePoint(0, -9196.f, -1552.f, -145.f, false, 11.f);
            Focus(NPC_STAFF_TARGET);
        });
        At(8s, [this](Player*)
        {
            if (Creature* center = Actor(NPC_STAFF_TARGET))
            {
                center->CastSpell(center, SPELL_STAR_POWER, true);
                center->CastSpell(center, SPELL_COLLAPSING_STAR, true);
                center->CastSpell(center, SPELL_SIPHON_STARS, true);
            }
        });
        At(13s, [this](Player*) { DoCastSelf(SPELL_FADE_TO_BLACK, true); });
        At(15s, [this](Player*)
        {
            me->CastStop();
            DoCastSelf(SPELL_OBELISK_CAMERA, true);
        });
        At(16s, [this](Player* player)
        {
            player->ChangeSeat(1);
            Position const top { -9261.f, -1553.f, 215.83f };
            if (GameObject* beam = me->SummonGameObject(GO_OBELISK_BEAM, top, QuaternionData(), 12))
            {
                beam->SetPrivateObjectOwner(me->GetPrivateObjectOwner());
                beam->SetVisibilityDistanceOverride(VisibilityDistanceType::Gigantic);
            }
            me->SetFacingTo(me->GetAngle(top));
        });
        At(17s, [this](Player*)
        {
            me->GetMotionMaster()->MovePoint(0, -9343.f, -1596.f, 197.f, false, 11.f);
        });
        At(23s, [this](Player*) { DoCastSelf(SPELL_FADE_TO_BLACK, true); });
        At(25s, [this](Player*) { DoCastSelf(SPELL_LANDING_CAMERA, true); });
        EndAt(26s);
    }

    void ClearActors() override
    {
        me->RemoveAllGameObjects();
        SceneCameraAI::ClearActors();
    }

    static void Complete(Player* player)
    {
        player->KilledMonsterCredit(NPC_OBELISK_CREDIT);
        player->CastSpell(player, SPELL_TELEPORT_PLAYER, true);
    }
};

// 89360 summons this copy when the player turns in Do the Honors.
struct npc_uldum_harrison_departure : PassiveAI
{
    npc_uldum_harrison_departure(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_DO_THE_HONORS) != QUEST_STATUS_REWARDED)
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        me->SetPrivateObjectOwner(player->GetGUID());
        me->SetFacingToObject(player);
        Talk(0, player);
        _scheduler.Schedule(4s, [this](TaskContext) { Talk(1); });
        _scheduler.Schedule(8s, [this](TaskContext)
        {
            Talk(2);
            me->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
        });
        _scheduler.Schedule(12s, [this](TaskContext)
        {
            Talk(3);
            me->HandleEmoteCommand(EMOTE_ONESHOT_WAVE);
        });
        _scheduler.Schedule(14s, [this](TaskContext)
        {
            me->GetMotionMaster()->MovePoint(0, -9467.f, -1467.f, 69.3f);
            me->DespawnOrUnsummon(8s);
        });
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    TaskScheduler _scheduler;
};

// A login cannot restore the private camera. The phase can outlive it,
// including while looking down on the obelisk from high above the ground.
class player_uldum_chamber : public PlayerScript
{
public:
    player_uldum_chamber() : PlayerScript("player_uldum_chamber") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (!player->HasAura(SPELL_CHAMBER_PHASE) || player->GetVehicle())
            return;

        player->RemoveAurasDueToSpell(SPELL_CHAMBER_PHASE);
        if (player->GetMapId() == 1 && player->GetExactDist2d(-9261.f, -1553.f) < 225.f &&
            player->GetQuestStatus(QUEST_BY_THE_LIGHT_OF_THE_STARS) == QUEST_STATUS_REWARDED &&
            player->GetQuestStatus(QUEST_DO_THE_HONORS) != QUEST_STATUS_REWARDED &&
            player->GetQuestStatus(QUEST_DO_THE_HONORS) != QUEST_STATUS_COMPLETE)
            player->NearTeleportTo(-9188.f, -1554.f, -172.56f, 0.f);
    }
};
}

void AddSC_uldum_chamber_of_the_stars()
{
    using namespace Uldum::Stars;
    new at_uldum_chamber_of_the_stars();
    new player_uldum_chamber();
    RegisterCreatureAI(npc_uldum_schnottz_scout);
    RegisterSpellScript(spell_uldum_aggro_protectors);
    RegisterSpellScript(spell_uldum_reveal_watchers);
    RegisterCreatureAI(npc_uldum_staff_camera);
    RegisterCreatureAI(npc_uldum_harrison_chamber);
    RegisterCreatureAI(npc_uldum_tipping_camera);
    RegisterSpellScript(spell_uldum_orbs_of_the_stars);
    RegisterCreatureAI(npc_uldum_orbs_camera);
    RegisterCreatureAI(npc_uldum_harrison_departure);
}
