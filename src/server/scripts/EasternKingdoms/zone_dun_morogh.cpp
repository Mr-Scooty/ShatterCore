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
#include "SpellInfo.h"
#include "SpellScript.h"
#include "QuestDef.h"
#include "ScriptedGossip.h"
#include "TaskScheduler.h"
#include "GameObject.h"
#include "PassiveAI.h"
#include "TemporarySummon.h"
#include "CombatAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"

namespace DunMorogh
{
enum FrozenMountaineer
{
    DATA_SET_ICE_BROKEN      = 1,
    EVENT_RUN_AWAY           = 1,
    SAY_MONSTEREMOTE         = 0,
    SPELL_SUMMON_FROZEN_TOMB = 77906,
    SPELL_FREEZE_ANIM        = 77910
};

enum Sanitron500
{
    NPC_CLEAN_CANNON_X2                 = 46208,
    PATH_SANITRON_500                   = 4618500, // Matches `sql/updates/world/4.3.4/2026_01_02_01_world.sql`
    QUEST_DECONTAMINATION              = 27635,
    SPELL_SANITRON_PULSE                = 86294,
    SPELL_DECONTAMINATION_STAGE_1       = 86075,
    SPELL_DECONTAMINATION_STAGE_2       = 86098,
    SPELL_DECONTAMINATION_COMPLETE      = 86086,
    SPELL_IRRADIATED                    = 80653,
    SPELL_CLEAN_CANNON_VISUAL           = 86080,
    EVENT_SANITRON_START_PATH           = 1,
    EVENT_SANITRON_SAY_COMPLETE         = 2,
    EVENT_SANITRON_SAY_WARNING          = 3,
    EVENT_SANITRON_FINISH               = 4,
    POINT_STAGE_1                       = 0,
    POINT_STAGE_2                       = 1,
    POINT_STAGE_3                       = 2,
    POINT_STAGE_4                       = 3,
    SAY_SANITRON_COMMENCE               = 0,
    SAY_SANITRON_COMPLETE               = 1,
    SAY_SANITRON_WARNING                = 2
};

Position const SanitronExitPos = { -5174.817f, 702.6089f, 291.72363f, 4.680743f };

/*######
# npc_frozen_mountaineer
######*/

class npc_frozen_mountaineer : public CreatureScript
{
public:
    npc_frozen_mountaineer() : CreatureScript("npc_frozen_mountaineer") { }

    struct npc_frozen_mountaineerAI : public ScriptedAI
    {
        npc_frozen_mountaineerAI(Creature* creature) : ScriptedAI(creature), _dataOneSet(false) { }

        void Reset() override
        {
            _events.Reset();
            _dataOneSet = false;
            me->SetReactState(REACT_PASSIVE);
            DoCastSelf(SPELL_SUMMON_FROZEN_TOMB, true);
            DoCastSelf(SPELL_FREEZE_ANIM, true);
        }

        void SetData(uint32 /*type*/, uint32 data) override
        {
            if (data == DATA_SET_ICE_BROKEN && !_dataOneSet)
            {
                me->RemoveAllAuras();
                Talk(SAY_MONSTEREMOTE);
                _dataOneSet = true;
                _events.ScheduleEvent(EVENT_RUN_AWAY, Seconds(3));
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (!_dataOneSet)
                return;

            _events.Update(diff);

            if (_events.ExecuteEvent() == EVENT_RUN_AWAY)
            {
                me->GetMotionMaster()->MovePoint(0, me->GetPositionX() + (std::cos(me->GetOrientation()) * 15.0f), me->GetPositionY() + (std::sin(me->GetOrientation()) * 15.0f), me->GetPositionZ());
                me->DespawnOrUnsummon(Seconds(2));
            }
        }
    private:
        EventMap _events;
        bool _dataOneSet;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_frozen_mountaineerAI(creature);
    }
};

/*######
# npc_sanitron_500
######*/

class npc_sanitron_500 : public CreatureScript
{
public:
    npc_sanitron_500() : CreatureScript("npc_sanitron_500") { }

    struct npc_sanitron_500AI : public VehicleAI
    {
        npc_sanitron_500AI(Creature* creature) : VehicleAI(creature), _inProgress(false) { }

        void Reset() override
        {
            _events.Reset();
            _passengerGuid.Clear();
            _inProgress = false;
        }

        void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
        {
            if (!passenger)
                return;

            if (!apply)
            {
                if (passenger->GetGUID() == _passengerGuid)
                {
                    Reset();
                    me->DespawnOrUnsummon(1ms, 5s);
                }
                return;
            }

            if (_inProgress || passenger->GetTypeId() != TYPEID_PLAYER)
                return;

            Player* player = passenger->ToPlayer();
            if (player->GetQuestStatus(QUEST_DECONTAMINATION) != QUEST_STATUS_INCOMPLETE)
            {
                player->ExitVehicle();
                return;
            }

            _inProgress = true;
            _passengerGuid = passenger->GetGUID();

            Talk(SAY_SANITRON_COMMENCE, player);

            _events.ScheduleEvent(EVENT_SANITRON_START_PATH, Milliseconds(1700));
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type != WAYPOINT_MOTION_TYPE || !_inProgress)
                return;

            switch (pointId)
            {
                case POINT_STAGE_1:
                    HandleStage1();
                    break;
                case POINT_STAGE_2:
                    HandleStage2();
                    break;
                case POINT_STAGE_3:
                    HandleStage3();
                    break;
                case POINT_STAGE_4:
                    HandleStage4();
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_SANITRON_START_PATH:
                        me->LoadPath(PATH_SANITRON_500);
                        me->GetMotionMaster()->MovePath(PATH_SANITRON_500, false);
                        break;
                    case EVENT_SANITRON_SAY_COMPLETE:
                        if (Player* player = GetPassenger())
                            Talk(SAY_SANITRON_COMPLETE, player);
                        break;
                    case EVENT_SANITRON_SAY_WARNING:
                        if (Player* player = GetPassenger())
                            Talk(SAY_SANITRON_WARNING, player);
                        break;
                    case EVENT_SANITRON_FINISH:
                        if (Player* player = GetPassenger())
                        {
                            _passengerGuid.Clear();
                            player->ExitVehicle();
                            player->NearTeleportTo(SanitronExitPos.GetPositionX(), SanitronExitPos.GetPositionY(), SanitronExitPos.GetPositionZ(), SanitronExitPos.GetOrientation());
                        }

                        me->KillSelf();
                        // Despawn the dead Sanitron and force a quick respawn at the original spawn position.
                        me->DespawnOrUnsummon(2000, Seconds(5));
                        Reset();
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        void HandleStage1()
        {
            if (Player* player = GetPassenger())
            {
                DoCastSelf(SPELL_SANITRON_PULSE, true);
                DoCast(player, SPELL_DECONTAMINATION_STAGE_1, true);
            }
        }

        void HandleStage2()
        {
            if (Player* player = GetPassenger())
            {
                DoCastSelf(SPELL_SANITRON_PULSE, true);
                DoCast(player, SPELL_DECONTAMINATION_STAGE_2, true);

                std::list<Creature*> cannons;
                GetCreatureListWithEntryInGrid(cannons, me, NPC_CLEAN_CANNON_X2, 60.0f);
                for (Creature* cannon : cannons)
                    cannon->CastSpell(cannon, SPELL_CLEAN_CANNON_VISUAL, true);
            }
        }

        void HandleStage3()
        {
            if (Player* player = GetPassenger())
            {
                DoCast(player, SPELL_DECONTAMINATION_COMPLETE, true);
                player->RemoveAurasDueToSpell(SPELL_IRRADIATED);
                _events.ScheduleEvent(EVENT_SANITRON_SAY_COMPLETE, Milliseconds(2500));
            }
        }

        void HandleStage4()
        {
            _events.ScheduleEvent(EVENT_SANITRON_SAY_WARNING, Milliseconds(1300));
            _events.ScheduleEvent(EVENT_SANITRON_FINISH, Milliseconds(2800));
        }

        Player* GetPassenger() const
        {
            if (_passengerGuid.IsEmpty())
                return nullptr;

            return ObjectAccessor::GetPlayer(*me, _passengerGuid);
        }

        EventMap _events;
        ObjectGuid _passengerGuid;
        bool _inProgress;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_sanitron_500AI(creature);
    }
};

enum Gnomeregan
{
    QUEST_MULTI_BOT             = 26205,
    NPC_MULTI_BOT               = 42598,
    NPC_TOXIC_POOL              = 42563,
    GO_TOXIC_POOL               = 203975,
    SPELL_CLEAN_UP_TOXIC_POOL   = 79424,
    SAY_CLEANUP                 = 0
};

// The invisible pool creature and its surface effect must respawn together.
struct npc_dun_morogh_toxic_pool : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void JustAppeared() override
    {
        me->SummonGameObject(GO_TOXIC_POOL, me->GetPosition(), QuaternionData(), 0);
    }
};

struct npc_gs_9x_multi_bot : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();

        // Grindspark also offers a replacement through gossip.
        std::list<Creature*> bots;
        me->GetCreatureListWithEntryInGrid(bots, NPC_MULTI_BOT, 100.0f);
        for (Creature* other : bots)
            if (other != me && other->IsSummon() && other->ToTempSummon()->GetSummonerGUID() == _owner)
                other->DespawnOrUnsummon();

        Follow(summoner);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 500;

        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || player->GetQuestStatus(QUEST_MULTI_BOT) != QUEST_STATUS_INCOMPLETE ||
            !me->IsWithinDistInMap(player, 100.0f))
        {
            me->DespawnOrUnsummon();
            return;
        }

        // The path down from Grindspark crosses a broken ledge. Regroup if the
        // bot loses its route, without cleaning anything from a distance.
        if (me->IsWithinDistInMap(player, 8.0f))
            _behind = 0;
        else if (++_behind >= 5)
        {
            _pool.Clear();
            _behind = 0;
            me->NearTeleportTo(player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), player->GetOrientation());
            Follow(player);
            return;
        }
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
            Follow(player);

        if (!_pool.IsEmpty())
        {
            Creature* pool = ObjectAccessor::GetCreature(*me, _pool);
            _pool.Clear();
            if (pool && pool->IsAlive() && pool->IsInWorld() && player->IsWithinDistInMap(pool, 10.0f) && me->IsWithinDistInMap(pool, 10.0f))
            {
                player->KilledMonsterCredit(NPC_TOXIC_POOL);
                pool->DespawnOrUnsummon(0s, 30s);
            }
            return;
        }

        if (Creature* pool = player->FindNearestCreature(NPC_TOXIC_POOL, 5.0f))
        {
            if (!me->IsWithinDistInMap(pool, 10.0f))
                return;
            _pool = pool->GetGUID();
            Talk(SAY_CLEANUP, player);
            me->SetFacingToObject(pool);
            DoCast(pool, SPELL_CLEAN_UP_TOXIC_POOL, true);
            _timer = 2000;
        }
    }

private:
    void Follow(Unit* owner)
    {
        me->GetMotionMaster()->MoveFollow(owner, 2.0f, 2.35f, false, true, false, MOTION_SLOT_ACTIVE);
    }

    ObjectGuid _owner;
    ObjectGuid _pool;
    uint32 _timer = 500;
    uint8 _behind = 0;
};

enum IceflowLake
{
    QUEST_DOWN_WITH_CRUSHCOG     = 26364,
    NPC_HIGH_TINKER              = 42849,
    NPC_STONEGRIND               = 42852,
    NPC_RAZLO                    = 42839,
    NPC_TECHNICIAN               = 43230,
    NPC_GUARDIAN                 = 42294,
    NPC_RAZLO_CREDIT             = 42860,
    NPC_GNOMEREGAN_INFANTRY      = 42316,
    NPC_DUN_MOROGH_MOUNTAINEER   = 13076,
    SPELL_FREEZE_ANIM_GUARDIAN   = 16245,
    SPELL_MEKKATORQUE_CANNON     = 80098,
    SPELL_MEKKATORQUE_MISSILES   = 80110,
    SPELL_MEKKATORQUE_RAY        = 80148,
    SPELL_MEKKATORQUE_DAMAGE     = 80220,
    ACTION_RAZLO_DEFEATED        = 1
};

// The level 83 mech fights the two commanders. Players direct Mekkatorque's
// percentage-based attacks with the Orbital Targeting Device.
struct npc_iceflow_razlo_crushcog : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void JustAppeared() override
    {
        me->SetFullHealth();
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* tinker = me->FindNearestCreature(NPC_HIGH_TINKER, 100.0f))
            tinker->AI()->DoAction(ACTION_RAZLO_DEFEATED);
    }
};

struct npc_iceflow_mekkatorque : public PassiveAI
{
    using PassiveAI::PassiveAI;

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != 11662 || option != 0)
            return false;

        CloseGossipMenuFor(player);
        if (_active || player->GetQuestStatus(QUEST_DOWN_WITH_CRUSHCOG) != QUEST_STATUS_INCOMPLETE)
            return true;

        Creature* razlo = me->FindNearestCreature(NPC_RAZLO, 90.0f);
        if (!razlo)
            return true;

        _razlo = razlo->GetGUID();
        razlo->SetFullHealth();
        _active = true;
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        Talk(0, player);
        _scheduler.Schedule(6s, [this, guid = player->GetGUID()](TaskContext)
        {
            Talk(1, ObjectAccessor::GetPlayer(*me, guid));
        });
        _scheduler.Schedule(12s, [this](TaskContext) { Talk(2); });
        _scheduler.Schedule(15s, [this](TaskContext)
        {
            if (Creature* dwarf = Stonegrind())
            {
                dwarf->AI()->Talk(0);
                dwarf->GetMotionMaster()->MovePoint(1, -5262.6f, 128.4f, 394.2f);
            }
            me->GetMotionMaster()->MovePoint(1, -5264.0f, 123.4f, 394.2f);
        });
        _scheduler.Schedule(23s, [this](TaskContext)
        {
            if (Creature* boss = Boss())
            {
                me->SetFacingToObject(boss);
                boss->SetFacingToObject(me);
                boss->AI()->Talk(0);
            }
        });
        _scheduler.Schedule(27s, [this](TaskContext)
        {
            Creature* boss = Boss();
            if (!boss)
                return;

            boss->AI()->Talk(1);
            std::list<Creature*> technicians;
            boss->GetCreatureListWithEntryInGrid(technicians, NPC_TECHNICIAN, 10.0f);
            std::list<Creature*> suits;
            boss->GetCreatureListWithEntryInGrid(suits, NPC_GUARDIAN, 20.0f);
            for (Creature* technician : technicians)
            {
                if (suits.empty())
                    break;
                suits.sort([technician](Creature* a, Creature* b) { return technician->GetDistance(a) < technician->GetDistance(b); });
                technician->GetMotionMaster()->MoveJump(suits.front()->GetPosition(), 12.0f, 8.0f);
                suits.pop_front();
                technician->DespawnOrUnsummon(1300ms, 75s);
            }
        });
        _scheduler.Schedule(30s, [this](TaskContext)
        {
            if (Creature* boss = Boss())
            {
                boss->AI()->Talk(2);
                boss->SetFaction(14);
                boss->SetImmuneToNPC(false);
                _fighting = true;
                std::list<Creature*> suits;
                boss->GetCreatureListWithEntryInGrid(suits, NPC_GUARDIAN, 20.0f);
                for (Creature* suit : suits)
                {
                    suit->RemoveAurasDueToSpell(SPELL_FREEZE_ANIM_GUARDIAN);
                    suit->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE);
                    suit->SetFaction(14);
                    suit->AI()->AttackStart(me);
                }
            }
        });
        _scheduler.Schedule(32s, [this](TaskContext context)
        {
            Creature* boss = Boss();
            if (!_fighting || !boss || !boss->IsAlive())
                return;

            if (Creature* suit = me->FindNearestCreature(NPC_GUARDIAN, 45.0f))
            {
                Unit* ally = Stonegrind();
                if (!ally || _tinkerTurn)
                    ally = me;
                _tinkerTurn = !_tinkerTurn;
                ally->SetFacingToObject(suit);
                ally->CastSpell(suit, SPELL_MEKKATORQUE_CANNON, true);
                Unit::DealDamage(ally, suit, suit->GetHealth());
                suit->DespawnOrUnsummon(3s, 65s);
                context.Repeat(2s);
            }
            else
            {
                me->SetFacingToObject(boss);
                me->CastSpell(boss, SPELL_MEKKATORQUE_DAMAGE, true);
                context.Repeat(4s);
            }
        });
        _scheduler.Schedule(120s, [this](TaskContext)
        {
            if (!_victory)
                Finish();
        });
        return true;
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (!_fighting)
            return;

        Creature* target = ObjectAccessor::GetCreature(*me, guid);
        Creature* boss = Boss();
        if (!target || !boss || !target->IsWithinDistInMap(boss, 25.0f))
            return;

        uint32 const spells[] = { SPELL_MEKKATORQUE_CANNON, SPELL_MEKKATORQUE_RAY, SPELL_MEKKATORQUE_MISSILES };
        uint8 index = urand(0, 2);
        Talk(5 + index);
        me->CastSpell(target, spells[index], true);
        me->CastSpell(target, SPELL_MEKKATORQUE_DAMAGE, true);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_RAZLO_DEFEATED || !_fighting)
            return;

        _fighting = false;
        _victory = true;
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 85.0f);
        for (Player* player : players)
            if (player->GetQuestStatus(QUEST_DOWN_WITH_CRUSHCOG) == QUEST_STATUS_INCOMPLETE)
                player->KilledMonsterCredit(NPC_RAZLO_CREDIT);

        Talk(3);
        _scheduler.Schedule(3s, [this](TaskContext)
        {
            if (Creature* dwarf = Stonegrind())
                dwarf->AI()->Talk(1);
        });
        _scheduler.Schedule(6s, [this](TaskContext) { Talk(4); });
        _scheduler.Schedule(14s, [this](TaskContext) { Finish(); });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    Creature* Boss() const { return ObjectAccessor::GetCreature(*me, _razlo); }
    Creature* Stonegrind() const { return me->FindNearestCreature(NPC_STONEGRIND, 100.0f); }

    void Finish()
    {
        _scheduler.CancelAll();
        if (Creature* boss = Boss())
        {
            boss->SetImmuneToNPC(true);
            boss->RestoreFaction();
            boss->DespawnOrUnsummon(1ms, 15s);
        }
        if (Creature* dwarf = Stonegrind())
            dwarf->GetMotionMaster()->MoveTargetedHome();
        me->CombatStop(true);
        me->GetMotionMaster()->MoveTargetedHome();
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        _active = _fighting = _victory = false;
        _razlo.Clear();
    }

    TaskScheduler _scheduler;
    ObjectGuid _razlo;
    bool _active = false;
    bool _fighting = false;
    bool _victory = false;
    bool _tinkerTurn = true;
};

struct npc_iceflow_orbital_target : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_DOWN_WITH_CRUSHCOG) != QUEST_STATUS_INCOMPLETE)
            return;
        if (Creature* tinker = me->FindNearestCreature(NPC_HIGH_TINKER, 50.0f))
            tinker->AI()->SetGUID(me->GetGUID());
    }
};

// The quest reward scene takes place in Brewnall, away from the battle.
struct npc_brewnall_jarvi_shadowstep : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void QuestReward(Player* player, Quest const* quest, uint32 /*option*/) override
    {
        if (quest->GetQuestId() != QUEST_DOWN_WITH_CRUSHCOG)
            return;

        me->Yell(42801, player);
        if (_celebrating)
            return;

        _celebrating = true;
        if (Creature* tinker = me->SummonCreature(42797, Position(-5377.5f, 307.3f, 394.1f, 1.6f), TEMPSUMMON_TIMED_DESPAWN, 17s))
        {
            tinker->SetFaction(me->GetFaction());
            tinker->SetReactState(REACT_PASSIVE);
            tinker->m_Events.AddEventAtOffset([tinker] { tinker->Yell(42999); }, 3s);
        }
        _scheduler.Schedule(8s, [this, guid = player->GetGUID()](TaskContext)
        {
            if (Creature* soldier = me->FindNearestCreature(NPC_GNOMEREGAN_INFANTRY, 25.0f))
                soldier->Say(42805, ObjectAccessor::GetPlayer(*me, guid));
        });
        _scheduler.Schedule(11s, [this](TaskContext) { me->Say(42802); });
        _scheduler.Schedule(14s, [this](TaskContext)
        {
            if (Creature* mountaineer = me->FindNearestCreature(NPC_DUN_MOROGH_MOUNTAINEER, 25.0f))
                mountaineer->Say(42809);
            _celebrating = false;
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    TaskScheduler _scheduler;
    bool _celebrating = false;
};

enum Kharanos
{
    QUEST_FORCED_TO_WATCH       = 313,
    QUEST_PUSHING_FORWARD       = 25792,
    QUEST_STRIKE_FROM_ABOVE     = 25841,
    QUEST_RAMS_ON_THE_LAM       = 25905,
    NPC_DUNSTAN                 = 40991,
    NPC_LEWIN                   = 40994,
    NPC_VALGRUM                 = 41056,
    NPC_OBSERVATION_BOT         = 41052,
    NPC_CONSTRICTION_TOTEM      = 41202,
    NPC_RETREAT_NORTH           = 41372,
    NPC_RETREAT_SOUTH           = 41373,
    NPC_RAM_RECOVERED           = 43064,
    SPELL_BURNING               = 61171,
    SPELL_BOMB_EXPLOSION        = 65779,
    SPELL_LAUNCH_PERSONNEL      = 77393,
    SPELL_VLD_PARACHUTE         = 77404,
    SPELL_RECALL_RAM            = 80464
};

struct npc_grizzled_den_mountaineer : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (option || menu < 11455 || menu > 11457)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QUEST_FORCED_TO_WATCH) != QUEST_STATUS_INCOMPLETE ||
            player->GetReqKillOrCastCurrentCount(QUEST_FORCED_TO_WATCH, me->GetEntry()))
            return true;

        switch (me->GetEntry())
        {
            case NPC_DUNSTAN: me->Say(41005, player); break;
            case NPC_LEWIN:   me->Say(41006, player); break;
            case NPC_VALGRUM: me->Say(41008, player); break;
            default: return false;
        }

        if (!me->FindNearestCreature(NPC_OBSERVATION_BOT, 6.0f))
            me->SummonCreature(NPC_OBSERVATION_BOT, me->GetRandomNearPosition(2.0f), TEMPSUMMON_TIMED_DESPAWN, 30s);
        player->KilledMonsterCredit(me->GetEntry());
        return true;
    }
};

// 77314 Burn Constriction Totem, 77488 Signal Flare
class spell_dun_morogh_frostmane_objective : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* target = GetHitCreature();
        if (!player || !target)
            return;

        switch (target->GetEntry())
        {
            case NPC_CONSTRICTION_TOTEM:
                if (player->GetQuestStatus(QUEST_PUSHING_FORWARD) != QUEST_STATUS_INCOMPLETE || target->HasAura(SPELL_BURNING))
                    return;
                target->CastSpell(target, SPELL_BURNING, true);
                target->DespawnOrUnsummon(2s, 30s);
                break;
            case NPC_RETREAT_NORTH:
            case NPC_RETREAT_SOUTH:
                if (player->GetQuestStatus(QUEST_STRIKE_FROM_ABOVE) != QUEST_STATUS_INCOMPLETE)
                    return;
                for (uint32 delay : { 1500, 2200, 2900 })
                    target->m_Events.AddEventAtOffset([target] { target->CastSpell(target, SPELL_BOMB_EXPLOSION, true); }, Milliseconds(delay));
                break;
            default:
                return;
        }
        player->KilledMonsterCredit(target->GetEntry());
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_dun_morogh_frostmane_objective::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Both spells knock the caster away from itself. Use a single directed arc
// from either platform to Slamp, keeping the DBC parachute timer and credit.
class spell_dun_morogh_personnel_launcher : public SpellScript
{
    void HandleLaunch(SpellEffIndex effIndex)
    {
        Player* player = GetHitPlayer();
        if (!player)
            return;

        PreventHitDefaultEffect(effIndex);
        if (GetSpellInfo()->Id != SPELL_LAUNCH_PERSONNEL)
            return;

        Position const landing(-5691.5f, -920.0f, 398.4f, 4.0f);
        player->GetMotionMaster()->MoveJump(landing, player->GetExactDist2d(landing) / 14.5f, 120.0f, EVENT_JUMP, true);
        player->m_Events.AddEventAtOffset([player]
        {
            player->RemoveAurasDueToSpell(SPELL_VLD_PARACHUTE);
            player->RemoveAurasDueToSpell(SPELL_LAUNCH_PERSONNEL);
        }, 16s);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_dun_morogh_personnel_launcher::HandleLaunch, EFFECT_FIRST_FOUND, SPELL_EFFECT_KNOCK_BACK);
    }
};

struct npc_amberstill_stolen_ram : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void Reset() override { _returning = false; }

    void ReceiveEmote(Player* player, uint32 emote) override
    {
        if (_returning || emote != TEXT_EMOTE_WHISTLE || player->GetQuestStatus(QUEST_RAMS_ON_THE_LAM) != QUEST_STATUS_INCOMPLETE ||
            !me->IsWithinDistInMap(player, 10.0f))
            return;

        _returning = true;
        player->CastSpell(me, SPELL_RECALL_RAM, true);
        player->KilledMonsterCredit(NPC_RAM_RECOVERED);
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(1, -5550.0f, -1325.0f, 399.0f);
        me->DespawnOrUnsummon(12s, 30s);
    }

private:
    bool _returning = false;
};

enum Amberstill
{
    QUEST_RAID_NIGHT            = 25932,
    NPC_RANCH_RAIDER            = 41603,
    NPC_AMBERSTILL_RAM          = 41604,
    NPC_RANCH_MOUNTAINEER       = 41611,
    NPC_AMBERSTILL_RAID_CREDIT  = 42169,
    SPELL_RAIDER_STEALTH        = 77780
};

struct npc_sergeant_flinthammer : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_RAID_NIGHT)
            BeginRaid(player);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        // A player returning after a failed defense can restart it at the sergeant.
        if (!_active && who->IsPlayer() && who->IsAlive() && me->IsWithinDistInMap(who, 12.0f) &&
            who->ToPlayer()->GetQuestStatus(QUEST_RAID_NIGHT) == QUEST_STATUS_INCOMPLETE)
            BeginRaid(who->ToPlayer());
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (!_active || summon->GetEntry() != NPC_RANCH_RAIDER || ++_dead != 4)
            return;

        _scheduler.CancelAll();
        for (ObjectGuid const& guid : _raiders)
            if (Creature* raider = ObjectAccessor::GetCreature(*me, guid))
                if (raider->IsAlive())
                {
                    raider->SetReactState(REACT_PASSIVE);
                    raider->CombatStop(true);
                    raider->GetMotionMaster()->MovePoint(1, -5610.0f, -1280.0f, 391.7f);
                    raider->DespawnOrUnsummon(8s);
                }

        me->Yell(41529);
        std::list<Player*> participants;
        me->GetPlayerListInGrid(participants, 65.0f);
        for (Player* player : participants)
            if (player->GetQuestStatus(QUEST_RAID_NIGHT) == QUEST_STATUS_INCOMPLETE)
                player->KilledMonsterCredit(NPC_AMBERSTILL_RAID_CREDIT);
        _scheduler.Schedule(10s, [this](TaskContext) { EndRaid(); });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    Creature* Defender() const { return me->FindNearestCreature(NPC_RANCH_MOUNTAINEER, 30.0f); }

    void BeginRaid(Player* player)
    {
        if (_active)
            return;
        _active = true;
        _dead = 0;
        me->Say(41525, player);
        _scheduler.Schedule(3s, [this](TaskContext)
        {
            if (Creature* guard = Defender())
                guard->Say(41521);
        });
        _scheduler.Schedule(5s, [this](TaskContext) { me->Say(41526); });
        _scheduler.Schedule(9s, [this](TaskContext)
        {
            me->Say(41527);
            for (int i = -2; i <= 2; ++i)
            {
                Position origin(-5565.0f, -1323.0f + i * 3.0f, 398.8f, 0.0f);
                if (Creature* raider = me->SummonCreature(NPC_RANCH_RAIDER, origin, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 120s))
                {
                    _raiders.push_back(raider->GetGUID());
                    raider->SetReactState(REACT_PASSIVE);
                    raider->SetImmuneToAll(true);
                    raider->CastSpell(raider, SPELL_RAIDER_STEALTH, true);
                    raider->GetMotionMaster()->MovePoint(1, -5548.0f, -1317.0f + i * 3.0f, 398.8f);
                }
            }
            me->SummonCreature(NPC_AMBERSTILL_RAM, Position(-5547.0f, -1316.0f, 398.8f, 3.1f), TEMPSUMMON_TIMED_DESPAWN, 30s);
        });
        _scheduler.Schedule(12s, [this](TaskContext)
        {
            if (Creature* guard = Defender())
                guard->Say(41522);
        });
        _scheduler.Schedule(15s, [this](TaskContext) { me->Yell(41528); });
        _scheduler.Schedule(18s, [this](TaskContext)
        {
            if (Creature* guard = Defender())
                guard->Yell(41523);
        });
        _scheduler.Schedule(20s, [this](TaskContext)
        {
            Creature* guard = Defender();
            if (guard)
                guard->Yell(41524);

            bool shouted = false;
            for (ObjectGuid const& guid : _raiders)
                if (Creature* raider = ObjectAccessor::GetCreature(*me, guid))
                {
                    if (!shouted)
                    {
                        raider->Yell(41519);
                        shouted = true;
                    }
                    raider->RemoveAurasDueToSpell(SPELL_RAIDER_STEALTH);
                    raider->SetImmuneToAll(false);
                    raider->SetReactState(REACT_AGGRESSIVE);
                    raider->AI()->AttackStart(guard ? guard : me);
                }
        });
        _scheduler.Schedule(110s, [this](TaskContext) { EndRaid(); });
    }

    void EndRaid()
    {
        _active = false;
        for (ObjectGuid const& guid : _raiders)
            if (Creature* raider = ObjectAccessor::GetCreature(*me, guid))
                raider->DespawnOrUnsummon();
        _raiders.clear();
    }

    TaskScheduler _scheduler;
    std::vector<ObjectGuid> _raiders;
    bool _active = false;
    uint8 _dead = 0;
};

enum IronforgeAirfield
{
    QUEST_EXTINGUISH_THE_FIRES  = 26078,
    QUEST_STRIKING_BACK         = 26094,
    NPC_GENERAL_GRIMAXE         = 42010,
    SPELL_BURNING_BOMBER_STATE  = 78357,
    SPELL_EXTINGUISH_FIRE       = 78369,
    TAXI_NODE_BOMBING_RUN       = 575
};

struct npc_ironforge_burning_bomber : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        Player* player = caster->ToPlayer();
        if (spell->Id != SPELL_EXTINGUISH_FIRE || !player || !me->HasAura(SPELL_BURNING_BOMBER_STATE) ||
            player->GetQuestStatus(QUEST_EXTINGUISH_THE_FIRES) != QUEST_STATUS_INCOMPLETE)
            return;

        me->RemoveAurasDueToSpell(SPELL_BURNING_BOMBER_STATE);
        player->KilledMonsterCredit(me->GetEntry());
        me->DespawnOrUnsummon(1s, 30s);
    }
};

class spell_ironforge_iron_hammer_bomb : public SpellScript
{
    SpellCastResult CheckFlight()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || !player->IsInFlight() || player->m_taxi.GetTaxiSource() != TAXI_NODE_BOMBING_RUN ||
            player->GetQuestStatus(QUEST_STRIKING_BACK) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_NOT_HERE;
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_ironforge_iron_hammer_bomb::CheckFlight);
    }
};

// Grimaxe and the golem are separate database spawns with independent respawns.
// Only the command golem carries him. The bombing targets use entry 42003.
struct npc_ironforge_grimaxe_golem : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        _general.Clear();
        me->SetImmuneToNPC(true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_general.IsEmpty())
        {
            if (_retry <= diff)
            {
                _retry = 1000;
                if (Creature* general = me->FindNearestCreature(NPC_GENERAL_GRIMAXE, 12.0f))
                {
                    if (!general->GetVehicle() && !general->IsInCombat())
                    {
                        _general = general->GetGUID();
                        general->SetImmuneToAll(true);
                        general->SetReactState(REACT_PASSIVE);
                        general->EnterVehicle(me, 0);
                    }
                }
            }
            else
                _retry -= diff;
        }
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

    void JustDied(Unit* killer) override
    {
        Creature* general = ObjectAccessor::GetCreature(*me, _general);
        if (!general)
            general = me->FindNearestCreature(NPC_GENERAL_GRIMAXE, 15.0f);
        if (!general || !general->IsAlive())
            return;

        Position pos = me->GetPosition();
        general->SetHomePosition(me->GetHomePosition());
        if (general->GetVehicleBase() == me)
            general->ExitVehicle(&pos);
        else
            general->NearTeleportTo(pos);
        general->SetImmuneToAll(false);
        general->SetReactState(REACT_AGGRESSIVE);
        if (killer && general->IsValidAttackTarget(killer))
            general->AI()->AttackStart(killer);
    }

private:
    ObjectGuid _general;
    uint32 _retry = 1;
};

enum HighSeat
{
    QUEST_DEMANDING_ANSWERS     = 26112,
    QUEST_SEIZE_THE_AMBASSADOR  = 26118,
    NPC_MOIRA                   = 42129,
    NPC_MURADIN                 = 42928,
    NPC_FALSTAD                 = 42131,
    NPC_ARRIVAL_CREDIT          = 42152,
    NPC_PRISONER                = 42153,
    NPC_IRONFORGE_GUARD         = 5595,
    SPELL_ARREST_CREDIT         = 78642
};

struct npc_high_seat_moira : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void QuestReward(Player* player, Quest const* quest, uint32 /*option*/) override
    {
        if (quest->GetQuestId() != QUEST_DEMANDING_ANSWERS || _speaking)
            return;

        _speaking = true;
        me->Say(42005, player);
        CouncilLine(5s, NPC_MOIRA, 42006);
        CouncilLine(10s, NPC_MURADIN, 42007);
        CouncilLine(15s, NPC_MURADIN, 42008);
        CouncilLine(20s, NPC_MURADIN, 42012);
        CouncilLine(26s, NPC_FALSTAD, 42017);
        CouncilLine(32s, NPC_MOIRA, 42022);
        CouncilLine(38s, NPC_MOIRA, 42026);
        CouncilLine(45s, NPC_MOIRA, 42028);
        _scheduler.Schedule(50s, [this](TaskContext) { _speaking = false; });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    void CouncilLine(Seconds delay, uint32 entry, uint32 text)
    {
        _scheduler.Schedule(delay, [this, entry, text](TaskContext)
        {
            if (Creature* speaker = entry == NPC_MOIRA ? me : me->FindNearestCreature(entry, 30.0f))
                speaker->Say(text);
        });
    }

    TaskScheduler _scheduler;
    bool _speaking = false;
};

// Arrest (78628) summons a separate prisoner for each player. Leave the
// quest target at the embassy available for other arrests and retries.
struct npc_arrested_slaghammer : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void IsSummonedBy(Unit* summoner) override
    {
        _escort = summoner->GetGUID();
        std::list<Creature*> prisoners;
        summoner->GetCreatureListWithEntryInGrid(prisoners, NPC_PRISONER, 100.0f);
        for (Creature* other : prisoners)
            if (other != me && other->IsSummon() && other->ToTempSummon()->GetSummonerGUID() == _escort)
                other->DespawnOrUnsummon();

        me->Say(42046, summoner);
        me->GetMotionMaster()->MoveFollow(summoner, 2.0f, 3.14f, false, true, false, MOTION_SLOT_ACTIVE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_delivered)
        {
            _scheduler.Update(diff);
            return;
        }

        if (_check > diff)
        {
            _check -= diff;
            return;
        }
        _check = 500;
        Player* player = ObjectAccessor::GetPlayer(*me, _escort);
        if (!player || !player->IsAlive() || player->GetQuestStatus(QUEST_SEIZE_THE_AMBASSADOR) != QUEST_STATUS_INCOMPLETE ||
            !me->IsWithinDistInMap(player, 80.0f))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!me->IsWithinDistInMap(player, 25.0f))
        {
            me->NearTeleportTo(player->GetPosition());
            me->GetMotionMaster()->MoveFollow(player, 2.0f, 3.14f, false, true, false, MOTION_SLOT_ACTIVE);
            return;
        }

        Creature* moira = player->FindNearestCreature(NPC_MOIRA, 40.0f);
        if (!moira || !me->IsWithinDistInMap(player, 12.0f) ||
            (!player->FindNearestCreature(NPC_ARRIVAL_CREDIT, 12.0f) && !player->IsWithinDistInMap(moira, 14.0f)))
            return;

        DoCastSelf(SPELL_ARREST_CREDIT, true);
        _delivered = true;
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(1, -4867.5f, -1032.0f, 505.8f);
        std::list<Creature*> guards;
        me->GetCreatureListWithEntryInGrid(guards, NPC_IRONFORGE_GUARD, 26.0f);
        if (!guards.empty())
        {
            guards.front()->Say(42039);
            if (guards.size() > 1)
            {
                Creature* guard = guards.back();
                guard->m_Events.AddEventAtOffset([guard] { guard->Say(42040); }, 3s);
            }
        }
        _scheduler.Schedule(7s, [this](TaskContext)
        {
            if (Creature* queen = me->FindNearestCreature(NPC_MOIRA, 40.0f))
            {
                me->SetFacingToObject(queen);
                queen->Say(42044, me);
            }
        });
        _scheduler.Schedule(13s, [this](TaskContext) { me->Say(42043); });
        _scheduler.Schedule(18s, [this](TaskContext)
        {
            if (Creature* guard = me->FindNearestCreature(NPC_IRONFORGE_GUARD, 35.0f))
                guard->Say(42048, me);
            me->GetMotionMaster()->MovePoint(2, -4846.55f, -1046.49f, 502.27f);
            me->DespawnOrUnsummon(6s);
        });
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _escort;
    bool _delivered = false;
    uint32 _check = 500;
};
}

void AddSC_dun_morogh()
{
    using namespace DunMorogh;
    new npc_frozen_mountaineer();
    new npc_sanitron_500();
    RegisterCreatureAI(npc_high_seat_moira);
    RegisterCreatureAI(npc_arrested_slaghammer);
    RegisterCreatureAI(npc_ironforge_burning_bomber);
    RegisterSpellScript(spell_ironforge_iron_hammer_bomb);
    RegisterCreatureAI(npc_ironforge_grimaxe_golem);
    RegisterCreatureAI(npc_sergeant_flinthammer);
    RegisterCreatureAI(npc_grizzled_den_mountaineer);
    RegisterSpellScript(spell_dun_morogh_frostmane_objective);
    RegisterSpellScript(spell_dun_morogh_personnel_launcher);
    RegisterCreatureAI(npc_amberstill_stolen_ram);
    RegisterCreatureAI(npc_brewnall_jarvi_shadowstep);
    RegisterCreatureAI(npc_iceflow_razlo_crushcog);
    RegisterCreatureAI(npc_iceflow_mekkatorque);
    RegisterCreatureAI(npc_iceflow_orbital_target);
    RegisterCreatureAI(npc_dun_morogh_toxic_pool);
    RegisterCreatureAI(npc_gs_9x_multi_bot);
}
