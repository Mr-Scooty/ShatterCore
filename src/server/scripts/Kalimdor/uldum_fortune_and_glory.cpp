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
#include "Containers.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <array>
#include <cmath>
#include <iterator>
#include <list>
#include <map>
#include <vector>

namespace Uldum::FortuneAndGlory
{
enum Temple
{
    QUEST_FORTUNE_AND_GLORY     = 27748,
    MENU_HARRISON               = 12231,

    NPC_COLOSSUS                = 46646,
    NPC_HARRISON                = 46798,
    NPC_SCHNOTTZ                = 47160,
    NPC_RIFLEMAN                = 47067,
    NPC_BALLOON                 = 47223,
    NPC_LADDER                  = 47224,
    NPC_STATUE                  = 46644,
    NPC_FOCUSED_LASER           = 46669,
    NPC_SENSOR                  = 47048,
    NPC_CHOPPER                 = 47221,
    NPC_SUPPLIES                = 47222,

    GO_LANDSLIDE                = 206544,
    GO_BERSERKING               = 206564,
    GO_RESTORATION              = 206565,

    SPELL_STONEFORM             = 86985,
    SPELL_SWEEPING_ATTACK       = 87680,
    SPELL_SWEEPING_DAMAGE       = 88102,
    SPELL_SWEEPING_VISUAL       = 88105,
    SPELL_FORCE_PUNCH           = 87988,
    SPELL_SHADOW_STORM          = 87990,
    SPELL_SHOOT                 = 84837,
    SPELL_BOMB                  = 8858,
    SPELL_LASER_LEFT            = 86956,
    SPELL_LASER_RIGHT           = 87115,
    SPELL_LASER_DAMAGE          = 64683,

    EVENT_SWEEPING_ATTACK       = 1,
    EVENT_FORCE_PUNCH           = 2,
    EVENT_SHADOW_STORM          = 3,

    DATA_EVENT_ACTIVE           = 1
};

bool InEncounter(Player const* player)
{
    return player->IsAlive() && player->GetQuestStatus(QUEST_FORTUNE_AND_GLORY) == QUEST_STATUS_INCOMPLETE;
}

struct npc_uldum_jones_at_temple : PassiveAI
{
    npc_uldum_jones_at_temple(Creature* creature) : PassiveAI(creature) { }

    // The two spawns can load in either order. Do not bring Jones back
    // during the fight or while the Colossus is waiting to respawn.
    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }
        _check = 1000;

        Creature* boss = me->FindNearestCreature(NPC_COLOSSUS, 100.f);
        bool show = boss && !boss->AI()->GetData(DATA_EVENT_ACTIVE);
        if (show != me->IsVisible())
            me->SetVisible(show);
    }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != MENU_HARRISON || option)
            return false;

        CloseGossipMenuFor(player);
        if (InEncounter(player) && player->CanSeeOrDetect(me))
            if (Creature* boss = me->FindNearestCreature(NPC_COLOSSUS, 100.f))
                boss->AI()->SetGUID(player->GetGUID());

        return true;
    }

private:
    uint32 _check = 0;
};

struct npc_uldum_schnottz_rifleman : ScriptedAI
{
    npc_uldum_schnottz_rifleman(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return target->GetEntry() == NPC_COLOSSUS;
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* target = me->GetVictim();
        if (!target || !target->IsAlive() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        // Force Punch can leave the squad out of range. Run back into
        // formation once the knockback ends, then resume firing.
        if (me->GetExactDist(me->GetHomePosition()) > 4.f)
        {
            MovementGeneratorType type = me->GetMotionMaster()->GetCurrentMovementGeneratorType();
            if (type != EFFECT_MOTION_TYPE && type != POINT_MOTION_TYPE)
                me->GetMotionMaster()->MovePoint(0, me->GetHomePosition());

            return;
        }

        if (_bomb <= diff)
        {
            DoCast(target, SPELL_BOMB);
            _bomb = urand(14500, 16800);
            return;
        }
        _bomb -= diff;

        if (me->IsWithinMeleeRange(target))
            DoMeleeAttackIfReady();
        else if (_shoot <= diff)
        {
            DoCast(target, SPELL_SHOOT);
            _shoot = urand(2300, 3900);
        }
        else
            _shoot -= diff;
    }

private:
    uint32 _shoot = urand(0, 1500);
    uint32 _bomb = urand(6000, 10000);
};

struct npc_uldum_obsidian_colossus : ScriptedAI
{
    npc_uldum_obsidian_colossus(Creature* creature) : ScriptedAI(creature), _summons(creature)
    {
        SetCombatMovement(false);
        me->SetCorpseDelay(10);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_EVENT_ACTIVE && _stage != Stage::Statue;
    }

    void Reset() override
    {
        Cleanup();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetFullHealth();
        me->SetFacingTo(me->GetHomePosition().GetOrientation(), false);
        if (!me->HasAura(SPELL_STONEFORM))
            DoCastSelf(SPELL_STONEFORM, true);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        // Stoneform would prevent a normal move-home from completing.
        if (_EnterEvadeMode(why))
            Reset();
    }

    void JustSummoned(Creature* creature) override
    {
        _summons.Summon(creature);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (_stage == Stage::Combat && summon->GetEntry() == NPC_CHOPPER)
            DropSupplies(summon);
    }

    void SummonedCreatureDespawn(Creature* creature) override
    {
        _summons.Despawn(creature);
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (_stage != Stage::Statue || !me->IsAlive())
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, guid);
        if (!player || !InEncounter(player) || !me->IsWithinDistInMap(player, 100.f))
            return;

        _stage = Stage::Approach;
        me->setActive(true);
        Creature* jones = Actor(NPC_HARRISON, { -8681.f, 204.f, 338.89f, 2.19f });
        Creature* schnottz = Actor(NPC_SCHNOTTZ, { -8766.f, 288.f, 329.22f, 5.57f });
        if (!jones || !schnottz)
        {
            Cleanup();
            return;
        }

        _jones = jones->GetGUID();
        _schnottz = schnottz->GetGUID();
        jones->AI()->Talk(0);
        jones->GetMotionMaster()->MovePoint(0, -8723.f, 269.f, 329.21f, true, 7.f);
        schnottz->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_SPELL_CHANNEL_OMNI);

        _scene.Schedule(9s, [this](TaskContext) { Speak(_jones, 1); });
        _scene.Schedule(12s, [this](TaskContext)
        {
            if (Creature* jones = Get(_jones))
                jones->GetMotionMaster()->MovePoint(0, -8756.f, 278.f, 329.25f, true, 7.f);
        });
        _scene.Schedule(18s, [this](TaskContext context)
        {
            if (!Participant(48.f))
            {
                context.Repeat(1s);
                return;
            }
            Confrontation();
        });
    }

    void JustDied(Unit* /*killer*/) override
    {
        // A surviving rifleman may land the killing blow. Credit the
        // adventurers inside the arena even if the NPC got the last hit.
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 75.f);
        for (Player* player : players)
            if (InEncounter(player))
                player->KilledMonsterCredit(NPC_COLOSSUS);

        Cleanup();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == Stage::Statue)
            return;

        _elapsed += Milliseconds(diff);
        if (_elapsed >= 10min || (_stage == Stage::Approach && _elapsed >= 2min))
        {
            EnterEvadeMode(EVADE_REASON_OTHER);
            return;
        }

        if (_presence <= diff)
        {
            _presence = 1000;
            if (Participant(_stage == Stage::Approach ? 105.f : 78.f))
                _empty = 0;
            else if (++_empty >= 6)
            {
                EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
                return;
            }
        }
        else
            _presence -= diff;

        _scene.Update(diff);
        if (_stage != Stage::Combat)
            return;

        _abilities.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_STUNNED) || me->HasAura(SPELL_SWEEPING_ATTACK) || me->HasAura(SPELL_SHADOW_STORM))
            return;

        if (!me->GetVictim())
            if (Player* player = Participant(65.f))
                AttackStart(player);

        if (!UpdateVictim())
            return;

        switch (_abilities.ExecuteEvent())
        {
            case EVENT_SWEEPING_ATTACK:
            {
                Talk(1);
                // Lock the direction at the start of the cast. A moving
                // target must be able to get behind the Colossus.
                me->SetFacingToObject(me->GetVictim());
                Position dest = *me;
                dest.RelocateOffset({ 15.f, 0.f, 0.f });
                me->CastSpell(dest, SPELL_SWEEPING_ATTACK);
                _abilities.ScheduleEvent(EVENT_FORCE_PUNCH, 11s);
                break;
            }
            case EVENT_FORCE_PUNCH:
                DoCastSelf(SPELL_FORCE_PUNCH);
                _abilities.ScheduleEvent(EVENT_SHADOW_STORM, 2s);
                break;
            case EVENT_SHADOW_STORM:
                Talk(2);
                DoCastSelf(SPELL_SHADOW_STORM);
                _abilities.ScheduleEvent(EVENT_SWEEPING_ATTACK, 23s);
                break;
            default:
                DoMeleeAttackIfReady();
                break;
        }
    }

private:
    enum class Stage { Statue, Approach, Dialogue, Combat };

    Creature* Get(ObjectGuid guid) const
    {
        return ObjectAccessor::GetCreature(*me, guid);
    }

    void Speak(ObjectGuid guid, uint8 line)
    {
        if (Creature* actor = Get(guid))
            actor->AI()->Talk(line);
    }

    Creature* Actor(uint32 entry, Position const& pos)
    {
        Creature* actor = me->SummonCreature(entry, pos);
        if (actor)
        {
            actor->SetReactState(REACT_PASSIVE);
            actor->SetImmuneToAll(true);
        }
        return actor;
    }

    Player* Participant(float range) const
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, range);
        for (Player* player : players)
            if (InEncounter(player) && player->GetExactDist(me) <= range)
                return player;

        return nullptr;
    }

    void Cleanup()
    {
        _stage = Stage::Statue;
        _scene.CancelAll();
        _abilities.Reset();
        _summons.DespawnAll();
        for (ObjectGuid guid : _objects)
            if (GameObject* object = ObjectAccessor::GetGameObject(*me, guid))
                object->Delete();
        _objects.clear();
        _riflemen.clear();
        _supplies.clear();
        _elapsed = 0ms;
        _presence = 0;
        _empty = 0;
        me->setActive(false);
    }

    void Confrontation()
    {
        _stage = Stage::Dialogue;
        Speak(_jones, 2);
        if (Creature* schnottz = Get(_schnottz))
        {
            schnottz->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
            if (Creature* jones = Get(_jones))
                schnottz->SetFacingToObject(jones);
        }

        PrepareEscape();
        _scene.Schedule(1s, [this](TaskContext) { SurroundJones(); });
        _scene.Schedule(4s, [this](TaskContext) { Speak(_schnottz, 0); });
        _scene.Schedule(11s, [this](TaskContext) { Speak(_jones, 3); });
        _scene.Schedule(17s, [this](TaskContext) { Speak(_schnottz, 1); });
        _scene.Schedule(22s, [this](TaskContext)
        {
            if (Creature* schnottz = Get(_schnottz))
                schnottz->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH);
        });
        _scene.Schedule(24s, [this](TaskContext) { Speak(_schnottz, 2); });
        _scene.Schedule(26s, [this](TaskContext)
        {
            if (Creature* schnottz = Get(_schnottz))
                schnottz->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
            me->RemoveAurasDueToSpell(SPELL_STONEFORM);
            me->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
        });
        _scene.Schedule(28s, [this](TaskContext)
        {
            if (!_riflemen.empty())
                Speak(_riflemen.front(), 0);
        });
        _scene.Schedule(30s, [this](TaskContext)
        {
            Speak(_schnottz, 3);
            if (Creature* schnottz = Get(_schnottz))
                schnottz->GetMotionMaster()->MovePoint(0, -8827.f, 319.f, 346.42f, true, 8.f);
        });
        _scene.Schedule(33s, [this](TaskContext)
        {
            Speak(_jones, 4);
            if (Creature* jones = Get(_jones))
                jones->GetMotionMaster()->MovePoint(0, -8841.f, 377.f, 353.57f, true, 9.f);
        });
        _scene.Schedule(41s, [this](TaskContext) { Awaken(); });
        _scene.Schedule(42s, [this](TaskContext)
        {
            Speak(_schnottz, 4);
            if (Creature* commander = Get(_schnottz))
                if (Creature* ladder = Get(_ladder))
                    commander->EnterVehicle(ladder, 3);
        });
        _scene.Schedule(44s, [this](TaskContext) { FlyAway(); });
        _scene.Schedule(50s, [this](TaskContext)
        {
            if (Creature* jones = Get(_jones))
                jones->DespawnOrUnsummon();
        });
    }

    void PrepareEscape()
    {
        Creature* balloon = Actor(NPC_BALLOON, { -8824.2f, 317.31f, 369.8f, 6.13f });
        Creature* ladder = Actor(NPC_LADDER, { -8828.2f, 317.94f, 351.4f, 6.13f });
        if (!balloon || !ladder)
            return;

        _balloon = balloon->GetGUID();
        _ladder = ladder->GetGUID();
        balloon->SetDisableGravity(true);
        ladder->SetDisableGravity(true);
        // The balloon has no seat zero. Its ladder occupies seat one.
        ladder->EnterVehicle(balloon, 1);
    }

    void FlyAway()
    {
        if (Creature* balloon = Get(_balloon))
        {
            static Position const path[] =
            {
                { -8829.f, 319.f, 383.f }, { -8868.f, 337.f, 396.f },
                { -8948.f, 380.f, 421.f }, { -9072.f, 419.f, 453.f }
            };

            balloon->GetMotionMaster()->MoveSmoothPath(0, path, std::size(path), false, true, 14.f);
        }

        _scene.Schedule(22s, [this](TaskContext)
        {
            for (ObjectGuid guid : { _schnottz, _ladder, _balloon })
                if (Creature* actor = Get(guid))
                    actor->DespawnOrUnsummon();
        });
    }

    void SurroundJones()
    {
        static Position const formation[] =
        {
            { -8754.f, 289.f, 329.22f }, { -8747.f, 285.f, 329.22f },
            { -8744.f, 278.f, 329.22f }, { -8750.f, 269.f, 329.22f },
            { -8758.f, 267.f, 329.22f }, { -8766.f, 271.f, 329.22f }
        };
        for (Position const& pos : formation)
        {
            if (Creature* rifleman = Actor(NPC_RIFLEMAN, { -8799.6f, 330.02f, 346.53f, 5.5f }))
            {
                _riflemen.push_back(rifleman->GetGUID());
                rifleman->GetMotionMaster()->MovePoint(0, pos, true, frand(7.f, 8.f));
                rifleman->SetHomePosition(pos);
            }
        }

        _scene.Schedule(14s, [this](TaskContext)
        {
            if (Creature* jones = Get(_jones))
                for (ObjectGuid guid : _riflemen)
                    if (Creature* rifleman = Get(guid))
                    {
                        rifleman->SetFacingToObject(jones);
                        rifleman->SetTarget(_jones);
                        rifleman->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY_RIFLE);
                    }
        });
    }

    void FireLasers()
    {
        std::list<Creature*> statues;
        me->GetCreatureListWithEntryInGrid(statues, NPC_STATUE, 100.f);
        std::list<Creature*> sensors;
        me->GetCreatureListWithEntryInGrid(sensors, NPC_SENSOR, 100.f);
        for (Creature* statue : statues)
        {
            // The two rows face one another across the courtyard. Take
            // turns sweeping towards the opposite wall.
            if ((std::cos(statue->GetOrientation()) > 0.f) != _east)
                continue;

            std::vector<Creature*> nearWall, farWall;
            for (Creature* sensor : sensors)
            {
                if (!statue->isInFront(sensor, 1.25f))
                    continue;
                if (statue->GetExactDist2d(sensor) <= 42.f)
                    nearWall.push_back(sensor);
                else if (statue->GetExactDist2d(sensor) >= 65.f)
                    farWall.push_back(sensor);
            }

            if (nearWall.empty() || farWall.empty())
                continue;

            Creature* start = Trinity::Containers::SelectRandomContainerElement(nearWall);
            Creature* end = Trinity::Containers::SelectRandomContainerElement(farWall);
            if (Creature* laser = me->SummonCreature(NPC_FOCUSED_LASER, start->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 9s))
            {
                // The otherwise identical visuals have opposite lateral
                // offsets in SpellVisual.dbc, one for each eye.
                statue->CastSpell(laser, SPELL_LASER_LEFT, true);
                statue->CastSpell(laser, SPELL_LASER_RIGHT, true);
                laser->GetMotionMaster()->MovePoint(0, end->GetPosition(), false, start->GetExactDist(end) / 9.f);
                _scene.Schedule(1s, [this, guid = laser->GetGUID()](TaskContext context)
                {
                    if (Creature* focus = Get(guid))
                    {
                        focus->CastSpell(focus, SPELL_LASER_DAMAGE, true);
                        context.Repeat(1s);
                    }
                });
            }
        }
        _east = !_east;
    }

    void LaunchChoppers()
    {
        // The second (and only) seat holds the crate below the chopper.
        for (uint8 side = 0; side < 2; ++side)
        {
            Position pos = side ? Position(-8784.8f, 264.6f, 379.5f, 5.26f) : Position(-8702.4f, 282.7f, 376.3f, 5.47f);
            Creature* chopper = me->SummonCreature(NPC_CHOPPER, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
            if (!chopper)
                continue;

            chopper->SetReactState(REACT_PASSIVE);
            chopper->SetDisableGravity(true);
            chopper->SetImmuneToNPC(true);
            pos.m_positionZ -= 5.f;
            if (Creature* crate = Actor(NPC_SUPPLIES, pos))
            {
                crate->SetDisableGravity(true);
                crate->EnterVehicle(chopper, 1);
                _supplies.emplace(chopper->GetGUID(), crate->GetGUID());
            }

            _scene.Schedule(500ms, [this, side, guid = chopper->GetGUID()](TaskContext context)
            {
                Creature* pilot = Get(guid);
                if (!pilot || !pilot->IsAlive())
                    return;

                static Position const circuit[] =
                {
                    { -8702.f, 283.f, 349.f }, { -8718.f, 305.f, 353.f },
                    { -8740.f, 311.f, 350.f }, { -8763.f, 296.f, 346.f },
                    { -8785.f, 265.f, 350.f }, { -8760.f, 233.f, 353.f },
                    { -8739.f, 226.f, 350.f }, { -8709.f, 250.f, 346.f }
                };
                std::array<Position, std::size(circuit)> path;
                for (size_t i = 0; i < path.size(); ++i)
                    path[i] = circuit[(i + side * path.size() / 2 + 1) % path.size()];
                pilot->GetMotionMaster()->MoveSmoothPath(0, path.data(), path.size(), false, true, 10.f);
                context.Repeat(27s);
            });
        }
    }

    void DropSupplies(Creature* chopper)
    {
        auto itr = _supplies.find(chopper->GetGUID());
        if (itr == _supplies.end())
            return;

        Position ground = chopper->GetPosition();
        ground.m_positionZ = 329.25f;
        if (Creature* crate = Get(itr->second))
        {
            crate->ExitVehicle();
            crate->GetMotionMaster()->MoveLand(0, ground, 16.f);
            crate->DespawnOrUnsummon(1400ms);
        }
        _supplies.erase(itr);
        _scene.Schedule(1400ms, [this, ground](TaskContext)
        {
            if (GameObject* buff = me->SummonGameObject(urand(0, 1) ? GO_RESTORATION : GO_BERSERKING,
                ground, QuaternionData(), 90, GO_SUMMON_TIMED_DESPAWN))
                _objects.push_back(buff->GetGUID());
        });
    }

    void Awaken()
    {
        Player* player = Participant(65.f);
        if (!player)
        {
            EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
            return;
        }

        _stage = Stage::Combat;
        for (Position const& pos : { Position(-8791.74f, 314.035f, 339.307f, 5.42798f),
            Position(-8686.21f, 212.443f, 336.896f, 5.51524f) })
        {
            QuaternionData rotation = QuaternionData::fromEulerAnglesZYX(pos.GetOrientation(), 0.f, 0.f);
            if (GameObject* rocks = me->SummonGameObject(GO_LANDSLIDE, pos, rotation, 600))
                _objects.push_back(rocks->GetGUID());
        }

        Talk(0);
        LaunchChoppers();
        _east = urand(0, 1);
        _scene.Schedule(5s, [this](TaskContext context)
        {
            FireLasers();
            context.Repeat(10s);
        });
        _abilities.ScheduleEvent(EVENT_SWEEPING_ATTACK, 3s);
        me->SetImmuneToAll(false);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_STUNNED);
        me->SetReactState(REACT_DEFENSIVE);
        me->ResetPlayerDamageReq();
        AttackStart(player);
        for (ObjectGuid guid : _riflemen)
            if (Creature* rifleman = Get(guid))
            {
                rifleman->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
                rifleman->SetImmuneToAll(false);
                rifleman->AI()->AttackStart(me);
            }
    }

    Stage _stage = Stage::Statue;
    TaskScheduler _scene;
    EventMap _abilities;
    SummonList _summons;
    ObjectGuid _jones;
    ObjectGuid _schnottz;
    ObjectGuid _balloon;
    ObjectGuid _ladder;
    std::vector<ObjectGuid> _riflemen;
    std::vector<ObjectGuid> _objects;
    std::map<ObjectGuid, ObjectGuid> _supplies;
    bool _east = false;
    Milliseconds _elapsed = 0ms;
    uint32 _presence = 0;
    uint8 _empty = 0;
};

// 87680 applies a short aura with a quarter-second tick. Advance the
// cracks across the floor as the Colossus brings its arms down.
class spell_uldum_sweeping_attack : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_SWEEPING_DAMAGE, SPELL_SWEEPING_VISUAL });
    }

    void Sweep(AuraEffect const* effect)
    {
        Unit* colossus = GetTarget();
        if (!effect->GetTotalTicks())
            return;

        float distance = float(effect->GetTickNumber() * GetSpellInfo()->Effects[EFFECT_0].BasePoints) / effect->GetTotalTicks();
        for (float angle : { -0.6f, 0.f, 0.6f })
        {
            Position dest = *colossus;
            dest.RelocateOffset({ distance * std::cos(angle), distance * std::sin(angle), 0.f });
            colossus->CastSpell(dest, SPELL_SWEEPING_VISUAL, true);
        }

        if (effect->GetTickNumber() == 1 || effect->GetTickNumber() == 6)
            colossus->CastSpell(colossus, SPELL_SWEEPING_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_uldum_sweeping_attack::Sweep, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 88102 has a circular target selector. Keep the cone from the windup
// so players who heed the warning can stand behind the Colossus.
class spell_uldum_sweeping_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_SWEEPING_ATTACK });
    }

    void Filter(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        float arc = DegToRad(sSpellMgr->GetSpellInfo(SPELL_SWEEPING_ATTACK)->ConeAngle);
        targets.remove_if([caster, arc](WorldObject* target)
        {
            return !caster->isInFront(target, arc);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_uldum_sweeping_damage::Filter, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 23493 heals and restores mana using the caster's maximum values.
// A trap has neither. Make only the temple pickup a self-cast.
class spell_uldum_supply_restoration : public SpellScript
{
    bool Load() override
    {
        GameObject* source = GetGObjCaster();
        return source && source->GetEntry() == GO_RESTORATION;
    }

    void Restore()
    {
        if (Player* player = GetHitPlayer())
        {
            PreventHitAura();
            player->CastSpell(player, GetSpellInfo()->Id, true);
        }
    }

    void Register() override
    {
        OnHit.Register(&spell_uldum_supply_restoration::Restore);
    }
};
}

void AddSC_uldum_fortune_and_glory()
{
    using namespace Uldum::FortuneAndGlory;
    RegisterCreatureAI(npc_uldum_obsidian_colossus);
    RegisterCreatureAI(npc_uldum_jones_at_temple);
    RegisterCreatureAI(npc_uldum_schnottz_rifleman);
    RegisterSpellScript(spell_uldum_sweeping_attack);
    RegisterSpellScript(spell_uldum_sweeping_damage);
    RegisterSpellScript(spell_uldum_supply_restoration);
}
