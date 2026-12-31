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
#include "ConditionMgr.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "GameObjectAI.h"
#include "GameObject.h"

namespace Gilneas::Chapter2
{
enum GilneasInvasionCamera
{
    CINEMATIC_FORSAKEN_INVASION = 168
};

struct go_gilneas_invasion_camera : public GameObjectAI
{
    go_gilneas_invasion_camera(GameObject* go) : GameObjectAI(go) { }

    bool OnReportUse(Player* player) override
    {
        player->SendCinematicStart(CINEMATIC_FORSAKEN_INVASION);
        return true;
    }
};

enum HorridAbomination
{
    // Horrid Abomination
    SPELL_KEG_PLACED                    = 68555,
    SPELL_ABOMINATION_KILL_ME           = 68558,
    SPELL_RANDOM_CIRCUMFERENCE_POISON   = 42266,
    SPELL_RANDOM_CIRCUMFERENCE_BONE     = 42267,
    SPELL_RANDOM_CIRCUMFERENCE_BONE_2   = 42274,
    SPELL_HORRID_ABOMINATION_EXPLOSION  = 68560,
    SPELL_RESTITCHING                   = 68864,

    QUEST_HORRID_ABOMINATION_CREDIT     = 36233,

    SAY_KEG_PLACED                      = 0,
    EVENT_ABOMINATION_KILL_ME           = 1,

    // Prince Liam Greymane
    SPELL_SHOOT                         = 68559
};

struct npc_gilneas_horrid_abomination : public ScriptedAI
{
    npc_gilneas_horrid_abomination(Creature* creature) : ScriptedAI(creature)
    {
        Initialize();
    }

    void Initialize()
    {
        _playerGUID = ObjectGuid::Empty;
        _allowEvents = false;
    }

    void Reset() override
    {
        Initialize();
        me->GetMotionMaster()->MoveRandom(6.0f);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        switch (spell->Id)
        {
            case SPELL_KEG_PLACED:
                Talk(SAY_KEG_PLACED);
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->GetMotionMaster()->InitDefault();
                me->StopMoving();
                _playerGUID = caster->GetGUID();
                _allowEvents = true;
                _events.ScheduleEvent(EVENT_ABOMINATION_KILL_ME, Seconds(2));
                break;
            case SPELL_SHOOT:
                if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGUID))
                    player->KilledMonsterCredit(QUEST_HORRID_ABOMINATION_CREDIT);

                me->RemoveAurasDueToSpell(SPELL_KEG_PLACED);

                for (uint8 i = 0; i < 11; i++)
                    DoCastSelf(SPELL_RANDOM_CIRCUMFERENCE_POISON, true);

                for (uint8 i = 0; i < 6; i++)
                    DoCastSelf(SPELL_RANDOM_CIRCUMFERENCE_BONE, true);

                for (uint8 i = 0; i < 4; i++)
                    DoCastSelf(SPELL_RANDOM_CIRCUMFERENCE_BONE_2, true);

                DoCastSelf(SPELL_HORRID_ABOMINATION_EXPLOSION, true);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                me->DespawnOrUnsummon(Seconds(5));
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        if (damage >= me->GetHealth())
        {
            damage = 0;
            if (!me->HasUnitState(UNIT_STATE_CASTING) && !me->HasAura(SPELL_RESTITCHING))
                DoCastSelf(SPELL_RESTITCHING);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !_allowEvents)
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ABOMINATION_KILL_ME:
                    DoCastAOE(SPELL_ABOMINATION_KILL_ME, true);
                    break;
                default:
                    break;
            }
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    ObjectGuid _playerGUID;
    bool _allowEvents;
};

enum SaveTheChildren
{
    SPELL_GILNEAS_QUEST_SAVE_JAMES      = 68596,
    SPELL_GILNEAS_QUEST_SAVE_CYNTHIA    = 68597,
    SPELL_GILNEAS_QUEST_SAVE_ASHLEY     = 68598,

    NPC_CYNTHIA                         = 36287,
    NPC_ASHLEY                          = 36288,
    NPC_JAMES                           = 36289,

    SAY_CHILD_RESCUED                   = 0,
    EVENT_TALK_RESCUED                  = 1,
    EVENT_RUN_TO_BASEMENT               = 2,
    EVENT_CRY                           = 3,

    POINT_BASEMENT_1                    = 1,
    POINT_BASEMENT_2                    = 2,
};

Position const JamesEscapePos = { -1913.021f, 2558.333f, 1.511007f };

Position const AshleyEscapePos[] =
{
    { -1923.283f, 2552.308f, 12.73581f }, // Ashley Point 1
    { -1920.023f, 2558.055f, 7.076692f }  // Ashley Point 2
};

Position const CynthiaEscapePos[] =
{
    { -1969.23f,  2517.465f, 2.580818f }, // Cynthia Point 1
    { -1947.472f, 2515.521f, 2.318746f }, // Cynthia Point 2
    { -1926.536f, 2519.312f, 2.246772f }  // Cynthia Point 3
};

class spell_gilneas_quest_save_the_children : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GILNEAS_QUEST_SAVE_JAMES });
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
        {
            if (Player* player = caster->ToPlayer())
            {
                Unit* target = GetHitUnit();
                player->Talk(GetSpellInfo()->Effects[effIndex].BasePoints, CHAT_MSG_SAY, 0.0f, target);
                player->KilledMonsterCredit(target->GetEntry());
            }
        }
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_GILNEAS_QUEST_SAVE_JAMES)
            OnEffectHitTarget.Register(&spell_gilneas_quest_save_the_children::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        else
            OnEffectHitTarget.Register(&spell_gilneas_quest_save_the_children::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

struct npc_gilneas_save_the_children : public ScriptedAI
{
    npc_gilneas_save_the_children(Creature* creature) : ScriptedAI(creature)
    {
        Initialize();
    }

    void Initialize()
    {
        _playerGUID = ObjectGuid::Empty;
    }

    void Reset() override
    {
        Initialize();
        if (me->GetEntry() == NPC_CYNTHIA)
            _events.ScheduleEvent(EVENT_CRY, Seconds(1));
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        switch (spell->Id)
        {
            case SPELL_GILNEAS_QUEST_SAVE_JAMES:
            case SPELL_GILNEAS_QUEST_SAVE_CYNTHIA:
            case SPELL_GILNEAS_QUEST_SAVE_ASHLEY:
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                _playerGUID = caster->GetGUID();
                _events.ScheduleEvent(EVENT_TALK_RESCUED, Seconds(2) + Milliseconds(500));
                _events.CancelEvent(EVENT_CRY);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_BASEMENT_1:
                if (me->GetEntry() == NPC_ASHLEY)
                    me->GetMotionMaster()->MovePoint(0, AshleyEscapePos[1], true);
                else
                    me->GetMotionMaster()->MovePoint(POINT_BASEMENT_2, CynthiaEscapePos[1], true);
                break;
            case POINT_BASEMENT_2:
                me->GetMotionMaster()->MovePoint(0, CynthiaEscapePos[2], true);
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
                case EVENT_TALK_RESCUED:
                    Talk(SAY_CHILD_RESCUED, ObjectAccessor::GetPlayer(*me, _playerGUID));
                    _events.ScheduleEvent(EVENT_RUN_TO_BASEMENT, me->GetEntry() == NPC_JAMES ? Seconds(3) + Milliseconds(600) : Seconds(2) + Milliseconds(300));
                    break;
                case EVENT_RUN_TO_BASEMENT:
                    switch (me->GetEntry())
                    {
                        case NPC_JAMES:
                            me->GetMotionMaster()->MovePoint(0, JamesEscapePos, true);
                            me->DespawnOrUnsummon(Seconds(5) + Milliseconds(200));
                            break;
                        case NPC_ASHLEY:
                            me->GetMotionMaster()->MovePoint(POINT_BASEMENT_1, AshleyEscapePos[0], true);
                            me->DespawnOrUnsummon(Seconds(3) + Milliseconds(800));
                            break;
                        case NPC_CYNTHIA:
                            me->GetMotionMaster()->MovePoint(POINT_BASEMENT_1, CynthiaEscapePos[0], true);
                            me->DespawnOrUnsummon(Seconds(8) + Milliseconds(500));
                            break;
                        default:
                            break;
                    }
                    break;
                case EVENT_CRY:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_CRY);
                    _events.Repeat(Seconds(1), Seconds(1) + Milliseconds(500));
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _playerGUID;
};

enum ForsakenCatapult
{
    NPC_FORSAKEN_MACHINIST  = 36292,

    SPELL_FIERY_BOULDER     = 68591,
    SPELL_LAUNCH_INTERNAL   = 96114,
    SPELL_LAUNCH_INTERNAL_2 = 96185,
    SPELL_LAUNCH            = 66251,

    EVENT_FIERY_BOULDER     = 1,
    EVENT_CHECK_AREA        = 2,

    SEAT_0                  = 0,

    SAY_WARN_OUT_OF_AREA    = 0,

    AREA_ID_DUSKMIST_SHORE  = 5720
};

struct npc_gilneas_forsaken_catapult : public VehicleAI
{
    npc_gilneas_forsaken_catapult(Creature* creature) : VehicleAI(creature)
    {
        Initialize();
    }

    void Initialize()
    {
        _preparedDespawn = false;
        _hasDestination = false;
    }

    void Reset() override
    {
        Initialize();
        _events.ScheduleEvent(EVENT_FIERY_BOULDER, Milliseconds(1), Seconds(7));
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger)
            return;

        if (passenger->GetEntry() == NPC_FORSAKEN_MACHINIST)
        {
            if (apply)
            {
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                passenger->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                if (Creature* creature = passenger->ToCreature())
                    creature->SetReactState(REACT_PASSIVE);
            }
            else
            {
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                me->SetFaction(FACTION_FRIENDLY);
                _events.CancelEvent(EVENT_FIERY_BOULDER);
            }
        }
        else if (passenger->GetTypeId() == TYPEID_PLAYER && !apply)
            me->DespawnOrUnsummon(Seconds(9));
        else if (passenger->GetTypeId() == TYPEID_PLAYER && apply)
            _events.ScheduleEvent(EVENT_CHECK_AREA, Milliseconds(1));
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spell) override
    {
        switch (spell->Id)
        {
            case SPELL_LAUNCH_INTERNAL:
                DoCastSelf(SPELL_LAUNCH_INTERNAL_2, true);
                break;
            default:
                break;
        }
    }

    void SetTargetDestination(Position pos)
    {
        _targetPos = pos;
        _hasDestination = true;
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spell) override
    {
        Unit* unitTarget = target->ToUnit();
        if (!unitTarget)
            return;

        switch (spell->Id)
        {
            case SPELL_LAUNCH:
                if (_hasDestination && unitTarget->GetVehicleBase() == me)
                {
                    _hasDestination = false;
                    unitTarget->ExitVehicle();
                    unitTarget->GetMotionMaster()->MoveJump(_targetPos, 58.62504f, 12.75955f);
                }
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
                case EVENT_FIERY_BOULDER:
                    DoCastAOE(SPELL_FIERY_BOULDER);
                    _events.Repeat(Seconds(7), Seconds(8));
                    break;
                case EVENT_CHECK_AREA:
                    if (me->GetAreaId() != AREA_ID_DUSKMIST_SHORE)
                    {
                        if (!_preparedDespawn)
                        {
                            if (Vehicle* vehicle = me->GetVehicleKit())
                                if (Unit* passenger = vehicle->GetPassenger(SEAT_0))
                                    Talk(SAY_WARN_OUT_OF_AREA, passenger);

                            _preparedDespawn = true;
                        }
                        else
                            me->DespawnOrUnsummon();

                        _events.Repeat(Seconds(10));
                    }
                    else
                    {
                        if (_preparedDespawn)
                        {
                            _preparedDespawn = false;
                            _events.Repeat(Seconds(2));
                        }
                        else
                            _events.Repeat(Seconds(2));
                    }
                    break;
                default:
                    break;
            }
        }

    }
private:
    EventMap _events;
    Position _targetPos;
    bool _hasDestination;
    bool _preparedDespawn;
};

class spell_gilneas_launch : public SpellScript
{
    void TransferDestination(SpellEffIndex /*effIndex*/)
    {
        if (GetExplTargetDest())
            if (npc_gilneas_forsaken_catapult* catapult = CAST_AI(npc_gilneas_forsaken_catapult, GetCaster()->GetAI()))
                catapult->SetTargetDestination(GetExplTargetDest()->GetPosition());
    }

    void Register() override
    {
        OnEffectLaunch.Register(&spell_gilneas_launch::TransferDestination, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class FireBoulderInFrontCheck
{
    public:
        FireBoulderInFrontCheck(Unit* _caster) : caster(_caster) { }

        bool operator()(WorldObject* object)
        {
            if (Unit* target = object->ToUnit())
                return (!caster->isInFront(target, float(M_PI * 0.3f)));

            return false;
        }
    private:
        Unit* caster;

};

class spell_gilneas_fiery_boulder : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        targets.remove_if(FireBoulderInFrontCheck(GetCaster()));

        if (targets.empty())
            return;

        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_gilneas_fiery_boulder::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

enum LeaderOfThePack
{
    NPC_ATTACK_MASTIFF = 36405
};

Position const AttackMastiffSummonPositions[] =
{
    { -1944.483f, 2656.656f, 1.051441f,  1.691914f  },
    { -1956.602f, 2649.942f, 1.374257f,  1.441419f  },
    { -1973.627f, 2654.836f, -0.6995407f, 1.098437f },
    { -1983.201f, 2662.242f, -1.66652f,  0.8627869f },
    { -1994.557f, 2672.134f, -2.303949f, 0.5766099f },
    { -1949.314f, 2642.024f, 1.299083f,  1.580745f  },
    { -1972.606f, 2639.383f, 1.211673f,  1.217789f  },
    { -1997.009f, 2650.811f, -1.030188f, 0.8184887f },
    { -2006.259f, 2663.115f, -2.00431f,  0.5941383f },
    { -1945.504f, 2653.386f, 1.177739f,  1.675516f  }
};

class spell_gilneas_call_attack_mastiff : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
        {
            for (uint8 i = 0; i < 10; i++)
                if (Creature* mastiff = caster->SummonCreature(NPC_ATTACK_MASTIFF, AttackMastiffSummonPositions[i], TEMPSUMMON_TIMED_DESPAWN, 60000))
                    mastiff->AI()->AttackStart(GetHitUnit());
        }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gilneas_call_attack_mastiff::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_gilneas_forcecast_cataclysm_1 : public SpellScript
{
    void HandleForcecast(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, GetSpellInfo()->Effects[effIndex].TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gilneas_forcecast_cataclysm_1::HandleForcecast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

class SummonerTargetSelector
{
public:
    SummonerTargetSelector(Unit* caster) : _caster(caster) { }

    bool operator() (WorldObject* target)
    {
        if (target->GetTypeId() != TYPEID_UNIT)
            return true;

        if (TempSummon* summon = target->ToUnit()->ToTempSummon())
            if (summon->GetSummoner() == _caster)
                return false;

        return true;
    }

private:
    Unit* _caster;
};

class spell_gilneas_worgen_intro_completion : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        targets.remove_if(SummonerTargetSelector(GetCaster()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_gilneas_worgen_intro_completion::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

enum GaspingForBreath
{
    NPC_DROWNING_WATCHMAN        = 36440,
    NPC_DROWNING_WATCHMAN_CREDIT = 36450,
    QUEST_GASPING_FOR_BREATH = 14395,
    SPELL_RESCUE_DROWNING_WATCHMAN = 68735,
    SPELL_SAVE_DROWNING_MILITIA_EFFECT = 68737,
    SPELL_DROWNING_MILITIA_DUMMY     = 68739,
    SPELL_DROWNING_VEHICLE_EXIT_DUMMY= 68741
};

// 68737 Save Drowning Militia Effect
class spell_gilneas_save_drowning_milita_effect : public SpellScript
{
    void HandleScript(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        if (Player* player = GetHitPlayer())
            player->KilledMonsterCredit(NPC_DROWNING_WATCHMAN_CREDIT);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gilneas_save_drowning_milita_effect::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 68741 Drowning Vehicle Exit Dummy
class spell_gilneas_drowning_vehicle_exit_dummy : public SpellScript
{
    void HandleScript(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        if (Player* player = GetHitPlayer())
            player->RemoveAurasDueToSpell(SPELL_RESCUE_DROWNING_WATCHMAN);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Unit* unit = GetHitUnit())
            unit->ExitVehicle();
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gilneas_drowning_vehicle_exit_dummy::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnEffectHitTarget.Register(&spell_gilneas_drowning_vehicle_exit_dummy::HandleHit, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

class at_gasping_for_breath : public AreaTriggerScript
{
public:
    at_gasping_for_breath() : AreaTriggerScript("at_gasping_for_breath") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (player->GetQuestStatus(QUEST_GASPING_FOR_BREATH) != QUEST_STATUS_INCOMPLETE || !player->HasAura(SPELL_RESCUE_DROWNING_WATCHMAN))
            return false;

        if (Vehicle* vehicle = player->GetVehicleKit())
            if (Unit* passenger = vehicle->GetPassenger(SEAT_0); passenger && passenger->GetEntry() == NPC_DROWNING_WATCHMAN)
            {
                player->CastSpell(passenger, SPELL_DROWNING_MILITIA_DUMMY, true);
                player->CastSpell(passenger, SPELL_DROWNING_VEHICLE_EXIT_DUMMY, true);
                player->CastSpell(player, SPELL_SAVE_DROWNING_MILITIA_EFFECT, true);
            }

        return true;
    }
};

enum GrandmasCat
{
    QUEST_GRANDMAS_CAT      = 14401,
    NPC_LUCIUS_THE_CRUEL    = 36461,
    NPC_GRANDMA_WAHL        = 36458,
    NPC_GRANDMA_WORGEN      = 36462,
    SPELL_INTERACT_CHANCE   = 68743,

    SAY_LUCIUS_BAIT         = 0,
    SAY_GRANDMA_KITTY       = 0,

    EVENT_LUCIUS_ATTACK     = 1,
    EVENT_GRANDMA_ARRIVE,
    EVENT_GRANDMA_INTERVENE
};

Position const LuciusSpawn = { -2111.53f, 2329.95f, 7.39035f, 0.220381f };
Position const GrandmaArrival = { -2098.37f, 2352.07f, 7.16064f, 4.92618f };

struct npc_gilneas_chance : public PassiveAI
{
    npc_gilneas_chance(Creature* creature) : PassiveAI(creature) { }

    bool IsAvailableFor(ObjectGuid player) const
    {
        return !_activePlayers.contains(player);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        Player* player = caster->ToPlayer();
        if (spell->Id != SPELL_INTERACT_CHANCE || !player || player->GetQuestStatus(QUEST_GRANDMAS_CAT) != QUEST_STATUS_INCOMPLETE ||
            !IsAvailableFor(player->GetGUID()))
            return;

        // Keep the pickup unavailable through the loot window. The quest item
        // comes from Lucius, and other players can still start their own fight.
        if (me->SummonCreature(NPC_LUCIUS_THE_CRUEL, LuciusSpawn, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60s, 0, player->GetGUID()))
        {
            _activePlayers.insert(player->GetGUID());
            me->ForceValuesUpdateAtIndex(UNIT_NPC_FLAGS);
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_LUCIUS_THE_CRUEL && _activePlayers.erase(summon->GetPrivateObjectOwner()))
            me->ForceValuesUpdateAtIndex(UNIT_NPC_FLAGS);
    }

private:
    GuidSet _activePlayers;
};

class condition_gilneas_chance : public ConditionScript
{
public:
    condition_gilneas_chance() : ConditionScript("condition_gilneas_chance") { }

    bool OnConditionCheck(Condition const* /*condition*/, ConditionSourceInfo& sourceInfo) override
    {
        WorldObject* clicker = sourceInfo.mConditionTargets[0];
        WorldObject* target = sourceInfo.mConditionTargets[1];
        if (clicker && target && target->IsCreature())
            if (auto* chance = CAST_AI(npc_gilneas_chance, target->ToCreature()->AI()))
                return chance->IsAvailableFor(clicker->GetGUID());

        return false;
    }
};

struct npc_gilneas_lucius_the_cruel : public ScriptedAI
{
    npc_gilneas_lucius_the_cruel(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        Talk(SAY_LUCIUS_BAIT, ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()));
        _events.ScheduleEvent(EVENT_LUCIUS_ATTACK, 3s);
        _events.ScheduleEvent(EVENT_GRANDMA_ARRIVE, 5s);
        _events.ScheduleEvent(EVENT_GRANDMA_INTERVENE, 7s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (Creature* grandma = ObjectAccessor::GetCreature(*me, _grandmaGUID))
            grandma->DespawnOrUnsummon();

        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner());
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 65.0f) ||
            player->GetQuestStatus(QUEST_GRANDMAS_CAT) != QUEST_STATUS_INCOMPLETE)
        {
            EnterEvadeMode(EVADE_REASON_OTHER);
            return;
        }

        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_LUCIUS_ATTACK:
                    // Preserve the rescuing player's loot even if Grandma lands every hit.
                    me->SetLootRecipient(player);
                    me->SetImmuneToPC(false);
                    me->SetReactState(REACT_DEFENSIVE);
                    AttackStart(player);
                    break;
                case EVENT_GRANDMA_ARRIVE:
                    // Leave the public questgiver at Wahl Cottage.
                    if (Creature* grandma = player->SummonCreature(NPC_GRANDMA_WAHL, GrandmaArrival, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 8s, 0, player->GetGUID()))
                    {
                        _grandmaGUID = grandma->GetGUID();
                        grandma->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
                        grandma->SetReactState(REACT_PASSIVE);
                        grandma->SetFacingToObject(me);
                        grandma->AI()->Talk(SAY_GRANDMA_KITTY, player);
                    }
                    break;
                case EVENT_GRANDMA_INTERVENE:
                    if (Creature* grandma = ObjectAccessor::GetCreature(*me, _grandmaGUID))
                        if (grandma->UpdateEntry(NPC_GRANDMA_WORGEN))
                        {
                            grandma->SetFullHealth();
                            grandma->SetReactState(REACT_DEFENSIVE);
                            grandma->AI()->AttackStart(me);
                            me->LowerPlayerDamageReq(me->GetMaxHealth());
                        }
                    break;
                default:
                    break;
            }
        }

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    ObjectGuid _grandmaGUID;
    EventMap _events;
};

enum MountainHorse
{
    QUEST_THE_HUNGRY_ETTIN      = 14416,
    NPC_MOUNTAIN_HORSE          = 36540,
    NPC_MOUNTAIN_HORSE_FOLLOWER = 36555,
    NPC_MOUNTAIN_HORSE_RESCUED  = 36560,
    NPC_LORNA_CROWLEY           = 36457,
    SPELL_ROPE_CHANNEL          = 68940,
    REQUIRED_HORSES             = 5
};

struct npc_mountain_horse : public VehicleAI
{
    npc_mountain_horse(Creature* creature) : VehicleAI(creature) { }

    bool CanRoundUp(Creature* target) const
    {
        if (!target || target == me || target->GetEntry() != NPC_MOUNTAIN_HORSE || !target->IsAlive() ||
            !target->GetVehicleKit() || target->GetVehicleKit()->IsVehicleInUse() || target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
            return false;

        Player* rider = ObjectAccessor::GetPlayer(*me, _rider);
        return rider && rider->GetVehicleBase() == me && rider->GetQuestStatus(QUEST_THE_HUNGRY_ETTIN) == QUEST_STATUS_INCOMPLETE &&
            rider->GetReqKillOrCastCurrentCount(QUEST_THE_HUNGRY_ETTIN, NPC_MOUNTAIN_HORSE_RESCUED) + _followers.size() + 1 < REQUIRED_HORSES;
    }

    void RoundUp(Creature* target)
    {
        if (!CanRoundUp(target))
            return;

        if (Creature* follower = me->SummonCreature(NPC_MOUNTAIN_HORSE_FOLLOWER, *target, TEMPSUMMON_TIMED_DESPAWN, 5min, 0, _rider))
        {
            target->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            target->DespawnOrUnsummon(100ms, 60s);

            float angle = float(M_PI) + (float(_followers.size()) - 1.5f) * 0.5f;
            _followers.push_back(follower->GetGUID());
            follower->SetReactState(REACT_PASSIVE);
            follower->CastSpell(me, SPELL_ROPE_CHANNEL, true);
            follower->GetMotionMaster()->MoveFollow(me, 4.0f, angle, false, true);
        }
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        Player* rider = passenger->ToPlayer();
        if (!rider)
            return;

        if (apply)
        {
            _rider = rider->GetGUID();
            return;
        }

        if (_rider != rider->GetGUID())
            return;

        _rider.Clear();
        // The ridden horse counts as one. Only this rider's ropes count toward the rest.
        Creature* lorna = me->FindNearestCreature(NPC_LORNA_CROWLEY, 12.0f);
        bool delivered = lorna && rider->GetQuestStatus(QUEST_THE_HUNGRY_ETTIN) == QUEST_STATUS_INCOMPLETE;
        if (delivered)
            rider->KilledMonsterCredit(NPC_MOUNTAIN_HORSE_RESCUED);

        for (ObjectGuid guid : _followers)
            if (Creature* follower = ObjectAccessor::GetCreature(*me, guid))
            {
                if (delivered && follower->IsAlive() && follower->IsWithinDistInMap(lorna, 25.0f))
                    rider->KilledMonsterCredit(NPC_MOUNTAIN_HORSE_RESCUED);
                follower->DespawnOrUnsummon();
            }

        _followers.clear();
        if (delivered)
            me->DespawnOrUnsummon(500ms, 60s);
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);
        if (_rider.IsEmpty())
            return;

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }

        _checkTimer = 500;
        std::erase_if(_followers, [this](ObjectGuid guid) { return !ObjectAccessor::GetCreature(*me, guid); });
        if (Player* player = ObjectAccessor::GetPlayer(*me, _rider))
            if (player->GetQuestStatus(QUEST_THE_HUNGRY_ETTIN) != QUEST_STATUS_INCOMPLETE || me->FindNearestCreature(NPC_LORNA_CROWLEY, 12.0f))
                player->ExitVehicle();
    }

private:
    ObjectGuid _rider;
    GuidVector _followers;
    uint32 _checkTimer = 500;
};

// 68903 - Round Up Horse
class spell_round_up_horse : public SpellScript
{
    npc_mountain_horse* GetMount() const
    {
        Unit* mount = GetCaster()->IsPlayer() ? GetCaster()->GetVehicleBase() : GetCaster();
        if (mount && mount->GetEntry() == NPC_MOUNTAIN_HORSE)
            return CAST_AI(npc_mountain_horse, mount->GetAI());
        return nullptr;
    }

    SpellCastResult CheckTarget()
    {
        npc_mountain_horse* mount = GetMount();
        Unit* target = GetExplTargetUnit();
        if (!mount || !target || !mount->CanRoundUp(target->ToCreature()))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void HandleTrigger(SpellEffIndex effIndex)
    {
        // Replace 68908's untracked summon with a follower owned by this ride.
        PreventHitDefaultEffect(effIndex);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (npc_mountain_horse* mount = GetMount())
            mount->RoundUp(GetHitCreature());
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_round_up_horse::CheckTarget);
        OnEffectLaunch.Register(&spell_round_up_horse::HandleTrigger, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget.Register(&spell_round_up_horse::HandleTrigger, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectHitTarget.Register(&spell_round_up_horse::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

}

void AddSC_gilneas_chapter_2()
{
    using namespace Gilneas::Chapter2;
    RegisterGameObjectAI(go_gilneas_invasion_camera);
    RegisterCreatureAI(npc_gilneas_horrid_abomination);
    RegisterCreatureAI(npc_gilneas_save_the_children);
    RegisterCreatureAI(npc_gilneas_forsaken_catapult);
    RegisterSpellScript(spell_gilneas_quest_save_the_children);
    RegisterSpellScript(spell_gilneas_launch);
    RegisterSpellScript(spell_gilneas_fiery_boulder);
    RegisterSpellScript(spell_gilneas_call_attack_mastiff);
    RegisterSpellScript(spell_gilneas_forcecast_cataclysm_1);
    RegisterSpellScript(spell_gilneas_worgen_intro_completion);
    RegisterSpellScript(spell_gilneas_save_drowning_milita_effect);
    RegisterSpellScript(spell_gilneas_drowning_vehicle_exit_dummy);
    new at_gasping_for_breath();
    RegisterCreatureAI(npc_gilneas_chance);
    new condition_gilneas_chance();
    RegisterCreatureAI(npc_gilneas_lucius_the_cruel);
    RegisterCreatureAI(npc_mountain_horse);
    RegisterSpellScript(spell_round_up_horse);
}
