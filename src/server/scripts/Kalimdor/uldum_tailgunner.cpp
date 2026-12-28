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
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "uldum_scene.h"

namespace Uldum::Tailgunner
{
enum Airstrip
{
    QUEST_TAILGUNNER             = 27905,
    NPC_CLONED_IMAGE             = 47049,
    NPC_HARRISON                 = 47050,
    NPC_BURLY_SEA_TROOPER        = 47051,
    NPC_UNCONSCIOUS_TROOPER      = 47052,
    NPC_SCHNOTTZ_BOMBER          = 47054,
    NPC_AIR_OFFICER              = 47074,
    NPC_FIRST_TROOPER            = 47075,
    NPC_SECOND_TROOPER           = 47083,
    NPC_TAILGUN_DISPLAY          = 47089,
    NPC_BOMBER_DISPLAY           = 47092,
    NPC_TAILGUN                  = 47102,
    NPC_SCHNOTTZ_FIGHTER         = 47562,

    SPELL_SUMMON_HARRISON        = 87673,
    SPELL_SUMMON_BURLY_TROOPER   = 87675,
    SPELL_SUMMON_WRENCH_TROOPER  = 87681,
    SPELL_SUMMON_CAMERA          = 87684,
    SPELL_PHASE_PLAYER           = 87688,
    SPELL_SUMMON_OFFICER         = 87730,
    SPELL_SUMMON_FIRST_TROOPER   = 87738,
    SPELL_SUMMON_SECOND_TROOPER  = 87744,
    SPELL_HOMING_MISSILE         = 88650,
    SPELL_ANTI_AIR_ROCKET        = 88669,
    SPELL_FIERY_EXPLOSION        = 87822,
    SPELL_SUMMON_FIGHTER         = 88706,
    SPELL_FADE_TO_BLACK          = 89404,
    SPELL_KILL_CREDIT            = 89407
};

static Position const AirfieldPosition { -10388.6f, -277.485f, 336.597f, 5.16788f };
static Position const LandingPosition { -9753.f, -978.f, 106.8f, 0.8f };

// 87664 - Also used when resuming an interrupted escape at the airfield.
class spell_uldum_tailgunner_initialize : public SpellScript
{
    void Start(SpellEffIndex /*index*/)
    {
        Player* player = GetHitPlayer();
        if (!player || player->GetQuestStatus(QUEST_TAILGUNNER) != QUEST_STATUS_INCOMPLETE ||
            player->GetVehicle() || player->HasAura(SPELL_PHASE_PLAYER) || !player->IsAlive())
            return;

        // Only the phase is needed here. The other effect summons the
        // runway marker, whose position is the last point of the taxi.
        if (player->AddAura(SPELL_PHASE_PLAYER, player))
            if (player->CastSpell(player, SPELL_SUMMON_CAMERA, true) != SPELL_CAST_OK)
                player->RemoveAurasDueToSpell(SPELL_PHASE_PLAYER);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_tailgunner_initialize::Start, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class player_uldum_tailgunner : public PlayerScript
{
public:
    player_uldum_tailgunner() : PlayerScript("player_uldum_tailgunner") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->GetVehicle() || !player->HasAura(SPELL_PHASE_PLAYER))
            return;

        // Neither the gun nor its carrier can be restored after a logout.
        player->RemoveAurasDueToSpell(SPELL_PHASE_PLAYER);
        if (player->GetMapId() == 1)
            player->NearTeleportTo(player->GetQuestStatus(QUEST_TAILGUNNER) == QUEST_STATUS_COMPLETE ? LandingPosition : AirfieldPosition);
    }
};

static Position const TaxiPath[] =
{
    { -10384.f, -282.f, 337.15f },
    { -10391.f, -260.f, 337.25f },
    { -10416.f, -252.f, 337.3f },
    { -10452.f, -253.f, 337.4f },
    { -10487.f, -258.f, 338.2f },
    { -10512.f, -267.f, 339.8f },
    { -10533.f, -282.f, 339.8f },
    { -10544.f, -324.f, 339.8f },
    { -10543.8f, -373.205f, 340.f }
};

static Position const EscapePath[] =
{
    { -10545.f, -430.f, 345.f },
    { -10562.f, -498.f, 363.f },
    { -10631.f, -545.f, 368.f },
    { -10721.f, -551.f, 357.f },
    { -10835.f, -511.f, 332.f },
    { -10880.f, -402.f, 302.f },
    { -10851.f, -286.f, 275.f },
    { -10765.f, -240.f, 261.f },
    { -10717.f, -267.f, 255.f },
    { -10710.f, -350.f, 249.f },
    { -10740.f, -414.f, 249.f },
    { -10720.f, -453.f, 264.f },
    { -10668.f, -460.f, 272.f },
    { -10614.f, -460.f, 272.f },
    { -10582.f, -460.f, 272.f },
    { -10548.f, -459.f, 267.f },
    { -10517.f, -458.f, 257.f },
    { -10481.f, -455.f, 251.f },
    { -10465.f, -433.f, 247.f },
    { -10463.f, -404.f, 248.f },
    { -10472.f, -375.f, 248.f },
    { -10457.f, -340.f, 252.f },
    { -10405.f, -311.f, 251.f },
    { -10359.f, -316.f, 252.f },
    { -10334.f, -317.f, 254.f },
    { -10304.f, -320.f, 261.f },
    { -10277.f, -321.f, 272.f },
    { -10248.f, -321.f, 274.f },
    { -10206.f, -322.f, 274.f },
    { -10118.f, -359.f, 271.f },
    { -10076.f, -440.f, 253.f },
    { -10085.f, -544.f, 223.f },
    { -10026.f, -700.f, 192.f },
    { -9944.f, -774.f, 179.f },
    { -9930.f, -927.f, 156.f },
    { -9873.f, -1037.f, 145.f },
    { -9828.f, -1044.f, 133.f },
    { -9797.f, -1021.f, 121.f },
    { -9769.f, -993.f, 112.f },
    { -9753.f, -978.f, 107.3f }
};

enum Takeoff
{
    SPELL_MIRROR_IMAGE         = 87671,
    SPELL_BRAWLER_EXPLOSION    = 87705,
    SPELL_BRAWLER_PARTS_1      = 87706,
    SPELL_BRAWLER_PARTS_2      = 87708,
    SPELL_BRAWLER_PARTS_3      = 87711,
    SPELL_FEIGN_DEATH          = 29266,
    ITEM_WRENCH                = 31824,
    SEAT_PILOT                 = 0,
    SEAT_COPILOT               = 1,
    SEAT_TAILGUN               = 2,
    POINT_TAXI                 = 1,
    POINT_LANDING              = 2
};

static Position const ParkedPosition { -10384.f, -302.073f, 337.15f, 1.5708f };

struct npc_uldum_tailgunner_camera : SceneCameraAI
{
    npc_uldum_tailgunner_camera(Creature* creature) : SceneCameraAI(creature, QUEST_TAILGUNNER, SPELL_PHASE_PLAYER, TakeOff) { }

    void Start(Player* player) override
    {
        Position start = AirfieldPosition;
        start.m_positionX += 4.f;
        if (Creature* image = Spawn(NPC_CLONED_IMAGE, start))
        {
            player->CastSpell(image, SPELL_MIRROR_IMAGE, true);
            image->SetDisplayId(player->GetNativeDisplayId());
        }

        Creature* jones = SpawnAtSpell(SPELL_SUMMON_HARRISON);
        Creature* burly = SpawnAtSpell(SPELL_SUMMON_BURLY_TROOPER);
        if (jones && burly)
        {
            jones->SetFacingToObject(burly);
            burly->SetFacingToObject(jones);
            jones->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY_UNARMED);
            burly->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
        }
        if (Creature* trooper = SpawnAtSpell(SPELL_SUMMON_WRENCH_TROOPER))
        {
            trooper->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID, ITEM_WRENCH);
            trooper->CastSpell(trooper, SPELL_FEIGN_DEATH, true);
        }
        if (Creature* bomber = Spawn(NPC_BOMBER_DISPLAY, ParkedPosition))
        {
            bomber->SetDisableGravity(true);
            if (Creature* gun = Spawn(NPC_TAILGUN_DISPLAY, ParkedPosition))
                gun->EnterVehicle(bomber, SEAT_TAILGUN);
        }
        Focus(NPC_CLONED_IMAGE);
        Move(NPC_CLONED_IMAGE, { -10388.8f, -275.f, 336.6f }, 5.f);

        At(1100ms, [this](Player*)
        {
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
                image->HandleEmoteCommand(EMOTE_ONESHOT_KNEEL);
            if (Creature* trooper = Actor(NPC_UNCONSCIOUS_TROOPER))
                trooper->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID, 0);
            if (Creature* harrison = Actor(NPC_HARRISON))
                harrison->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
        });
        At(2s, [this](Player*)
        {
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
            {
                image->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID, ITEM_WRENCH);
                image->SetSheath(SHEATH_STATE_MELEE);
            }
            Move(NPC_CLONED_IMAGE, { -10389.f, -282.f, 336.6f }, 7.f);
            Focus(NPC_BURLY_SEA_TROOPER);
        });
        At(3200ms, [this](Player*)
        {
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
                image->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
            if (Creature* trooper = Actor(NPC_BURLY_SEA_TROOPER))
            {
                trooper->HandleEmoteCommand(EMOTE_ONESHOT_WOUND_CRITICAL);
                trooper->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_STUN);
            }
        });
        At(3900ms, [this](Player* player)
        {
            Speak(NPC_HARRISON, 0, player);
            if (Creature* harrison = Actor(NPC_HARRISON))
                harrison->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
                image->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID, 0);
            Move(NPC_HARRISON, { -10381.f, -299.f, 336.6f }, 8.f);
            Move(NPC_CLONED_IMAGE, { -10387.f, -300.f, 336.6f }, 8.f);
            me->GetMotionMaster()->MovePoint(0, -10366.f, -286.f, 342.f, false, 7.f);
            Focus(NPC_BOMBER_DISPLAY);
        });
        At(6500ms, [this](Player*)
        {
            for (uint32 entry : { NPC_HARRISON, NPC_CLONED_IMAGE })
                if (Creature* actor = Actor(entry))
                    actor->GetMotionMaster()->MoveJump({ -10384.f, -302.f, 340.f }, 5.f, 11.f);
        });
        At(7800ms, [this](Player*)
        {
            if (Creature* bomber = Actor(NPC_BOMBER_DISPLAY))
            {
                if (Creature* pilot = Actor(NPC_HARRISON))
                    pilot->EnterVehicle(bomber, SEAT_PILOT);
                if (Creature* image = Actor(NPC_CLONED_IMAGE))
                    image->EnterVehicle(bomber, SEAT_COPILOT);
            }
            if (Creature* burly = Actor(NPC_BURLY_SEA_TROOPER))
                burly->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
        });
        At(9s, [this](Player*)
        {
            if (Creature* bomber = Actor(NPC_BOMBER_DISPLAY))
                bomber->GetMotionMaster()->MoveSmoothPath(POINT_TAXI, TaxiPath, std::size(TaxiPath), false, true, 18.f);
        });
        At(9800ms, [this](Player*)
        {
            if (Creature* trooper = Actor(NPC_BURLY_SEA_TROOPER))
            {
                for (uint32 spell : { SPELL_BRAWLER_EXPLOSION, SPELL_BRAWLER_PARTS_1, SPELL_BRAWLER_PARTS_2, SPELL_BRAWLER_PARTS_3 })
                    trooper->CastSpell(trooper, spell, true);
                trooper->DespawnOrUnsummon(100ms);
            }
        });
        At(11s, [this](Player* player)
        {
            player->ChangeSeat(1);
            me->GetMotionMaster()->MovePoint(0, -10451.f, -230.f, 347.f, false, 20.f);
        });
        At(15s, [this](Player*)
        {
            SpawnAtSpell(SPELL_SUMMON_OFFICER);
            SpawnAtSpell(SPELL_SUMMON_FIRST_TROOPER);
            SpawnAtSpell(SPELL_SUMMON_SECOND_TROOPER);
            for (uint32 entry : { NPC_FIRST_TROOPER, NPC_SECOND_TROOPER })
                if (Creature* trooper = Actor(entry))
                    trooper->SetFacingToObject(me);
        });
        At(16s, [this](Player* player)
        {
            Focus(NPC_AIR_OFFICER);
            Speak(NPC_AIR_OFFICER, 0, player);
            if (Creature* officer = Actor(NPC_AIR_OFFICER))
                officer->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
            Move(NPC_FIRST_TROOPER, { -10520.f, -250.f, 339.1f }, 8.f);
            Move(NPC_SECOND_TROOPER, { -10532.f, -237.f, 339.1f }, 8.f);
            me->GetMotionMaster()->MovePoint(0, -10512.f, -244.f, 343.f, false, 25.f);
        });
        At(19300ms, [this](Player* player)
        {
            player->ChangeSeat(2);
            Focus(NPC_BOMBER_DISPLAY);
            me->GetMotionMaster()->MovePoint(0, -10524.f, -342.f, 351.f, false, 21.f);
        });
        At(24s, [](Player* player) { player->CastSpell(player, SPELL_FADE_TO_BLACK, true); });
        EndAt(25s);
    }

    static void TakeOff(Player* player)
    {
        if (player->GetQuestStatus(QUEST_TAILGUNNER) != QUEST_STATUS_INCOMPLETE)
            return;

        player->AddAura(SPELL_PHASE_PLAYER, player);
        Position runway = TaxiPath[std::size(TaxiPath) - 1];
        runway.SetOrientation(4.69f);
        // Skipping at the brawl can leave the passenger outside the
        // runway grid. Wait for the teleport before boarding the turret.
        if (player->GetExactDist(runway) > 60.f)
            player->NearTeleportTo(runway);
        if (!player->SummonCreature(NPC_SCHNOTTZ_BOMBER, runway, TEMPSUMMON_TIMED_DESPAWN, 3min, 0, player->GetGUID()))
        {
            player->RemoveAurasDueToSpell(SPELL_PHASE_PLAYER);
            player->NearTeleportTo(AirfieldPosition);
        }
    }
};

// The player controls the turret, which is itself a passenger. Keeping
// the route on the bomber lets the gun turn without steering the plane.
struct npc_uldum_tailgun : PassiveAI
{
    npc_uldum_tailgun(Creature* creature) : PassiveAI(creature) { }

    bool GetPassengerSavePosition(Player const* passenger, Position& position) const override
    {
        if (passenger->GetGUID() != me->GetPrivateObjectOwner())
            return false;

        position = passenger->GetQuestStatus(QUEST_TAILGUNNER) == QUEST_STATUS_COMPLETE ? LandingPosition : AirfieldPosition;
        return true;
    }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        // Anti-Air Homing Missile uses 50 energy per shot.
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
        me->SetFullPower(POWER_ENERGY);
        me->UpdatePowerRegeneration(POWER_ENERGY);
    }

    void OnCharmed(bool /*isNew*/) override { }
};

struct npc_uldum_schnottz_fighter : PassiveAI
{
    npc_uldum_schnottz_fighter(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (summoner->GetEntry() == NPC_SCHNOTTZ_BOMBER)
            _scheduler.Schedule(2s, 4s, [this](TaskContext context)
            {
                if (Unit* bomber = me->ToTempSummon()->GetSummoner())
                    if (me->IsWithinDistInMap(bomber, 100.f))
                        me->CastSpell(bomber->GetPosition(), SPELL_ANTI_AIR_ROCKET, true);
                context.Repeat(4s, 6s);
            });
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_FIERY_EXPLOSION, true);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

struct npc_uldum_escape_bomber : PassiveAI
{
    npc_uldum_escape_bomber(Creature* creature) : PassiveAI(creature), _summons(me) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || !me->GetVehicleKit() || player->GetQuestStatus(QUEST_TAILGUNNER) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        _owner = player->GetGUID();
        me->setActive(true);
        me->SetDisableGravity(true);
        if (Creature* pilot = Spawn(NPC_HARRISON, me->GetPosition()))
            pilot->EnterVehicle(me, SEAT_PILOT);
        if (Creature* turret = Spawn(NPC_TAILGUN, me->GetPosition()))
        {
            _turret = turret->GetGUID();
            turret->EnterVehicle(me, SEAT_TAILGUN);
        }
    }

    void Fly()
    {
        _flying = true;
        me->GetMotionMaster()->MoveSmoothPath(POINT_LANDING, EscapePath, std::size(EscapePath), false, true, 30.f);
        // Launch in pairs. The same splines take the pursuers through
        // both openings in the obelisk without cutting through the walls.
        _scheduler.Schedule(1s, [this](TaskContext) { Pursue(0); });
        _scheduler.Schedule(28s, [this](TaskContext) { Pursue(8); });
        _scheduler.Schedule(58s, [this](TaskContext) { Pursue(29); });
    }

    Creature* Spawn(uint32 entry, Position const& pos)
    {
        if (Creature* creature = me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 3min, 0, _owner))
        {
            creature->SetDisableGravity(true);
            creature->SetReactState(REACT_PASSIVE);
            return creature;
        }
        return nullptr;
    }

    void Pursue(std::size_t first)
    {
        Position start;
        if (first)
            start = EscapePath[first - 1];
        else
        {
            SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(SPELL_SUMMON_FIGHTER, EFFECT_0);
            if (!dest)
                return;
            start.Relocate(dest->target_X, dest->target_Y, dest->target_Z);
        }

        for (float side : { -4.f, 4.f })
        {
            Position origin = start;
            origin.m_positionX += side;
            if (Creature* fighter = Spawn(NPC_SCHNOTTZ_FIGHTER, origin))
            {
                std::vector<Position> path(std::begin(EscapePath) + first, std::end(EscapePath));
                for (Position& point : path)
                {
                    point.m_positionX += side;
                    point.m_positionZ += side > 0 ? 2.f : -2.f;
                }
                fighter->GetMotionMaster()->MoveSmoothPath(0, path.data(), path.size(), false, true, 30.f);
                fighter->DespawnOrUnsummon(26s);
            }
        }
    }

    void JustSummoned(Creature* summon) override { _summons.Summon(summon); }
    void SummonedCreatureDespawn(Creature* summon) override { _summons.Despawn(summon); }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == EFFECT_MOTION_TYPE && point == POINT_LANDING)
            _arrived = true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || player->GetSession()->PlayerLogout() || !player->IsAlive() ||
            player->GetQuestStatus(QUEST_TAILGUNNER) != QUEST_STATUS_INCOMPLETE || !player->HasAura(SPELL_PHASE_PLAYER))
        {
            EndFlight(player, false);
            return;
        }

        if (!_flying)
        {
            _boardingTime += Milliseconds(diff);
            Creature* turret = ObjectAccessor::GetCreature(*me, _turret);
            if (_boardingTime > 10s || !turret)
                EndFlight(player, false);
            else if (player->GetVehicleBase() == turret && turret->GetVehicleBase() == me)
                Fly();
            else if (turret->GetVehicleBase() == me && !player->IsBeingTeleported() && !player->GetVehicle() && !_boarding)
            {
                _boarding = true;
                player->EnterVehicle(turret, 0);
            }
            return;
        }
        _scheduler.Update(diff);
        Unit* gun = player->GetVehicleBase();
        if (!gun || gun->GetGUID() != _turret || gun->GetVehicleBase() != me)
            EndFlight(player, false);
        else if (_arrived)
            EndFlight(player, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (!_finished)
            EndFlight(ObjectAccessor::GetPlayer(*me, _owner), false);
    }

    void EndFlight(Player* player, bool success)
    {
        _finished = true;
        if (player && !player->GetSession()->PlayerLogout())
        {
            if (success)
                DoCastSelf(SPELL_KILL_CREDIT, true);
            if (Unit* vehicle = player->GetVehicleBase())
                if (vehicle->GetGUID() == _turret)
                    player->ExitVehicle();
            player->RemoveAurasDueToSpell(SPELL_PHASE_PLAYER);
            if (!player->GetVehicle() && !player->IsBeingTeleported() && player->IsAlive())
                player->NearTeleportTo(success ? LandingPosition : AirfieldPosition);
        }
        _summons.DespawnAll();
        me->DespawnOrUnsummon(100ms);
    }

private:
    ObjectGuid _owner;
    ObjectGuid _turret;
    TaskScheduler _scheduler;
    SummonList _summons;
    Milliseconds _boardingTime = 0ms;
    bool _boarding = false;
    bool _flying = false;
    bool _arrived = false;
    bool _finished = false;
};

// 88650, 88669 and 88698 - Keep both sides' fire within the same flight.
// The homing missile locks on to one plane. The gun hits the area under the reticle.
class spell_uldum_tailgun_targeting : public SpellScript
{
    void Filter(std::list<WorldObject*>& targets)
    {
        Unit* source = GetCaster();
        uint32 target = m_scriptSpellId == SPELL_ANTI_AIR_ROCKET ? NPC_SCHNOTTZ_BOMBER : NPC_SCHNOTTZ_FIGHTER;
        targets.remove_if([source, target](WorldObject* object)
        {
            return object->GetEntry() != target || !object->ToCreature() || !object->ToCreature()->IsAlive() ||
                object->GetPrivateObjectOwner() != source->GetPrivateObjectOwner();
        });
        if (m_scriptSpellId == SPELL_HOMING_MISSILE && targets.size() > 1)
        {
            targets.sort(Trinity::ObjectDistanceOrderPred(source));
            targets.resize(1);
        }
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_HOMING_MISSILE)
            OnObjectAreaTargetSelect.Register(&spell_uldum_tailgun_targeting::Filter, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        else
            OnObjectAreaTargetSelect.Register(&spell_uldum_tailgun_targeting::Filter, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};
}

void AddSC_uldum_tailgunner()
{
    using namespace Uldum::Tailgunner;
    new player_uldum_tailgunner();
    RegisterSpellScript(spell_uldum_tailgunner_initialize);
    RegisterCreatureAI(npc_uldum_tailgunner_camera);
    RegisterCreatureAI(npc_uldum_tailgun);
    RegisterCreatureAI(npc_uldum_escape_bomber);
    RegisterCreatureAI(npc_uldum_schnottz_fighter);
    RegisterSpellScript(spell_uldum_tailgun_targeting);
}
