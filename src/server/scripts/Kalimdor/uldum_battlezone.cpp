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
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace Uldum::Battlezone
{
enum Battlezone
{
    QUEST_BATTLEZONE                 = 27990,
    NPC_DECREPIT_WATCHER             = 47385,
    NPC_PARKED_TANK                  = 47732,
    NPC_SIEGE_GUN                    = 47744,
    NPC_SIEGE_DRIVER                 = 47746,
    NPC_WATCHER_CREDIT               = 47778,
    NPC_SCHNOTTZ_CREDIT              = 47898,
    NPC_ASSASSINATION_TRIGGER        = 47911,
    SPELL_TANK_VISIBILITY            = 88847,
    SPELL_SUMMON_TANK                = 88870,
    SPELL_DRIVER_POSITION            = 88874,
    SPELL_WATCHER_CREDIT             = 89096,
    SPELL_ASSASSINATION_INITIALIZE   = 89100,
    SPELL_ASSASSINATION_CREDIT       = 89119,
    SPELL_RETURN_TO_BASE             = 89134,
    MODEL_INVISIBLE                  = 11686,
    SAY_DRIVING                      = 0,
    SAY_SHOOTING                     = 1,
    SAY_RETURN                       = 2,
    POINT_CIRCUIT                    = 1,
    POINT_BASE                       = 2
};

static constexpr uint32 WatchersRequired = 7;
static constexpr uint32 ExplosionSpells[] = { 89108, 89109, 89110, 89111, 89113, 89114 };

// A full circuit of the nine excavations, starting and ending at the
// parked tank. Heights are sampled from the terrain on map 1.
static Position const Circuit[] =
{
    { -10676.0f, 1126.05f, 21.773f },
    { -10660.0f, 1130.0f, 23.469f },
    { -10640.0f, 1136.46f, 25.395f },
    { -10624.05f, 1150.0f, 24.481f },
    { -10614.46f, 1162.0f, 24.735f },
    { -10612.27f, 1170.0f, 25.591f },
    { -10611.95f, 1186.0f, 27.107f },
    { -10607.05f, 1202.0f, 28.634f },
    { -10592.0f, 1218.0f, 31.014f },
    { -10573.51f, 1237.73f, 34.604f },
    { -10559.96f, 1245.73f, 38.143f },
    { -10544.0f, 1245.95f, 41.401f },
    { -10528.0f, 1241.05f, 44.743f },
    { -10516.0f, 1230.0f, 46.952f },
    { -10508.0f, 1222.0f, 46.368f },
    { -10492.0f, 1206.73f, 48.778f },
    { -10476.0f, 1198.69f, 51.2f },
    { -10468.0f, 1197.14f, 52.804f },
    { -10460.0f, 1193.96f, 55.495f },
    { -10448.0f, 1188.75f, 58.375f },
    { -10440.0f, 1186.69f, 59.147f },
    { -10424.69f, 1186.95f, 61.524f },
    { -10418.49f, 1190.69f, 62.414f },
    { -10415.31f, 1193.31f, 63.818f },
    { -10407.96f, 1197.05f, 68.806f },
    { -10392.0f, 1197.05f, 76.417f },
    { -10380.0f, 1189.95f, 80.834f },
    { -10372.0f, 1183.55f, 82.868f },
    { -10356.0f, 1174.64f, 87.231f },
    { -10340.0f, 1165.73f, 90.75f },
    { -10324.95f, 1150.0f, 93.784f },
    { -10320.0f, 1130.0f, 91.637f },
    { -10320.0f, 1114.0f, 91.507f },
    { -10319.09f, 1098.0f, 90.159f },
    { -10312.91f, 1082.0f, 88.221f },
    { -10312.27f, 1062.0f, 83.837f },
    { -10314.46f, 1054.05f, 79.462f },
    { -10320.27f, 1046.95f, 77.194f },
    { -10336.0f, 1041.78f, 73.088f },
    { -10352.0f, 1033.74f, 68.184f },
    { -10364.0f, 1022.69f, 63.979f },
    { -10371.95f, 1016.49f, 63.034f },
    { -10383.05f, 1002.0f, 61.22f },
    { -10384.0f, 982.0f, 60.647f },
    { -10384.95f, 966.0f, 59.604f },
    { -10399.32f, 946.0f, 55.775f },
    { -10405.51f, 938.05f, 53.73f },
    { -10412.22f, 930.95f, 47.246f },
    { -10428.0f, 926.05f, 44.771f },
    { -10444.0f, 926.0f, 43.308f },
    { -10464.0f, 925.09f, 42.156f },
    { -10480.0f, 918.91f, 42.135f },
    { -10496.0f, 918.0f, 42.432f },
    { -10512.0f, 917.78f, 43.29f },
    { -10532.0f, 912.71f, 43.637f },
    { -10548.0f, 909.82f, 44.058f },
    { -10564.0f, 906.43f, 43.464f },
    { -10580.0f, 902.66f, 41.145f },
    { -10599.95f, 918.0f, 37.658f },
    { -10611.73f, 934.0f, 35.089f },
    { -10615.96f, 954.0f, 33.22f },
    { -10616.0f, 970.0f, 32.899f },
    { -10616.0f, 990.0f, 32.895f },
    { -10615.78f, 1006.0f, 31.485f },
    { -10612.69f, 1022.0f, 28.929f },
    { -10612.05f, 1038.0f, 28.431f },
    { -10614.41f, 1050.0f, 27.602f },
    { -10619.31f, 1058.0f, 27.461f },
    { -10623.95f, 1074.0f, 26.789f },
    { -10624.05f, 1089.95f, 25.832f },
    { -10628.95f, 1101.31f, 25.169f },
    { -10648.0f, 1111.85f, 24.545f },
    { -10664.0f, 1119.8f, 23.422f },
    { -10680.0f, 1122.21f, 22.04f },
    { -10696.6f, 1124.12f, 21.608f }
};

// The leftmost tank is the only one offering a ride. The parked vehicle
// remains in place for the next gunner while the player rides a private one.
class spell_uldum_blitzkrieg_initialize : public SpellScript
{
    void TakeSeat(SpellEffIndex /*index*/)
    {
        Player* player = GetHitPlayer();
        if (!player || player->GetQuestStatus(QUEST_BATTLEZONE) != QUEST_STATUS_INCOMPLETE ||
            player->GetReqKillOrCastCurrentCount(QUEST_BATTLEZONE, NPC_WATCHER_CREDIT) >= WatchersRequired ||
            !player->HasAura(SPELL_TANK_VISIBILITY) || player->GetVehicle() || !player->IsAlive() ||
            !player->FindNearestCreature(NPC_PARKED_TANK, 12.f))
            return;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        player->CastSpell(player, SPELL_SUMMON_TANK, true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_blitzkrieg_initialize::TakeSeat, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

struct npc_uldum_siege_driver : PassiveAI
{
    npc_uldum_siege_driver(Creature* creature) : PassiveAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_callTimer || !who->IsPlayer() || who->GetVehicle() || !me->IsWithinDistInMap(who, 45.f))
            return;

        Player* player = who->ToPlayer();
        if (player->GetQuestStatus(QUEST_BATTLEZONE) == QUEST_STATUS_INCOMPLETE &&
            player->GetReqKillOrCastCurrentCount(QUEST_BATTLEZONE, NPC_WATCHER_CREDIT) < WatchersRequired)
        {
            Talk(0, player);
            _callTimer = 20000;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _callTimer -= std::min(diff, _callTimer);
    }

private:
    uint32 _callTimer = 0;
};

struct npc_uldum_siege_gun : PassiveAI
{
    npc_uldum_siege_gun(Creature* creature) : PassiveAI(creature) { }

    void OnCharmed(bool /*isNew*/) override { }
};

struct npc_uldum_siege_tank : PassiveAI
{
    npc_uldum_siege_tank(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || !me->GetVehicleKit() || player->GetQuestStatus(QUEST_BATTLEZONE) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        _owner = player->GetGUID();
        me->setActive(true);
        player->RemoveAurasDueToSpell(SPELL_TANK_VISIBILITY);
        if (Creature* gun = me->SummonCreature(NPC_SIEGE_GUN, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 10min, 0, _owner))
        {
            _gun = gun->GetGUID();
            gun->EnterVehicle(me, 0);
        }

        if (SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(SPELL_DRIVER_POSITION, EFFECT_0))
            if (Creature* driver = me->SummonCreature(NPC_SIEGE_DRIVER, { dest->target_X, dest->target_Y, dest->target_Z, dest->target_Orientation },
                TEMPSUMMON_TIMED_DESPAWN, 6s, 0, _owner))
            {
                _driver = driver->GetGUID();
                driver->SetFacingToObject(player);
                driver->AI()->Talk(SAY_DRIVING, player);
            }
    }

    void StartCircuit()
    {
        _moving = true;
        _atBase = false;
        me->GetMotionMaster()->MoveSmoothPath(POINT_CIRCUIT, Circuit, std::size(Circuit), false, false, 7.f);
    }

    void ReturnToBase(Player* player)
    {
        _returning = true;
        me->AddAura(SPELL_RETURN_TO_BASE, me);
        if (Creature* driver = me->SummonCreature(NPC_SIEGE_DRIVER, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 2s, 0, _owner))
        {
            driver->SetDisplayId(MODEL_INVISIBLE);
            driver->AI()->Talk(SAY_RETURN, player);
        }

        // Keep following the road. The return speed aura triples the
        // tank's speed, so relaunch the remaining part of the spline.
        std::size_t next = std::min<std::size_t>(me->movespline->currentPathIdx(), std::size(Circuit));
        if (next < std::size(Circuit))
            me->GetMotionMaster()->MoveSmoothPath(POINT_BASE, Circuit + next, std::size(Circuit) - next, false, false, 21.f);
        else
            _atBase = true;
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        // Replacing the circuit spline also finalizes its movement generator.
        if (type == EFFECT_MOTION_TYPE && point == (_returning ? POINT_BASE : POINT_CIRCUIT))
            _atBase = true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        Creature* gun = ObjectAccessor::GetCreature(*me, _gun);
        _elapsed += Milliseconds(diff);
        if (!player || !player->IsAlive() || player->GetSession()->PlayerLogout() ||
            player->GetQuestStatus(QUEST_BATTLEZONE) != QUEST_STATUS_INCOMPLETE || !gun || !gun->IsAlive() || _elapsed >= 10min)
        {
            Finish(player);
            return;
        }

        if (!_moving)
        {
            if (gun->GetVehicleBase() == me && !_boarding && !player->GetVehicle())
            {
                _boarding = true;
                player->EnterVehicle(gun, 0);
            }
            if (_elapsed >= 3s && !_briefed)
            {
                _briefed = true;
                if (Creature* driver = ObjectAccessor::GetCreature(*me, _driver))
                {
                    driver->AI()->Talk(SAY_SHOOTING, player);
                    driver->GetMotionMaster()->MovePoint(0, me->GetPosition());
                }
            }
            if (_elapsed >= 5s && gun->GetVehicleBase() == me && player->GetVehicleBase() == gun)
                StartCircuit();
            else if (_elapsed > 6s)
                Finish(player);
            return;
        }

        if (gun->GetVehicleBase() != me || player->GetVehicleBase() != gun)
        {
            Finish(player);
            return;
        }

        if (!_returning && player->GetReqKillOrCastCurrentCount(QUEST_BATTLEZONE, NPC_WATCHER_CREDIT) >= WatchersRequired)
            ReturnToBase(player);
        if (_atBase)
        {
            if (_returning)
                Finish(player);
            else
                StartCircuit();
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (!_finished)
            Finish(ObjectAccessor::GetPlayer(*me, _owner));
    }

    void Finish(Player* player)
    {
        _finished = true;
        if (player)
        {
            if (Unit* gun = player->GetVehicleBase())
                if (gun->GetGUID() == _gun)
                    player->ExitVehicle();
            if (player->IsAlive() && !player->GetSession()->PlayerLogout() && player->GetQuestStatus(QUEST_BATTLEZONE) == QUEST_STATUS_INCOMPLETE)
                player->CastSpell(player, SPELL_TANK_VISIBILITY, true);
        }

        for (ObjectGuid guid : { _driver, _gun })
            if (Creature* actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon(1ms);
        me->DespawnOrUnsummon(100ms);
    }

private:
    ObjectGuid _owner;
    ObjectGuid _gun;
    ObjectGuid _driver;
    Milliseconds _elapsed = 0ms;
    bool _boarding = false;
    bool _briefed = false;
    bool _moving = false;
    bool _returning = false;
    bool _atBase = false;
    bool _finished = false;
};

// 88891 - Credit is awarded by the gun to its passenger on a lethal
// cannon impact. Ordinary attacks against a watcher do not count.
class spell_uldum_blitzkrieg_cannon : public SpellScript
{
    // A knockback resets the center of a random movement generator.
    // Do not permanently drive living Watchers out of the gun's range.
    void HandleKnockback(SpellEffIndex index)
    {
        if (Creature* watcher = GetHitCreature())
            if (watcher->GetEntry() == NPC_DECREPIT_WATCHER && int32(watcher->GetHealth()) > GetHitDamage())
                PreventHitDefaultEffect(index);
    }

    void CheckKill()
    {
        Unit* gun = GetCaster();
        Creature* watcher = GetHitCreature();
        if (gun->GetEntry() != NPC_SIEGE_GUN || !watcher || watcher->GetEntry() != NPC_DECREPIT_WATCHER || watcher->IsAlive())
            return;

        if (Vehicle* kit = gun->GetVehicleKit())
            if (Unit* player = kit->GetPassenger(0))
                gun->CastSpell(player, SPELL_WATCHER_CREDIT, true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_blitzkrieg_cannon::HandleKnockback, EFFECT_2, SPELL_EFFECT_KNOCK_BACK);
        AfterHit.Register(&spell_uldum_blitzkrieg_cannon::CheckKill);
    }
};

// The bunker explodes on approach after the last kill, even when the
// player leaves the tank manually or reconnects before reaching the door.
struct npc_uldum_assassination_attempt : PassiveAI
{
    npc_uldum_assassination_attempt(Creature* creature) : PassiveAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || !player->IsAlive() || player->GetVehicle() || !me->IsWithinDistInMap(player, 13.f) ||
            player->GetQuestStatus(QUEST_BATTLEZONE) != QUEST_STATUS_INCOMPLETE ||
            player->GetReqKillOrCastCurrentCount(QUEST_BATTLEZONE, NPC_WATCHER_CREDIT) < WatchersRequired ||
            player->GetReqKillOrCastCurrentCount(QUEST_BATTLEZONE, NPC_SCHNOTTZ_CREDIT))
            return;

        me->CastSpell(player, SPELL_ASSASSINATION_INITIALIZE, true);
    }
};

class spell_uldum_assassination_attempt : public SpellScript
{
    void Explode(SpellEffIndex /*index*/)
    {
        Player* player = GetHitPlayer();
        if (!player || GetCaster()->GetEntry() != NPC_ASSASSINATION_TRIGGER)
            return;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        GetCaster()->CastSpell(player, SPELL_ASSASSINATION_CREDIT, true);
        // The credit changes phases. Spawn the private explosion effects
        // afterwards so they remain visible from the burning camp.
        for (uint32 spell : ExplosionSpells)
            player->CastSpell(player, spell, true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_assassination_attempt::Explode, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class player_uldum_battlezone : public PlayerScript
{
public:
    player_uldum_battlezone() : PlayerScript("player_uldum_battlezone") { }

    void OnPlayerQuestStatusChange(Player* player, uint32 questId) override
    {
        // The quest ends at a different Schnottz. Update the landing on
        // completion and abandonment, before the quest is turned in.
        if (questId == QUEST_BATTLEZONE && player->IsInWorld())
            PhasingHandler::OnConditionChange(player);
    }
};
}

void AddSC_uldum_battlezone()
{
    using namespace Uldum::Battlezone;
    RegisterSpellScript(spell_uldum_blitzkrieg_initialize);
    RegisterCreatureAI(npc_uldum_siege_driver);
    RegisterCreatureAI(npc_uldum_siege_gun);
    RegisterCreatureAI(npc_uldum_siege_tank);
    RegisterSpellScript(spell_uldum_blitzkrieg_cannon);
    RegisterCreatureAI(npc_uldum_assassination_attempt);
    RegisterSpellScript(spell_uldum_assassination_attempt);
    new player_uldum_battlezone();
}
