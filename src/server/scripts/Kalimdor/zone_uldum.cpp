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
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "GameObjectData.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Unit.h"
#include "Vehicle.h"
#include "uldum_scene.h"

namespace Uldum
{
enum EasyMoney
{
    QUEST_EASY_MONEY               = 27003,

    SPELL_INITIALIZE_INTRO         = 86748,
    SPELL_SUMMON_CAMERA            = 86792,
    SPELL_MIRROR_IMAGE             = 86784,
    SPELL_COPY_WEAPON              = 41055,
    SPELL_COPY_OFFHAND             = 45206,
    SPELL_FADE_TO_BLACK            = 88267,
    SPELL_FADE_TO_BLACK_LONG       = 94642,
    SPELL_NETTED                   = 87097,
    SPELL_IMPRISONED               = 89318,

    NPC_ADARRAH                    = 46533,
    NPC_LADY_HUMPS                 = 46536,
    NPC_PACK_MULE                  = 46537,
    NPC_BUDDS_CAMEL                = 46538,
    NPC_BUDD                       = 46539,
    NPC_SAMIRS_CAMEL               = 46540,
    NPC_SAMIR                      = 46541,
    NPC_MACK                       = 46542,
    NPC_MACKS_CAMEL                = 46543,
    NPC_ADARRAHS_CAMEL             = 46546,
    NPC_CLONED_IMAGE               = 46554,
    NPC_HARNESS                    = 46596,
    NPC_BEAM_TARGET                = 46661,
    NPC_BEAM_TARGET_02             = 46674,
    NPC_SKARF                      = 46679,
    NPC_SULTAN_OOGAH               = 46680,
    NPC_PYGMY_AMBUSHER             = 46720,
    NPC_FINAL_PYGMY                = 46777,
    NPC_JAILER                     = 46780
};

// 86750 - Player Prep (Lady Humps)
class spell_uldum_caravan_prep : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_INITIALIZE_INTRO, SPELL_SUMMON_CAMERA, SPELL_IMPRISONED });
    }

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_EASY_MONEY) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_BAD_TARGETS;
        if (player->IsInCombat())
            return SPELL_FAILED_AFFECTING_COMBAT;
        if (player->GetVehicle() || player->HasAura(SPELL_SUMMON_CAMERA) || player->HasAura(SPELL_INITIALIZE_INTRO))
            return SPELL_FAILED_NOT_READY;
        return SPELL_CAST_OK;
    }

    void Prepare()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        player->CastSpell(player, SPELL_INITIALIZE_INTRO, true);
        player->m_Events.AddEventAtOffset([player]()
        {
            if (player->IsAlive() && !player->GetVehicle() && player->GetQuestStatus(QUEST_EASY_MONEY) == QUEST_STATUS_INCOMPLETE)
                player->CastSpell(player, SPELL_SUMMON_CAMERA, true);
        }, 1100ms);
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_uldum_caravan_prep::CheckCast);
        AfterCast.Register(&spell_uldum_caravan_prep::Prepare);
    }
};

struct npc_uldum_caravan_camera : SceneCameraAI
{
    npc_uldum_caravan_camera(Creature* creature) : SceneCameraAI(creature, QUEST_EASY_MONEY, SPELL_SUMMON_CAMERA, Complete) { }

    void Board(uint32 rider, uint32 mount, int8 seat = 0)
    {
        if (Creature* vehicle = Actor(mount))
        {
            Creature* passenger = Actor(rider);
            if (!passenger)
                passenger = Spawn(rider, *vehicle);
            if (passenger)
                passenger->EnterVehicle(vehicle, seat);
        }
    }

    void Clone(Player* player, Position const& pos)
    {
        if (Creature* image = Spawn(NPC_CLONED_IMAGE, pos))
        {
            player->AddAura(SPELL_MIRROR_IMAGE, image);
            image->CastSpell(player, SPELL_COPY_WEAPON, true);
            image->CastSpell(player, SPELL_COPY_OFFHAND, true);
        }
    }

    void Start(Player* player) override
    {
        // Times are relative to the first all-actors ping in the 15595 capture.
        for (uint32 spell : { 86751, 86752, 86753, 86754, 86755, 86756, 86757, 86758, 86942 })
            SpawnAtSpell(spell);

        Clone(player, _start);
        Board(NPC_BUDD, NPC_BUDDS_CAMEL);
        Board(NPC_SAMIR, NPC_SAMIRS_CAMEL);
        Board(NPC_MACK, NPC_MACKS_CAMEL);
        Board(46544, NPC_HARNESS);
        Board(46547, NPC_HARNESS, 2);
        Board(46548, NPC_HARNESS, 3);
        Board(46534, NPC_HARNESS, 4);
        Board(46545, NPC_HARNESS, 5);
        Focus(NPC_CLONED_IMAGE);

        At(400ms, [this](Player*) { Move(NPC_ADARRAH, { -8926.04f, -2263.39f, 9.002f }, 6.0f); });
        At(1200ms, [this](Player* player)
        {
            Speak(NPC_ADARRAH, 0, player);
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
                if (Creature* adarrah = Actor(NPC_ADARRAH))
                    image->SetFacingToObject(adarrah);
        });
        At(4800ms, [this](Player* player) { Speak(NPC_ADARRAH, 1, player); });
        At(8500ms, [this](Player*) { Move(NPC_ADARRAH, { -8936.73f, -2274.35f, 9.003f }, 7.0f); });
        At(10500ms, [this](Player*) { Board(NPC_ADARRAH, NPC_ADARRAHS_CAMEL); });
        At(11s, [this](Player*)
        {
            me->GetMotionMaster()->MoveAlongSplineChain(0, 1, true);
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
            {
                image->SetFacingTo(3.944444f);
                image->HandleEmoteCommand(EMOTE_ONESHOT_QUESTION);
            }
        });
        At(17s, [this](Player*) { Move(NPC_CLONED_IMAGE, { -8922.09f, -2270.60f, 9.002f }, 2.5f); });
        At(25500ms, [this](Player*) { Move(NPC_CLONED_IMAGE, { -8929.25f, -2269.74f, 9.002f }, 6.0f); });
        At(27s, [this](Player*) { Board(NPC_CLONED_IMAGE, NPC_HARNESS, 1); });
        At(30400ms, [this](Player* player) { Speak(NPC_BUDD, 0, player); });

        struct CaravanPath
        {
            uint32 Entry;
            Milliseconds Departure;
            Position First;
            Position Second;
            Position AmbushStart;
            Position AmbushEnd;
        };

        static CaravanPath const paths[] =
        {
            { NPC_ADARRAHS_CAMEL, 10600ms, { -8931.88f, -2249.08f, 9.0f }, { -8942.33f, -2190.52f, 9.0f }, { -8971, -1727, 94.45f, 1.57f }, { -8976.28f, -1612.19f, 94.58f } },
            { NPC_MACKS_CAMEL,    13400ms, { -8919.02f, -2248.40f, 9.0f }, { -8935.07f, -2190.94f, 9.0f }, { -8956, -1735, 94.45f, 1.57f }, { -8956.64f, -1614.71f, 94.58f } },
            { NPC_SAMIRS_CAMEL,   13400ms, { -8923.14f, -2255.77f, 9.0f }, { -8930.85f, -2208.77f, 9.5f }, { -8958, -1744, 94.45f, 1.57f }, { -8956.91f, -1622.85f, 94.58f } },
            { NPC_PACK_MULE,      13400ms, { -8922.56f, -2250.76f, 9.0f }, { -8934.89f, -2199.31f, 9.0f }, { -8960, -1728, 94.45f, 1.57f }, { -8960.71f, -1616.34f, 94.58f } },
            { NPC_LADY_HUMPS,     13400ms, { -8931.92f, -2234.18f, 9.0f }, { -8947.44f, -2170.03f, 9.0f }, { -8965, -1720, 94.45f, 1.57f }, { -8967.16f, -1607.32f, 94.58f } },
            { NPC_HARNESS,        17000ms, { -8935.14f, -2234.49f, 9.0f }, { -8939.94f, -2211.02f, 9.0f }, { -8965, -1735, 94.45f, 1.57f }, { -8966.66f, -1627.04f, 94.58f } },
            { NPC_BUDDS_CAMEL,    21900ms, { -8933.07f, -2249.24f, 9.0f }, { -8937.89f, -2211.88f, 9.0f }, { -8968, -1746, 94.45f, 1.57f }, { -8967.31f, -1641.22f, 94.58f } }
        };

        for (CaravanPath const& path : paths)
        {
            At(path.Departure, [this, path](Player*) { Move(path.Entry, path.First, 3.0f); });
            At(path.Departure + 12s, [this, path](Player*) { Move(path.Entry, path.Second, 3.0f); });
            At(47s, [this, path](Player*)
            {
                if (Creature* actor = Actor(path.Entry))
                {
                    actor->StopMoving();
                    actor->NearTeleportTo(path.AmbushStart);
                }
            });
            At(55s, [this, path](Player*) { Move(path.Entry, path.AmbushEnd, 4.1f); });
        }

        At(34s, [this](Player*)
        {
            Focus(NPC_BEAM_TARGET);
            if (Creature* beam = Actor(NPC_BEAM_TARGET))
                beam->GetMotionMaster()->MoveAlongSplineChain(0, 1, false);
            me->GetMotionMaster()->MoveAlongSplineChain(0, 2, true);
        });
        At(42500ms, [this](Player*)
        {
            me->GetMap()->LoadGrid(-8958.f, -1658.f);
            DoCastSelf(SPELL_FADE_TO_BLACK, true);
        });
        At(43500ms, [this](Player* player)
        {
            me->CastStop();
            player->ChangeSeat(1);
            me->NearTeleportTo(-8892.82f, -1759.05f, 270.f, 1.44862f);
            SpawnAtSpell(86964);
        });
        At(47500ms, [this](Player* player)
        {
            player->ChangeSeat(2);
            Focus(NPC_BEAM_TARGET_02);
            me->GetMotionMaster()->MoveAlongSplineChain(0, 3, false);
            if (Creature* beam = Actor(NPC_BEAM_TARGET_02))
                beam->GetMotionMaster()->MoveAlongSplineChain(0, 1, false);
        });
        At(59400ms, [this](Player*)
        {
            Focus(NPC_CLONED_IMAGE);
            me->GetMotionMaster()->MoveAlongSplineChain(0, 4, false);
        });
        Ambush();
    }

    void Ambush()
    {
        At(76s, [this](Player*)
        {
            SpawnAtSpell(87012);
            Board(NPC_SULTAN_OOGAH, NPC_SKARF);
        });
        At(78s, [this](Player* player)
        {
            player->ChangeSeat(3);
            Focus(NPC_SKARF);
            Speak(NPC_SULTAN_OOGAH, 0, player);
        });
        At(79700ms, [this](Player*)
        {
            if (Creature* skarf = Actor(NPC_SKARF))
            {
                skarf->PlayDirectSound(22585);
                skarf->GetMotionMaster()->MoveJump({ -9005.86f, -1657.31f, 107.515f }, 20.f, 15.f);
            }
            for (uint32 spell : { 87036, 87037, 87039, 87040, 87041, 87042, 87044, 87045, 87046, 87047, 87049, 87050, 87051, 87078, 87079 })
                if (Creature* actor = SpawnAtSpell(spell))
                {
                    Position dest = actor->GetPosition();
                    dest.m_positionX = (dest.GetPositionX() + 3 * -8965.f) / 4;
                    dest.m_positionY = (dest.GetPositionY() + 3 * -1627.f) / 4;
                    dest.m_positionZ = 94.58f;
                    actor->GetMotionMaster()->MovePoint(0, dest);
                }
        });
        At(84s, [this](Player*)
        {
            Focus(NPC_CLONED_IMAGE);
            for (uint32 camel : { NPC_MACKS_CAMEL, NPC_SAMIRS_CAMEL, NPC_ADARRAHS_CAMEL })
                if (Creature* actor = Actor(camel))
                    if (Vehicle* vehicle = actor->GetVehicleKit())
                        vehicle->RemoveAllPassengers();

            Move(NPC_MACKS_CAMEL, { -8907.16f, -1644.48f, 96.05f }, 7.f);
            Move(NPC_SAMIRS_CAMEL, { -8889.91f, -1617.43f, 97.52f }, 7.f);
            Move(NPC_ADARRAHS_CAMEL, { -9044.94f, -1613.99f, 94.55f }, 7.f);
            Move(NPC_LADY_HUMPS, { -9030.65f, -1549.04f, 94.58f }, 7.f);
            Move(NPC_PACK_MULE, { -8953.83f, -1501.06f, 94.58f }, 7.f);
        });
        At(86s, [this](Player*)
        {
            for (uint32 entry : { NPC_ADARRAH, NPC_BUDD, NPC_MACK, NPC_SAMIR })
                if (Creature* actor = Actor(entry))
                {
                    actor->ExitVehicle();
                    actor->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_COWER);
                }

            if (Creature* image = Actor(NPC_CLONED_IMAGE))
            {
                image->ExitVehicle();
                image->HandleEmoteCommand(EMOTE_ONESHOT_RUDE);
            }
        });
        At(90s, [this](Player* player)
        {
            player->ChangeSeat(2);
            me->GetMotionMaster()->MoveAlongSplineChain(0, 5, false);
        });
        At(94s, [this](Player*)
        {
            for (uint32 entry : { NPC_ADARRAH, NPC_BUDD, NPC_MACK, NPC_SAMIR, NPC_CLONED_IMAGE })
                if (Creature* actor = Actor(entry))
                    actor->CastSpell(actor, SPELL_NETTED, true);
        });
        At(102s, [this](Player* player) { Speak(NPC_PYGMY_AMBUSHER, 0, player); });
        At(111s, [this](Player*)
        {
            me->GetMap()->LoadGrid(-10995.f, -1258.f);
            DoCastSelf(SPELL_FADE_TO_BLACK_LONG, true);
        });
        At(114500ms, [this](Player* player)
        {
            ClearActors();
            me->NearTeleportTo(-11027.4f, -1288.01f, 23.3145f, 1.44862f);
            Clone(player, { -10994.9f, -1255.9f, 13.24f, 1.57f });
            for (uint32 spell : { 87120, 87121, 87123, 87124, 87128, 87129, 87130, 87131, 87150, 87157 })
                SpawnAtSpell(spell);
            Spawn(46774, { -11002.9f, -1248.02f, 13.3259f, 4.66f });
            Spawn(NPC_JAILER, { -11006.8f, -1265.6f, 13.3259f, 1.57f });
            Focus(NPC_JAILER);
            me->GetMotionMaster()->MovePoint(0, -11001.f, -1265.f, 16.f, false, 3.f);
        });
        At(120s, [this](Player* player) { Speak(NPC_FINAL_PYGMY, 0, player); });
        At(124s, [this](Player*) { Focus(NPC_CLONED_IMAGE); });
        EndAt(128s);
    }

    static void Complete(Player* player)
    {
        // The client spell combines Adarrah credit and the cage destination.
        player->CastSpell(player, SPELL_IMPRISONED, true);
    }

private:
    Position const _start = { -8926.f, -2266.5f, 9.002f, 3.94f };
};

class player_uldum_caravan : public PlayerScript
{
public:
    player_uldum_caravan() : PlayerScript("player_uldum_caravan") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // The camera cannot survive a disconnect. Its ten-minute disguise
        // can, and the saved location may be hundreds of yards in the air.
        if (!player->HasAura(SPELL_SUMMON_CAMERA) || player->GetVehicle())
            return;

        player->RemoveAurasDueToSpell(SPELL_SUMMON_CAMERA);
        if (player->GetMapId() == 1 && player->GetQuestStatus(QUEST_EASY_MONEY) == QUEST_STATUS_INCOMPLETE)
            player->NearTeleportTo(-8926.f, -2266.5f, 9.002f, 3.94f);
    }
};

// Gobbles! Quest
enum SummonSchnottz
{
    NPC_SCHNOTTZ                  = 47159,
    SPELL_SUMMON_SCHNOTTZ_00      = 88108,
    SPELL_SUMMON_VEVAH            = 88109,
    SPELL_PHASE_PLAYER            = 88111
};

// 88107 - Gobbles Initialize
class spell_gobbles_initialize : public SpellScript
{
    void HandleScript(SpellEffIndex /*eff*/)
    {
        if (Player* player = GetHitUnit()->ToPlayer())
        {
            // Does not work correctly if done in db
            player->CastSpell(player, SPELL_SUMMON_SCHNOTTZ_00);
            player->CastSpell(player, SPELL_SUMMON_VEVAH);
            player->CastSpell(player, SPELL_PHASE_PLAYER);
        }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gobbles_initialize::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 88108 - Summon Schnottz
class spell_summon_schnottz : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        if (Creature * Schnottz = GetCaster()->FindNearestCreature(NPC_SCHNOTTZ, 10.0f, true))
            dest.Relocate(Schnottz->GetPosition());
    }

    void Register() override
    {
        OnDestinationTargetSelect.Register(&spell_summon_schnottz::SetDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

static constexpr uint32 NPC_VENOMBLOOD_SCORPID = 45859;
static constexpr uint32 NPC_DRAINED_VENOMBLOOD_SCORPID = 47750;

// 88882 - Draining Venom
class spell_uldum_draining_venom : public SpellScript
{
    SpellCastResult CheckCast()
    {
        Unit* target = GetExplTargetUnit();
        if (!target || target == GetCaster() || target->GetEntry() != NPC_VENOMBLOOD_SCORPID)
            return SpellCastResult::SPELL_FAILED_BAD_TARGETS;

        if (target->IsAlive())
            return SPELL_FAILED_TARGET_NOT_DEAD;

        return SPELL_CAST_OK;
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        if (Creature* creature = GetHitCreature())
            creature->UpdateEntry(NPC_DRAINED_VENOMBLOOD_SCORPID, nullptr, false);
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_uldum_draining_venom::CheckCast);
        OnEffectHitTarget.Register(&spell_uldum_draining_venom::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

enum ThievingLittlePluckers
{
    QUEST_THIEVING_LITTLE_PLUCKERS = 28250,
    NPC_PYGMY_OAF                  = 48040,
    NPC_PYGMY_SCOUT                = 48041,
    NPC_PYGMY_THIEF                = 48043,
    NPC_PLUCKER_CREDIT             = 48105,
    SPELL_OAF_KNOCKBACK            = 89432,
    SPELL_SCOUT_KNOCKBACK          = 89433,
    SPELL_THIEF_KNOCKBACK          = 89434
};

// Installing both riders on spawn schedules two overlapping Ride Vehicle
// casts on the scout. Wait until it is seated before adding the thief.
class vehicle_uldum_pygmy_oaf : public VehicleScript
{
public:
    vehicle_uldum_pygmy_oaf() : VehicleScript("vehicle_uldum_pygmy_oaf") { }

    void OnInstallAccessory(Vehicle*, Creature* accessory) override
    {
        if (accessory->GetEntry() == NPC_PYGMY_SCOUT)
            if (Vehicle* scout = accessory->GetVehicleKit())
                scout->InstallAccessory(NPC_PYGMY_THIEF, 0, true, TEMPSUMMON_MANUAL_DESPAWN, 0);
    }
};

// 89445 - Mallet! This is the impact, 300 ms after swinging the hammer.
// Dismount top to bottom. Killing the base first kills the accessories with
// it before they can receive their individual knockbacks or give credit.
class spell_uldum_tahret_mallet : public SpellScript
{
    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_OAF_KNOCKBACK, SPELL_SCOUT_KNOCKBACK, SPELL_THIEF_KNOCKBACK });
    }

    void Smash(Player* player, Creature* pygmy)
    {
        if (!pygmy->IsAlive())
            return;

        uint32 spell;
        switch (pygmy->GetEntry())
        {
            case NPC_PYGMY_OAF:
                spell = SPELL_OAF_KNOCKBACK;
                break;
            case NPC_PYGMY_SCOUT:
                spell = SPELL_SCOUT_KNOCKBACK;
                break;
            case NPC_PYGMY_THIEF:
                spell = SPELL_THIEF_KNOCKBACK;
                break;
            default:
                return;
        }

        if (Vehicle* vehicle = pygmy->GetVehicleKit())
        {
            if (Unit* rider = vehicle->GetPassenger(0))
                if (Creature* passenger = rider->ToCreature())
                    Smash(player, passenger);
            // Vehicle kits normally suppress knockbacks.
            pygmy->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK_DEST, false);
        }

        pygmy->ExitVehicle();
        pygmy->CastSpell(pygmy, spell, true);
        if (!pygmy->IsAlive())
            player->RewardPlayerAndGroupAtEvent(NPC_PLUCKER_CREDIT, player);
        else if (pygmy->GetVehicleKit())
            pygmy->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK_DEST, true);
    }

    void HandleHit()
    {
        if (Player* player = GetCaster()->ToPlayer())
            if (player->GetQuestStatus(QUEST_THIEVING_LITTLE_PLUCKERS) == QUEST_STATUS_INCOMPLETE)
                if (Creature* pygmy = GetHitCreature())
                    Smash(player, pygmy);
    }

    void Register() override { OnHit.Register(&spell_uldum_tahret_mallet::HandleHit); }
};

enum UnderTheChokingSands
{
    SPELL_SAND_BURST            = 85377,
    SPELL_CHOKING_SANDS_VISUAL  = 85704,
    SAY_RESCUED                 = 0
};

// 85372 - Rescue Survivor
class spell_uldum_rescue_survivor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SAND_BURST, SPELL_CHOKING_SANDS_VISUAL });
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        Player* caster = GetCaster()->ToPlayer();
        Creature* creature = GetHitCreature();
        // Several players can start the two-second cast at the same time.
        if (!caster || !creature || !creature->HasAura(SPELL_CHOKING_SANDS_VISUAL))
            return;

        creature->RemoveAurasDueToSpell(SPELL_CHOKING_SANDS_VISUAL);
        caster->RewardPlayerAndGroupAtEvent(creature->GetEntry(), creature);
        creature->CastSpell(nullptr, SPELL_SAND_BURST);
        creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);

        if (Vehicle* vehicle = creature->GetVehicle())
            if (vehicle->GetBase()->IsCreature())
                vehicle->GetBase()->ToCreature()->DespawnOrUnsummon(5s);

        // All of this here should be a native vehicle functionality. So we have to move this to the vehicle class in the near future.
        {
            creature->ExitVehicle();
            creature->SetDisableGravity(false);
            creature->SetAnimationTier(AnimationTier::Ground, false);
            creature->DespawnOrUnsummon(30s);

            Position dest = creature->GetPosition();
            dest.m_positionZ = creature->GetMapHeight(dest.GetPositionX(), dest.GetPositionY(), creature->GetPositionZ() + 5.f);
            creature->MovePositionToFirstCollision(dest, 1.f, Position::NormalizeOrientation(creature->GetRelativeAngle(caster) + float(M_PI)));

            Movement::MoveSplineInit init(creature);
            init.SetFall();
            init.MoveTo(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), false);
            init.Launch();
        }

        ObjectGuid casterGuid = caster->GetGUID();
        creature->m_Events.AddEventAtOffset([creature, casterGuid]()
        {
            if (Unit* caster = ObjectAccessor::GetUnit(*creature, casterGuid))
            {
                if (CreatureAI* ai = creature->AI())
                    ai->Talk(SAY_RESCUED, caster);
            }
        }, 4s);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_rescue_survivor::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Do the World a Favor and Just a Fancy Cockroach use 100-yard
// quest launches. Offer these only to the party that tapped the kill.
class spell_uldum_launch_kill_quest : public SpellScript
{
    void Filter(std::list<WorldObject*>& targets)
    {
        Creature* creature = GetCaster()->ToCreature();
        targets.remove_if([creature](WorldObject* obj)
        {
            Player* player = obj->ToPlayer();
            return !creature || !player || !creature->isTappedBy(player);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_uldum_launch_kill_quest::Filter, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};
}

void AddSC_uldum()
{
    using namespace Uldum;
    new player_uldum_caravan();
    RegisterCreatureAI(npc_uldum_caravan_camera);
    RegisterSpellScript(spell_uldum_caravan_prep);
    RegisterSpellScript(spell_gobbles_initialize);
    RegisterSpellScript(spell_summon_schnottz);
    RegisterSpellScript(spell_uldum_draining_venom);
    new vehicle_uldum_pygmy_oaf();
    RegisterSpellScript(spell_uldum_tahret_mallet);
    RegisterSpellScript(spell_uldum_rescue_survivor);
    RegisterSpellScript(spell_uldum_launch_kill_quest);
}
