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
#include "Group.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "uldum_scene.h"

namespace Uldum::NefersetCity
{
enum SalhetsGambit
{
    QUEST_SALHETS_GAMBIT    = 28486,
    NPC_RANGER_CAPTAIN      = 49253,
    NPC_RAMKAHEN_RANGER     = 49255,
    NPC_NEFERSET_SCOUT      = 49281,
    NPC_HIGH_GROUND_CREDIT  = 49250,

    SPELL_SHOOT             = 85232,
    SPELL_AMBUSH_THREAT     = 91934
};

// Mount Akher. Keep the captain on the switchbacks, with a stop at each
// of the three groups of scouts. The last group surrounds the summit.
static Position const RangerRoute[] =
{
    { -11025.f, -818.f, 170.1f },
    { -11044.4f, -878.7f, 189.6f },
    { -11124.f, -880.f, 260.05f }
};

static Position const RangerPositions[] =
{
    { -10955.4f, -912.38f, 106.18f, 2.16f },
    { -10962.9f, -909.8f, 106.18f, 2.15f },
    { -10967.9f, -915.57f, 106.95f, 2.27f },
    { -10966.1f, -922.07f, 107.55f, 2.36f }
};

static Position const FirstAmbush[] =
{
    { -11029.5f, -816.18f, 173.59f, 2.98f }, { -11024.6f, -818.36f, 170.09f, 2.72f },
    { -11029.f, -820.03f, 174.76f, 2.16f }, { -11026.5f, -817.16f, 171.46f, 3.05f }
};

static Position const SecondAmbush[] =
{
    { -11038.4f, -873.5f, 187.28f, 1.12f }, { -11044.4f, -878.69f, 189.63f, 1.01f },
    { -11036.1f, -868.96f, 186.84f, 4.34f }, { -11049.8f, -894.84f, 191.1f, 0.74f },
    { -11044.5f, -883.7f, 189.29f, 0.03f }
};

static Position const SummitAmbush[] =
{
    { -11142.f, -893.89f, 262.36f, 1.20f }, { -11143.5f, -862.75f, 260.95f, 5.43f },
    { -11143.6f, -880.38f, 262.46f, 0.37f }, { -11134.1f, -907.2f, 261.48f, 1.20f },
    { -11122.8f, -916.8f, 260.58f, 1.66f }, { -11128.7f, -855.11f, 261.19f, 5.25f },
    { -11108.7f, -856.32f, 260.78f, 4.28f }, { -11119.4f, -850.07f, 261.84f, 4.45f }
};

struct npc_uldum_ranger_captain : ScriptedAI
{
    npc_uldum_ranger_captain(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_SALHETS_GAMBIT) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        ObjectGuid owner = player->GetGroup() ? player->GetGroup()->GetGUID() : player->GetGUID();
        std::list<Creature*> escorts;
        me->GetCreatureListWithEntryInGrid(escorts, NPC_RANGER_CAPTAIN, 300.f);
        for (Creature* captain : escorts)
            if (captain != me && captain->IsAlive() && captain->GetPrivateObjectOwner() == owner)
            {
                me->DespawnOrUnsummon(1ms);
                return;
            }

        me->SetPrivateObjectOwner(owner);
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(false);
        Talk(0, player);

        for (Position const& pos : RangerPositions)
            if (Creature* ranger = Spawn(NPC_RAMKAHEN_RANGER, pos))
                _rangers.push_back(ranger->GetGUID());

        Advance();
    }

    Creature* Spawn(uint32 entry, Position const& pos)
    {
        return me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 15min, 0, me->GetPrivateObjectOwner());
    }

    void JustSummoned(Creature* creature) override
    {
        _summons.Summon(creature);
    }

    void SummonedCreatureDespawn(Creature* creature) override
    {
        _summons.Despawn(creature);
    }

    void Advance()
    {
        _moving = true;
        me->GetMotionMaster()->MovePoint(_leg + 1, RangerRoute[_leg]);

        for (size_t i = 0; i < _rangers.size(); ++i)
            if (Creature* ranger = ObjectAccessor::GetCreature(*me, _rangers[i]))
                if (ranger->IsAlive())
                {
                    // Their SmartAI otherwise returns home when the last
                    // scout dies, overriding the next leg of the escort.
                    if (SmartAI* ai = CAST_AI(SmartAI, ranger->AI()))
                    {
                        ai->SetRun();
                        ai->SetFollow(me, i < 2 ? 3.f : 6.f, i % 2 ? 2.6f : 3.7f);
                    }
                }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != _leg + 1 || !_moving)
            return;

        _moving = false;
        me->SetHomePosition(me->GetPosition());
        switch (_leg)
        {
            case 0: Ambush(FirstAmbush); break;
            case 1: Ambush(SecondAmbush); break;
            case 2: Ambush(SummitAmbush); break;
            default: break;
        }
    }

    template <size_t N>
    void Ambush(Position const (&positions)[N])
    {
        std::vector<Creature*> defenders = { me };
        for (ObjectGuid const& guid : _rangers)
            if (Creature* ranger = ObjectAccessor::GetCreature(*me, guid))
                if (ranger->IsAlive())
                {
                    ranger->SetHomePosition(me->GetPosition());
                    defenders.push_back(ranger);
                }

        for (Position const& pos : positions)
            if (Creature* scout = Spawn(NPC_NEFERSET_SCOUT, pos))
            {
                Creature* defender = defenders[_scouts.size() % defenders.size()];
                scout->AI()->AttackStart(defender);
                if (defender != me)
                    defender->AI()->AttackStart(scout);
                _scouts.push_back(scout->GetGUID());
            }

        DoCastSelf(SPELL_AMBUSH_THREAT, true);
        _shoot = 0ms;
    }

    void JustDied(Unit*) override
    {
        Finish();
    }

    void Finish()
    {
        _finished = true;
        _summons.DespawnAll();
        me->DespawnOrUnsummon(2s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;

        _shoot -= Milliseconds(diff);
        _check -= Milliseconds(diff);
        if (_check > 0ms)
            return;
        _check = 500ms;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 80.f);
        players.remove_if([this](Player* player)
        {
            return !me->CheckPrivateObjectOwnerVisibility(player) || player->GetQuestStatus(QUEST_SALHETS_GAMBIT) != QUEST_STATUS_INCOMPLETE;
        });
        if (players.empty())
        {
            if (++_away >= 10)
                Finish();
            return;
        }
        _away = 0;

        if (_moving)
            return;

        for (ObjectGuid const& guid : _scouts)
            if (Creature* scout = ObjectAccessor::GetCreature(*me, guid))
                if (scout->IsAlive())
                {
                    if (!scout->IsInCombat())
                        scout->AI()->AttackStart(me);
                    if (_shoot <= 0ms)
                    {
                        DoCast(scout, SPELL_SHOOT);
                        _shoot = Milliseconds(urand(2300, 3900));
                    }
                    return;
                }

        _scouts.clear();
        if (++_leg < std::size(RangerRoute))
            Advance();
        else
        {
            for (Player* player : players)
                player->KilledMonsterCredit(NPC_HIGH_GROUND_CREDIT);
            Finish();
        }
    }

private:
    SummonList _summons;
    std::vector<ObjectGuid> _rangers;
    std::vector<ObjectGuid> _scouts;
    Milliseconds _check = 500ms;
    Milliseconds _shoot = 0ms;
    uint32 _leg = 0;
    uint8 _away = 0;
    bool _moving = false;
    bool _finished = false;
};

enum FallOfNefersetCity
{
    QUEST_FALL_OF_NEFERSET_CITY = 28520,

    AREA_NEFERSET_CITY           = 5663,
    NPC_PYRAMID_WATCHER          = 47810,
    NPC_KING_PHAORIS             = 47867,
    NPC_CHAMPION_LEFT            = 47868,
    NPC_CHAMPION_RIGHT           = 39410,
    NPC_FALLING_COLOSSUS         = 49377,
    NPC_LEGIONNAIRE              = 49382,
    NPC_HIGH_COMMANDER_KAMSES    = 49383,

    SPELL_STATUE                 = 88639,
    SPELL_BLAZING_ERUPTION       = 87753,
    SPELL_PACT_OF_DARKNESS       = 88883,
    SPELL_SHADOW_BOLT            = 88886,
    SPELL_DARK_RUNE              = 88887,
    SPELL_PHARAOHS_MARK          = 89005,
    SPELL_HEROIC_PRESENCE        = 89019,
    SPELL_FALL_OF_NEFERSET       = 91956,
    SPELL_CAMERA_RIDE            = 89082,
    SPELL_FADE_TO_BLACK          = 89404
};

struct npc_uldum_dark_pharaoh_tekahn : ScriptedAI
{
    npc_uldum_dark_pharaoh_tekahn(Creature* creature) : ScriptedAI(creature), _allies(me) { }

    enum Events
    {
        EVENT_BOLT = 1,
        EVENT_PACT,
        EVENT_RUNE,
        EVENT_ERUPTION
    };

    void Reset() override
    {
        _events.Reset();
        _allies.DespawnAll();
        if (Player* player = ObjectAccessor::GetPlayer(*me, _marked))
            player->RemoveAurasDueToSpell(SPELL_PHARAOHS_MARK, me->GetGUID());
        _marked.Clear();
        for (ObjectGuid const& guid : _watchers)
            if (Creature* watcher = ObjectAccessor::GetCreature(*me, guid))
            {
                watcher->RemoveAurasDueToSpell(SPELL_BLAZING_ERUPTION);
                watcher->CastSpell(watcher, SPELL_STATUE, true);
                watcher->CombatStop(true);
            }
        _watchers.clear();
    }

    void JustEngagedWith(Unit* who) override
    {
        Talk(0);
        std::list<Creature*> watchers;
        me->GetCreatureListWithEntryInGrid(watchers, NPC_PYRAMID_WATCHER, 60.f);
        for (Creature* watcher : watchers)
        {
            watcher->RemoveAurasDueToSpell(SPELL_STATUE);
            _watchers.push_back(watcher->GetGUID());
        }

        CallForHelp(who);
        _events.ScheduleEvent(EVENT_BOLT, 1s);
        _events.ScheduleEvent(EVENT_PACT, 5s);
        _events.ScheduleEvent(EVENT_RUNE, 7s);
        _events.ScheduleEvent(EVENT_ERUPTION, 8s);
    }

    void DamageTaken(Unit* attacker, uint32&) override
    {
        if (attacker)
            CallForHelp(attacker);
    }

    void CallForHelp(Unit* unit)
    {
        if (_marked)
            return;
        Player* player = unit->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player || player->GetQuestStatus(QUEST_FALL_OF_NEFERSET_CITY) != QUEST_STATUS_INCOMPLETE)
            return;

        // The three summons belong to the questing player, so their damage
        // also counts towards the player's loot and kill credit.
        _marked = player->GetGUID();
        DoCast(player, SPELL_PHARAOHS_MARK, true);
        player->CastSpell(player, SPELL_HEROIC_PRESENCE, true);
        for (uint32 entry : { NPC_KING_PHAORIS, NPC_CHAMPION_LEFT, NPC_CHAMPION_RIGHT })
            if (Creature* ally = me->FindNearestCreature(entry, 75.f))
                if (TempSummon* summon = ally->ToTempSummon())
                    if (summon->GetSummonerGUID() == player->GetGUID())
                    {
                        _allies.Summon(ally);
                        ally->SetReactState(REACT_DEFENSIVE);
                        ally->AI()->AttackStart(me);
                    }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 event = _events.ExecuteEvent())
        {
            switch (event)
            {
                case EVENT_BOLT:
                    DoCastVictim(SPELL_SHADOW_BOLT);
                    _events.ScheduleEvent(EVENT_BOLT, 3400ms, 4700ms);
                    break;
                case EVENT_PACT:
                    DoCastSelf(SPELL_PACT_OF_DARKNESS);
                    _events.ScheduleEvent(EVENT_PACT, 11s, 13s);
                    break;
                case EVENT_RUNE:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 35.f, true))
                        DoCast(target, SPELL_DARK_RUNE);
                    _events.ScheduleEvent(EVENT_RUNE, 15800ms, 18300ms);
                    break;
                case EVENT_ERUPTION:
                    for (ObjectGuid const& guid : _watchers)
                        if (Creature* watcher = ObjectAccessor::GetCreature(*me, guid))
                            watcher->CastSpell(watcher, SPELL_BLAZING_ERUPTION, true);
                    _events.ScheduleEvent(EVENT_ERUPTION, 16s, 19s);
                    break;
                default:
                    break;
            }
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
        DoMeleeAttackIfReady();
    }

    void JustDied(Unit*) override
    {
        Reset();

        // RewardPlayerAndGroupAtKill runs before JustDied. Only show the
        // scene to members of this kill's party who completed the quest.
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 100.f);
        for (Player* player : players)
            if (player->IsAlive() && me->isTappedBy(player) && player->GetQuestStatus(QUEST_FALL_OF_NEFERSET_CITY) == QUEST_STATUS_COMPLETE)
            {
                player->m_Events.AddEventAtOffset([player]()
                {
                    if (player->IsAlive() && !player->GetVehicle() && !player->IsBeingTeleported() &&
                        player->GetAreaId() == AREA_NEFERSET_CITY && player->GetQuestStatus(QUEST_FALL_OF_NEFERSET_CITY) == QUEST_STATUS_COMPLETE)
                        player->CastSpell(player, SPELL_FALL_OF_NEFERSET, true);
                }, 1s);
            }
    }

private:
    SummonList _allies;
    std::vector<ObjectGuid> _watchers;
    EventMap _events;
    ObjectGuid _marked;
};

// 91956 - The victory is seen from the front line outside the city.
// Use the camera's own immortals and soldiers. A player still fighting
// their way through the siege must continue to see the real army.
struct npc_uldum_fall_of_neferset_camera : SceneCameraAI
{
    npc_uldum_fall_of_neferset_camera(Creature* creature) : SceneCameraAI(creature, QUEST_FALL_OF_NEFERSET_CITY, SPELL_CAMERA_RIDE, Complete), _army(me) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestStatus(QUEST_FALL_OF_NEFERSET_CITY) == QUEST_STATUS_COMPLETE;
    }

    void SpawnTroop(uint32 entry, Position const& pos)
    {
        if (Creature* unit = me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, 25s, 0, me->GetPrivateObjectOwner()))
        {
            unit->SetReactState(REACT_PASSIVE);
            unit->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            _army.Summon(unit);
        }
    }

    void Start(Player*) override
    {
        // Cross-grid relocation completes at the end of a map update.
        // Starting the pan in the same tick would start it at the pyramid.
        At(400ms, [this](Player*) { me->NearTeleportTo(-10725.f, -774.f, 114.f, 3.14f); });
        At(1s, [this](Player*)
        {
            SpawnTroop(NPC_FALLING_COLOSSUS, { -10798.7f, -806.43f, 88.20f, 6.05f });
            SpawnTroop(NPC_FALLING_COLOSSUS, { -10840.9f, -854.81f, 88.33f, 0.17f });
            SpawnTroop(NPC_FALLING_COLOSSUS, { -10813.6f, -699.90f, 86.13f, 3.99f });
            Spawn(NPC_HIGH_COMMANDER_KAMSES, { -10763.f, -781.f, 88.5f, 3.14f });
            for (float y : { -769.f, -775.f, -787.f, -793.f })
                SpawnTroop(NPC_LEGIONNAIRE, { -10754.f, y, 88.f, 3.14f });
            me->GetMotionMaster()->MovePoint(0, -10757.f, -776.f, 105.f, false, 3.f);
        });
        At(3s, [this](Player* player)
        {
            for (ObjectGuid const& guid : _army)
                if (Creature* unit = ObjectAccessor::GetCreature(*me, guid))
                    if (unit->GetEntry() == NPC_FALLING_COLOSSUS)
                        unit->KillSelf();
            Speak(NPC_HIGH_COMMANDER_KAMSES, 0, player);
        });
        At(8s, [this](Player* player)
        {
            Speak(NPC_HIGH_COMMANDER_KAMSES, 1, player);
            Move(NPC_HIGH_COMMANDER_KAMSES, { -10828.f, -781.f, 88.f }, 8.f);
            for (ObjectGuid const& guid : _army)
                if (Creature* unit = ObjectAccessor::GetCreature(*me, guid))
                    if (unit->GetEntry() == NPC_LEGIONNAIRE)
                        unit->GetMotionMaster()->MovePoint(0, -10819.f, unit->GetPositionY(), 88.f, false, 8.f);
        });
        At(14s, [this](Player*) { DoCastSelf(SPELL_FADE_TO_BLACK, true); });
        EndAt(15s);
    }

    void ClearActors() override
    {
        _army.DespawnAll();
        SceneCameraAI::ClearActors();
    }

    static void Complete(Player* player)
    {
        player->NearTeleportTo(-11428.f, -775.f, 136.60f, 1.6f);
    }

private:
    SummonList _army;
};
}

void AddSC_uldum_neferset_city()
{
    using namespace Uldum::NefersetCity;
    RegisterCreatureAI(npc_uldum_ranger_captain);
    RegisterCreatureAI(npc_uldum_dark_pharaoh_tekahn);
    RegisterCreatureAI(npc_uldum_fall_of_neferset_camera);
}
