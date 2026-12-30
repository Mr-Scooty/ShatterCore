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

#include "gilneas.h"
#include "ScriptMgr.h"
#include "CombatAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace Gilneas::Chapter1
{

/*######
## Quest 14098 - Evacuate the Merchant Square
######*/

enum FrightenedCitizen
{
    SAY_FRIGHTENED_CITIZEN_RESCUE   = 0,

    NPC_EVACUATION_STALKER_FIRST    = 35830,
    NPC_EVACUATION_STALKER_NEAR     = 35010,
    NPC_EVACUATION_STALKER_FAR      = 35011,
    NPC_RAMPAGING_WORGEN            = 35660,

    CREDIT_35830                    = 35830,

    POINT_STALKER_FIRST             = 1,
    POINT_STALKER_NEAR              = 2,
    POINT_STALKER_FAR               = 3,

    EVENT_TALK_FRIGHTENED           = 1,
    EVENT_MOVE_TO_NEAR_STALKER      = 2,
    EVENT_MOVE_TO_FAR_STALKER       = 3,
    EVENT_DESPAWN                   = 4
};

struct npc_frightened_citizen : public PassiveAI
{
    npc_frightened_citizen(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        if (Creature* stalkerNear = me->FindNearestCreature(NPC_EVACUATION_STALKER_FIRST, 20.0f))
            me->GetMotionMaster()->MovePoint(POINT_STALKER_FIRST, stalkerNear->GetPosition(), true);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_STALKER_FIRST:
                _events.ScheduleEvent(EVENT_TALK_FRIGHTENED, 1s);
                break;
            case POINT_STALKER_NEAR:
                _events.ScheduleEvent(EVENT_MOVE_TO_FAR_STALKER, 1ms);
                break;
            case POINT_STALKER_FAR:
                _events.ScheduleEvent(EVENT_DESPAWN, 1ms);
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
                case EVENT_TALK_FRIGHTENED:
                    if (Unit* summoner = me->ToTempSummon()->GetSummoner())
                    {
                        if (Player* player = summoner->ToPlayer())
                        {
                            player->KilledMonsterCredit(CREDIT_35830);
                            Talk(SAY_FRIGHTENED_CITIZEN_RESCUE, summoner);
                        }
                    }
                    _events.ScheduleEvent(EVENT_MOVE_TO_NEAR_STALKER, 2s);
                    break;
                case EVENT_MOVE_TO_NEAR_STALKER:
                    if (Creature* stalker = me->FindNearestCreature(NPC_EVACUATION_STALKER_FAR, 50.0f))
                        me->GetMotionMaster()->MovePoint(POINT_STALKER_FAR, stalker->GetPosition(), true);
                    else if (Creature* stalker = me->FindNearestCreature(NPC_EVACUATION_STALKER_NEAR, 100.0f))
                        me->GetMotionMaster()->MovePoint(POINT_STALKER_NEAR, stalker->GetPosition(), true);
                    break;
                case EVENT_MOVE_TO_FAR_STALKER:
                    if (Creature* stalker = me->FindNearestCreature(NPC_EVACUATION_STALKER_FAR, 500.0f))
                        me->GetMotionMaster()->MovePoint(POINT_STALKER_FAR, stalker->GetPosition(), true);
                    break;
                case EVENT_DESPAWN:
                    me->DespawnOrUnsummon();
                    break;
                default:
                    break;
            }
        }
    }
private:
    EventMap _events;
};

/*######
## Quest 14154 - By the Skin of his Teeth
######*/

enum GilneasPrison
{
    QUEST_BY_THE_SKIN_OF_HIS_TEETH  = 14154,

    NPC_LORD_DARIUS_CROWLEY         = 35077,
    NPC_TOBIAS_MISTMANTLE           = 35124,
    NPC_WORGEN_ALPHA                = 35167,
    NPC_WORGEN_ALPHA_ALTERNATE      = 35170,
    NPC_WORGEN_RUNT_SPELL           = 35188,
    NPC_WORGEN_RUNT                 = 35456,
    NPC_BLOODFANG_BLOODLETTER       = 35457,

    SPELL_GILNEAS_PRISON_PERIODIC   = 66894,
    SPELL_PRISON_TIMER              = 68218,
    SPELL_SUMMON_WORGEN_ALPHA       = 66836,
    SPELL_SUMMON_WORGEN_RUNT        = 66925,
    SPELL_ENRAGE                    = 8599,
    SPELL_HORRIFYING_HOWL           = 75355,

    POINT_ROOF_EDGE                 = 1,
    POINT_PRISON                    = 2
};

static Position const RuntSpellSummonJumpPos = { -1671.915f, 1446.734f, 52.28712f };

struct npc_gilneas_prison_worgen : public ScriptedAI
{
    explicit npc_gilneas_prison_worgen(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _playerGuid = summoner->GetGUID();
        // Keep the defenders on the prison while the pack is crossing the rooftops.
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToNPC(true);

        // These two come from the DB-targeted summon spells on the cathedral.
        if (me->GetEntry() == NPC_WORGEN_RUNT_SPELL)
            me->GetMotionMaster()->MoveJump(RuntSpellSummonJumpPos, 16.0f, 4.371286f, POINT_PRISON);
        else if (me->GetEntry() == NPC_WORGEN_ALPHA)
            RunToEdge(CathedralRoutes[2], false);
    }

    void RunToEdge(PrisonRoute const& route, bool fromHouse)
    {
        _landing = route.Landing;
        _jumpSpeedZ = fromHouse ? 19.2911f : frand(3.945607f, 4.852813f);
        me->GetMotionMaster()->MoveSmoothPath(POINT_ROOF_EDGE, route.Path.data(), route.Path.size());
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == EFFECT_MOTION_TYPE)
            _arrived = pointId;
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(5s);
    }

    void Land()
    {
        me->SetHomePosition(me->GetPosition());
        me->SetImmuneToNPC(false);
        me->SetReactState(REACT_DEFENSIVE);

        // Register every arrival with both defenders, even while they are fighting
        // another worgen. Normal damage and healing can still change the victim.
        for (uint32 entry : { NPC_LORD_DARIUS_CROWLEY, NPC_TOBIAS_MISTMANTLE })
            if (Creature* defender = me->FindNearestCreature(entry, 50.0f))
            {
                me->EngageWithTarget(defender);
                defender->EngageWithTarget(me);
            }

        if (!me->IsEngaged())
            if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
                if (me->IsWithinDistInMap(player, 40.0f))
                    me->EngageWithTarget(player);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_checkTimer <= diff)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
            if (!player || !player->IsAlive() || !player->HasAura(SPELL_PRISON_TIMER) ||
                player->GetQuestStatus(QUEST_BY_THE_SKIN_OF_HIS_TEETH) != QUEST_STATUS_INCOMPLETE)
            {
                me->DespawnOrUnsummon();
                return;
            }
            _checkTimer = 1000;
        }
        else
            _checkTimer -= diff;

        // Start the next motion after the previous spline has been finalized.
        if (_arrived == POINT_ROOF_EDGE)
            me->GetMotionMaster()->MoveJump(_landing, 16.0f, _jumpSpeedZ, POINT_PRISON);
        else if (_arrived == POINT_PRISON)
            Land();
        _arrived = 0;

        if (me->HasReactState(REACT_PASSIVE) || !UpdateVictim())
            return;

        bool alpha = me->GetEntry() == NPC_WORGEN_ALPHA || me->GetEntry() == NPC_WORGEN_ALPHA_ALTERNATE;
        if (alpha && !_howled && me->IsWithinMeleeRange(me->GetVictim()))
        {
            DoCastSelf(SPELL_HORRIFYING_HOWL);
            _howled = true;
        }

        if ((alpha || me->GetEntry() == NPC_WORGEN_RUNT) && !_enraged && me->HealthBelowPct(30))
        {
            DoCastSelf(SPELL_ENRAGE, true);
            Talk(0);
            _enraged = true;
        }

        DoMeleeAttackIfReady();
    }

private:
    ObjectGuid _playerGuid;
    Position _landing;
    float _jumpSpeedZ = 0.0f;
    uint32 _arrived = 0;
    uint32 _checkTimer = 1000;
    bool _howled = false;
    bool _enraged = false;
};

class spell_gilneas_prison_periodic_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GILNEAS_PRISON_PERIODIC, SPELL_PRISON_TIMER, SPELL_SUMMON_WORGEN_ALPHA, SPELL_SUMMON_WORGEN_RUNT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || !player->HasAura(SPELL_PRISON_TIMER) ||
            player->GetQuestStatus(QUEST_BY_THE_SKIN_OF_HIS_TEETH) != QUEST_STATUS_INCOMPLETE)
            return;

        // Effect 1 triggers the first wave before effect 2 applies the periodic aura.
        // The three subsequent waves arrive at 29-second intervals.
        AuraEffect const* periodic = player->GetAuraEffect(SPELL_GILNEAS_PRISON_PERIODIC, EFFECT_2);
        bool lateWave = periodic && periodic->GetTickNumber() >= 2;
        bool house = urand(0, 1) != 0;
        player->CastSpell(player, lateWave && !house ? SPELL_SUMMON_WORGEN_ALPHA : SPELL_SUMMON_WORGEN_RUNT, true);

        std::span<PrisonRoute const> routes = house ? std::span<PrisonRoute const>(HouseRoutes) : std::span<PrisonRoute const>(CathedralRoutes);
        for (size_t i = 0; i < routes.size(); ++i)
        {
            uint32 entry = NPC_WORGEN_RUNT;
            if (i == 0)
                entry = NPC_BLOODFANG_BLOODLETTER;
            else if (i == 1 && lateWave && house)
                entry = NPC_WORGEN_ALPHA_ALTERNATE;

            PrisonRoute const& route = routes[i];
            if (TempSummon* worgen = player->SummonCreature(entry, route.Path.front(), TEMPSUMMON_TIMED_DESPAWN, 70s))
                if (auto* ai = CAST_AI(npc_gilneas_prison_worgen, worgen->AI()))
                    ai->RunToEdge(route, house);
        }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gilneas_prison_periodic_dummy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

/*######
## Quest 14159 - The Rebel Lord's Arsenal
######*/

enum TheRebelLordsArsenal
{
    PHASE_ID_SUMMON         = 170,
    PHASE_ID_WOUND          = 171,
    NPC_LORNA_CROWLEY       = 35378,
    NPC_GENERIC_TRIGGER_LAB = 35374,

    SPELL_SHOOT_INSTAKILL   = 67593,
    SPELL_COSMETIC_ATTACK   = 42880,
    SPELL_PULL_TO           = 67357,

    EVENT_COSMETIC_ATTACK   = 1,
    EVENT_JUMP_TO_PLAYER,
    POINT_JOSIAH_LANDING
};

static Position const JosiahJumpPos = { -1796.63f, 1427.73f, 12.4624f };

struct npc_josiah_avery : public PassiveAI
{
    npc_josiah_avery(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        PhasingHandler::AddPhase(me, PHASE_ID_SUMMON, true);
        PhasingHandler::AddPhase(me, PHASE_ID_WOUND, true);
        _playerGuid = summoner->GetGUID();
        _events.ScheduleEvent(EVENT_COSMETIC_ATTACK, 500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != POINT_JOSIAH_LANDING || !me->IsAlive())
            return;

        if (Creature* lorna = me->FindNearestCreature(NPC_LORNA_CROWLEY, 30.0f, true))
        {
            // Summon Josiah creates a private worgen. Let Lorna target this one
            // for the triggered shot without making it visible to other players.
            ObjectGuid const owner = me->GetPrivateObjectOwner();
            me->SetPrivateObjectOwner(lorna->GetGUID());
            lorna->CastSpell(me, SPELL_SHOOT_INSTAKILL, true);
            me->SetPrivateObjectOwner(owner);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_COSMETIC_ATTACK:
                    if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
                    {
                        DoCast(player, SPELL_COSMETIC_ATTACK);
                        if (Creature* lorna = me->FindNearestCreature(NPC_LORNA_CROWLEY, 30.0f, true))
                            if (Creature* labTrigger = lorna->FindNearestCreature(NPC_GENERIC_TRIGGER_LAB, 5.0f, true))
                                labTrigger->CastSpell(player, SPELL_PULL_TO);

                        _events.ScheduleEvent(EVENT_JUMP_TO_PLAYER, 1s);
                    }
                    break;
                case EVENT_JUMP_TO_PLAYER:
                    me->GetMotionMaster()->MoveJump(JosiahJumpPos, 10.0f, 14.18636f, POINT_JOSIAH_LANDING);
                    break;
                default:
                    break;
            }
        }
    }
private:
    ObjectGuid _playerGuid;
    EventMap _events;
};

/*######
## Quest 14293 - Save Krennan Aranas
######*/

static Position const GreymanesHorseJumpPos = { -1676.16f, 1346.19f, 15.1349f };

enum GreymanesHorse
{
    SAY_ANNOUNCE_RESCUE     = 0,
    SAY_RESCUED             = 0,
    SAY_TRAPPED             = 0,

    PATH_KRENNAN_TREE       = 0,
    PATH_KRENNAN_BACK       = 1,

    EVENT_START_PATH_1      = 1,
    EVENT_START_PATH_2,
    EVENT_JUMP_TO_KRENNAN,
    EVENT_ANNOUNCE_RESCUE,
    EVENT_DISMOUNT_PLAYER,

    NPC_RESCUED_KRENNAN     = 35907,
    NPC_TRAPPED_KRENNAN     = 35753,
};

struct npc_greymanes_horse : public VehicleAI
{
    npc_greymanes_horse(Creature* creature) : VehicleAI(creature), _currentPath(PATH_KRENNAN_TREE) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (apply && passenger->GetTypeId() == TYPEID_PLAYER)
        {
            me->SetControlled(true, UNIT_STATE_ROOT);
            _events.ScheduleEvent(EVENT_START_PATH_1, 1s);
        }
        else if (apply && passenger->GetEntry() == NPC_RESCUED_KRENNAN)
            _events.ScheduleEvent(EVENT_START_PATH_2, 1s);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == EFFECT_MOTION_TYPE && pointId == pathSize1 && _currentPath == PATH_KRENNAN_TREE)
            _events.ScheduleEvent(EVENT_JUMP_TO_KRENNAN, 1ms);
        else if (type == EFFECT_MOTION_TYPE && pointId == pathSize2 && _currentPath == PATH_KRENNAN_BACK)
            _events.ScheduleEvent(EVENT_DISMOUNT_PLAYER, 1ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_PATH_1:
                    me->SetControlled(false, UNIT_STATE_ROOT);
                    _currentPath = PATH_KRENNAN_TREE;
                    me->GetMotionMaster()->MoveSmoothPath(pathSize1, greymanesHorsePath1, pathSize1);
                    break;
                case EVENT_JUMP_TO_KRENNAN:
                    me->GetMotionMaster()->MoveJump(GreymanesHorseJumpPos, 16.0f, 14.00968f);
                    _events.ScheduleEvent(EVENT_ANNOUNCE_RESCUE, 2s);
                    break;
                case EVENT_ANNOUNCE_RESCUE:
                    me->SetControlled(true, UNIT_STATE_ROOT);
                    if (Unit* passenger = me->GetVehicleKit()->GetPassenger(0))
                    {
                        Talk(SAY_ANNOUNCE_RESCUE, passenger);
                        if (Creature* krennan = me->FindNearestCreature(NPC_TRAPPED_KRENNAN, 30.0f, true))
                            krennan->AI()->Talk(SAY_TRAPPED, passenger);
                    }
                    break;
                case EVENT_START_PATH_2:
                    me->SetControlled(true, UNIT_STATE_ROOT);
                    _currentPath = PATH_KRENNAN_BACK;
                    me->GetMotionMaster()->MoveSmoothPath(pathSize2, greymanesHorsePath2, pathSize2);
                    break;
                case EVENT_DISMOUNT_PLAYER:
                    if (Unit* passenger = me->GetVehicleKit()->GetPassenger(1))
                    {
                        if (Unit* player = me->GetVehicleKit()->GetPassenger(0))
                        {
                            if (Creature* krennan = passenger->ToCreature())
                            {
                                std::vector<Unit*> storedAttackers;

                                for (Unit* attacker : me->getAttackers())
                                    storedAttackers.push_back(attacker);

                                for (Unit* attacker : storedAttackers)
                                {
                                    if (Creature* creature = attacker->ToCreature())
                                        if (creature->IsAIEnabled())
                                            creature->AI()->EnterEvadeMode();
                                }

                                player->ExitVehicle();
                                krennan->AddUnitState(UNIT_STATE_ROOT);
                                krennan->ExitVehicle();
                                krennan->AI()->Talk(SAY_RESCUED, me);
                                krennan->DespawnOrUnsummon(7s);
                            }
                        }
                    }
                    break;
                default:
                    break;
            }
        }
    }
private:
    EventMap _events;
    uint32 _currentPath;
};

/*######
## Quest 14212 - Sacrifices
######*/

enum CrowleysHorse
{
    EVENT_JUMP_OVER_BARRICADES_1 = 1,
    EVENT_JUMP_OVER_BARRICADES_2,
    EVENT_MOVE_PATH_MAIN_1,
    EVENT_MOVE_PATH_MAIN_2,
    EVENT_MOVE_OFF_PATH = 6,

    PATH_ID_CROWLEYS_HORSE_1    = 352310,
    PATH_ID_CROWLEYS_HORSE_2    = 352311,
    PATH_ID_CROWLEYS_HORSE_3    = 444280,

    SPELL_THROW_TORCH           = 67063,
    NPC_CROWLEYS_HORSE_2        = 44428,
};

static Position const CrowleysHorseJumpPos = { -1714.762f, 1673.16f, 20.49182f };
static Position const CrowleysHorseJumpPos2 = { -1566.71f, 1708.04f, 20.4849f };

struct npc_crowleys_horse : public VehicleAI
{
    npc_crowleys_horse(Creature* creature) : VehicleAI(creature), _currentPath(0) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (apply && passenger->GetTypeId() == TYPEID_PLAYER && me->GetEntry() != NPC_CROWLEYS_HORSE_2)
        {
            me->SetControlled(true, UNIT_STATE_ROOT);
            _events.ScheduleEvent(EVENT_JUMP_OVER_BARRICADES_1, 2s);
        }
        else if (apply && passenger->GetTypeId() == TYPEID_PLAYER)
        {
            me->SetControlled(true, UNIT_STATE_ROOT);
            _events.ScheduleEvent(EVENT_MOVE_OFF_PATH, 2s);
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == WAYPOINT_MOTION_TYPE && pointId == 14 && _currentPath == PATH_ID_CROWLEYS_HORSE_1)
            _events.ScheduleEvent(EVENT_JUMP_OVER_BARRICADES_2, 1s);
        else if (type == WAYPOINT_MOTION_TYPE && pointId == 15 && _currentPath == PATH_ID_CROWLEYS_HORSE_2)
            _events.ScheduleEvent(EVENT_DISMOUNT_PLAYER, 1ms);
        else if (type == WAYPOINT_MOTION_TYPE && pointId == 16 && _currentPath == PATH_ID_CROWLEYS_HORSE_3)
            _events.ScheduleEvent(EVENT_DISMOUNT_PLAYER, 1ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_JUMP_OVER_BARRICADES_1:
                    me->SetControlled(false, UNIT_STATE_ROOT);
                    me->GetMotionMaster()->MoveJump(CrowleysHorseJumpPos, 16.0f, 18.56182f);
                    _events.ScheduleEvent(EVENT_MOVE_PATH_MAIN_1, 2s);
                    break;
                case EVENT_MOVE_PATH_MAIN_1:
                    me->GetMotionMaster()->MovePath(PATH_ID_CROWLEYS_HORSE_1, false);
                    _currentPath = PATH_ID_CROWLEYS_HORSE_1;
                    break;
                case EVENT_JUMP_OVER_BARRICADES_2:
                    me->GetMotionMaster()->MoveJump(CrowleysHorseJumpPos2, 16.0f, 18.56182f);
                    _events.ScheduleEvent(EVENT_MOVE_PATH_MAIN_2, 2s);
                    break;
                case EVENT_MOVE_PATH_MAIN_2:
                    _currentPath = PATH_ID_CROWLEYS_HORSE_2;
                    me->GetMotionMaster()->MovePath(PATH_ID_CROWLEYS_HORSE_2, false);
                    break;
                case EVENT_DISMOUNT_PLAYER:
                {
                    std::set<Unit*> attackersCopy = me->getAttackers();
                    for (Unit* attacker : attackersCopy)
                    {
                        if (Creature* creature = attacker->ToCreature())
                            if (creature->IsAIEnabled())
                                creature->AI()->EnterEvadeMode();
                    }

                    me->RemoveAurasDueToSpell(VEHICLE_SPELL_RIDE_HARDCODED);
                    me->DespawnOrUnsummon(5s);
                    break;
                }
                case EVENT_MOVE_OFF_PATH:
                    me->SetControlled(false, UNIT_STATE_ROOT);
                    _currentPath = PATH_ID_CROWLEYS_HORSE_3;
                    me->GetMotionMaster()->MovePath(PATH_ID_CROWLEYS_HORSE_3, false);
                    break;
                default:
                    break;
            }
        }
    }
private:
    EventMap _events;
    uint32 _currentPath;
};

enum GileanCrow
{
    SPELL_GILNEAN_CROW      = 93275,
    EVENT_APPLY_HOVER_BYTES = 1,
    EVENT_FLY_AWAY_1        = 2,
    EVENT_FLY_AWAY_2        = 3,

    POINT_NONE              = 0,
    POINT_CROW_FLIGHT       = 1
};

struct npc_gilnean_crow : public PassiveAI
{
    npc_gilnean_crow(Creature* creature) : PassiveAI(creature) { }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_GILNEAN_CROW)
            _events.ScheduleEvent(EVENT_APPLY_HOVER_BYTES, 500ms);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_CROW_FLIGHT)
        {
            Position pos = me->GetRandomNearPosition(8.0f);
            pos.m_positionZ = me->GetPositionZ() + 10.0f;
            me->GetMotionMaster()->MovePoint(POINT_NONE, pos);
            me->DespawnOrUnsummon(14s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_APPLY_HOVER_BYTES:
                    me->SetStandState(UNIT_STAND_STATE_SIT);
                    me->SetAnimationTier(AnimationTier::Submerged);
                    _events.ScheduleEvent(EVENT_FLY_AWAY_1, 1s);
                    break;
                case EVENT_FLY_AWAY_1:
                {
                    Position pos = me->GetRandomNearPosition(7.0f);
                    pos.m_positionZ = me->GetPositionZ() + 8.0f;
                    me->GetMotionMaster()->MovePoint(POINT_CROW_FLIGHT, pos);
                    break;
                }
                default:
                    break;
            }
        }
    }
private:
    EventMap _events;
};
}

void AddSC_gilneas_chapter_1()
{
    using namespace Gilneas::Chapter1;
    RegisterCreatureAI(npc_frightened_citizen);
    RegisterCreatureAI(npc_gilneas_prison_worgen);
    RegisterSpellScript(spell_gilneas_prison_periodic_dummy);
    RegisterCreatureAI(npc_josiah_avery);
    RegisterCreatureAI(npc_greymanes_horse);
    RegisterCreatureAI(npc_crowleys_horse);
    RegisterCreatureAI(npc_gilnean_crow);
}
