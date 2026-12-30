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
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace Mulgore
{
enum SpiritJourney
{
    NPC_EAGLE_SPIRIT = 36790,
    SPELL_SPIRIT_FORM = 69324,
    POINT_ARRIVAL = 1
};

Position const EagleSpiritFlightPath[] =
{
    { -2884.155f, -71.08681f, 242.0678f },
    { -2720.592f, -111.0035f, 242.5955f },
    { -2683.951f, -382.9010f, 231.1792f },
    { -2619.148f, -484.9288f, 231.1792f },
    { -2543.868f, -525.3333f, 231.1792f },
    { -2465.321f, -502.4896f, 190.7347f },
    { -2343.872f, -401.8281f, -8.320873f }
};

// The wolf follows the ground across the bridge out of Bloodhoof Village,
// then turns north along the eastern side of the bluffs to Camp Sungraze.
Position const WolfSpiritPath[] =
{
    { -2220.0f, -405.0f, -8.93f },
    { -2196.0f, -405.0f, -5.27f },
    { -2169.0f, -378.0f, -3.44f },
    { -2136.0f, -378.0f, -3.37f },
    { -2109.0f, -405.0f, -8.33f },
    { -2103.0f, -411.0f, -8.59f },
    { -2100.0f, -414.0f, -7.31f },
    { -2088.0f, -402.0f, -9.45f },
    { -2079.0f, -391.0f, -10.16f },
    { -2070.0f, -379.0f, -9.98f },
    { -2065.0f, -371.0f, -9.39f },
    { -2061.0f, -363.0f, -8.37f },
    { -2055.0f, -363.0f, -7.59f },
    { -2052.0f, -363.0f, -8.57f },
    { -2046.0f, -363.0f, -6.71f },
    { -2037.0f, -363.0f, -6.78f },
    { -2019.0f, -363.0f, -4.06f },
    { -1989.0f, -363.0f, -2.50f },
    { -1947.0f, -405.0f, -3.75f },
    { -1917.0f, -405.0f, -1.74f },
    { -1881.0f, -405.0f, -6.71f },
    { -1857.0f, -405.0f, -8.62f },
    { -1833.0f, -405.0f, -8.38f },
    { -1800.0f, -405.0f, -11.40f },
    { -1773.0f, -405.0f, -11.30f },
    { -1746.0f, -405.0f, -16.39f },
    { -1695.0f, -405.0f, -20.08f },
    { -1671.0f, -405.0f, -26.35f },
    { -1653.0f, -405.0f, -26.70f },
    { -1599.0f, -459.0f, -35.56f },
    { -1578.0f, -459.0f, -41.07f },
    { -1518.0f, -459.0f, -48.46f },
    { -1467.0f, -459.0f, -52.24f },
    { -1422.0f, -459.0f, -53.02f },
    { -1383.0f, -459.0f, -56.57f },
    { -1368.0f, -459.0f, -56.85f },
    { -1335.0f, -492.0f, -59.05f },
    { -1326.0f, -492.0f, -59.47f },
    { -1245.0f, -492.0f, -57.50f },
    { -1197.0f, -492.0f, -49.34f },
    { -1143.0f, -492.0f, -49.23f },
    { -1134.0f, -492.0f, -48.62f },
    { -1122.0f, -492.0f, -45.50f },
    { -1110.0f, -492.0f, -47.33f },
    { -1059.0f, -492.0f, -47.85f },
    { -990.0f, -492.0f, -53.14f },
    { -972.0f, -492.0f, -53.21f },
    { -948.0f, -492.0f, -50.23f },
    { -909.0f, -492.0f, -38.45f },
    { -885.0f, -492.0f, -33.97f },
    { -834.0f, -492.0f, -29.18f },
    { -810.0f, -492.0f, -32.10f }
};

struct npc_mulgore_spirit_guide : ScriptedAI
{
    explicit npc_mulgore_spirit_guide(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->SetImmuneToAll(true);
        me->SetReactState(REACT_PASSIVE);
        me->DespawnOrUnsummon(110s);
    }

    void PassengerBoarded(Unit* /*passenger*/, int8 /*seatId*/, bool apply) override
    {
        if (!apply)
        {
            me->DespawnOrUnsummon(500ms);
            return;
        }

        DoCastSelf(SPELL_SPIRIT_FORM, true);
        if (me->GetEntry() == NPC_EAGLE_SPIRIT)
            me->GetMotionMaster()->MoveSmoothPath(POINT_ARRIVAL, EagleSpiritFlightPath, std::size(EagleSpiritFlightPath), false, true, 28.f);
        else
            me->GetMotionMaster()->MoveSmoothPath(POINT_ARRIVAL, WolfSpiritPath, std::size(WolfSpiritPath), false, false, 22.f);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == EFFECT_MOTION_TYPE && pointId == POINT_ARRIVAL)
            if (Vehicle* vehicle = me->GetVehicleKit())
                vehicle->RemoveAllPassengers();
    }
};

enum OurTribeImprisoned
{
    // Move Points
    POINT_ID_BRAVE_ESCAPED  = 1,

    // Spells
    SPELL_UNLOCKING         = 71725,

    // Events
    EVENT_TALK_FREED        = 1,
    EVENT_ESCAPE            = 2,

    // Texts
    SAY_BRAVE_FREED         = 0
};

static std::array<Position, 4> CapturedBraveEscapePoints =
{
    Position(-3042.8743f, -678.6991f, 45.932663f),
    Position(-3022.8967f, -674.9234f, 46.631878f),
    Position(-3006.0527f, -683.7966f, 47.65608f),
    Position(-2999.302f,   -695.0346f , 48.756355f)
};

struct npc_mulgore_captured_brave : public ScriptedAI
{
    npc_mulgore_captured_brave(Creature* creature) : ScriptedAI(creature) { }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_UNLOCKING)
            return;

        Position pos = me->GetPosition();
        me->MovePosition(pos, 10.f, 0.f);
        me->GetMotionMaster()->MovePoint(0, pos);
        _events.ScheduleEvent(EVENT_TALK_FREED, 3s + 600ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_FREED:
                    Talk(SAY_BRAVE_FREED);
                    _events.ScheduleEvent(EVENT_ESCAPE, 4s);
                    break;
                case EVENT_ESCAPE:
                {
                    Position dest = CapturedBraveEscapePoints.front();
                    for (uint8 i = 1; i < CapturedBraveEscapePoints.size(); ++i)
                        if (me->GetExactDist(CapturedBraveEscapePoints[i]) <= me->GetExactDist(dest))
                            dest = CapturedBraveEscapePoints[i];

                    me->setActive(true); // Ensure that the npc is always updating even when moving out of grid update range
                    me->GetMotionMaster()->MovePoint(POINT_ID_BRAVE_ESCAPED, dest);
                    break;
                }
                default:
                    break;
            }
        }
    }

    void MovementInform(uint32 motionType, uint32 pointId) override
    {
        if (motionType != POINT_MOTION_TYPE || pointId != POINT_ID_BRAVE_ESCAPED)
            return;

        me->DespawnOrUnsummon();
    }

private:
    EventMap _events;
};

enum RiteOfHonor
{
    // Texts
    SAY_AGGRO = 0,

    // Events
    EVENT_QUILLHORN     = 1,
    EVENT_TORCH_TOSS    = 2,

    // Spells
    SPELL_QUILLHORN     = 81691,
    SPELL_TORCH_TOSS    = 81695,
    SPELL_IMMOLATION    = 69316
};

struct npc_mulgore_chief_squealer_thornmantle : public ScriptedAI
{
    npc_mulgore_chief_squealer_thornmantle(Creature* creature) : ScriptedAI(creature) { }

    void JustEngagedWith(Unit* who) override
    {
        Talk(SAY_AGGRO, who);
        _events.ScheduleEvent(EVENT_QUILLHORN, 10s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        ScriptedAI::EnterEvadeMode(why);
        _events.Reset();
    }

    void JustDied(Unit* killer) override
    {
        ScriptedAI::JustDied(killer);
        _events.Reset();
        me->m_Events.AddEventAtOffset([&]() { DoCastSelf(SPELL_IMMOLATION); }, 4s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_QUILLHORN:
                    DoCastVictim(SPELL_QUILLHORN);
                    _events.ScheduleEvent(EVENT_TORCH_TOSS, 2s + 500ms);
                    _events.Repeat(60s);
                    break;
                case EVENT_TORCH_TOSS:
                    DoCastVictim(SPELL_TORCH_TOSS);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

// Camp Narache shares the same practice credit between both healing lessons.
struct npc_mulgore_wounded_brave : PassiveAI
{
    using PassiveAI::PassiveAI;

    enum
    {
        QUEST_HEALING_IN_A_FLASH  = 27066,
        QUEST_REJUVENATING_TOUCH = 27067,
        SPELL_FLASH_HEAL         = 2061,
        SPELL_REJUVENATION       = 774,
        NPC_PRACTICE_CREDIT      = 44175
    };

    void Reset() override
    {
        _recoveryTimer = 0;
        me->setRegeneratingHealth(false);
        me->SetHealth(me->CountPctFromMaxHealth(25));
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        if (Player* player = caster->ToPlayer())
            if ((spell->Id == SPELL_FLASH_HEAL && player->GetQuestStatus(QUEST_HEALING_IN_A_FLASH) == QUEST_STATUS_INCOMPLETE) ||
                (spell->Id == SPELL_REJUVENATION && player->GetQuestStatus(QUEST_REJUVENATING_TOUCH) == QUEST_STATUS_INCOMPLETE))
            {
                player->KilledMonsterCredit(NPC_PRACTICE_CREDIT);
                if (!_recoveryTimer)
                    _recoveryTimer = 20000;
            }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_recoveryTimer)
            return;

        if (_recoveryTimer <= diff)
            Reset();
        else
            _recoveryTimer -= diff;
    }

private:
    uint32 _recoveryTimer = 0;
};

// 36845 - Play the drum once per spirit. An angry spirit keeps its normal
// Rock Barrage combat script. A calmed one leaves without a kill or loot.
struct npc_mulgore_agitated_earth_spirit : SmartAI
{
    using SmartAI::SmartAI;

    enum
    {
        QUEST_RESTLESS_EARTH = 14491,
        SPELL_SOOTHE_EARTH   = 69453,
        NPC_EARTH_CREDIT     = 36872,
        EMOTE_DISPLEASED     = 36715
    };

    void JustAppeared() override
    {
        _played = false;
        me->RestoreFaction();
        me->SetReactState(REACT_AGGRESSIVE);
        SmartAI::JustAppeared();
    }

    void JustReachedHome() override
    {
        _played = false;
        SmartAI::JustReachedHome();
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        SmartAI::SpellHit(caster, spell);
        if (_played || spell->Id != SPELL_SOOTHE_EARTH || !me->IsAlive())
            return;

        Player* player = caster->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_RESTLESS_EARTH) != QUEST_STATUS_INCOMPLETE)
            return;

        _played = true;
        if (urand(0, 2) == 0)
        {
            me->TextEmote(EMOTE_DISPLEASED, player);
            AttackStart(player);
            return;
        }

        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(35);
        me->CombatStop(true);
        player->KilledMonsterCredit(NPC_EARTH_CREDIT);
        me->DespawnOrUnsummon(5s, 30s);
    }

private:
    bool _played = false;
};

// 36931 - War Dance. Keep Orno's normal Bloody Strike until Baine intervenes.
struct npc_mulgore_orno_grimtotem : SmartAI
{
    using SmartAI::SmartAI;

    enum
    {
        QUEST_WAR_DANCE    = 24540,
        NPC_BAINE          = 37058,
        NPC_AMBUSHER       = 37062,
        SPELL_AMBUSH_LEFT  = 69827,
        SPELL_AMBUSH_RIGHT = 69834,
        SPELL_WAR_STOMP    = 69830,
        SPELL_CHARGE       = 69879,
        SPELL_FINAL_STOMP  = 69847,

        SAY_ORNO_ENOUGH    = 0,
        SAY_ORNO_AMBUSH    = 1,
        SAY_ORNO_TAUNT     = 2,
        SAY_ORNO_DEFEAT    = 3,
        SAY_BAINE_ARRIVAL  = 0,
        SAY_BAINE_CAIRNE   = 1,
        SAY_BAINE_STOMP    = 2,
        SAY_BAINE_FINISH   = 3,
        SAY_BAINE_VICTORY  = 4,
        SAY_BAINE_RETURN   = 5
    };

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        SmartAI::DamageTaken(attacker, damage);
        if (!_baine.IsEmpty() || !attacker || !damage || damage >= me->GetHealth() || !me->HealthBelowPctDamaged(80, damage))
            return;

        Player* player = me->GetLootRecipient();
        if (!player)
            player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player || player->GetQuestStatus(QUEST_WAR_DANCE) != QUEST_STATUS_INCOMPLETE)
            return;

        Creature* baine = me->SummonCreature(NPC_BAINE, me->GetNearPosition(7.0f, 1.57f), TEMPSUMMON_TIMED_DESPAWN, 40s);
        if (!baine)
            return;

        me->setActive(true); // Finish or reset even if the last player leaves the grid.
        _player = player->GetGUID();
        _baine = baine->GetGUID();
        baine->SetReactState(REACT_PASSIVE);
        baine->SetFacingToObject(me);
        me->InterruptNonMeleeSpells(true);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->setRegeneratingHealth(false);
        me->SetImmuneToPC(true, true);
        me->GetMotionMaster()->MoveIdle();
        me->SetFacingToObject(baine);
        Talk(SAY_ORNO_ENOUGH, player);
        _timer = 1500;
    }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        if (summon->GetEntry() != NPC_AMBUSHER)
            return;

        _ambushers.push_back(summon->GetGUID());
        summon->DespawnOrUnsummon(25s);
        if (Creature* baine = ObjectAccessor::GetCreature(*me, _baine))
        {
            summon->SetReactState(REACT_DEFENSIVE);
            summon->AI()->AttackStart(baine);
        }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (Creature* baine = ObjectAccessor::GetCreature(*me, _baine))
            baine->DespawnOrUnsummon();

        ClearScene();
        SmartAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        if (Creature* baine = ObjectAccessor::GetCreature(*me, _baine))
        {
            baine->AI()->Talk(SAY_BAINE_FINISH);
            baine->m_Events.AddEventAtOffset([baine] { baine->AI()->Talk(SAY_BAINE_VICTORY); }, 2s);
            baine->m_Events.AddEventAtOffset([baine] { baine->AI()->Talk(SAY_BAINE_RETURN); }, 7s);
            baine->DespawnOrUnsummon(11s);
        }

        ClearScene();
        SmartAI::JustDied(killer);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_baine.IsEmpty())
        {
            SmartAI::UpdateAI(diff);
            return;
        }

        Player* player = ObjectAccessor::GetPlayer(*me, _player);
        Creature* baine = ObjectAccessor::GetCreature(*me, _baine);
        if (!baine || !baine->IsAlive() || !player || !player->IsAlive() || !me->IsWithinDistInMap(player, 60.0f)
            || player->GetQuestStatus(QUEST_WAR_DANCE) != QUEST_STATUS_INCOMPLETE)
        {
            EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
            return;
        }

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        switch (_step++)
        {
            case 0:
                baine->AI()->Talk(SAY_BAINE_ARRIVAL, me);
                _timer = 2000;
                break;
            case 1:
                Talk(SAY_ORNO_AMBUSH, baine);
                DoCastSelf(SPELL_AMBUSH_LEFT, true);
                DoCastSelf(SPELL_AMBUSH_RIGHT, true);
                _timer = 3500;
                break;
            case 2:
                Talk(SAY_ORNO_TAUNT, baine);
                _timer = 3000;
                break;
            case 3:
                baine->AI()->Talk(SAY_BAINE_CAIRNE, me);
                _timer = 4500;
                break;
            case 4:
                baine->AI()->Talk(SAY_BAINE_STOMP, me);
                baine->CastSpell(baine, SPELL_WAR_STOMP, true);
                _timer = 800;
                break;
            case 5:
                for (ObjectGuid guid : _ambushers)
                    if (Creature* ambusher = ObjectAccessor::GetCreature(*me, guid))
                        if (ambusher->IsAlive())
                            Unit::Kill(baine, ambusher);

                baine->CastSpell(me, SPELL_CHARGE, true);
                _timer = 600;
                break;
            case 6:
                baine->CastSpell(baine, SPELL_FINAL_STOMP, true);
                _timer = 1100;
                break;
            case 7:
                Talk(SAY_ORNO_DEFEAT, baine);
                _timer = 2000;
                break;
            default:
                // Baine supplies the finishing blow. Reward the original tap and its group.
                me->LowerPlayerDamageReq(me->GetMaxHealth());
                Unit::Kill(baine, me);
                break;
        }
    }

private:
    void ClearScene()
    {
        for (ObjectGuid guid : _ambushers)
            if (Creature* ambusher = ObjectAccessor::GetCreature(*me, guid))
                ambusher->DespawnOrUnsummon();

        _ambushers.clear();
        _baine.Clear();
        _player.Clear();
        _step = 0;
        me->setActive(false);
        me->setRegeneratingHealth(true);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    std::vector<ObjectGuid> _ambushers;
    ObjectGuid _baine;
    ObjectGuid _player;
    uint32 _timer = 0;
    uint8 _step = 0;
};
}

void AddSC_mulgore()
{
    using namespace Mulgore;
    RegisterCreatureAI(npc_mulgore_spirit_guide);
    RegisterCreatureAI(npc_mulgore_captured_brave);
    RegisterCreatureAI(npc_mulgore_chief_squealer_thornmantle);
    RegisterCreatureAI(npc_mulgore_wounded_brave);
    RegisterCreatureAI(npc_mulgore_agitated_earth_spirit);
    RegisterCreatureAI(npc_mulgore_orno_grimtotem);
}
