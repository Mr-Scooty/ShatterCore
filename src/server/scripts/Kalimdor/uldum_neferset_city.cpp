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
}

void AddSC_uldum_neferset_city()
{
    using namespace Uldum::NefersetCity;
    RegisterCreatureAI(npc_uldum_ranger_captain);
}
