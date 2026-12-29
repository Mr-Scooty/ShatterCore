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

/*
 * Vashj'ir intro ship event ("Call of Duty" 14482 Alliance / 25924 Horde).
 *
 * The mercenary ships (GO 197195 Alliance / TaxiPath 1368, GO 203466 Horde /
 * TaxiPath 2204) are permanent MOTransports driven by the transports table.
 * Both paths share the wreck-site stop at -4632.93, 3863.71 (map 0, 45 s stop);
 * the Alliance dock stop is Stormwind Harbor node 4 (-8290.86, 1423.76, 35 s),
 * the Horde dock stop is Bladefist Bay node 12 (map 1, 1440.22, -5035.89, 40 s).
 *
 * Timeline reconstructed from a retail sniff (see scratchpad batchA reports):
 *  - phase_area applies the dock phases while the quest is in the log,
 *  - the transport maintains the passenger's phase across area changes,
 *  - dock conversations follow actual ship arrivals and departures,
 *  - at the wreck stop every quest player runs a personal grab chain:
 *    69459 summon tentacle -> 69460 ride -> 69522 summon submerge bunny ->
 *    69523 ride / 69524 phase 179 -> seat shuffles 75647/75711 -> Erunak
 *    rescue (75726/75680/75733/75746/74345/75751) -> 75757/73734 blackout ->
 *    73716 + eject + 74427/75759 + faction-specific invisibility and cave teleport.
 */

#include "ScriptMgr.h"
#include "CinematicMgr.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Transport.h"
#include "TransportMgr.h"
#include "Vehicle.h"
#include "vashjir.h"
#include <span>
#include <cmath>
#include <limits>
#include <type_traits>

using namespace Vashjir;

namespace Vashjir::Intro
{

enum IntroCreatureIds
{
    // Ship crew (summoned as transport passengers)
    NPC_CAPTAIN_SAMIR               = 39447,
    NPC_ADARRAH                     = 39460,
    NPC_MACK_FEARSEN                = 39478,
    NPC_BUDD                        = 39480,
    NPC_SHIP_CONTROLLER             = 40559, // "Ship to Vashj'ir Phase Caster Bunny"
    NPC_CAPTAIN_GREMBUL             = 36818,
    NPC_CREWMAN_BANNON              = 36819,
    NPC_BILLYCLUB_BILLY             = 36820,
    NPC_BELINDAH                    = 36821,
    NPC_BUDDS_VEHICLE_BUNNY         = 42202, // water-splash landing pad

    // Stormwind Harbor expedition
    NPC_STORMWIND_SOLDIER           = 42021,
    NPC_STORMWIND_RECRUIT_A         = 42022,
    NPC_STORMWIND_RECRUIT_B         = 42059,
    NPC_STAGING_RECRUIT_94          = 42094,
    NPC_STAGING_RECRUIT             = 42095,
    NPC_STAGING_SOLDIER             = 42096,
    NPC_CAPTAIN_TAYLOR              = 42103,

    // Bladefist Bay expedition
    NPC_LEGIONNAIRE_NAZGRIM         = 43844,
    NPC_HELLSCREAMS_VANGUARD        = 44523,

    // Wreck-site event
    NPC_TENTACLE_GREMBUL            = 36826, // grabs Grembul
    NPC_TENTACLE_BELINDAH           = 36835, // grabs Belindah
    NPC_TENTACLE_KNOCKBACK          = 36846, // knocks Billy/Bannon around
    NPC_TENTACLE_SAMIR              = 39620, // grabs Captain Samir
    NPC_TENTACLE_ADARRAH            = 39652, // grabs Adarrah
    NPC_TENTACLE_SCENERY_1          = 39661,
    NPC_TENTACLE_SCENERY_2          = 42208,
    NPC_INTRO_TENTACLE              = 36878, // per-player grab tentacle (vehicle 559)
    NPC_SUBMERGE_BUNNY              = 36901, // per-player controller (vehicle 561)
    NPC_ERUNAK_RESCUER              = 40601,
    NPC_NAGA_ASSAILANT              = 40587,
    NPC_NAGA_DEATH_BUNNY            = 40605
};

enum IntroSpells
{
    // Ship phase upkeep
    SPELL_PHASE_1_INTRO_AURA        = 75633, // A261 PhaseId 170, 20 s, pulsed on players aboard

    // Budd / crew gags
    SPELL_RIDE_VEHICLE_BUDD         = 78739, // TargA=38 -> 42202 (conditions)
    SPELL_WATER_SPLASH              = 36005,
    SPELL_RIDE_VEHICLE_SOLDIER_1    = 78749, // seat 2
    SPELL_RIDE_VEHICLE_RECRUIT      = 78752, // seat 2
    SPELL_RIDE_VEHICLE_SOLDIER_2    = 78762, // seat 3
    SPELL_RIDE_VEHICLE_SOLDIER_3    = 78760, // seat 3

    // Wreck chaos (cosmetic)
    SPELL_TENTACLE_VS_GREMBUL       = 69394, // force-cast 69396 on 36818
    SPELL_TENTACLE_VS_BELINDAH      = 69408, // force-cast 69407 on 36821
    SPELL_TENTACLE_VS_SAMIR         = 74067, // force-cast 74068 on 39447
    SPELL_TENTACLE_VS_ADARRAH       = 74131, // force-cast 74130 on 39460
    SPELL_TENTACLE_KNOCKBACK        = 69414, // knockback on 36820/36819 (conditions)
    SPELL_SUBMERGE_VISUAL           = 28819,
    SPELL_CAMERA_SHAKE_MED          = 44762,
    SPELL_VOMIT                     = 43391,

    // Wreck approach detection auras (self-casts on quest players)
    SPELL_SEE_SAMIR                 = 76326,
    SPELL_SEE_ADARRAH               = 74481,
    SPELL_SEE_DROWNING_SOLDIERS     = 77823,
    SPELL_KELP_FOREST_QUEST_INVIS_1 = 74145,
    SPELL_SEE_DROWNING_WARRIORS    = 77822,
    SPELL_IMMORTAL_COIL_QUEST_INVIS_1 = 77784,

    // Personal grab chain
    SPELL_SUMMON_TENTACLE           = 69459, // 36878, spell_target_position
    SPELL_TENTACLE_ENTRY            = 69518,
    SPELL_PLAYER_RIDE_TENTACLE      = 69460,
    SPELL_SUMMON_SUBMERGE_BUNNY     = 69522, // 36901, spell_target_position
    SPELL_RIDE_SUBMERGE_BUNNY       = 69523,
    SPELL_SUBMERGE_BUNNY_PHASE      = 69524, // A261 PhaseId 179 + stun (faction-neutral effects)
    SPELL_RIDE_SUBMERGE_BUNNY_SEAT2 = 75647,
    SPELL_RIDE_SUBMERGE_BUNNY_SEAT3 = 75711,
    SPELL_SUMMON_ERUNAK             = 75726, // 40601, spell_target_position
    SPELL_SUMMON_NAGA_ASSAILANT     = 75680, // 40587, spell_target_position
    SPELL_INTRO_DAZED               = 75869, // TargA=92 (summoner)
    SPELL_LAVA_BOLT                 = 75733,
    SPELL_SUMMON_NAGA_DEATH_BUNNY   = 75743,
    SPELL_SUICIDE_NO_LOG            = 51744,
    SPELL_TURTLE_PARTS_00           = 77310,
    SPELL_TURTLE_PARTS_01           = 75375,
    SPELL_TURTLE_PARTS_02           = 75376,
    SPELL_RED_RADIATION             = 52679,
    SPELL_BLOW_BUBBLE               = 75746, // TargA=92
    SPELL_INVISIBLE_CHANNEL_BEAM    = 74345,
    SPELL_BUBBLE_SELF_INTRO         = 75751,
    SPELL_BLACKOUT_TIMER            = 75757, // TargA=92
    SPELL_DROWNED_SCREEN_EFFECT     = 73734,
    SPELL_LEAVE_SUBMERGE_BUNNY      = 73716, // removes 69524 + 75751 on summoner

    // Wake-up
    SPELL_POST_SEA_MONSTER_BINDING  = 74427, // A261 PhaseId 169 (default)
    SPELL_WAKE_UP_DEAD              = 75759,
    SPELL_INTRO_INVIS               = 75777,
    SPELL_IMMORTAL_COIL_INVIS_SELF = 77874,
    SPELL_TELEPORT_ALLIANCE_PLAYER  = 73727  // spell_target_position -> Alliance cave
};

enum IntroTexts
{
    // 39460 Adarrah
    TEXT_ADARRAH_BUDD_NO            = 0,
    TEXT_ADARRAH_SHIPWRECK          = 1,
    // 39478 Mack Fearsen
    TEXT_MACK_BOARDING_0            = 0, // "Come aboard, now. Step right up!"
    TEXT_MACK_BOARDING_1            = 1,
    TEXT_MACK_BOARDING_2            = 2,
    TEXT_MACK_BOARDING_3            = 3,
    TEXT_MACK_BUDD_REACT            = 4,
    TEXT_MACK_WHAT_THE              = 5,
    TEXT_MACK_NEVERMIND             = 6,
    TEXT_MACK_HORDE_BOARDING        = 7, // 7..10
    // 39480 Budd
    TEXT_BUDD_AHOY                  = 0,
    TEXT_BUDD_SAILING               = 1,
    TEXT_BUDD_OUT_ON_A_BOAT         = 2,
    TEXT_BUDD_INTO_THE_WIND         = 3,
    TEXT_BUDD_SHINY                 = 4,
    // 42103 Captain Taylor
    TEXT_TAYLOR_THATS_ENOUGH        = 0,
    TEXT_TAYLOR_MINDS_RIGHT         = 1,
    TEXT_TAYLOR_LISTEN_UP           = 2,
    TEXT_TAYLOR_FALL_IN             = 3,
    TEXT_TAYLOR_MOVE_OUT            = 4,
    TEXT_TAYLOR_CIVILIANS           = 5,
    TEXT_TAYLOR_FALL_IN_MEN         = 6,
    TEXT_TAYLOR_SPEECH_FIRST        = 7,  // 7..13 voyage speech
    TEXT_TAYLOR_SPEECH_LAST         = 13,
    // 42022 Stormwind Recruit
    TEXT_RECRUIT_A_WHY_MERCS        = 0,
    TEXT_RECRUIT_A_MAKES_SENSE      = 1,
    // 42059 Stormwind Recruit
    TEXT_RECRUIT_B_EARTHQUAKES      = 0,
    TEXT_RECRUIT_B_YESSIR           = 1,
    // 42095 Staging Recruit
    TEXT_RECRUIT_95_MAKE_WHAT_OUT   = 0,
    TEXT_RECRUIT_95_BEEN_THERE      = 1,
    TEXT_RECRUIT_95_SEE_IT_TOO      = 2,
    // 43844 Legionnaire Nazgrim
    TEXT_NAZGRIM_SPEECH_FIRST       = 3,
    TEXT_NAZGRIM_SPEECH_LAST        = 10,
    // 44523 Hellscream's Vanguard
    TEXT_VANGUARD_REEKS             = 25,
    TEXT_VANGUARD_HUMANS            = 26,
    // 40601 Erunak Stonespeaker (rescuer)
    TEXT_ERUNAK_TO_THE_DEPTHS       = 0,
    TEXT_ERUNAK_HOLD_ON             = 1
};

enum IntroEvents
{
    // ship controller (40559)
    EVENT_MACK_BOARDING             = 1,
    EVENT_CHAOS_START,
    EVENT_CHAOS_GRABS_PIRATES,
    EVENT_CHAOS_SHAKE,
    EVENT_CHAOS_KNOCKBACK,
    EVENT_CHAOS_SOLDIER_1,
    EVENT_CHAOS_MACK_VOMIT,
    EVENT_CHAOS_SAMIR,
    EVENT_CHAOS_SOLDIER_2,
    EVENT_CHAOS_ADARRAH,
    EVENT_CHAOS_SOLDIER_3,
    EVENT_CHAOS_SOLDIER_4,
    EVENT_CHAOS_CLEANUP,

    // grab tentacle
    EVENT_TENTACLE_GRAB,
    EVENT_TENTACLE_SUBMERGE,
    EVENT_TENTACLE_VANISH,

    // personal tentacle (36878)
    EVENT_INTRO_TENTACLE_ENTRY,
    EVENT_INTRO_TENTACLE_RIDE,
    EVENT_INTRO_TENTACLE_HANDOFF,

    // submerge bunny (36901)
    EVENT_BUNNY_RIDE,
    EVENT_BUNNY_DESCEND,
    EVENT_BUNNY_SEAT_2,
    EVENT_BUNNY_SUMMON_SCENE,
    EVENT_BUNNY_NAGA_MOVE,
    EVENT_BUNNY_SEAT_3,
    EVENT_BUNNY_LAVA_BOLT,
    EVENT_BUNNY_TALK_DEPTHS,
    EVENT_BUNNY_NAGA_DIE,
    EVENT_BUNNY_TURTLE_PARTS,
    EVENT_BUNNY_BUBBLE,
    EVENT_BUNNY_HOLD_ON,
    EVENT_BUNNY_BUBBLE_SELF,
    EVENT_BUNNY_BLACKOUT,
    EVENT_BUNNY_SCREEN_EFFECT,
    EVENT_BUNNY_FINALE,
    EVENT_BUNNY_VALIDATE
};

enum IntroData
{
    DATA_SHIP_EVENT                 = 1,

    // values for DATA_SHIP_EVENT (controller 40559)
    SHIP_EVENT_DOCKED               = 1,
    SHIP_EVENT_WRECK_APPROACH       = 3,
    SHIP_EVENT_WRECK_CHAOS          = 4
};

enum IntroActions
{
    ACTION_BUDD_JUMP                = 1
};

enum IntroPoints
{
    POINT_BUNNY_DESCENT             = 1,
    POINT_NAGA_SCENE                = 2,
    POINT_BUDD_SPLASH               = 3
};

enum IntroPhases
{
    PHASE_WRECK                     = 179
};

Position const AllianceDockPos    = { -8290.86f, 1423.76f,  0.0f, 0.0f };
Position const HordeDockPos       = {  1440.22f, -5035.89f, 0.0f, 0.0f };
Position const WreckStopPos       = { -4632.93f, 3863.71f,  7.58f, 0.0f };
Position const HordeCaveArrival   = { -4608.16f, 3981.21f, -70.8f, 2.217f }; // 73728 spell_target_position

// Submerge bunny descent (from its spell_target_position spawn -4650.89, 3794.72, 1.08
// down to the rescue scene in front of Erunak's spawn -4628.94, 3788.61, -77.37).
Position const BunnyDescentPath[] =
{
    { -4646.0f, 3792.5f, -15.0f },
    { -4639.0f, 3790.5f, -40.0f },
    { -4633.0f, 3789.5f, -60.0f },
    { -4629.4f, 3788.9f, -73.5f }
};

Position const NagaScenePos       = { -4634.0f, 3792.0f, -70.0f, 5.6f };
Position const SceneryTentacle1   = { -4659.65f, 3841.26f, -1.0f, 1.2f };
Position const SceneryTentacle2   = { -4607.89f, 3846.32f, -1.0f, 3.9f };

struct CrewSlot
{
    uint32 Entry;
    Position Offset; // transport-relative
};

// Transport-relative offsets from the sniffed crew manifest; the deck extras
// use local deck offsets. The expeditions board separately.
CrewSlot const AllianceCrew[] =
{
    { NPC_SHIP_CONTROLLER,   {   7.73f, -0.81f,  5.26f, 0.00f } },
    { NPC_ADARRAH,           { -14.88f,  4.36f,  5.62f, 2.13f } },
    { NPC_MACK_FEARSEN,      {  15.46f, -3.40f,  5.15f, 3.11f } },
    { NPC_BUDD,              { -13.18f, -0.03f,  5.66f, 0.00f } },
    { NPC_CAPTAIN_SAMIR,     {  36.46f,  0.05f, 12.04f, 3.11f } },
    { NPC_CAPTAIN_GREMBUL,   {  25.00f,  3.50f,  5.15f, 3.50f } },
    { NPC_BELINDAH,          {  -8.00f,  3.50f,  5.66f, 4.00f } },
    { NPC_BILLYCLUB_BILLY,   {   5.00f, -4.00f,  5.15f, 1.80f } },
    { NPC_CREWMAN_BANNON,    {   8.00f,  4.00f,  5.15f, 4.50f } }
};

// Only Samir's mercenaries are shared. Grembul and his sailors belong to
// the Alliance and would attack Horde passengers on the way to Vashj'ir.
CrewSlot const HordeCrew[] =
{
    { NPC_SHIP_CONTROLLER,   {   7.73f, -0.81f,  5.26f, 0.00f } },
    { NPC_ADARRAH,           { -14.88f,  4.36f,  5.62f, 2.13f } },
    { NPC_MACK_FEARSEN,      {  15.46f, -3.40f,  5.15f, 3.11f } },
    { NPC_BUDD,              { -13.18f, -0.03f,  5.66f, 0.00f } },
    { NPC_CAPTAIN_SAMIR,     {  36.46f,  0.05f, 12.04f, 3.11f } }
};

// Each row is one person, in the order they file onto the ship. The pier
// uses world coordinates. All positions on the deck are ship-relative.
enum DockSpeaker : uint8
{
    SPEAK_TAYLOR,
    SPEAK_RECRUIT_22,
    SPEAK_RECRUIT_59,
    SPEAK_RECRUIT_95,
    SPEAK_SOLDIER_0,
    SPEAK_SOLDIER_1,
    SPEAK_SOLDIER_2,
    SPEAK_SOLDIER_3,
    SPEAK_HORIZON_96
};

struct ExpeditionMember
{
    uint32 Entry;
    Position Start;
    Position Waiting;
    Position Deck;
};

ExpeditionMember const StormwindExpedition[] =
{
    { NPC_CAPTAIN_TAYLOR,      { -8286.76f, 1343.75f, 5.31f }, { -8285.7f, 1402.8f, 4.46f, 0.7f }, { -6.0f,  0.0f, 5.39f, 0.0f } },
    { NPC_STORMWIND_RECRUIT_A, { -8296.49f, 1328.95f, 5.31f }, { -8299.6f, 1390.2f, 4.90f, 1.8f }, { -9.5f, -5.2f, 5.48f, 0.8f } },
    { NPC_STORMWIND_RECRUIT_B, { -8282.89f, 1335.82f, 5.31f }, { -8280.3f, 1387.2f, 5.09f, 2.9f }, { 10.0f, -5.3f, 5.23f, 1.9f } },
    { NPC_STAGING_RECRUIT,     { -8285.10f, 1332.00f, 5.31f }, { -8279.4f, 1406.1f, 4.46f, 1.9f }, {  0.5f, -6.1f, 5.18f, 1.6f } },
    { NPC_STORMWIND_SOLDIER,   { -8300.92f, 1329.84f, 5.31f }, { -8300.2f, 1393.1f, 4.68f, 4.9f }, { -7.0f, -5.0f, 5.38f, 1.6f } },
    { NPC_STORMWIND_SOLDIER,   { -8288.77f, 1328.65f, 5.31f }, { -8283.0f, 1387.7f, 5.03f, 6.1f }, { 10.5f,  3.4f, 5.14f, 3.1f } },
    { NPC_STORMWIND_SOLDIER,   { -8299.44f, 1330.72f, 5.31f }, { -8284.1f, 1396.0f, 4.50f, 1.1f }, { -3.8f, -3.8f, 5.31f, 1.7f } },
    { NPC_STORMWIND_SOLDIER,   { -8293.96f, 1330.38f, 5.31f }, { -8282.8f, 1398.7f, 4.46f, 4.2f }, {  4.6f,  5.8f, 5.10f, 4.9f } },
    { NPC_STAGING_SOLDIER,     { -8283.00f, 1332.00f, 5.31f }, { -8283.0f, 1406.7f, 4.46f, 1.4f }, { -3.0f,  4.7f, 5.20f, 4.8f } },
    { NPC_STAGING_SOLDIER,     { -8299.80f, 1325.50f, 5.31f }, { -8301.3f, 1401.1f, 4.50f, 0.2f }, {  3.3f, -5.4f, 5.18f, 1.9f } },
    { NPC_STAGING_SOLDIER,     { -8297.50f, 1325.50f, 5.31f }, { -8298.7f, 1403.1f, 4.49f, 3.9f }, { -6.0f,  5.4f, 5.30f, 4.7f } },
    { NPC_STAGING_SOLDIER,     { -8300.80f, 1334.00f, 5.31f }, { -8300.8f, 1375.8f, 5.31f, 3.1f }, {  7.0f,  6.2f, 5.10f, 4.9f } },
    { NPC_STAGING_RECRUIT_94,  { -8298.20f, 1333.00f, 5.31f }, { -8301.8f, 1379.9f, 5.31f, 3.7f }, {  0.0f,  4.5f, 5.19f, 4.8f } }
};

// The same ship model presents its port gangplank to Bladefist Bay.
// Nazgrim leads five members of Hellscream's Vanguard down the pier.
ExpeditionMember const BladefistExpedition[] =
{
    { NPC_LEGIONNAIRE_NAZGRIM,  { 1430.0f, -4935.0f, 12.0f }, { 1438.8f, -5012.7f, 12.3f, 4.7f }, { -6.0f,  0.0f, 5.39f, 0.0f } },
    { NPC_HELLSCREAMS_VANGUARD, { 1429.0f, -4936.5f, 12.0f }, { 1432.0f, -5016.1f, 12.3f, 6.1f }, { -8.0f,  3.5f, 5.40f, 4.0f } },
    { NPC_HELLSCREAMS_VANGUARD, { 1431.0f, -4936.5f, 12.0f }, { 1435.0f, -5016.6f, 12.3f, 3.0f }, {  5.0f, -4.0f, 5.15f, 1.8f } },
    { NPC_HELLSCREAMS_VANGUARD, { 1429.0f, -4934.0f, 12.0f }, { 1444.0f, -5015.2f, 12.3f, 5.4f }, {  8.0f,  4.0f, 5.12f, 4.5f } },
    { NPC_HELLSCREAMS_VANGUARD, { 1431.0f, -4934.0f, 12.0f }, { 1446.8f, -5015.3f, 12.3f, 3.6f }, {  2.5f,  2.0f, 5.20f, 3.5f } },
    { NPC_HELLSCREAMS_VANGUARD, { 1430.0f, -4932.0f, 12.0f }, { 1445.1f, -5017.2f, 12.3f, 1.8f }, { -1.0f,  3.0f, 5.22f, 2.9f } }
};

ObjectGuid::LowType const BladefistDockTrigger = 9001122;
Position const BladefistGangplank = { 1440.0f, -5021.7f, 12.3f, 4.71f };

ObjectGuid::LowType const StormwindDockTrigger = 9001056;
Position const StormwindGangplank = { -8294.0f, 1410.0f, 4.97f, 1.57f };

static void MoveOnDeck(Creature* actor, Position const& dest, bool walk, bool boarding = false)
{
    Movement::MoveSplineInit move(actor);
    move.DisableTransportPathTransformations();
    if (boarding)
    {
        // Start at the end of the pier, step over the lip, then fan out.
        Movement::PointsArray path = { { }, { 2.0f, 12.9f, 5.50f }, { 2.0f, 11.0f, 5.54f },
            { 2.0f, 9.4f, 5.04f }, { 2.0f, 7.0f, 5.10f }, { dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ() } };
        move.MovebyPath(path);
    }
    else
        move.MoveTo(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), false);

    move.SetFacing(dest.GetOrientation());
    move.SetWalk(walk);
    actor->GetMotionMaster()->LaunchMoveSpline(std::move(move));
}


struct DockLine
{
    uint16 Offset; // seconds after dock departure
    uint8 Speaker;
    uint8 Group;
};

// Speaker 0 is Nazgrim. The five soldiers follow in BladefistExpedition order.
DockLine const VanguardScript[] =
{
    {  44, 5,  0 }, {  48, 5,  1 }, {  54, 3,  2 }, {  59, 3,  3 },
    {  64, 5,  4 }, {  69, 3,  5 }, {  75, 3,  6 },
    {  88, 1,  7 }, {  94, 1,  8 }, { 101, 2,  9 }, { 105, 2, 10 },
    { 112, 2, 11 }, { 116, 2, 12 }, { 122, 1, 13 }, { 128, 1, 14 },
    { 136, 2, 15 },
    { 154, 3, 16 }, { 159, 3, 17 }, { 165, 4, 18 }, { 170, 4, 19 },
    { 177, 3, 20 }, { 183, 3, 21 }, { 190, 3, 22 }, { 208, 4, 23 },
    { 215, 5, 24 }, { 263, 0,  0 }, { 269, 0,  1 }, { 275, 0,  2 }
};

DockLine const StormwindScript[] =
{
    // "Why must we ride to battle on a mercenary ship?"
    {  34, SPEAK_RECRUIT_22, 0 },
    {  42, SPEAK_SOLDIER_0,  0 },
    {  46, SPEAK_SOLDIER_0,  1 },
    {  52, SPEAK_SOLDIER_0,  2 },
    {  57, SPEAK_SOLDIER_0,  3 },
    {  64, SPEAK_SOLDIER_0,  4 },
    {  69, SPEAK_RECRUIT_22, 1 },
    // "Earthquakes every other day..."
    {  77, SPEAK_RECRUIT_59, 0 },
    {  83, SPEAK_SOLDIER_1,  6 },
    {  89, SPEAK_SOLDIER_1,  5 },
    {  95, SPEAK_SOLDIER_1,  7 },
    { 100, SPEAK_RECRUIT_59, 1 },
    // war story ("park district" -> "the beast is insane")
    { 116, SPEAK_SOLDIER_2,  8 },
    { 121, SPEAK_SOLDIER_3,  9 },
    { 126, SPEAK_SOLDIER_3, 10 },
    { 131, SPEAK_SOLDIER_2, 11 },
    { 136, SPEAK_SOLDIER_3, 12 },
    { 141, SPEAK_SOLDIER_3, 13 },
    { 146, SPEAK_SOLDIER_2, 14 },
    // "I think I can just make it out from here..."
    { 163, SPEAK_HORIZON_96, 0 },
    { 168, SPEAK_RECRUIT_95, 0 },
    { 173, SPEAK_HORIZON_96, 1 },
    { 179, SPEAK_HORIZON_96, 2 },
    { 184, SPEAK_RECRUIT_95, 1 },
    { 189, SPEAK_HORIZON_96, 3 },
    { 195, SPEAK_HORIZON_96, 4 },
    { 201, SPEAK_HORIZON_96, 5 },
    // Taylor shuts it down
    { 218, SPEAK_TAYLOR,     TEXT_TAYLOR_THATS_ENOUGH },
    { 221, SPEAK_TAYLOR,     TEXT_TAYLOR_MINDS_RIGHT },
    { 233, SPEAK_RECRUIT_95, TEXT_RECRUIT_95_SEE_IT_TOO }
};

// The ship and the next contingent waiting ashore can coexist.
// Use the transport's clock for both. A grid loaded halfway through the
// conversation must not start another five-minute timer or replay old lines.
class BoardingParty
{
    using Members = std::vector<ObjectGuid>;

public:
    explicit BoardingParty(bool alliance) : _alliance(alliance),
        _members(alliance ? std::span<ExpeditionMember const>(StormwindExpedition) : std::span<ExpeditionMember const>(BladefistExpedition)),
        _gangplank(alliance ? StormwindGangplank : BladefistGangplank), _pier(_members.size()), _deck(_members.size()) { }

    void Update(Transport* ship, bool hasRider, Position const& dockPos)
    {
        uint32 const period = ship->GetTransportPeriod();
        if (!_departure)
        {
            TransportTemplate const* route = sTransportMgr->GetTransportTemplate(ship->GetEntry());
            for (TransportPathLeg const& leg : route->PathLegs)
                for (TransportPathSegment const& segment : leg.Segments)
                    if (segment.Delay)
                    {
                        Optional<Position> pos = route->ComputePosition(segment.SegmentEndArrivalTimestamp, nullptr, nullptr);
                        if (pos && pos->GetExactDist2d(&dockPos) < 1.0f)
                        {
                            _departure = segment.SegmentEndArrivalTimestamp + segment.Delay;
                            _arrival = period - segment.Delay;
                        }
                    }

            if (!_departure)
                return;
        }

        uint32 now = (ship->GetTimer() % period + period - _departure) % period;
        if (now < _previous)
        {
            Dismiss(ship, _pier);
            _inFormation = false;
        }

        // A new batch can assemble on shore before the previous ship sinks.
        if (now < _arrival)
        {
            if ((!hasRider && now > 10 * IN_MILLISECONDS) || now > 190 * IN_MILLISECONDS)
                Dismiss(ship, _deck);
            else if (hasRider && now < 140 * IN_MILLISECONDS)
                RestoreDeck(ship);
        }

        // A shore-side summoner supplies phase 170 before the first create
        // packet. There is no reason to keep the pier grid loaded at sea.
        if (Creature* dock = ship->GetMap()->GetCreatureBySpawnId(_alliance ? StormwindDockTrigger : BladefistDockTrigger))
        {
            if (dock->SelectNearestPlayer(180.0f))
                UpdatePier(ship, dock, now, dockPos);
            else
                Dismiss(ship, _pier);
        }

        _previous = now;
    }

    void ResetDeck(Transport* ship)
    {
        Dismiss(ship, _deck);
        _inFormation = false;
    }

    void RestoreDeck(Transport* ship)
    {
        for (size_t i = 0; i < _deck.size(); ++i)
            if (!Get(ship, _deck[i]))
                RestorePassenger(ship, i);
    }

    void Speech(Transport* ship, uint8 line)
    {
        if (Creature* leader = Get(ship, _deck.front()))
            sCreatureTextMgr->SendChat(leader, (_alliance ? TEXT_TAYLOR_CIVILIANS : TEXT_NAZGRIM_SPEECH_FIRST) + line);

        bool const fallIn = _alliance ? TEXT_TAYLOR_CIVILIANS + line == TEXT_TAYLOR_FALL_IN_MEN : line == 0;
        bool const cheer = _alliance ? TEXT_TAYLOR_CIVILIANS + line == TEXT_TAYLOR_SPEECH_LAST - 1 :
            TEXT_NAZGRIM_SPEECH_FIRST + line == TEXT_NAZGRIM_SPEECH_LAST;
        if (fallIn)
            _inFormation = true;

        if (fallIn || cheer)
            for (size_t i = 1; i < _deck.size(); ++i)
                if (Creature* soldier = Get(ship, _deck[i]))
                {
                    if (fallIn)
                        MoveOnDeck(soldier, Formation(i), false);
                    else
                        soldier->HandleEmoteCommand(EMOTE_ONESHOT_CHEER);
                }
    }

    void Panic(Transport* ship)
    {
        for (size_t i = 1; i < _deck.size(); ++i)
            if (Creature* soldier = Get(ship, _deck[i]))
                MoveOnDeck(soldier, _members[i].Deck, false);
    }

private:
    static Creature* Get(Transport* ship, ObjectGuid guid)
    {
        if (!guid.IsEmpty())
            if (Creature* actor = ObjectAccessor::GetCreature(*ship, guid))
                if (actor->IsInWorld())
                    return actor;
        return nullptr;
    }

    static void Dismiss(Transport* ship, Members& members)
    {
        for (ObjectGuid& guid : members)
        {
            if (Creature* actor = Get(ship, guid))
                actor->DespawnOrUnsummon();
            guid.Clear();
        }
    }

    Position Formation(size_t i) const
    {
        if (!_alliance)
        {
            // Three in front and two behind facing Nazgrim.
            if (i <= 3)
                return { -2.0f, (float(i) - 2.0f) * 2.4f, 5.27f, float(M_PI) };
            return { 0.6f, (float(i) - 4.5f) * 2.4f, 5.20f, float(M_PI) };
        }

        // Three ranks of four facing Taylor.
        float x = -2.0f + float((i - 1) / 4) * 2.2f;
        float y = -3.6f + float((i - 1) % 4) * 2.4f;
        return { x, y, 5.22f - 0.025f * x, float(M_PI) };
    }

    void RestorePassenger(Transport* ship, size_t i)
    {
        Position pos = i && _inFormation ? Formation(i) : _members[i].Deck;
        if (TempSummon* troop = ship->SummonPassenger(_members[i].Entry, pos, TEMPSUMMON_MANUAL_DESPAWN))
        {
            troop->SetReactState(REACT_PASSIVE);
            _deck[i] = troop->GetGUID();
        }
    }

    Position InLine(size_t i) const
    {
        if (!_alliance)
            return { 1440.0f, -5019.5f + float(i) * 1.5f, 12.3f, 4.71f };

        float y = 1407.0f - float(i) * 1.5f;
        return { _gangplank.GetPositionX(), y, 4.46f + std::max(1397.0f - y, 0.0f) * 0.065f, 1.57f };
    }

    void March(Creature* actor, Position const& to, bool walk) const
    {
        Movement::MoveSplineInit move(actor);
        Movement::PointsArray path = { { } };
        // Follow the bend in Bladefist Bay, or the slope down the Stormwind pier.
        if (!_alliance && actor->GetPositionY() > -4970.0f)
        {
            path.emplace_back(1435.0f, -4978.0f, 12.3f);
            path.emplace_back(1440.0f, -5010.0f, 12.3f);
        }
        if (_alliance && actor->GetPositionY() < 1383.0f && to.GetPositionY() > 1386.0f)
            path.emplace_back(to.GetPositionX(), 1385.0f, 5.20f);
        if (_alliance && actor->GetPositionY() < 1395.0f && to.GetPositionY() > 1398.0f)
            path.emplace_back(to.GetPositionX(), 1397.0f, 4.46f);
        path.emplace_back(to.GetPositionX(), to.GetPositionY(), to.GetPositionZ());
        move.MovebyPath(path);
        move.SetWalk(walk);
        move.SetFacing(to.GetOrientation());
        actor->GetMotionMaster()->LaunchMoveSpline(std::move(move));
    }

    void Board(Transport* ship, Creature* actor, size_t i)
    {
        // Keep the same NPC and GUID through the walk across the gangplank.
        float x, y, z, o;
        actor->GetPosition(x, y, z, o);
        ship->CalculatePassengerOffset(x, y, z, &o);
        actor->m_movementInfo.transport.pos.Relocate(x, y, z, o);
        actor->setActive(false);
        ship->AddPassenger(actor);
        actor->SetTransportHomePosition(_members[i].Deck);
        _deck[i] = actor->GetGUID();
        _pier[i].Clear();
        MoveOnDeck(actor, _members[i].Deck, true, true);
    }

    void UpdatePier(Transport* ship, Creature* dock, uint32 now, Position const& dockPos)
    {
        auto crossed = [&](uint32 when) { return _previous < when && now >= when; };
        uint32 const fallIn = _arrival - (_alliance ? 16 : 8) * IN_MILLISECONDS;
        bool const docked = now >= _arrival && ship->IsInWorld() && ship->GetExactDist2d(&dockPos) < 0.5f;
        for (size_t i = 0; i < _pier.size(); ++i)
        {
            uint32 start = i == 0 ? (_alliance ? 192 : 198) * IN_MILLISECONDS : 1200 + uint32(i / 2) * 900;
            if (now < start || (docked && Get(ship, _deck[i])))
                continue;

            Creature* troop = Get(ship, _pier[i]);
            if (!troop)
            {
                // Late grid loads pick up the current staging positions.
                if (docked && now > _arrival + 12 * IN_MILLISECONDS)
                {
                    RestorePassenger(ship, i);
                    continue;
                }

                ExpeditionMember const& member = _members[i];
                bool walking = now < start + 2000;
                Position pos = now >= fallIn ? InLine(i) : walking ? member.Start : member.Waiting;
                troop = dock->SummonCreature(member.Entry, pos);
                if (!troop)
                    continue;
                _pier[i] = troop->GetGUID();
                troop->SetReactState(REACT_PASSIVE);
                troop->setActive(true);
                if (walking)
                    March(troop, member.Waiting, true);
            }
            else if (crossed(fallIn))
                March(troop, InLine(i), false);

            if (docked && troop->movespline->Finalized())
            {
                if (troop->GetExactDist2d(&_gangplank) < 0.5f)
                    Board(ship, troop, i);
                else
                    March(troop, _gangplank, true);
            }
        }

        if (crossed((_alliance ? 225 : 266) * IN_MILLISECONDS))
            if (Creature* leader = Get(ship, _pier.front()))
                for (size_t i = 1; i < _pier.size(); ++i)
                    if (Creature* soldier = Get(ship, _pier[i]))
                    {
                        soldier->SetFacingToObject(leader);
                        soldier->HandleEmoteCommand(EMOTE_ONESHOT_SALUTE);
                    }

        std::span<DockLine const> lines = _alliance ? std::span<DockLine const>(StormwindScript) : std::span<DockLine const>(VanguardScript);
        for (DockLine const& line : lines)
            if (crossed(line.Offset * IN_MILLISECONDS))
                if (Creature* speaker = Get(ship, _pier[line.Speaker]))
                    sCreatureTextMgr->SendChat(speaker, line.Group);

        if (!_alliance)
        {
            if (crossed(_arrival + 24 * IN_MILLISECONDS))
                if (Creature* soldier = Get(ship, _deck[1]))
                    sCreatureTextMgr->SendChat(soldier, TEXT_VANGUARD_REEKS);
            if (crossed(_arrival + 28 * IN_MILLISECONDS))
                if (Creature* soldier = Get(ship, _deck[2]))
                    sCreatureTextMgr->SendChat(soldier, TEXT_VANGUARD_HUMANS);
            return;
        }

        if (Creature* taylor = Get(ship, _pier[SPEAK_TAYLOR]))
        {
            if (crossed(231 * IN_MILLISECONDS))
                if (Creature* recruit = Get(ship, _pier[SPEAK_RECRUIT_95]))
                {
                    recruit->SetFacingTo(_members[SPEAK_RECRUIT_95].Waiting.GetOrientation());
                    recruit->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
                }

            if (crossed(fallIn - 4 * IN_MILLISECONDS))
                sCreatureTextMgr->SendChat(taylor, TEXT_TAYLOR_LISTEN_UP);
            if (crossed(fallIn))
                sCreatureTextMgr->SendChat(taylor, TEXT_TAYLOR_FALL_IN);
            if (crossed(_arrival))
                sCreatureTextMgr->SendChat(taylor, TEXT_TAYLOR_MOVE_OUT);
        }
    }

    bool const _alliance;
    std::span<ExpeditionMember const> const _members;
    Position const& _gangplank;
    Members _pier;
    Members _deck;
    uint32 _arrival = 0;
    uint32 _departure = 0;
    uint32 _previous = std::numeric_limits<uint32>::max();
    bool _inFormation = false;
};


uint32 GetIntroQuestId(Player const* player)
{
    return player->GetTeam() == ALLIANCE ? QUEST_CALL_OF_DUTY_A : QUEST_CALL_OF_DUTY_H;
}

// 90244 and 90245 are server-side destination selectors. Start at the
// wreck, then move the arrival point as the player reaches each refuge.
struct go_earthshrine_vashjir : public GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool GossipHello(Player* player) override
    {
        bool const alliance = player->GetTeam() == ALLIANCE;
        if (me->GetEntry() != (alliance ? 207691u : 207690u) || !player->GetQuestRewardStatus(GetIntroQuestId(player)))
            return true;

        if (player->GetQuestRewardStatus(alliance ? 26219 : 26221)) // Full Circle
        {
            if (alliance)
                player->TeleportTo(0, -6889.0f, 5966.0f, -765.2f, 4.71f); // Darkbreak Cove
            else
                player->TeleportTo(0, -6553.0f, 6131.0f, -670.3f, 1.57f); // Tenebrous Cavern
        }
        else if (player->GetQuestRewardStatus(alliance ? 25583 : 25956)) // Upon the Scene of Battle
        {
            if (alliance)
                player->TeleportTo(0, -6612.5f, 4279.3f, -562.7f, 1.57f); // Tranquil Wash
            else
                player->TeleportTo(0, -6785.14f, 4202.74f, -480.7f, 0.218f); // Legion's Rest
        }
        else if (player->GetQuestRewardStatus(25222)) // Silver Tide Hollow
            player->TeleportTo(0, -6114.43f, 4287.74f, -348.9f, 2.01f);
        else if (alliance)
            player->CastSpell(player, SPELL_TELEPORT_ALLIANCE_PLAYER, true);
        else
            player->TeleportTo(WorldLocation(0, HordeCaveArrival));

        return true;
    }
};

bool IsOnIntroQuest(Player const* player)
{
    QuestStatus status = player->GetQuestStatus(GetIntroQuestId(player));
    return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
}

bool IsEligibleForGrab(Player const* player)
{
    if (!player->IsAlive() || !IsOnIntroQuest(player))
        return false;
    if (player->GetVehicle() || player->HasAura(SPELL_SUBMERGE_BUNNY_PHASE))
        return false;
    return true;
}

void FinishIntroArrival(Player* player)
{
    player->RemoveAurasDueToSpell(SPELL_INTRO_DAZED);
    player->CastSpell(player, SPELL_POST_SEA_MONSTER_BINDING, true);
    player->CastSpell(player, SPELL_WAKE_UP_DEAD, true);
    // Erunak detection is applied by spell_area after entering the cave.
    // The Horde spell is restricted to the destination area. Apply the
    // aura directly during the transfer from the underwater scene.
    player->AddAura(player->GetTeam() == ALLIANCE ? SPELL_INTRO_INVIS : SPELL_IMMORTAL_COIL_INVIS_SELF, player);

    player->RemoveAurasDueToSpell(SPELL_PHASE_1_INTRO_AURA);

    if (player->GetTeam() == ALLIANCE)
        player->CastSpell(player, SPELL_TELEPORT_ALLIANCE_PLAYER, true);
    else
        // 73728's teleport effect targets TARGET_DEST_CHANNEL_CASTER and cannot
        // consume its spell_target_position row - teleport directly instead.
        player->TeleportTo(0, HordeCaveArrival.GetPositionX(), HordeCaveArrival.GetPositionY(),
            HordeCaveArrival.GetPositionZ(), HordeCaveArrival.GetOrientation());

    // Retail strips 75777 via 73735 (cast by the cave rescue bunny ~20 s after
    // Sea Legs is accepted). Self-contained approximation: drop it after 90 s.
    player->m_Events.AddEventAtOffset([player]()
    {
        player->RemoveAurasDueToSpell(SPELL_INTRO_INVIS);
        player->RemoveAurasDueToSpell(SPELL_IMMORTAL_COIL_INVIS_SELF);
    }, 90s);
}

// The Eye of the Storm (28826 / 28805). The flyby uses the Maelstrom
// terrain and Thrall's existing spawn, so it must start after the map transfer.
enum Farseeing
{
    MAP_MAELSTROM             = 730,
    SPELL_WATERS_OF_FARSEEING = 94687,
    SPELL_FARSEEING_TELEPORT  = 94689,
    CINEMATIC_MAELSTROM       = 173,
    CAMERA_MAELSTROM          = 277,
    NPC_FARSEEING_CREDIT      = 50054
};

bool IsAtFarseeingPoint(Player const* player)
{
    if (player->GetMapId() != MAP_MAELSTROM)
        return false;

    SpellTargetPosition const* pos = sSpellMgr->GetSpellTargetPosition(SPELL_FARSEEING_TELEPORT, EFFECT_0);
    return pos && player->GetExactDist(pos->target_X, pos->target_Y, pos->target_Z) < 10.0f;
}

bool NeedsFarseeingCredit(Player const* player)
{
    uint32 questId = player->GetTeam() == ALLIANCE ? QUEST_EYE_OF_THE_STORM_A : QUEST_EYE_OF_THE_STORM_H;
    return player->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
}

void CheckFarseeingCamera(Player* player, WorldLocation const& origin, uint64 deadline)
{
    if (!player->IsInWorld() || player->GetMapId() != MAP_MAELSTROM || player->IsBeingTeleported())
        return;

    CinematicMgr* camera = player->GetCinematicMgr();
    if (camera->GetActiveCinematicCamera() == CAMERA_MAELSTROM)
    {
        // The client ends the camera on completion or skip. Also handle a
        // missing camera acknowledgement, before CinematicMgr starts its timer.
        if (NeedsFarseeingCredit(player) && player->m_Events.CalculateTime(0) < deadline)
        {
            player->m_Events.AddEventAtOffset([player, origin, deadline]
            {
                CheckFarseeingCamera(player, origin, deadline);
            }, 250ms);
            return;
        }
        camera->EndCinematic();
    }
    else if (!camera->GetActiveCinematicCamera() && NeedsFarseeingCredit(player))
        player->KilledMonsterCredit(NPC_FARSEEING_CREDIT);

    player->TeleportTo(origin);
}

// 94688 - the two-second fade applied by the Waters of Farseeing.
class spell_waters_of_farseeing_timer : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WATERS_OF_FARSEEING, SPELL_FARSEEING_TELEPORT });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->HasAura(SPELL_WATERS_OF_FARSEEING))
            return;

        player->RemoveAurasDueToSpell(SPELL_WATERS_OF_FARSEEING);
        if (!GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired) ||
            !NeedsFarseeingCredit(player) || !player->IsAlive() || player->IsBeingTeleported())
            return;

        WorldLocation const origin(player->GetMapId(), player->GetPosition());
        if (player->CastSpell(player, SPELL_FARSEEING_TELEPORT, true) != SPELL_CAST_OK)
            return;

        // Player events resume after the client has acknowledged the worldport.
        player->m_Events.AddEventAtOffset([player, origin]
        {
            if (!IsAtFarseeingPoint(player))
                return;

            if (!NeedsFarseeingCredit(player))
            {
                player->TeleportTo(origin);
                return;
            }

            player->SendCinematicStart(CINEMATIC_MAELSTROM);
            CheckFarseeingCamera(player, origin, player->m_Events.CalculateTime(60 * IN_MILLISECONDS));
        }, 500ms);
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_waters_of_farseeing_timer::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

/*######
## PlayerScript - The Eye of the Storm and Call of Duty
######*/

class player_vashjir_intro : public PlayerScript
{
public:
    player_vashjir_intro() : PlayerScript("player_vashjir_intro") { }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        if (questId != QUEST_CALL_OF_DUTY_A && questId != QUEST_CALL_OF_DUTY_H)
            return;

        // The dock phases belong to phase_area. Re-evaluate their quest
        // conditions immediately, including when abandoning at the pier.
        if (!IsOnIntroQuest(player))
            player->RemoveAurasDueToSpell(SPELL_PHASE_1_INTRO_AURA);

        PhasingHandler::OnConditionChange(player);
    }

    void OnLogout(Player* player) override
    {
        if (player->GetCinematicMgr()->GetActiveCinematicCamera() == CAMERA_MAELSTROM)
            player->GetCinematicMgr()->EndCinematic();
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // Player events are lost on logout. Only recover the isolated flyby
        // point, leaving the normal Deepholm introduction at Thrall alone.
        if (IsAtFarseeingPoint(player))
        {
            if (player->GetTeam() == ALLIANCE)
                player->TeleportTo(0, -8222.8f, 429.1f, 119.6f, 1.5f);
            else
                player->TeleportTo(1, 2048.65f, -4390.24f, 99.4f, 4.7f);
            return;
        }

        // Logged out mid-grab: the infinite 69524 aura (phase 179 + stun) is
        // restored on login but its controller chain is gone - finish gracefully.
        if (player->HasAura(SPELL_SUBMERGE_BUNNY_PHASE) && !player->GetVehicle())
        {
            player->RemoveAurasDueToSpell(SPELL_SUBMERGE_BUNNY_PHASE);
            player->RemoveAurasDueToSpell(SPELL_BUBBLE_SELF_INTRO);
            FinishIntroArrival(player);
            return;
        }

        if (IsOnIntroQuest(player))
            PhasingHandler::OnConditionChange(player);
    }
};

/*######
## TransportScript - "Ship to Vashj'ir" (197195 Alliance / 203466 Horde)
######*/

class transport_vashjir_ship : public TransportScript
{
protected:
    transport_vashjir_ship(char const* scriptName, uint32 dockMapId, Position const& dockPos,
        uint32 questId, CrewSlot const* crew, size_t crewSize)
        : TransportScript(scriptName), _dockMapId(dockMapId), _dockPos(dockPos), _questId(questId),
        _crew(crew), _home(crewSize, questId == QUEST_CALL_OF_DUTY_A), _overseas(crewSize, false) { }

    enum ShipState
    {
        SHIP_STATE_INACTIVE,
        SHIP_STATE_SAILING,
        SHIP_STATE_DOCK_APPROACH,
        SHIP_STATE_DOCKED,
        SHIP_STATE_DOCK_LEAVING,
        SHIP_STATE_WRECK_APPROACH,
        SHIP_STATE_AT_WRECK,
        SHIP_STATE_WRECK_LEAVING
    };

    // Each map updates its own copy of the Horde transport. The script
    // itself is shared, even when the maps run on different threads.
    struct Voyage
    {
        Voyage(size_t crewSize, bool alliance) : Party(alliance), CrewGuids(crewSize) { }

        BoardingParty Party;

        std::vector<ObjectGuid> CrewGuids;
        uint32 Elapsed = 0;
        size_t NextLine = 0;
        Position const* BuddPosition = nullptr;
        bool BuddOverboard = false;
        uint32 SpeechTimer = 0;
        uint8 SpeechLine = 0;
        ShipState State = SHIP_STATE_SAILING;
        uint32 CheckTimer = 0;
    };

public:
    void OnRelocate(Transport* /*transport*/, uint32 mapId, float /*x*/, float /*y*/, float /*z*/) override
    {
        // The incoming copy still has its last stop's coordinates when it
        // reappears. Wait for a new position before processing the next leg.
        Voyage& voyage = mapId == _dockMapId ? _home : _overseas;
        if (voyage.State == SHIP_STATE_INACTIVE)
        {
            voyage.State = SHIP_STATE_SAILING;
            // Nazgrim speaks on the Eastern Kingdoms leg, after the crossing.
            if (mapId != _dockMapId)
            {
                voyage.BuddOverboard = true;
                voyage.SpeechLine = 0;
                voyage.SpeechTimer = 18 * IN_MILLISECONDS;
            }
        }
    }

    void OnUpdate(Transport* transport, uint32 diff) override
    {
        Voyage& voyage = transport->GetMapId() == _dockMapId ? _home : _overseas;
        if (!transport->IsInWorld() && voyage.State != SHIP_STATE_INACTIVE)
        {
            // Only the dock-side transport sees the next departure. Reset
            // the other copy when it returns to Kalimdor.
            voyage.Party.ResetDeck(transport);
            voyage.State = SHIP_STATE_INACTIVE;
        }

        voyage.CheckTimer += diff;
        if (voyage.CheckTimer < 200)
            return;
        uint32 elapsed = voyage.CheckTimer;
        voyage.CheckTimer = 0;

        // The Vanguard is already waiting at Bladefist Bay while the ship
        // is still in the Eastern Kingdoms.
        if (voyage.State == SHIP_STATE_INACTIVE)
        {
            if (transport->GetMapId() == _dockMapId)
                voyage.Party.Update(transport, false, _dockPos);
            return;
        }

        bool hasRider = false;
        for (WorldObject* passenger : transport->GetPassengers())
            if (Player* player = passenger->ToPlayer())
                if (RefreshShipPhase(player))
                    hasRider = true;

        // Static passengers can be unloaded on grid changes and are always
        // unloaded on a map transfer. Restore the crew for riders on board.
        if (hasRider && !GetCrewMember(transport, voyage, NPC_SHIP_CONTROLLER))
            EnsureCrew(transport, voyage);

        if (transport->GetMapId() == _dockMapId)
            voyage.Party.Update(transport, hasRider, _dockPos);
        else if (hasRider && voyage.State == SHIP_STATE_SAILING)
            voyage.Party.RestoreDeck(transport);

        if (voyage.Elapsed)
            UpdateVoyage(transport, voyage, elapsed);

        if (voyage.SpeechTimer)
            UpdateSpeech(transport, voyage, elapsed);

        float distDock = DistanceTo(transport, _dockMapId, _dockPos);
        float distWreck = DistanceTo(transport, 0, WreckStopPos);

        switch (voyage.State)
        {
            case SHIP_STATE_SAILING:
                if (distDock < 150.0f)
                {
                    voyage.State = SHIP_STATE_DOCK_APPROACH;
                    voyage.BuddOverboard = false;
                    voyage.BuddPosition = nullptr;
                    EnsureCrew(transport, voyage);
                }
                else if (distWreck < 420.0f)
                {
                    voyage.State = SHIP_STATE_WRECK_APPROACH;
                    OnWreckApproach(transport, voyage);
                }
                break;
            case SHIP_STATE_DOCK_APPROACH:
                if (distDock < 0.5f)
                {
                    voyage.State = SHIP_STATE_DOCKED;
                    EnsureCrew(transport, voyage);
                    if (Creature* controller = GetCrewMember(transport, voyage, NPC_SHIP_CONTROLLER))
                        controller->AI()->SetData(DATA_SHIP_EVENT, SHIP_EVENT_DOCKED);
                }
                else if (distDock > 200.0f)
                    voyage.State = SHIP_STATE_SAILING;
                break;
            case SHIP_STATE_DOCKED:
                if (distDock > 30.0f)
                {
                    voyage.State = SHIP_STATE_DOCK_LEAVING;
                    if (_questId == QUEST_CALL_OF_DUTY_A)
                    {
                        voyage.SpeechLine = 0;
                        voyage.SpeechTimer = 51 * IN_MILLISECONDS;
                    }
                    voyage.NextLine = 0;
                    voyage.Elapsed = 1;
                }
                break;
            case SHIP_STATE_DOCK_LEAVING:
                if (distDock > 200.0f)
                    voyage.State = SHIP_STATE_SAILING;
                break;
            case SHIP_STATE_WRECK_APPROACH:
                if (distWreck < 0.5f)
                {
                    voyage.State = SHIP_STATE_AT_WRECK;
                    OnWreckArrive(transport, voyage);
                }
                else if (distWreck > 450.0f)
                    voyage.State = SHIP_STATE_SAILING;
                break;
            case SHIP_STATE_AT_WRECK:
                if (distWreck > 30.0f)
                    voyage.State = SHIP_STATE_WRECK_LEAVING;
                break;
            case SHIP_STATE_WRECK_LEAVING:
                if (distWreck > 450.0f)
                    voyage.State = SHIP_STATE_SAILING;
                break;
            default:
                break;
        }
    }

    void OnAddPassenger(Transport* /*transport*/, Player* player) override
    {
        RefreshShipPhase(player);
    }

private:
    bool RefreshShipPhase(Player* player) const
    {
        // A phase aura survives OnAreaChange on the open sea. Apply it
        // immediately on boarding, then refresh only actual quest riders.
        if (GetIntroQuestId(player) != _questId || !IsOnIntroQuest(player) || player->HasAura(SPELL_SUBMERGE_BUNNY_PHASE))
            return false;

        if (Aura* aura = player->GetAura(SPELL_PHASE_1_INTRO_AURA))
        {
            if (aura->GetDuration() <= 15 * IN_MILLISECONDS)
                aura->RefreshDuration();
        }
        else
            player->AddAura(SPELL_PHASE_1_INTRO_AURA, player);

        return true;
    }

    static float DistanceTo(Transport* transport, uint32 mapId, Position const& pos)
    {
        if (transport->GetMapId() != mapId)
            return std::numeric_limits<float>::max();
        return transport->GetExactDist2d(&pos);
    }

    void EnsureCrew(Transport* transport, Voyage& voyage)
    {
        for (size_t i = 0; i < voyage.CrewGuids.size(); ++i)
        {
            if (voyage.BuddOverboard && _crew[i].Entry == NPC_BUDD)
                continue;

            if (Creature* member = ObjectAccessor::GetCreature(*transport, voyage.CrewGuids[i]))
                if (member->IsInWorld() && member->GetTransport() == transport)
                    continue;

            Position const& offset = _crew[i].Entry == NPC_BUDD && voyage.BuddPosition ? *voyage.BuddPosition : _crew[i].Offset;
            if (TempSummon* summon = transport->SummonPassenger(_crew[i].Entry, offset, TEMPSUMMON_MANUAL_DESPAWN))
            {
                // Both factions can reach the same wreck at once.
                summon->SetReactState(REACT_PASSIVE);
                voyage.CrewGuids[i] = summon->GetGUID();
            }
        }
    }

    Creature* GetCrewMember(Transport* transport, Voyage const& voyage, uint32 entry) const
    {
        for (size_t i = 0; i < voyage.CrewGuids.size(); ++i)
            if (_crew[i].Entry == entry)
                if (Creature* member = ObjectAccessor::GetCreature(*transport, voyage.CrewGuids[i]))
                    if (member->IsInWorld() && member->GetTransport() == transport)
                        return member;
        return nullptr;
    }

    // Crew spawns can be reloaded mid-crossing. Keep the dialogue clock on
    // the ship and resolve each speaker at the time their line is due.
    void UpdateVoyage(Transport* ship, Voyage& voyage, uint32 elapsed)
    {
        struct Line
        {
            uint32 Seconds;
            uint32 Entry;
            uint8 Text;
        };
        static Line const lines[] =
        {
            {  3, NPC_BUDD,         TEXT_BUDD_AHOY },
            { 13, NPC_BUDD,         TEXT_BUDD_SAILING },
            { 17, NPC_MACK_FEARSEN, TEXT_MACK_NEVERMIND },
            { 22, NPC_BUDD,         TEXT_BUDD_OUT_ON_A_BOAT },
            { 30, NPC_BUDD,         TEXT_BUDD_INTO_THE_WIND },
            { 42, NPC_BUDD,         TEXT_BUDD_SHINY },
            { 46, NPC_ADARRAH,      TEXT_ADARRAH_BUDD_NO },
            { 48, NPC_MACK_FEARSEN, TEXT_MACK_BUDD_REACT }
        };
        static Position const buddRun[] =
        {
            {  9.5f,  2.2f, 5.18f, 3.1f },
            { -9.5f,  2.8f, 5.48f, 0.0f },
            {  7.0f, -2.6f, 5.20f, 3.1f },
            { -6.0f, -8.8f, 5.20f, 4.7f }
        };

        voyage.Elapsed += elapsed;
        while (voyage.NextLine < std::size(lines) && voyage.Elapsed >= lines[voyage.NextLine].Seconds * IN_MILLISECONDS)
        {
            Line const& line = lines[voyage.NextLine++];
            if (line.Entry == NPC_BUDD && line.Text == TEXT_BUDD_SHINY)
                voyage.BuddOverboard = true;

            if (Creature* actor = GetCrewMember(ship, voyage, line.Entry))
            {
                sCreatureTextMgr->SendChat(actor, line.Text);
                if (line.Entry == NPC_BUDD)
                {
                    if (line.Text < std::size(buddRun))
                    {
                        voyage.BuddPosition = &buddRun[line.Text];
                        MoveOnDeck(actor, *voyage.BuddPosition, false);
                    }
                    else
                        actor->AI()->DoAction(ACTION_BUDD_JUMP);
                }
                else if (line.Entry == NPC_ADARRAH)
                    actor->HandleEmoteCommand(EMOTE_ONESHOT_CRY);
            }
        }

        if (voyage.NextLine == std::size(lines))
            voyage.Elapsed = 0;
    }


    // Keep the speech on the voyage so unloading a deck actor mid-speech
    // neither restarts nor cancels the remaining lines.
    void UpdateSpeech(Transport* transport, Voyage& voyage, uint32 elapsed)
    {
        if (voyage.SpeechTimer > elapsed)
        {
            voyage.SpeechTimer -= elapsed;
            return;
        }

        uint8 line = voyage.SpeechLine++;
        voyage.Party.Speech(transport, line);
        if (_questId == QUEST_CALL_OF_DUTY_A)
        {
            static uint32 const gaps[] = { 15, 5, 7, 8, 7, 7, 7, 7 };
            voyage.SpeechTimer = line < std::size(gaps) ? gaps[line] * IN_MILLISECONDS : 0;
        }
        else
        {
            voyage.SpeechTimer = TEXT_NAZGRIM_SPEECH_FIRST + line < TEXT_NAZGRIM_SPEECH_LAST ? 7 * IN_MILLISECONDS : 0;
        }
    }

    void OnWreckApproach(Transport* transport, Voyage const& voyage)
    {
        if (Creature* controller = GetCrewMember(transport, voyage, NPC_SHIP_CONTROLLER))
            controller->AI()->SetData(DATA_SHIP_EVENT, SHIP_EVENT_WRECK_APPROACH);

        for (WorldObject* passenger : transport->GetPassengers())
        {
            Player* player = passenger->ToPlayer();
            if (!player || GetIntroQuestId(player) != _questId)
                continue;

            if (player->GetQuestStatus(_questId) == QUEST_STATUS_INCOMPLETE)
                player->AreaExploredOrEventHappens(_questId);

            if (IsEligibleForGrab(player))
            {
                player->CastSpell(player, SPELL_SEE_SAMIR, true);
                player->CastSpell(player, SPELL_SEE_ADARRAH, true);
                bool alliance = player->GetTeam() == ALLIANCE;
                player->CastSpell(player, alliance ? SPELL_SEE_DROWNING_SOLDIERS : SPELL_SEE_DROWNING_WARRIORS, true);
                player->CastSpell(player, alliance ? SPELL_KELP_FOREST_QUEST_INVIS_1 : SPELL_IMMORTAL_COIL_QUEST_INVIS_1, true);
            }
        }
    }

    void OnWreckArrive(Transport* transport, Voyage& voyage)
    {
        bool anyEligible = false;
        for (WorldObject* passenger : transport->GetPassengers())
        {
            Player* player = passenger->ToPlayer();
            if (!player || GetIntroQuestId(player) != _questId || !IsEligibleForGrab(player))
                continue;

            anyEligible = true;
            // Personal grab chain: 69459 summons the player's tentacle at the
            // sniffed spot (spell_target_position); its AI runs the hand-off.
            player->CastSpell(player, SPELL_SUMMON_TENTACLE, true);
        }

        // Deck chaos is cosmetic and runs once per stop (not per player).
        if (anyEligible)
        {
            voyage.Party.Panic(transport);
            if (Creature* controller = GetCrewMember(transport, voyage, NPC_SHIP_CONTROLLER))
                controller->AI()->SetData(DATA_SHIP_EVENT, SHIP_EVENT_WRECK_CHAOS);
        }
    }

    uint32 _dockMapId;
    Position _dockPos;
    uint32 _questId;
    CrewSlot const* _crew;
    Voyage _home;
    Voyage _overseas;
};

class transport_vashjir_ship_a : public transport_vashjir_ship
{
public:
    transport_vashjir_ship_a() : transport_vashjir_ship("transport_vashjir_ship_a", 0, AllianceDockPos,
        QUEST_CALL_OF_DUTY_A, AllianceCrew, std::extent<decltype(AllianceCrew)>::value) { }
};

class transport_vashjir_ship_h : public transport_vashjir_ship
{
public:
    transport_vashjir_ship_h() : transport_vashjir_ship("transport_vashjir_ship_h", 1, HordeDockPos,
        QUEST_CALL_OF_DUTY_H, HordeCrew, std::extent<decltype(HordeCrew)>::value) { }
};

/*######
## npc_vashjir_ship_controller - 40559 "Ship to Vashj'ir Phase Caster Bunny"
## Runs the shipboard timelines.
######*/

struct npc_vashjir_ship_controller : public PassiveAI
{
    npc_vashjir_ship_controller(Creature* creature) : PassiveAI(creature), _mackLine(0), _shakeCount(0) { }

    void SetData(uint32 id, uint32 value) override
    {
        if (id != DATA_SHIP_EVENT)
            return;

        switch (value)
        {
            case SHIP_EVENT_DOCKED:
                _mackLine = 0;
                _events.ScheduleEvent(EVENT_MACK_BOARDING, 6s);
                break;
            case SHIP_EVENT_WRECK_APPROACH:
                if (Creature* adarrah = FindCrew(NPC_ADARRAH))
                    sCreatureTextMgr->SendChat(adarrah, TEXT_ADARRAH_SHIPWRECK);
                break;
            case SHIP_EVENT_WRECK_CHAOS:
                _shakeCount = 0;
                _overboardGuids.clear();
                _events.ScheduleEvent(EVENT_CHAOS_START, 1s);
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
                case EVENT_MACK_BOARDING:
                    if (Creature* mack = FindCrew(NPC_MACK_FEARSEN))
                    {
                        // The Horde boards in Kalimdor. Nazgrim may still be on the pier.
                        bool const horde = me->GetMapId() == 1;
                        sCreatureTextMgr->SendChat(mack, (horde ? TEXT_MACK_HORDE_BOARDING : TEXT_MACK_BOARDING_0) + _mackLine);
                    }
                    if (++_mackLine < 4)
                        _events.ScheduleEvent(EVENT_MACK_BOARDING, _mackLine == 2 ? 7s : 6s);
                    break;

                // ---- wreck-site deck chaos (cosmetic, once per stop) ----
                case EVENT_CHAOS_START:
                    if (Creature* mack = FindCrew(NPC_MACK_FEARSEN))
                        sCreatureTextMgr->SendChat(mack, TEXT_MACK_WHAT_THE);
                    me->SummonCreature(NPC_TENTACLE_SCENERY_1, SceneryTentacle1, TEMPSUMMON_TIMED_DESPAWN, 20s);
                    me->SummonCreature(NPC_TENTACLE_SCENERY_2, SceneryTentacle2, TEMPSUMMON_TIMED_DESPAWN, 20s);
                    SummonPads();
                    _events.ScheduleEvent(EVENT_CHAOS_GRABS_PIRATES, 2s);
                    _events.ScheduleEvent(EVENT_CHAOS_SHAKE, 3s);
                    _events.ScheduleEvent(EVENT_CHAOS_KNOCKBACK, 5s);
                    _events.ScheduleEvent(EVENT_CHAOS_SOLDIER_1, 6s);
                    _events.ScheduleEvent(EVENT_CHAOS_MACK_VOMIT, 8s);
                    _events.ScheduleEvent(EVENT_CHAOS_SAMIR, 9s);
                    _events.ScheduleEvent(EVENT_CHAOS_SOLDIER_2, 9s + 500ms);
                    _events.ScheduleEvent(EVENT_CHAOS_ADARRAH, 11s);
                    _events.ScheduleEvent(EVENT_CHAOS_SOLDIER_3, 12s);
                    _events.ScheduleEvent(EVENT_CHAOS_SOLDIER_4, 15s);
                    _events.ScheduleEvent(EVENT_CHAOS_CLEANUP, 25s);
                    break;
                case EVENT_CHAOS_GRABS_PIRATES:
                    SummonGrabTentacle(NPC_TENTACLE_GREMBUL, NPC_CAPTAIN_GREMBUL);
                    SummonGrabTentacle(NPC_TENTACLE_BELINDAH, NPC_BELINDAH);
                    break;
                case EVENT_CHAOS_SHAKE:
                    me->CastSpell(nullptr, SPELL_CAMERA_SHAKE_MED, true);
                    if (++_shakeCount < 3)
                        _events.ScheduleEvent(EVENT_CHAOS_SHAKE, 3s);
                    break;
                case EVENT_CHAOS_KNOCKBACK:
                    // No pacer bunny staged: the tentacle knocks Billy/Bannon around itself.
                    SummonGrabTentacle(NPC_TENTACLE_KNOCKBACK, NPC_BILLYCLUB_BILLY);
                    break;
                case EVENT_CHAOS_SOLDIER_1:
                    SoldierOverboard(NPC_STAGING_SOLDIER, 0, SPELL_RIDE_VEHICLE_SOLDIER_1);
                    break;
                case EVENT_CHAOS_MACK_VOMIT:
                    if (Creature* mack = FindCrew(NPC_MACK_FEARSEN))
                        mack->CastSpell(mack, SPELL_VOMIT, true);
                    break;
                case EVENT_CHAOS_SAMIR:
                    SummonGrabTentacle(NPC_TENTACLE_SAMIR, NPC_CAPTAIN_SAMIR);
                    break;
                case EVENT_CHAOS_SOLDIER_2:
                    SoldierOverboard(NPC_STAGING_RECRUIT, 0, SPELL_RIDE_VEHICLE_RECRUIT);
                    break;
                case EVENT_CHAOS_ADARRAH:
                    SummonGrabTentacle(NPC_TENTACLE_ADARRAH, NPC_ADARRAH);
                    break;
                case EVENT_CHAOS_SOLDIER_3:
                    SoldierOverboard(NPC_STAGING_SOLDIER, 1, SPELL_RIDE_VEHICLE_SOLDIER_2);
                    break;
                case EVENT_CHAOS_SOLDIER_4:
                    SoldierOverboard(NPC_STAGING_SOLDIER, 2, SPELL_RIDE_VEHICLE_SOLDIER_3);
                    SoldierOverboard(NPC_CAPTAIN_TAYLOR, 0, SPELL_RIDE_VEHICLE_SOLDIER_2);
                    break;
                case EVENT_CHAOS_CLEANUP:
                    for (ObjectGuid guid : _overboardGuids)
                        if (Creature* crew = ObjectAccessor::GetCreature(*me, guid))
                            crew->DespawnOrUnsummon();
                    _overboardGuids.clear();
                    break;
                default:
                    break;
            }
        }
    }

private:
    Creature* FindCrew(uint32 entry, uint8 index = 0) const
    {
        std::list<Creature*> list;
        me->GetCreatureListWithEntryInGrid(list, entry, 150.0f);
        list.remove_if([&](Creature* creature)
        {
            return creature->GetTransGUID() != me->GetTransGUID();
        });
        list.sort([](Creature* left, Creature* right) { return left->GetGUID() < right->GetGUID(); });
        for (Creature* creature : list)
            if (index-- == 0)
                return creature;
        return nullptr;
    }

    float GetShipOrientation() const
    {
        if (GameObject* ship = ObjectAccessor::GetGameObject(*me, me->GetTransGUID()))
            return ship->GetOrientation();
        return me->GetOrientation();
    }

    // Two splash pads in the water beside the ship for the jump-overboard gags.
    void SummonPads()
    {
        float o = GetShipOrientation();
        for (int8 side = -1; side <= 1; side += 2)
        {
            Position pos = { me->GetPositionX() + 18.0f * std::cos(o + float(M_PI) / 2.0f) * float(side),
                             me->GetPositionY() + 18.0f * std::sin(o + float(M_PI) / 2.0f) * float(side), 0.0f, 0.0f };
            me->SummonCreature(NPC_BUDDS_VEHICLE_BUNNY, pos, TEMPSUMMON_TIMED_DESPAWN, 60s);
        }
    }

    void SummonGrabTentacle(uint32 tentacleEntry, uint32 victimEntry)
    {
        Creature* victim = FindCrew(victimEntry);
        if (!victim)
            return; // Horde ship / victim already gone

        float o = GetShipOrientation();
        Position pos = { victim->GetPositionX() + 6.0f * std::cos(o + float(M_PI) / 2.0f),
                         victim->GetPositionY() + 6.0f * std::sin(o + float(M_PI) / 2.0f),
                         victim->GetPositionZ() - 2.0f, victim->GetOrientation() };
        me->SummonCreature(tentacleEntry, pos, TEMPSUMMON_TIMED_DESPAWN, 20s);
    }

    void SoldierOverboard(uint32 entry, uint8 index, uint32 rideSpell)
    {
        if (Creature* crew = FindCrew(entry, index))
        {
            _overboardGuids.push_back(crew->GetGUID());
            crew->CastSpell(nullptr, rideSpell, true); // TargA=38 -> nearest 42202 pad (conditions)
        }
    }

    EventMap _events;
    uint8 _mackLine;
    uint8 _shakeCount;
    std::vector<ObjectGuid> _overboardGuids;
};

/*######
## npc_vashjir_budd - 39480
## Sailing lines are driven by the transport. This AI owns the
## jump-overboard gag (78739 ride onto a splash pad, then "lost at sea").
######*/

struct npc_vashjir_budd : public PassiveAI
{
    npc_vashjir_budd(Creature* creature) : PassiveAI(creature) { }

    void DoAction(int32 action) override
    {
        if (action != ACTION_BUDD_JUMP)
            return;

        TransportBase* ship = me->GetTransport();
        if (!ship)
            return;

        // Jump over the rail while the ship is moving. Detach at the water
        // so the splash and its rider are left behind.
        float x = -6.0f, y = -17.0f, z = 0.0f;
        ship->CalculatePassengerPosition(x, y, z);
        me->GetMotionMaster()->MoveJump({ x, y, 0.0f }, 11.0f, 12.0f, POINT_BUDD_SPLASH);
        me->DespawnOrUnsummon(12s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != POINT_BUDD_SPLASH)
            return;

        if (TransportBase* ship = me->GetTransport())
            ship->RemovePassenger(me);
        if (Creature* pad = me->SummonCreature(NPC_BUDDS_VEHICLE_BUNNY, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 12s))
            me->CastSpell(pad, SPELL_RIDE_VEHICLE_BUDD, true);
    }
};

/*######
## npc_vashjir_vehicle_pad - 42202 "Budd's Vehicle Bunny"
## Water-splash landing pad: splashes whenever someone lands on it.
######*/

struct npc_vashjir_vehicle_pad : public PassiveAI
{
    npc_vashjir_vehicle_pad(Creature* creature) : PassiveAI(creature) { }

    void PassengerBoarded(Unit* /*passenger*/, int8 /*seatId*/, bool apply) override
    {
        if (apply)
            me->CastSpell(me, SPELL_WATER_SPLASH, true);
    }
};

/*######
## npc_vashjir_grab_tentacle - 36826/36835/36846/39620/39652/39661/42208
## Cosmetic deck-chaos tentacles: emerge beside a victim, grab (force-cast the
## matching ride spell), submerge and drag the victim under.
######*/

struct npc_vashjir_grab_tentacle : public PassiveAI
{
    npc_vashjir_grab_tentacle(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_TENTACLE_GRAB, 2s);
        _events.ScheduleEvent(EVENT_TENTACLE_SUBMERGE, 8s);
        _events.ScheduleEvent(EVENT_TENTACLE_VANISH, 10s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TENTACLE_GRAB:
                    if (uint32 spellId = GetGrabSpell())
                        me->CastSpell(nullptr, spellId, true);
                    break;
                case EVENT_TENTACLE_SUBMERGE:
                    me->CastSpell(me, SPELL_SUBMERGE_VISUAL, true);
                    break;
                case EVENT_TENTACLE_VANISH:
                {
                    // Drag grabbed crew down with us.
                    if (Vehicle* kit = me->GetVehicleKit())
                    {
                        std::vector<Creature*> riders;
                        for (SeatMap::const_iterator itr = kit->Seats.begin(); itr != kit->Seats.end(); ++itr)
                            if (Unit* passenger = ObjectAccessor::GetUnit(*me, itr->second.Passenger.Guid))
                                if (Creature* creature = passenger->ToCreature())
                                    riders.push_back(creature);
                        for (Creature* rider : riders)
                        {
                            rider->ExitVehicle();
                            rider->DespawnOrUnsummon();
                        }
                    }
                    me->DespawnOrUnsummon();
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    uint32 GetGrabSpell() const
    {
        switch (me->GetEntry())
        {
            case NPC_TENTACLE_GREMBUL:   return SPELL_TENTACLE_VS_GREMBUL;
            case NPC_TENTACLE_BELINDAH:  return SPELL_TENTACLE_VS_BELINDAH;
            case NPC_TENTACLE_SAMIR:     return SPELL_TENTACLE_VS_SAMIR;
            case NPC_TENTACLE_ADARRAH:   return SPELL_TENTACLE_VS_ADARRAH;
            case NPC_TENTACLE_KNOCKBACK: return SPELL_TENTACLE_KNOCKBACK;
            default:                     return 0; // scenery tentacles just emerge/submerge
        }
    }

    EventMap _events;
};

/*######
## npc_vashjir_intro_tentacle - 36878 (vehicle 559), per-player grab
######*/

struct npc_vashjir_intro_tentacle : public PassiveAI
{
    npc_vashjir_intro_tentacle(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player)
        {
            me->DespawnOrUnsummon();
            return;
        }

        // A summon inherits its caster's transport. The grab takes place
        // at a fixed point in the sea, independent of the departing ship.
        if (TransportBase* ship = me->GetTransport())
            ship->RemovePassenger(me);

        _playerGUID = player->GetGUID();
        _events.ScheduleEvent(EVENT_INTRO_TENTACLE_ENTRY, 5s);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        // The player transfers from us onto the submerge bunny: sink away.
        if (!apply && passenger->GetGUID() == _playerGUID)
        {
            me->CastSpell(me, SPELL_SUBMERGE_VISUAL, true);
            me->DespawnOrUnsummon(3s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _playerGUID);
            if (!player)
            {
                me->DespawnOrUnsummon();
                return;
            }

            switch (eventId)
            {
                case EVENT_INTRO_TENTACLE_ENTRY:
                    me->CastSpell(me, SPELL_TENTACLE_ENTRY, true);
                    _events.ScheduleEvent(EVENT_INTRO_TENTACLE_RIDE, 2s);
                    break;
                case EVENT_INTRO_TENTACLE_RIDE:
                    if (!IsEligibleForGrab(player))
                    {
                        me->DespawnOrUnsummon();
                        return;
                    }
                    // Stop ship relocations before the vehicle takes control.
                    if (TransportBase* ship = player->GetTransport())
                        ship->RemovePassenger(player);
                    player->CastSpell(me, SPELL_PLAYER_RIDE_TENTACLE, true);
                    _events.ScheduleEvent(EVENT_INTRO_TENTACLE_HANDOFF, Milliseconds(2500));
                    break;
                case EVENT_INTRO_TENTACLE_HANDOFF:
                    if (player->GetVehicleBase() != me)
                    {
                        me->DespawnOrUnsummon();
                        return;
                    }
                    // Summons the 36901 submerge bunny (spell_target_position);
                    // its AI takes over the rest of the chain.
                    player->CastSpell(player, SPELL_SUMMON_SUBMERGE_BUNNY, true);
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

/*######
## npc_vashjir_submerge_bunny - 36901 (vehicle 561), per-player controller
## Owns the drag-down, the Erunak rescue scene and the wake-up teleport.
######*/

struct npc_vashjir_submerge_bunny : public PassiveAI
{
    npc_vashjir_submerge_bunny(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player)
        {
            me->DespawnOrUnsummon();
            return;
        }

        _playerGUID = player->GetGUID();
        me->SetDisableGravity(true);

        _events.ScheduleEvent(EVENT_BUNNY_RIDE, 2s);
        _events.ScheduleEvent(EVENT_BUNNY_VALIDATE, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _playerGUID);
            if (!player)
            {
                Cleanup();
                return;
            }

            switch (eventId)
            {
                case EVENT_BUNNY_VALIDATE:
                    // Player must be riding us until the finale ejects them.
                    if (player->GetVehicleBase() != me)
                    {
                        if (!_finished)
                        {
                            player->RemoveAurasDueToSpell(SPELL_SUBMERGE_BUNNY_PHASE);
                            player->RemoveAurasDueToSpell(SPELL_BUBBLE_SELF_INTRO);
                            Cleanup();
                            return;
                        }
                        break;
                    }
                    _events.ScheduleEvent(EVENT_BUNNY_VALIDATE, 5s);
                    break;
                case EVENT_BUNNY_RIDE:
                    if (!player->IsAlive())
                    {
                        Cleanup();
                        return;
                    }
                    // We were summoned while the player was still in phase 170;
                    // join the wreck phase so the ride stays visible to them.
                    PhasingHandler::AddPhase(me, PHASE_WRECK, true);
                    player->CastSpell(me, SPELL_RIDE_SUBMERGE_BUNNY, true);
                    // A261 MiscValueB 179 + stun; faction-neutral effects, used for both sides
                    // (no "Submerge Bunny Phase - Horde" spell exists in 4.3.4).
                    player->CastSpell(player, SPELL_SUBMERGE_BUNNY_PHASE, true);
                    player->RemoveAurasDueToSpell(SPELL_PHASE_1_INTRO_AURA);
                    _events.ScheduleEvent(EVENT_BUNNY_DESCEND, 4s);
                    break;
                case EVENT_BUNNY_DESCEND:
                    me->GetMotionMaster()->MoveSmoothPath(POINT_BUNNY_DESCENT, BunnyDescentPath,
                        std::extent<decltype(BunnyDescentPath)>::value, false, true);
                    _events.ScheduleEvent(EVENT_BUNNY_SEAT_2, 5s);
                    _events.ScheduleEvent(EVENT_BUNNY_SUMMON_SCENE, 14s);
                    break;
                case EVENT_BUNNY_SEAT_2:
                    player->CastSpell(me, SPELL_RIDE_SUBMERGE_BUNNY_SEAT2, true);
                    break;
                case EVENT_BUNNY_SUMMON_SCENE:
                    // Both summoned by the PLAYER so that Erunak's summoner-targeted
                    // casts (75746 etc.) resolve to the player; positions come from
                    // spell_target_position (shared wreck site for both factions).
                    player->CastSpell(player, SPELL_SUMMON_ERUNAK, true);
                    player->CastSpell(player, SPELL_SUMMON_NAGA_ASSAILANT, true);
                    _events.ScheduleEvent(EVENT_BUNNY_NAGA_MOVE, Milliseconds(1500));
                    _events.ScheduleEvent(EVENT_BUNNY_SEAT_3, 7s);
                    break;
                case EVENT_BUNNY_NAGA_MOVE:
                    if (Creature* naga = FindPlayerSummon(NPC_NAGA_ASSAILANT))
                    {
                        naga->SetDisableGravity(true);
                        naga->GetMotionMaster()->MovePoint(POINT_NAGA_SCENE, NagaScenePos, false);
                    }
                    break;
                case EVENT_BUNNY_SEAT_3:
                    player->CastSpell(me, SPELL_RIDE_SUBMERGE_BUNNY_SEAT3, true);
                    me->CastSpell(nullptr, SPELL_INTRO_DAZED, true); // TargA=92 -> our summoner
                    if (Creature* naga = FindPlayerSummon(NPC_NAGA_ASSAILANT))
                        naga->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
                    _events.ScheduleEvent(EVENT_BUNNY_LAVA_BOLT, 2s);
                    break;
                case EVENT_BUNNY_LAVA_BOLT:
                    if (Creature* erunak = FindPlayerSummon(NPC_ERUNAK_RESCUER))
                        if (Creature* naga = FindPlayerSummon(NPC_NAGA_ASSAILANT))
                            erunak->CastSpell(naga, SPELL_LAVA_BOLT, true);
                    _events.ScheduleEvent(EVENT_BUNNY_TALK_DEPTHS, Milliseconds(1500));
                    break;
                case EVENT_BUNNY_TALK_DEPTHS:
                    if (Creature* erunak = FindPlayerSummon(NPC_ERUNAK_RESCUER))
                        sCreatureTextMgr->SendChat(erunak, TEXT_ERUNAK_TO_THE_DEPTHS);
                    _events.ScheduleEvent(EVENT_BUNNY_NAGA_DIE, 1s);
                    break;
                case EVENT_BUNNY_NAGA_DIE:
                    if (Creature* naga = FindPlayerSummon(NPC_NAGA_ASSAILANT))
                    {
                        naga->CastSpell(naga, SPELL_SUMMON_NAGA_DEATH_BUNNY, true);
                        naga->CastSpell(naga, SPELL_SUICIDE_NO_LOG, true);
                    }
                    _events.ScheduleEvent(EVENT_BUNNY_TURTLE_PARTS, 1s);
                    break;
                case EVENT_BUNNY_TURTLE_PARTS:
                    if (Creature* debris = me->FindNearestCreature(NPC_NAGA_DEATH_BUNNY, 60.0f))
                    {
                        debris->CastSpell(debris, SPELL_TURTLE_PARTS_00, true);
                        debris->CastSpell(debris, SPELL_TURTLE_PARTS_01, true);
                        debris->CastSpell(debris, SPELL_TURTLE_PARTS_02, true);
                        debris->CastSpell(debris, SPELL_RED_RADIATION, true);
                    }
                    _events.ScheduleEvent(EVENT_BUNNY_BUBBLE, Milliseconds(1500));
                    break;
                case EVENT_BUNNY_BUBBLE:
                    if (Creature* erunak = FindPlayerSummon(NPC_ERUNAK_RESCUER))
                    {
                        erunak->CastSpell(nullptr, SPELL_BLOW_BUBBLE, true); // TargA=92 -> player
                        erunak->CastSpell(player, SPELL_INVISIBLE_CHANNEL_BEAM, true);
                    }
                    _events.ScheduleEvent(EVENT_BUNNY_HOLD_ON, Milliseconds(2500));
                    break;
                case EVENT_BUNNY_HOLD_ON:
                    if (Creature* erunak = FindPlayerSummon(NPC_ERUNAK_RESCUER))
                        sCreatureTextMgr->SendChat(erunak, TEXT_ERUNAK_HOLD_ON, player);
                    _events.ScheduleEvent(EVENT_BUNNY_BUBBLE_SELF, Milliseconds(500));
                    break;
                case EVENT_BUNNY_BUBBLE_SELF:
                    player->CastSpell(player, SPELL_BUBBLE_SELF_INTRO, true);
                    _events.ScheduleEvent(EVENT_BUNNY_BLACKOUT, 3s);
                    break;
                case EVENT_BUNNY_BLACKOUT:
                    me->CastSpell(nullptr, SPELL_BLACKOUT_TIMER, true); // TargA=92 -> player
                    _events.ScheduleEvent(EVENT_BUNNY_SCREEN_EFFECT, 3s);
                    break;
                case EVENT_BUNNY_SCREEN_EFFECT:
                    player->CastSpell(player, SPELL_DROWNED_SCREEN_EFFECT, true);
                    _events.ScheduleEvent(EVENT_BUNNY_FINALE, 3s);
                    break;
                case EVENT_BUNNY_FINALE:
                    _finished = true;
                    // Removes 69524 (phase 179 + stun) and 75751 on our summoner.
                    me->CastSpell(nullptr, SPELL_LEAVE_SUBMERGE_BUNNY, true);
                    player->ExitVehicle();
                    FinishIntroArrival(player);
                    if (Creature* erunak = FindPlayerSummon(NPC_ERUNAK_RESCUER))
                        erunak->DespawnOrUnsummon(3s);
                    if (Creature* naga = FindPlayerSummon(NPC_NAGA_ASSAILANT))
                        naga->DespawnOrUnsummon(3s);
                    me->DespawnOrUnsummon(2s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    // Finds the scene actor that THIS player summoned (multiple players may run
    // the event concurrently in the shared 179 phase).
    Creature* FindPlayerSummon(uint32 entry) const
    {
        std::list<Creature*> list;
        me->GetCreatureListWithEntryInGrid(list, entry, 120.0f);
        for (Creature* creature : list)
            if (TempSummon* summon = creature->ToTempSummon())
                if (summon->GetSummonerGUID() == _playerGUID)
                    return creature;
        return nullptr;
    }

    void Cleanup()
    {
        if (Creature* erunak = FindPlayerSummon(NPC_ERUNAK_RESCUER))
            erunak->DespawnOrUnsummon();
        if (Creature* naga = FindPlayerSummon(NPC_NAGA_ASSAILANT))
            naga->DespawnOrUnsummon();
        me->DespawnOrUnsummon();
    }

    EventMap _events;
    ObjectGuid _playerGUID;
    bool _finished = false;
};

} // namespace Vashjir::Intro

void AddSC_vashjir_intro()
{
    using namespace Vashjir::Intro;

    new player_vashjir_intro();
    RegisterGameObjectAI(go_earthshrine_vashjir);
    RegisterSpellScript(spell_waters_of_farseeing_timer);
    new transport_vashjir_ship_a();
    new transport_vashjir_ship_h();
    RegisterCreatureAI(npc_vashjir_ship_controller);
    RegisterCreatureAI(npc_vashjir_budd);
    RegisterCreatureAI(npc_vashjir_vehicle_pad);
    RegisterCreatureAI(npc_vashjir_grab_tentacle);
    RegisterCreatureAI(npc_vashjir_intro_tentacle);
    RegisterCreatureAI(npc_vashjir_submerge_bunny);
}
