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
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace Gilneas::Chapter3
{
/*######
## Quest 14465 - To Greymane Manor
######*/

enum ToGreymaneManor
{
    EVENT_START_DRIVE = 1
};

// Reconciled WPP path 860 / sniff spline table (summon-point node dropped,
// the drive starts from the coach's current position). Speed 13.0 yd/s.
Position const SwiftMountainHorsePath[] =
{
    { -1866.48f, 2290.80f, 42.31f }, // joins road (WPP node 1)
    { -1859.98f, 2297.05f, 42.56f },
    { -1857.55f, 2299.51f, 42.29f },
    { -1850.72f, 2305.36f, 41.59f },
    { -1843.22f, 2311.86f, 40.09f },
    { -1836.22f, 2317.61f, 39.09f },
    { -1832.42f, 2321.03f, 38.02f },
    { -1824.22f, 2327.41f, 37.23f },
    { -1816.97f, 2332.91f, 36.73f },
    { -1804.72f, 2342.16f, 36.23f },
    { -1796.72f, 2348.41f, 36.48f },
    { -1789.52f, 2353.78f, 36.94f }, // turn N off road
    { -1787.49f, 2362.50f, 38.99f },
    { -1786.99f, 2364.50f, 39.24f },
    { -1784.99f, 2373.25f, 40.99f },
    { -1783.01f, 2382.44f, 43.14f },
    { -1782.17f, 2392.43f, 46.38f },
    { -1781.17f, 2401.43f, 48.88f },
    { -1780.17f, 2411.18f, 51.63f },
    { -1779.42f, 2421.18f, 54.88f },
    { -1779.20f, 2422.81f, 55.29f }, // bend NE
    { -1774.96f, 2430.75f, 57.79f },
    { -1770.72f, 2438.70f, 60.11f },
    { -1766.49f, 2446.64f, 62.44f },
    { -1762.25f, 2454.59f, 65.55f },
    { -1758.49f, 2461.65f, 67.87f }, // turn E
    { -1757.00f, 2462.54f, 68.52f },
    { -1754.00f, 2462.54f, 69.27f },
    { -1752.25f, 2462.04f, 70.02f },
    { -1743.00f, 2463.54f, 73.02f },
    { -1733.50f, 2465.04f, 76.27f },
    { -1724.50f, 2466.54f, 79.02f },
    { -1717.50f, 2467.79f, 81.27f },
    { -1717.25f, 2466.04f, 81.02f },
    { -1711.24f, 2466.49f, 82.77f }, // turn NE up final ramp
    { -1706.29f, 2474.20f, 86.93f },
    { -1701.29f, 2481.45f, 90.18f },
    { -1696.04f, 2488.95f, 93.43f },
    { -1694.04f, 2492.20f, 94.68f },
    { -1691.42f, 2495.97f, 95.83f },
    { -1684.65f, 2503.78f, 97.61f },
    { -1677.90f, 2511.53f, 98.11f },
    { -1669.87f, 2520.10f, 97.90f }  // END - manor gate, eject here
};

// Summoned by 69255 on quest accept; ride-back 69254 boards the summoner and
// carries the transient phase 184 aura - no manual boarding or phase work here.
struct npc_swift_mountain_horse : public VehicleAI
{
    npc_swift_mountain_horse(Creature* creature) : VehicleAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger || !passenger->IsPlayer())
            return;

        if (apply)
            _events.ScheduleEvent(EVENT_START_DRIVE, Seconds(1), Seconds(2));
        else
        {
            _events.Reset();
            me->DespawnOrUnsummon(Seconds(3));
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE && type != POINT_MOTION_TYPE)
            return;

        if (pointId != std::size(SwiftMountainHorsePath) - 1)
            return;

        if (Vehicle* vehicle = me->GetVehicleKit())
            vehicle->RemoveAllPassengers();

        me->DespawnOrUnsummon(Seconds(2));
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_DRIVE:
                    me->GetMotionMaster()->MoveSmoothPath(uint32(std::size(SwiftMountainHorsePath) - 1), SwiftMountainHorsePath, std::size(SwiftMountainHorsePath), false, false, 13.0f);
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
## Quest 14466 - The King's Observatory
######*/

enum KingsObservatory
{
    SPELL_PHASE_QUEST_ZONE_SPECIFIC_03 = 69484 // phase 186
};

// 68953 - The King's Observatory (reward 68954 force-casts this on the player)
class spell_gilneas_king_observatory : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PHASE_QUEST_ZONE_SPECIFIC_03 });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Player* player = GetHitPlayer())
            player->CastSpell(player, SPELL_PHASE_QUEST_ZONE_SPECIFIC_03, true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gilneas_king_observatory::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

/*######
## Quest 14467 - Alas, Gilneas!
######*/

enum AlasGilneas
{
    CINEMATIC_TELESCOPE = 167
};

// 69257 - Alas, Gilneas! (effects PlayMusic + ActivateObject are native)
class spell_gilneas_alas_gilneas : public SpellScript
{
    void HandleCinematic()
    {
        if (Player* player = GetCaster()->ToPlayer())
            player->SendCinematicStart(CINEMATIC_TELESCOPE);
    }

    void Register() override
    {
        AfterCast.Register(&spell_gilneas_alas_gilneas::HandleCinematic);
    }
};

/*######
## Quest 24616 - Losing Your Tail
######*/

enum LosingYourTail
{
    QUEST_LOSING_YOUR_TAIL      = 24616,

    NPC_DARK_SCOUT              = 37953,

    SPELL_FREEZING_TRAP_EFFECT  = 70794, // stun + forcecast 95845 + 70795 (summons 37953)
    SPELL_TALISMAN_BREAK_FREE   = 72752,

    // 37953 creature_text groups (break-free line pre-exists as group 0)
    SAY_BREAK_FREE              = 0,
    SAY_TAUNT                   = 1,
    SAY_TALISMAN_HINT           = 2,

    EVENT_TAUNT                 = 1,
    EVENT_TALISMAN_HINT         = 2
};

Creature* GetOwnedDarkScout(Player* player)
{
    std::list<Creature*> scouts;
    player->GetCreatureListWithEntryInGrid(scouts, NPC_DARK_SCOUT, 100.0f);
    for (Creature* scout : scouts)
        if (TempSummon* summon = scout->ToTempSummon())
            if (summon->GetSummonerGUID() == player->GetGUID())
                return scout;

    return nullptr;
}

// 70797 - Belysra's Talisman (the trail ambush itself is fired by trigger 35374, not this spell)
class spell_gilneas_belysras_talisman : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FREEZING_TRAP_EFFECT, SPELL_TALISMAN_BREAK_FREE });
    }

    SpellCastResult CheckQuest()
    {
        Unit* caster = GetCaster();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player || player->GetQuestStatus(QUEST_LOSING_YOUR_TAIL) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_DONT_REPORT;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player)
            return;

        if (player->HasAura(SPELL_FREEZING_TRAP_EFFECT))
        {
            player->RemoveAurasDueToSpell(SPELL_FREEZING_TRAP_EFFECT);
            player->CastSpell(player, SPELL_TALISMAN_BREAK_FREE, true);
            if (Creature* scout = GetOwnedDarkScout(player))
                scout->AI()->Talk(SAY_BREAK_FREE);
        }
        else if (!GetOwnedDarkScout(player))
            player->CastSpell(player, SPELL_FREEZING_TRAP_EFFECT, true); // fallback when no ambush ran
    }

    // The implicit NEARBY_ENTRY search has no conditions data - pin the target so
    // the cast cannot fail with no scout around (the handler only uses the caster).
    void SetTarget(WorldObject*& target)
    {
        Unit* caster = GetCaster();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player)
            return;

        if (Creature* scout = GetOwnedDarkScout(player))
            target = scout;
        else
            target = player;
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_gilneas_belysras_talisman::CheckQuest);
        OnObjectTargetSelect.Register(&spell_gilneas_belysras_talisman::SetTarget, EFFECT_1, TARGET_UNIT_NEARBY_ENTRY);
        OnEffectHitTarget.Register(&spell_gilneas_belysras_talisman::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

struct npc_gilneas_dark_scout : public ScriptedAI
{
    npc_gilneas_dark_scout(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (!summoner->IsPlayer())
            return;

        _summonerGUID = summoner->GetGUID();
        AttackStart(summoner);
        _events.ScheduleEvent(EVENT_TAUNT, Seconds(3) + Milliseconds(600));
        _events.ScheduleEvent(EVENT_TALISMAN_HINT, Seconds(6) + Milliseconds(400));
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(Seconds(30));
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TAUNT:
                    Talk(SAY_TAUNT);
                    break;
                case EVENT_TALISMAN_HINT:
                    if (Player* player = ObjectAccessor::GetPlayer(*me, _summonerGUID))
                        Talk(SAY_TALISMAN_HINT, player);
                    break;
                default:
                    break;
            }
        }

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    ObjectGuid _summonerGUID;
};

/*######
## Quest 24646 - Take Back What's Ours (Horn of Tal'doren)
######*/

enum HornOfTaldoren
{
    QUEST_TAKE_BACK_WHATS_OURS = 24646,

    NPC_TALDOREN_TRACKER    = 38027,
    NPC_VETERAN_DARK_RANGER = 38022
};

// Sniffed 38027 create positions at the Blackwald cabin front
Position const TaldorenTrackerSummonPos[] =
{
    { -2166.77f, 1608.44f, -43.27f, 6.0f },
    { -2150.44f, 1610.97f, -43.44f, 6.0f },
    { -2134.15f, 1613.50f, -43.60f, 6.0f }
};

// 71061 - Horn of Tal'doren (single effect SEND_EVENT 23338; AfterCast fires on the caster regardless)
class spell_gilneas_horn_of_taldoren : public SpellScript
{
    SpellCastResult CheckRequirements()
    {
        Unit* caster = GetCaster();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player || player->GetQuestStatus(QUEST_TAKE_BACK_WHATS_OURS) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_DONT_REPORT;

        if (player->GetDistance(TaldorenTrackerSummonPos[1]) > 100.0f)
            return SPELL_FAILED_NOT_HERE;

        return SPELL_CAST_OK;
    }

    void HandleSummonTrackers()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        for (Position const& pos : TaldorenTrackerSummonPos)
            if (TempSummon* tracker = caster->SummonCreature(NPC_TALDOREN_TRACKER, pos, TEMPSUMMON_TIMED_DESPAWN, Seconds(300)))
                if (Creature* ranger = tracker->FindNearestCreature(NPC_VETERAN_DARK_RANGER, 40.0f))
                    if (tracker->IsAIEnabled())
                        tracker->AI()->AttackStart(ranger);
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_gilneas_horn_of_taldoren::CheckRequirements);
        AfterCast.Register(&spell_gilneas_horn_of_taldoren::HandleSummonTrackers);
    }
};

// 24593 - Neither Human Nor Beast. Tal'doren Master summons three actors
// for the player. Darius remains available as the shared quest giver.
struct npc_gilneas_taldoren_reunion : public ScriptedAI
{
    npc_gilneas_taldoren_reunion(Creature* creature) : ScriptedAI(creature) { }

    enum
    {
        NPC_DARIUS          = 37195,
        NPC_GODFREY         = 38766,
        NPC_GENN            = 38767,
        NPC_LORNA           = 38768,
        SPELL_GENN_WORGEN   = 86141,
        SAY_DARIUS_LORNA    = 1,
        SAY_DARIUS_QUESTION = 2,
        SAY_DARIUS_PLEDGE   = 3
    };

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetPrivateObjectOwner(summoner->GetGUID());
        me->DespawnOrUnsummon(55s);
        me->NearTeleportTo(-2078.3f, 1288.5f, -84.0f, 5.4f);

        switch (me->GetEntry())
        {
            case NPC_LORNA:
                me->GetMotionMaster()->MovePoint(0, -2071.6f, 1279.5f, -85.1f);
                _scheduler.Schedule(2s, [this](TaskContext) { Talk(0); });
                _scheduler.Schedule(4s, [this](TaskContext) { DariusTalk(SAY_DARIUS_LORNA); });
                break;
            case NPC_GODFREY:
                me->GetMotionMaster()->MovePoint(0, -2074.8f, 1277.1f, -85.2f);
                _scheduler.Schedule(7s, [this](TaskContext) { Talk(0); });
                _scheduler.Schedule(29s, [this](TaskContext) { Talk(1); });
                break;
            case NPC_GENN:
                me->SetWalk(true);
                _scheduler.Schedule(11s, [this](TaskContext)
                {
                    me->GetMotionMaster()->MovePoint(0, -2073.8f, 1281.2f, -84.9f);
                });
                _scheduler.Schedule(16s, [this](TaskContext) { DariusTalk(SAY_DARIUS_QUESTION); });
                _scheduler.Schedule(23s, [this](TaskContext) { Talk(0); });
                _scheduler.Schedule(27s, [this](TaskContext) { DoCastSelf(SPELL_GENN_WORGEN, true); });
                _scheduler.Schedule(32s, [this](TaskContext) { DariusTalk(SAY_DARIUS_PLEDGE); });
                _scheduler.Schedule(41s, [this](TaskContext) { Talk(1); });
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 /*pointId*/) override
    {
        if (type == POINT_MOTION_TYPE)
            if (Creature* darius = me->FindNearestCreature(NPC_DARIUS, 25.0f))
                me->SetFacingToObject(darius);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    void DariusTalk(uint8 line)
    {
        if (Creature* darius = me->FindNearestCreature(NPC_DARIUS, 25.0f))
            darius->AI()->Talk(line, me);
    }

    TaskScheduler _scheduler;
};

// 24438 - Exodus. The carriage rides in the back of the harness. The player
// and the evacuees occupy its seats, leaving the front two for the horses.
enum Exodus
{
    QUEST_EXODUS                 = 24438,
    NPC_STAGECOACH_HARNESS       = 43336,
    NPC_STAGECOACH_CARRIAGE      = 43337,
    NPC_STAGECOACH_HORSE         = 43338,
    NPC_LORNA_PASSENGER          = 38612,
    NPC_MARIE_PASSENGER          = 43558,
    NPC_WATCHMAN_PASSENGER       = 43907,
    NPC_OGRE_AMBUSHER            = 38762,
    SPELL_FADE_TO_BLACK          = 89404,
    EVENT_START_CARRIAGE         = 1,
    EVENT_CHECK_CARRIAGE         = 2,
    EVENT_EXIT_CARRIAGE          = 3,
    POINT_CRASH_SITE             = 1
};

// Follow the upper road on map 654. The bridge uses the deck height, not the terrain below.
Position const StagecoachStart = { -1676.6f, 2510.8f, 98.1f, 4.08f };
Position const StagecoachLanding = { -2219.0f, 1811.0f, 11.85f, 3.56f }; // Facing Prince Liam
Position const StagecoachPath[] =
{
    // Leave Greymane Manor and follow the upper road.
    { -1682.0f, 2502.0f, 97.62f },
    { -1686.0f, 2495.0f, 96.09f },
    { -1696.0f, 2475.0f, 88.58f },
    { -1702.0f, 2461.0f, 83.52f },
    { -1703.0f, 2453.0f, 81.53f },
    { -1702.0f, 2445.0f, 79.63f },
    { -1700.0f, 2437.0f, 77.57f },
    { -1704.0f, 2425.0f, 73.0f },
    { -1711.0f, 2413.0f, 67.41f },
    { -1719.0f, 2401.0f, 63.02f },
    { -1726.0f, 2388.0f, 60.54f },
    { -1730.0f, 2380.0f, 60.38f },
    { -1734.0f, 2369.0f, 61.81f },
    { -1747.0f, 2334.0f, 69.03f },
    { -1752.0f, 2320.0f, 71.61f },
    { -1759.0f, 2303.0f, 75.56f },
    { -1770.0f, 2283.0f, 79.92f },
    { -1777.0f, 2274.0f, 81.85f },
    { -1797.0f, 2255.0f, 86.99f },
    { -1808.0f, 2245.0f, 89.06f },
    { -1845.0f, 2209.0f, 89.32f },
    { -1856.0f, 2197.0f, 89.32f },
    { -1863.0f, 2176.0f, 89.32f },
    { -1871.0f, 2144.0f, 89.32f },
    // King's Gate and the turn onto the bridge.
    { -1875.0f, 2108.0f, 89.32f },
    { -1875.0f, 2084.0f, 89.32f },
    { -1877.0f, 2066.0f, 89.32f },
    { -1881.0f, 2054.0f, 89.32f },
    { -1885.0f, 2030.0f, 89.32f },
    { -1885.0f, 2010.0f, 89.32f },
    { -1880.0f, 1982.0f, 89.32f },
    { -1880.0f, 1950.0f, 89.16f },
    { -1882.0f, 1928.0f, 89.13f },
    { -1884.0f, 1918.0f, 89.14f },
    { -1888.0f, 1911.0f, 89.15f },
    { -1893.0f, 1906.0f, 89.15f },
    { -1899.0f, 1904.0f, 89.15f },
    { -1908.0f, 1903.0f, 89.28f },
    { -1952.0f, 1903.0f, 89.28f },
    { -1999.0f, 1903.0f, 89.28f },
    // Descend past the ogres to the crash site.
    { -2015.0f, 1905.0f, 87.66f },
    { -2026.0f, 1907.0f, 85.85f },
    { -2042.0f, 1908.0f, 81.13f },
    { -2056.0f, 1905.0f, 75.91f },
    { -2069.0f, 1898.0f, 69.0f },
    { -2086.0f, 1887.0f, 58.43f },
    { -2099.0f, 1878.50f, 50.34f },
    { -2112.0f, 1869.0f, 42.70f },
    { -2117.0f, 1863.0f, 39.34f },
    { -2120.0f, 1856.0f, 36.25f },
    { -2122.0f, 1844.0f, 32.46f },
    { -2127.0f, 1837.0f, 29.22f },
    { -2138.0f, 1828.0f, 23.88f },
    { -2154.0f, 1818.0f, 17.75f },
    { -2167.0f, 1816.0f, 14.78f },
    { -2178.0f, 1814.0f, 12.61f },
    { -2191.0f, 1814.0f, 12.42f },
    { -2206.0f, 1816.0f, 12.09f },
    { -2223.40f, 1817.40f, 12.49f }
};

struct npc_gilneas_stagecoach : public VehicleAI
{
    npc_gilneas_stagecoach(Creature* creature) : VehicleAI(creature), _passengers(creature) { }

    Creature* Board(uint32 entry, Unit* vehicle, int8 seat)
    {
        Creature* passenger = me->SummonCreature(entry, *me, TEMPSUMMON_TIMED_DESPAWN, 120s, 0, _owner);
        if (passenger)
        {
            _passengers.Summon(passenger);
            passenger->SetReactState(REACT_PASSIVE);
            passenger->SetUInt32Value(UNIT_NPC_FLAGS, 0);
            passenger->EnterVehicle(vehicle, seat);
        }
        return passenger;
    }

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();
        Board(NPC_STAGECOACH_HORSE, me, 0);
        Board(NPC_STAGECOACH_HORSE, me, 1);
        if (Creature* carriage = Board(NPC_STAGECOACH_CARRIAGE, me, 2))
        {
            _carriage = carriage->GetGUID();
            summoner->EnterVehicle(carriage, 0);
            Board(NPC_MARIE_PASSENGER, carriage, 1);
            Board(NPC_LORNA_PASSENGER, carriage, 5);
            Board(NPC_WATCHMAN_PASSENGER, carriage, 6);
        }

        _events.ScheduleEvent(EVENT_START_CARRIAGE, 1500ms);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == EFFECT_MOTION_TYPE && pointId == POINT_CRASH_SITE && me->IsWithinDist3d(&StagecoachLanding, 10.0f))
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
                if (player->GetVehicleBase() && player->GetVehicleBase()->GetGUID() == _carriage)
                    player->CastSpell(player, SPELL_FADE_TO_BLACK, true);
            _events.ScheduleEvent(EVENT_EXIT_CARRIAGE, 1s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _owner);
            Creature* carriage = ObjectAccessor::GetCreature(*me, _carriage);
            if (!player || !carriage || player->GetVehicleBase() != carriage || carriage->GetVehicleBase() != me ||
                player->GetQuestStatus(QUEST_EXODUS) != QUEST_STATUS_COMPLETE || eventId == EVENT_EXIT_CARRIAGE)
            {
                if (player && carriage && player->GetVehicleBase() == carriage)
                {
                    player->ExitVehicle();
                    // Replace the exit spline from the nested vehicle during the
                    // fade. The teleport acknowledgement resets the fall origin.
                    if (eventId == EVENT_EXIT_CARRIAGE && player->IsAlive() && player->GetQuestStatus(QUEST_EXODUS) == QUEST_STATUS_COMPLETE)
                        player->NearTeleportTo(StagecoachLanding);
                }
                _passengers.DespawnAll();
                me->DespawnOrUnsummon();
                return;
            }

            if (eventId == EVENT_START_CARRIAGE)
                me->GetMotionMaster()->MoveSmoothPath(POINT_CRASH_SITE, StagecoachPath, std::size(StagecoachPath), false, false, 15.0f);
            else if (!_ambushed)
                if (Creature* ogre = me->FindNearestCreature(NPC_OGRE_AMBUSHER, 40.0f))
                {
                    ogre->SetFacingToObject(me);
                    ogre->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
                    _ambushed = true;
                }

            _events.ScheduleEvent(EVENT_CHECK_CARRIAGE, 500ms);
        }
    }

private:
    ObjectGuid _owner;
    ObjectGuid _carriage;
    SummonList _passengers;
    EventMap _events;
    bool _ambushed = false;
};

// 72767 - Summon Carriage. The native ride spell tries to seat the player in
// the harness, which would take a horse's seat.
class spell_gilneas_summon_carriage : public SpellScript
{
    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Player* player = GetCaster()->ToPlayer())
            if (!player->GetVehicle() && player->GetQuestStatus(QUEST_EXODUS) == QUEST_STATUS_COMPLETE)
                player->SummonCreature(NPC_STAGECOACH_HARNESS, StagecoachStart, TEMPSUMMON_TIMED_DESPAWN, 120s, 0, player->GetGUID());
    }

    void Register() override
    {
        OnEffectHit.Register(&spell_gilneas_summon_carriage::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

// 24677 - Flank the Forsaken. Lord Hewell's horse takes the road to Lorna.
Position const LiveryOutpostPath[] =
{
    { -2045.87f, 961.07f, 70.12f },
    { -2025.20f, 951.20f, 68.48f },
    { -2004.53f, 941.33f, 58.95f },
    { -1999.86f, 941.46f, 57.35f },
    { -1995.20f, 941.60f, 57.83f },
    { -1988.40f, 943.64f, 59.21f },
    { -1981.60f, 945.69f, 61.85f },
    { -1968.00f, 949.78f, 70.56f },
    { -1954.40f, 953.87f, 72.69f },
    { -1948.07f, 957.33f, 70.60f },
    { -1935.40f, 964.27f, 75.83f },
    { -1929.07f, 967.73f, 75.89f },
    { -1912.00f, 972.53f, 76.06f },
    { -1905.77f, 976.53f, 76.10f },
    { -1880.83f, 992.53f, 74.08f },
    { -1862.13f, 1004.53f, 68.19f },
    { -1854.51f, 1006.15f, 59.93f },
    { -1846.89f, 1007.78f, 56.51f },
    { -1831.64f, 1011.02f, 58.86f },
    { -1816.40f, 1014.27f, 58.08f },
    { -1793.54f, 1019.13f, 59.29f },
    { -1770.67f, 1024.00f, 56.89f },
    { -1758.40f, 1024.53f, 54.65f },
    { -1751.57f, 1031.36f, 49.77f },
    { -1738.30f, 1045.44f, 42.72f },
    { -1729.33f, 1054.67f, 40.28f },
    { -1706.67f, 1066.67f, 38.29f },
    { -1691.15f, 1070.55f, 36.95f },
    { -1675.64f, 1074.43f, 33.15f },
    { -1660.12f, 1078.30f, 33.44f },
    { -1629.09f, 1086.06f, 31.51f },
    { -1621.33f, 1088.00f, 33.27f },
    { -1614.22f, 1091.55f, 33.15f },
    { -1592.89f, 1102.22f, 29.36f },
    { -1578.67f, 1109.33f, 28.76f },
    { -1564.45f, 1114.07f, 30.29f },
    { -1514.67f, 1130.67f, 30.40f },
    { -1507.14f, 1131.92f, 31.97f },
    { -1477.02f, 1136.94f, 28.96f },
    { -1469.49f, 1138.20f, 29.27f },
    { -1454.43f, 1140.71f, 26.34f },
    { -1446.91f, 1141.96f, 28.18f },
    { -1416.79f, 1146.98f, 30.31f },
    { -1401.73f, 1149.49f, 27.83f },
    { -1394.20f, 1150.75f, 29.13f },
    { -1386.67f, 1152.00f, 26.38f },
    { -1378.67f, 1163.20f, 25.54f },
    { -1374.67f, 1168.80f, 26.58f },
    { -1370.67f, 1174.40f, 30.43f },
    { -1370.54f, 1178.94f, 30.88f },
    { -1370.40f, 1183.47f, 35.27f },
    { -1371.00f, 1205.00f, 35.60f }
};

struct npc_gilneas_stout_mountain_horse : public VehicleAI
{
    npc_gilneas_stout_mountain_horse(Creature* creature) : VehicleAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToNPC(true);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger->IsPlayer())
            return;

        if (apply)
            _events.ScheduleEvent(EVENT_START_DRIVE, 1s);
        else
        {
            _events.Reset();
            me->DespawnOrUnsummon(2s);
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == EFFECT_MOTION_TYPE && pointId == std::size(LiveryOutpostPath))
            me->GetVehicleKit()->RemoveAllPassengers();
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);
        _events.Update(diff);
        if (_events.ExecuteEvent() == EVENT_START_DRIVE)
            me->GetMotionMaster()->MoveSmoothPath(std::size(LiveryOutpostPath), LiveryOutpostPath, std::size(LiveryOutpostPath), false, false, 15.0f);
    }

private:
    EventMap _events;
};

}

void AddSC_gilneas_chapter_3()
{
    using namespace Gilneas::Chapter3;
    RegisterCreatureAI(npc_swift_mountain_horse);
    RegisterCreatureAI(npc_gilneas_stagecoach);
    RegisterCreatureAI(npc_gilneas_stout_mountain_horse);
    RegisterSpellScript(spell_gilneas_summon_carriage);
    RegisterCreatureAI(npc_gilneas_dark_scout);
    RegisterCreatureAI(npc_gilneas_taldoren_reunion);
    RegisterSpellScript(spell_gilneas_king_observatory);
    RegisterSpellScript(spell_gilneas_alas_gilneas);
    RegisterSpellScript(spell_gilneas_belysras_talisman);
    RegisterSpellScript(spell_gilneas_horn_of_taldoren);
}
