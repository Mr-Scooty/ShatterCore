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

#include "AreaBoundary.h"
#include "Creature.h"
#include "DBCEnums.h"
#include "GameObject.h"
#include "Group.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WorldSession.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "dragon_soul.h"

namespace DragonSoul
{
ObjectData const creatureData[] =
{
    { BOSS_MORCHOK,                         DATA_MORCHOK                            },
    { NPC_KOHCROM,                          DATA_KOHCROM                            },
    { BOSS_WARLORD_ZONOZZ,                  DATA_WARLORD_ZONOZZ                     },
    { BOSS_YORSAHJ,                         DATA_YORSAHJ_THE_UNSLEEPING             },
    { BOSS_HAGARA,                          DATA_HAGARA_THE_STORMBINDER             },
    { NPC_TRAVEL_TO_EYE_OF_ETERNITY,        DATA_TRAVEL_TO_EYE_OF_ETERNITY          },
    { BOSS_ULTRAXION,                       DATA_ULTRAXION                          },
    { NPC_ULTRAXION_GAUNTLET,               DATA_ULTRAXION_GAUNTLET_CONTROLLER      },
    { NPC_TRAVEL_TO_WYRMREST_SUMMIT,        DATA_TRAVEL_TO_WYRMREST_SUMMIT          },
    { NPC_THRALL_ULTRAXION,                 DATA_THRALL_ULTRAXION                   },
    { NPC_ALEXSTRASZA_ULTRAXION,            DATA_ALEXSTRASZA_ULTRAXION              },
    { NPC_YSERA_ULTRAXION,                  DATA_YSERA_ULTRAXION                    },
    { NPC_KALECGOS_ULTRAXION,               DATA_KALECGOS_ULTRAXION                 },
    { NPC_NOZDORMU_ULTRAXION,               DATA_NOZDORMU_ULTRAXION                 },
    { NPC_DEATHWING_ULTRAXION,              DATA_DEATHWING_ULTRAXION                },
    { BOSS_WARMASTER_BLACKHORN,             DATA_WARMASTER_BLACKHORN                },
    { NPC_GORIONA,                          DATA_GORIONA                            },
    { NPC_THE_SKYFIRE,                      DATA_THE_SKYFIRE                        },
    { NPC_GUNSHIP_PURSUIT_CONTROLLER,       DATA_GUNSHIP_PURSUIT_CONTROLLER         },
    { NPC_SKY_CAPTAIN_SWAYZE,               DATA_SKY_CAPTAIN_SWAYZE                 },
    { NPC_KAANU_REEVS,                      DATA_KAANU_REEVS                        },
    { NPC_TRAVEL_TO_SKYFIRE_DECK,           DATA_TRAVEL_TO_SKYFIRE_DECK             },
    { BOSS_SPINE_OF_DEATHWING,              DATA_SPINE_OF_DEATHWING                 },
    { NPC_TRAVEL_TO_MAELSTROM,              DATA_TRAVEL_TO_MAELSTROM                },
    { BOSS_MADNESS_OF_DEATHWING,            DATA_MADNESS_OF_DEATHWING               },
    { NPC_DEATHWING_MADNESS_OF_DEATHWING,   DATA_DEATHWING_MADNESS_OF_DEATHWING     },
    { NPC_THRALL_MADNESS_OF_DEATHWING,      DATA_THRALL_MADNESS_OF_DEATHWING        },
    { NPC_YSERA_MADNESS_OF_DEATHWING,       DATA_YSERA_MADNESS_OF_DEATHWING         },
    { NPC_ALEXSTRASZA_MADNESS_OF_DEATHWING, DATA_ALEXSTRASZA_MADNESS_OF_DEATHWING   },
    { NPC_NOZDORMU_MADNESS_OF_DEATHWING,    DATA_NOZDORMU_MADNESS_OF_DEATHWING      },
    { NPC_KALECGOS_MADNESS_OF_DEATHWING,    DATA_KALECGOS_MADNESS_OF_DEATHWING      },
    { NPC_TAIL_TENTACLE,                    DATA_TAIL_TENTACLE_MADNESS_OF_DEATHWING },
    { 0,                                    0                                       } // END
};

ObjectData const gameobjectData[] =
{
    { GO_DEATHWING_BACK_PLATE_1, DATA_SPINE_PLATE_1 },
    { GO_DEATHWING_BACK_PLATE_2, DATA_SPINE_PLATE_2 },
    { GO_DEATHWING_BACK_PLATE_3, DATA_SPINE_PLATE_3 },
    { 0,                         0                  } // END
};

DoorData const doorData[] =
{
    { 0, 0, DOOR_TYPE_ROOM } // END
};

BossBoundaryData const boundaries =
{
    { DATA_MORCHOK,                 new CircleBoundary(Position(-1981.03, -2409.30), 95.0) },
    { DATA_WARLORD_ZONOZZ,          new CircleBoundary(Position(-1765.00, -1915.00), 65.0) },
    { DATA_YORSAHJ_THE_UNSLEEPING,  new CircleBoundary(Position(-1765.65, -3034.35), 115.0) },
    { DATA_HAGARA_THE_STORMBINDER,  new CircleBoundary(Position(13587.29, 13611.83), 60.0) },
    { DATA_ULTRAXION,               new CircleBoundary(Position(-1786.00, -2393.00), 100.0) },
    { DATA_WARMASTER_BLACKHORN,     new CircleBoundary(Position(13444.90, -12133.30), 120.0) }
};

enum DSAchievementCriteria
{
    CRITERIA_DONT_STAND_SO_CLOSE_TO_ME = 18607,

    // Ping Pong Champion: the Void of the Unmaking bounced 10+ times before
    // detonating on the boss, on any single sphere during the kill attempt
    CRITERIA_PING_PONG_CHAMPION        = 18494,

    // Taste the Rainbow!
    CRITERIA_RAINBOW_BLACK_YELLOW      = 18495,
    CRITERIA_RAINBOW_RED_GREEN         = 18496,
    CRITERIA_RAINBOW_BLACK_BLUE        = 18497,
    CRITERIA_RAINBOW_PURPLE_YELLOW     = 18498,

    // Holding Hands: all conductors charged by one unbroken conduit chain
    CRITERIA_HOLDING_HANDS             = 18608,

    // Minutes to Midnight: no raid member hit by Hour of Twilight more than once
    CRITERIA_MINUTES_TO_MIDNIGHT       = 18391,

    // Deck Defender: no Twilight Barrage damaged the Skyfire
    CRITERIA_DECK_DEFENDER             = 18444,

    // Maybe He'll Get Dizzy...: force Deathwing to roll 4 times, then win
    CRITERIA_MAYBE_HELL_GET_DIZZY      = 18502
};

// Required encounters in progression raids. Heroic additionally checks kill difficulty.
// Zon'ozz and Yor'sahj may be done in either order.
constexpr uint32 SiegeOfWyrmrestTemple = 416;
constexpr uint32 FallOfDeathwing = 417;

uint32 const RequiredBossMask[EncounterCount] =
{
    /*DATA_MORCHOK*/                0,
    /*DATA_WARLORD_ZONOZZ*/         1 << DATA_MORCHOK,
    /*DATA_YORSAHJ_THE_UNSLEEPING*/ 1 << DATA_MORCHOK,
    /*DATA_HAGARA_THE_STORMBINDER*/ (1 << DATA_MORCHOK) | (1 << DATA_WARLORD_ZONOZZ) | (1 << DATA_YORSAHJ_THE_UNSLEEPING),
    /*DATA_ULTRAXION*/              (1 << DATA_MORCHOK) | (1 << DATA_WARLORD_ZONOZZ) | (1 << DATA_YORSAHJ_THE_UNSLEEPING) | (1 << DATA_HAGARA_THE_STORMBINDER),
    /*DATA_WARMASTER_BLACKHORN*/    (1 << DATA_MORCHOK) | (1 << DATA_WARLORD_ZONOZZ) | (1 << DATA_YORSAHJ_THE_UNSLEEPING) | (1 << DATA_HAGARA_THE_STORMBINDER) | (1 << DATA_ULTRAXION),
    /*DATA_SPINE_OF_DEATHWING*/     (1 << DATA_MORCHOK) | (1 << DATA_WARLORD_ZONOZZ) | (1 << DATA_YORSAHJ_THE_UNSLEEPING) | (1 << DATA_HAGARA_THE_STORMBINDER) | (1 << DATA_ULTRAXION) | (1 << DATA_WARMASTER_BLACKHORN),
    /*DATA_MADNESS_OF_DEATHWING*/   (1 << DATA_MORCHOK) | (1 << DATA_WARLORD_ZONOZZ) | (1 << DATA_YORSAHJ_THE_UNSLEEPING) | (1 << DATA_HAGARA_THE_STORMBINDER) | (1 << DATA_ULTRAXION) | (1 << DATA_WARMASTER_BLACKHORN) | (1 << DATA_SPINE_OF_DEATHWING)
};

// broadcast_text 57063/57064
char const* HeroicGateNotification = "You cannot begin this encounter on Heroic Difficulty unless all prior encounters have been defeated on Heroic Difficulty.";

// Boss creature entry per encounter data index, used for Raid Finder loot lockouts
uint32 GetBossEntryForData(uint32 bossId)
{
    switch (bossId)
    {
        case DATA_MORCHOK:
            return BOSS_MORCHOK;
        case DATA_WARLORD_ZONOZZ:
            return BOSS_WARLORD_ZONOZZ;
        case DATA_YORSAHJ_THE_UNSLEEPING:
            return BOSS_YORSAHJ;
        case DATA_HAGARA_THE_STORMBINDER:
            return BOSS_HAGARA;
        case DATA_ULTRAXION:
            return BOSS_ULTRAXION;
        case DATA_WARMASTER_BLACKHORN:
            return BOSS_WARMASTER_BLACKHORN;
        case DATA_SPINE_OF_DEATHWING:
            return BOSS_SPINE_OF_DEATHWING;
        case DATA_MADNESS_OF_DEATHWING:
            return BOSS_MADNESS_OF_DEATHWING;
        default:
            return 0;
    }
}

// Infinite-duration encounter auras that must never leak out of the fight
// (saved player auras survive relogs; see OnPlayerEnter)
uint32 const UltraxionPersistentAuras[] =
{
    106368, // Twilight Shift
    105554, // Heroic Will (extra action button grant)
    106108, // Heroic Will (button aura)
    105984, // Timeloop
    105896, // Gift of Life
    105900, // Essence of Dreams
    105903, // Source of Magic
    106498  // Looming Darkness
};

// Spine of Deathwing auras that must not leak out of an attempt
uint32 const SpinePersistentAuras[] =
{
    105479, // Searing Plasma (+ difficulty forks)
    109362,
    109363,
    109364,
    106005, // Degradation
    106199, // Blood Corruption: Death
    106200, // Blood Corruption: Earth
    106213  // Blood of Neltharion
};

// Madness of Deathwing auras that must not leak out of an attempt (kept in
// sync with EncounterPlayerAuras in boss_madness_of_deathwing.cpp)
uint32 const MadnessPersistentAuras[] =
{
    106730, 109603, 109604, 109605, // Tetanus
    105841, 109625, 109626, 109627, // Degenerative Bite
    106794, 110139, 110140, 110141, // Shrapnel (target marker)
    106444, 109631, 109632, 109633, // Impale
    106663, 106668, 106670, 106672, 106674, 106676, // Carrying Winds (landing dummies)
    108649, 108601                  // Corrupting Parasite + its bleed (heroic)
};

class instance_dragon_soul : public InstanceMapScript
{
public:
    instance_dragon_soul() : InstanceMapScript(DSScriptName, 967) { }

    struct instance_dragon_soul_InstanceMapScript : public InstanceScript
    {
        instance_dragon_soul_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadBossBoundaries(boundaries);
            LoadDoorData(doorData);
            LoadObjectData(creatureData, gameobjectData);
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            // Loading a saved instance must never re-award a defeated encounter.
            bool const raidKill = type < EncounterCount && state == DONE && GetBossState(type) == IN_PROGRESS
                && !IsLFR();
            if (!InstanceScript::SetBossState(type, state))
                return false;

            if (raidKill)
            {
                constexpr uint32 MoteOfDarkness = 614;
                constexpr uint32 EssenceOfCorruptedDeathwing = 615;
                for (MapReference const& ref : instance->GetPlayers())
                    if (Player* player = ref.GetSource())
                        if (!player->IsGameMaster())
                        {
                            player->ModifyCurrency(CURRENCY_TYPE_VALOR_POINTS, 100 * CURRENCY_PRECISION);
                            player->ModifyCurrency(type == DATA_MADNESS_OF_DEATHWING ? EssenceOfCorruptedDeathwing : MoteOfDarkness, 1);
                        }
            }

            if (type == DATA_MORCHOK && state == IN_PROGRESS)
                _morchokAchievementFailed = false;

            if (type == DATA_WARLORD_ZONOZZ && state == IN_PROGRESS)
                _zonozzPingPong = false;

            if (type == DATA_YORSAHJ_THE_UNSLEEPING && state == IN_PROGRESS)
                _yorsahjRainbowMask = 0;

            if (type == DATA_HAGARA_THE_STORMBINDER && state == IN_PROGRESS)
                _hagaraHoldingHands = false;

            if (type == DATA_ULTRAXION && state == IN_PROGRESS)
                _ultraxionAchievementFailed = false;

            if (type == DATA_WARMASTER_BLACKHORN && state == IN_PROGRESS)
                _blackhornShipHit = false;

            if (type == DATA_SPINE_OF_DEATHWING)
            {
                if (state == IN_PROGRESS)
                    _spineRollCount = 0;
                else
                    for (uint32 spellId : SpinePersistentAuras)
                        DoRemoveAurasDueToSpellOnPlayers(spellId);
            }

            if (state == DONE)
                for (ObjectGuid guid : _travel)
                    if (Creature* travel = instance->GetCreature(guid))
                        UpdateTravel(travel);

            // Heroic progression gate bookkeeping
            if (state == DONE && type < EncounterCount && instance->IsHeroic())
            {
                _heroicKillMask |= 1 << type;
                SaveToDB();
            }

            if (state == DONE && IsLFR())
                if (uint32 bossEntry = GetBossEntryForData(type))
                    RegisterLFRLootLockouts(type, bossEntry);

            return true;
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == DATA_MORCHOK_ACHIEVEMENT_FAILED)
                _morchokAchievementFailed = true;
            else if (type == DATA_ZONOZZ_PING_PONG)
                _zonozzPingPong = true;
            else if (type == DATA_YORSAHJ_TASTE_THE_RAINBOW)
                _yorsahjRainbowMask |= data;
            else if (type == DATA_HAGARA_HOLDING_HANDS)
                _hagaraHoldingHands = true;
            else if (type == DATA_HAGARA_INTRO_DONE)
            {
                _hagaraIntroDone = data != 0;
                SaveToDB();
            }
            else if (type == DATA_ULTRAXION_ACHIEVEMENT_FAILED)
                _ultraxionAchievementFailed = true;
            else if (type == DATA_ULTRAXION_GAUNTLET_DONE)
            {
                _ultraxionGauntletDone = data != 0;
                SaveToDB();
            }
            else if (type == DATA_BLACKHORN_ACHIEVEMENT_FAILED)
                _blackhornShipHit = true;
            else if (type == DATA_SPINE_ROLL_OCCURRED && _spineRollCount < 4)
            {
                // The achievement requires left, right, left, right.
                uint32 expected = (_spineRollCount % 2) + 1;
                _spineRollCount = data == expected ? _spineRollCount + 1 : uint32(data == 1);
            }
            else if (type == DATA_ASPECTS_DISABLED && data && !_aspectsDisabled
                && !IsLFR() && !IsEncounterInProgress())
            {
                _aspectsDisabled = true;
                RemovePowerOfTheAspects();
                SaveToDB();
            }
        }

        uint32 GetData(uint32 type) const override
        {
            if (type == DATA_ASPECTS_DISABLED)
                return _aspectsDisabled;
            if (type == DATA_IS_LFR)
                return IsLFR() ? 1 : 0;
            if (type == DATA_HAGARA_INTRO_DONE)
                return _hagaraIntroDone ? 1 : 0;
            if (type == DATA_ULTRAXION_GAUNTLET_DONE)
                return _ultraxionGauntletDone ? 1 : 0;
            if (type == DATA_BLACKHORN_ACHIEVEMENT_FAILED)
                return _blackhornShipHit ? 1 : 0;
            return 0;
        }

        void UpdateTravel(Creature* travel) const
        {
            // The second wing starts on the summit. Keep the summit portal
            // available after a release, but do not open the other wing.
            if (IsLFR() && _raidFinderWing && travel->GetEntry() == NPC_TRAVEL_TO_WYRMREST_SUMMIT)
            {
                travel->SetVisible(_raidFinderWing == FallOfDeathwing);
                return;
            }

            switch (travel->GetEntry())
            {
                case NPC_EIENDORMI:
                case NPC_VALEERA:
                    travel->SetVisible(GetBossState(DATA_MORCHOK) == DONE);
                    break;
                case NPC_TRAVEL_TO_WYRMREST_TEMPLE:
                    travel->SetVisible(GetBossState(travel->GetPositionY() > -2400.0f ? DATA_WARLORD_ZONOZZ : DATA_YORSAHJ_THE_UNSLEEPING) == DONE);
                    break;
                case NPC_TRAVEL_TO_EYE_OF_ETERNITY:
                    travel->SetVisible(GetBossState(DATA_WARLORD_ZONOZZ) == DONE && GetBossState(DATA_YORSAHJ_THE_UNSLEEPING) == DONE);
                    break;
                case NPC_TRAVEL_TO_WYRMREST_SUMMIT:
                    travel->SetVisible(GetBossState(DATA_HAGARA_THE_STORMBINDER) == DONE);
                    break;
                case NPC_TRAVEL_TO_SKYFIRE_DECK:
                    travel->SetVisible(GetBossState(DATA_WARMASTER_BLACKHORN) == DONE);
                    break;
                case NPC_TRAVEL_TO_MAELSTROM:
                    travel->SetVisible(GetBossState(DATA_SPINE_OF_DEATHWING) == DONE);
                    break;
            }
        }

        void OnCreatureRemove(Creature* creature) override
        {
            _affectedByAspects.erase(creature->GetGUID());
            _travel.erase(creature->GetGUID());
            InstanceScript::OnCreatureRemove(creature);
        }

        bool CheckRequiredBosses(uint32 bossId, Player const* player = nullptr) const override
        {
            if (bossId >= EncounterCount || !CheckHeroicGate(bossId, player))
                return false;

            uint32 firstBoss = DATA_MORCHOK;
            if (IsLFR())
            {
                if (!_raidFinderWing)
                    return true; // Manual test instance with no queue ticket.
                if ((_raidFinderWing == FallOfDeathwing) != (bossId >= DATA_ULTRAXION))
                    return false;

                // Keep the other wing untouched. Faking DONE would grant
                // loot locks, expose portals and pollute encounter progress.
                if (_raidFinderWing == FallOfDeathwing)
                    firstBoss = DATA_ULTRAXION;
            }

            for (uint32 i = firstBoss; i < bossId; ++i)
                if ((RequiredBossMask[bossId] & (1u << i)) && GetBossState(i) != DONE)
                    return false;

            return true;
        }

        // Only the two Deathwing encounters require an all-heroic save.
        // The first six still follow the ordinary wing prerequisites.
        bool CheckHeroicGate(uint32 bossId, Player const* player = nullptr) const
        {
            if (!instance->IsHeroic() || (bossId != DATA_SPINE_OF_DEATHWING && bossId != DATA_MADNESS_OF_DEATHWING))
                return true;

            uint32 required = RequiredBossMask[bossId];
            if ((_heroicKillMask & required) == required)
                return true;

            if (player && player->GetSession())
                player->GetSession()->SendNotification("%s", HeroicGateNotification);

            return false;
        }

        bool CheckAchievementCriteriaMeet(uint32 criteriaId, Player const* /*source*/, Unit const* /*target*/, uint32 /*miscvalue1*/) override
        {
            switch (criteriaId)
            {
                case CRITERIA_DONT_STAND_SO_CLOSE_TO_ME:
                    return !IsLFR() && !_morchokAchievementFailed;
                case CRITERIA_PING_PONG_CHAMPION:
                    return !IsLFR() && _zonozzPingPong;
                // Glory criteria are not earnable through the Raid Finder
                case CRITERIA_RAINBOW_BLACK_YELLOW:
                    return !IsLFR() && (_yorsahjRainbowMask & RAINBOW_BIT_BLACK_YELLOW) != 0;
                case CRITERIA_RAINBOW_RED_GREEN:
                    return !IsLFR() && (_yorsahjRainbowMask & RAINBOW_BIT_RED_GREEN) != 0;
                case CRITERIA_RAINBOW_BLACK_BLUE:
                    return !IsLFR() && (_yorsahjRainbowMask & RAINBOW_BIT_BLACK_BLUE) != 0;
                case CRITERIA_RAINBOW_PURPLE_YELLOW:
                    return !IsLFR() && (_yorsahjRainbowMask & RAINBOW_BIT_PURPLE_YELLOW) != 0;
                case CRITERIA_HOLDING_HANDS:
                    return !IsLFR() && _hagaraHoldingHands;
                // "on Normal or Heroic Difficulty" per the achievement text
                case CRITERIA_MINUTES_TO_MIDNIGHT:
                    return !IsLFR() && !_ultraxionAchievementFailed;
                case CRITERIA_DECK_DEFENDER:
                    return !IsLFR() && !_blackhornShipHit;
                case CRITERIA_MAYBE_HELL_GET_DIZZY:
                    return !IsLFR() && _spineRollCount >= 4;
                default:
                    break;
            }

            return false;
        }

        // Raid Finder: players who already looted this boss this week are
        // excluded from item rolls. Eligibility is snapshotted at the kill,
        // before the fresh lockouts are recorded.
        void RegisterLFRLootLockouts(uint32 bossId, uint32 bossEntry)
        {
            GuidSet& eligible = _lfrLootEligible[bossId];
            eligible.clear();

            for (MapReference const& ref : instance->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (!player || player->IsGameMaster())
                    continue;

                if (!player->HasLFRLootLockout(bossEntry))
                    eligible.insert(player->GetGUID());

                player->AddLFRLootLockout(bossEntry);
            }
        }

        bool IsEligibleForLootRoll(Player const* player, WorldObject const* lootSource) const override
        {
            if (!IsLFR())
                return true;

            uint32 bossId = EncounterCount;

            // Spine and Madness award loot from cache gameobjects
            if (GameObject const* go = lootSource->ToGameObject())
            {
                switch (go->GetEntry())
                {
                    case GO_LESSER_CACHE_OF_THE_ASPECTS:
                    case GO_GREATER_CACHE_OF_THE_ASPECTS:
                        bossId = DATA_SPINE_OF_DEATHWING;
                        break;
                    case GO_ELEMENTIUM_FRAGMENT_10_NORMAL:
                    case GO_ELEMENTIUM_FRAGMENT_25_NORMAL:
                    case GO_ELEMENTIUM_FRAGMENT_25_LFR:
                    case GO_ELEMENTIUM_FRAGMENT_10_HEROIC:
                    case GO_ELEMENTIUM_FRAGMENT_25_HEROIC:
                        bossId = DATA_MADNESS_OF_DEATHWING;
                        break;
                    default:
                        break;
                }
            }
            else if (Creature const* creature = lootSource->ToCreature())
            {
                for (bossId = 0; bossId < EncounterCount; ++bossId)
                    if (GetBossEntryForData(bossId) == creature->GetEntry())
                        break;
            }

            if (bossId >= EncounterCount)
                return true;

            auto itr = _lfrLootEligible.find(bossId);
            if (itr == _lfrLootEligible.end())
                return !player->HasLFRLootLockout(GetBossEntryForData(bossId));

            return itr->second.find(player->GetGUID()) != itr->second.end();
        }

        void WriteSaveDataMore(std::ostringstream& data) override
        {
            data << uint32(IsLFR() ? 1 : 0) << ' ' << uint32(_hagaraIntroDone ? 1 : 0) << ' ' << uint32(_ultraxionGauntletDone ? 1 : 0) << ' ' << _heroicKillMask << ' ' << uint32(_aspectsDisabled) << ' ' << _raidFinderWing;
        }

        void ReadSaveDataMore(std::istringstream& data) override
        {
            uint32 isLfr = 0;
            data >> isLfr;
            SetLFR(isLfr != 0);

            // absent in old save strings - stream failure leaves the default
            uint32 hagaraIntroDone = 0;
            data >> hagaraIntroDone;
            _hagaraIntroDone = hagaraIntroDone != 0;

            uint32 ultraxionGauntletDone = 0;
            data >> ultraxionGauntletDone;
            _ultraxionGauntletDone = ultraxionGauntletDone != 0;

            uint32 heroicKillMask = 0;
            data >> heroicKillMask;
            _heroicKillMask = heroicKillMask;
            uint32 disabled = 0;
            if (data >> disabled)
                _aspectsDisabled = disabled != 0;
            uint32 wing = 0;
            if (IsLFR() && data >> wing && (wing == SiegeOfWyrmrestTemple || wing == FallOfDeathwing))
                _raidFinderWing = wing;
        }

        void RemovePowerOfTheAspects()
        {
            for (ObjectGuid guid : _affectedByAspects)
                if (Creature* creature = instance->GetCreature(guid))
                {
                    creature->RemoveAurasDueToSpell(SpellPowerOfTheAspects);
                    creature->RemoveAurasDueToSpell(SpellPresenceOfTheDragonSoul);
                }
            _affectedByAspects.clear();
        }

        void ApplyPowerOfTheAspects(Creature* creature)
        {
            // Hostile raid creatures only. The friendly Skyfire, the Aspects,
            // player summons and travel vehicles must keep their own stats.
            if (IsLFR() || _aspectsDisabled || !creature->IsAlive()
                || (creature->GetFaction() != 14 && creature->GetFaction() != 16)
                || creature->IsControlledByPlayer() || creature->IsPet() || creature->IsTotem()
                || creature->IsTrigger() || creature->HasAura(SpellPresenceOfTheDragonSoul))
                return;

            // 109253 carries the client tooltip. The hidden stat aura has
            // different default amounts, so override both of its effects.
            creature->SetStatFlatModifier(UNIT_MOD_HEALTH, BASE_VALUE, float(creature->GetMaxHealth()));
            creature->CastSpell(creature, SpellPresenceOfTheDragonSoul,
                CastSpellExtraArgs(true).AddSpellBP0(-15).AddSpellMod(SPELLVALUE_BASE_POINT1, -15));
            creature->CastSpell(creature, SpellPowerOfTheAspects, true);
            _affectedByAspects.insert(creature->GetGUID());
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);
            ApplyPowerOfTheAspects(creature);

            // Raid Finder bosses use the LFR loot rows (LootMode 2). Must be
            // set at create time - loot is filled before JustDied fires.
            if (IsLFR() && (creature->GetEntry() == BOSS_MORCHOK || creature->GetEntry() == BOSS_WARLORD_ZONOZZ || creature->GetEntry() == BOSS_YORSAHJ || creature->GetEntry() == BOSS_HAGARA || creature->GetEntry() == BOSS_ULTRAXION || creature->GetEntry() == BOSS_WARMASTER_BLACKHORN))
                creature->SetLootMode(LOOT_MODE_HARD_MODE_1);

            switch (creature->GetEntry())
            {
                case NPC_EIENDORMI:
                case NPC_VALEERA:
                case NPC_TRAVEL_TO_WYRMREST_TEMPLE:
                case NPC_TRAVEL_TO_EYE_OF_ETERNITY:
                case NPC_TRAVEL_TO_WYRMREST_SUMMIT:
                case NPC_TRAVEL_TO_SKYFIRE_DECK:
                case NPC_TRAVEL_TO_MAELSTROM:
                    // Several locations can have a portal to the same destination.
                    _travel.insert(creature->GetGUID());
                    UpdateTravel(creature);
                    break;
                case NPC_YSERA_MADNESS_OF_DEATHWING:
                case NPC_ALEXSTRASZA_MADNESS_OF_DEATHWING:
                case NPC_NOZDORMU_MADNESS_OF_DEATHWING:
                case NPC_KALECGOS_MADNESS_OF_DEATHWING:
                    creature->setActive(true); // Ugly as fuck but the boss area is just too big...
                    break;
                default:
                    break;
            }
        }

        void OnPlayerEnter(Player* player) override
        {
            if (GetBossState(DATA_MADNESS_OF_DEATHWING) == DONE)
                player->CastSpell(player, SPELL_CALM_MAELSTROM_SKYBOX);

            // Ultraxion's infinite encounter auras are saved with the player;
            // strip them from anyone entering outside an active attempt
            if (GetBossState(DATA_ULTRAXION) != IN_PROGRESS)
                for (uint32 spellId : UltraxionPersistentAuras)
                    player->RemoveAurasDueToSpell(spellId);

            // Blackhorn: relogging players must get the encounter frames back;
            // players logging into a stale flight arena get sent to the parked
            // ship (the arena is only populated during an attempt / after a kill)
            if (GetBossState(DATA_WARMASTER_BLACKHORN) == IN_PROGRESS)
            {
                if (Creature* skyfire = GetCreature(DATA_THE_SKYFIRE))
                    SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, skyfire, 2);
                if (Creature* blackhorn = GetCreature(DATA_WARMASTER_BLACKHORN))
                    if (blackhorn->IsAlive() && blackhorn->IsInCombat())
                        SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, blackhorn, 1);
                // Goriona only carries a frame while grounded (heroic landing);
                // her AI flips to REACT_AGGRESSIVE exactly then
                if (Creature* goriona = GetCreature(DATA_GORIONA))
                    if (goriona->IsAlive() && goriona->IsInCombat() && goriona->GetReactState() == REACT_AGGRESSIVE)
                        SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, goriona, 3);
            }
            else if (GetBossState(DATA_WARMASTER_BLACKHORN) != DONE
                && player->GetExactDist2d(SkyfireDeckCenterPos.GetPositionX(), SkyfireDeckCenterPos.GetPositionY()) < 200.0f)
                player->NearTeleportTo(SkyfireStagingPos);

            // Spine: strip encounter auras outside an active attempt; players
            // logging into a stale spine get sent back to the flight deck
            if (GetBossState(DATA_SPINE_OF_DEATHWING) != IN_PROGRESS)
            {
                for (uint32 spellId : SpinePersistentAuras)
                    player->RemoveAurasDueToSpell(spellId);

                if (player->GetExactDist2d(SpineOfDeathwingLandingPos.GetPositionX(), SpineOfDeathwingLandingPos.GetPositionY()) < 200.0f)
                    player->NearTeleportTo(SkyfireDeckLandingPos);
            }

            // Madness: strip encounter auras outside an active attempt;
            // players relogging mid-fight get their encounter frames back
            if (GetBossState(DATA_MADNESS_OF_DEATHWING) != IN_PROGRESS)
            {
                for (uint32 spellId : MadnessPersistentAuras)
                    player->RemoveAurasDueToSpell(spellId);
            }
            else
            {
                if (Creature* deathwing = GetCreature(DATA_MADNESS_OF_DEATHWING))
                {
                    // Phase one: the body owns the frame; phase two flags it
                    // unselectable and hands the frame to the head
                    if (deathwing->IsAlive() && !deathwing->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
                        SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, deathwing, 1);

                    if (deathwing->IsAIEnabled())
                    {
                        if (Creature* limb = ObjectAccessor::GetCreature(*deathwing, deathwing->AI()->GetGUID(DATA_MADNESS_CURRENT_LIMB_GUID)))
                            if (limb->IsAlive())
                                SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, limb, 2);

                        if (Creature* corruption = ObjectAccessor::GetCreature(*deathwing, deathwing->AI()->GetGUID(DATA_MADNESS_LIVE_CORRUPTION_GUID)))
                            SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, corruption, 1);
                    }
                }

                if (Creature* head = GetCreature(DATA_DEATHWING_MADNESS_OF_DEATHWING))
                    if (head->IsAlive() && !head->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
                        SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, head, 1);
            }

            // Raid Finder: groups formed by the Raid Finder queue flag the
            // instance automatically on first entry (25 normal mode only)
            if (!_raidFinderWing && instance->GetDifficulty() == RAID_DIFFICULTY_25MAN_NORMAL)
            {
                if (Group const* group = player->GetGroup())
                {
                    if (group->isLFRGroup() && sLFGMgr->inLfgDungeonMap(group->GetGUID(), instance->GetId(), instance->GetDifficulty()))
                    {
                        uint32 wing = sLFGMgr->GetDungeon(group->GetGUID());
                        if (wing != SiegeOfWyrmrestTemple && wing != FallOfDeathwing)
                            return;

                        _raidFinderWing = wing;
                        SetLFR(true);
                        RemovePowerOfTheAspects();
                        for (ObjectGuid guid : _travel)
                            if (Creature* travel = instance->GetCreature(guid))
                                UpdateTravel(travel);

                        // The map and its bosses can be loaded before the first
                        // queued player establishes that this is an LFR run.
                        for (uint32 bossId : { DATA_MORCHOK, DATA_WARLORD_ZONOZZ, DATA_YORSAHJ_THE_UNSLEEPING,
                            DATA_HAGARA_THE_STORMBINDER, DATA_ULTRAXION, DATA_WARMASTER_BLACKHORN })
                            if (Creature* boss = GetCreature(bossId))
                                boss->SetLootMode(LOOT_MODE_HARD_MODE_1);

                        SaveToDB();
                    }
                }
            }
        }

    private:
        uint32 _raidFinderWing = 0;
        bool _aspectsDisabled = false;
        GuidSet _affectedByAspects;
        GuidSet _travel;
        bool _morchokAchievementFailed = false;
        bool _zonozzPingPong = false;
        uint32 _yorsahjRainbowMask = 0;
        bool _hagaraHoldingHands = false;
        bool _hagaraIntroDone = false;
        bool _ultraxionAchievementFailed = false;
        bool _ultraxionGauntletDone = false;
        bool _blackhornShipHit = false;
        uint32 _spineRollCount = 0;
        uint32 _heroicKillMask = 0;
        std::unordered_map<uint32, GuidSet> _lfrLootEligible;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_dragon_soul_InstanceMapScript(map);
    }
};

namespace
{
    // Leave the temple through the side doors, cross the rim of the Maw
    // and take the passenger down to the clear edge of the encounter floor.
    Position const PathToShuma[] =
    {
        { -1787.0f, -2455.0f, 55.0f }, { -1785.0f, -2510.0f, 95.0f },
        { -1780.0f, -2720.0f, 172.0f }, { -1773.0f, -2960.0f, 177.0f },
        { -1771.21f, -3039.36f, 155.61f }, { -1766.0f, -3040.0f, 60.0f },
        { -1765.0f, -3035.0f, -110.0f }, { -1765.0f, -3010.0f, -156.0f },
        { -1765.0f, -2964.0f, -178.0f }
    };
    Position const PathToGorath[] =
    {
        { -1787.0f, -2330.0f, 55.0f }, { -1785.0f, -2270.0f, 95.0f },
        { -1775.0f, -2090.0f, 165.0f }, { -1765.0f, -1980.0f, 164.0f },
        { -1758.8f, -1919.16f, 130.4f }, { -1762.0f, -1917.0f, 55.0f },
        { -1765.0f, -1917.0f, -145.0f }, { -1774.0f, -1937.0f, -205.0f },
        { -1785.0f, -1977.0f, -222.0f }
    };
}

struct npc_ds_lord_afrasastrasz : public ScriptedAI
{
    explicit npc_ds_lord_afrasastrasz(Creature* creature) : ScriptedAI(creature) { }

    bool CanDecline(Player const* player) const
    {
        InstanceScript* instance = me->GetInstanceScript();
        Group const* group = player->GetGroup();
        return !instance->IsLFR() && !instance->GetData(DATA_ASPECTS_DISABLED)
            && !instance->IsEncounterInProgress() && !player->IsInCombat()
            && (!group || group->IsLeader(player->GetGUID()));
    }

    bool GossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 13411);
        if (me->IsQuestGiver())
            player->PrepareQuestMenu(me->GetGUID());
        if (CanDecline(player))
            AddGossipItemFor(player, 13411, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, 19058, me);
        return true;
    }

    bool GossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        uint32 action = GetGossipActionFor(player, gossipListId);
        ClearGossipMenuFor(player);
        if (!CanDecline(player))
            CloseGossipMenuFor(player);
        else if (menuId == 13411 && action == GOSSIP_ACTION_INFO_DEF)
        {
            InitGossipMenuFor(player, 13357);
            AddGossipItemFor(player, 13357, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
            SendGossipMenuFor(player, 18953, me);
        }
        else if (menuId == 13357 && action == GOSSIP_ACTION_INFO_DEF + 1)
        {
            me->GetInstanceScript()->SetData(DATA_ASPECTS_DISABLED, 1);
            SendGossipMenuFor(player, 18954, me);
        }
        return true;
    }
};

// The ride is individual. A full raid can use the same stationary drake.
struct npc_ds_wyrmrest_drake : public ScriptedAI
{
    explicit npc_ds_wyrmrest_drake(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        if (!result || !me->IsVisible() || !clicker->IsPlayer() || !clicker->IsAlive()
            || clicker->IsInCombat() || clicker->GetVehicle() || me->GetInstanceScript()->IsEncounterInProgress())
        {
            result = false;
            return;
        }

        uint32 entry = me->GetEntry() == NPC_EIENDORMI ? NPC_TIME_WARDEN : NPC_DREAM_WARDEN;
        clicker->SummonCreature(entry, *clicker, TEMPSUMMON_TIMED_DESPAWN, 35s);
    }
};

struct npc_ds_transport_drake : public ScriptedAI
{
    explicit npc_ds_transport_drake(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (!summoner || !summoner->IsPlayer() || !me->GetVehicleKit() || summoner->GetVehicle()
            || summoner->IsInCombat() || me->GetInstanceScript()->GetBossState(DATA_MORCHOK) != DONE)
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        summoner->CastSpell(me, 108582, true); // Ride Drake
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (!apply)
        {
            if (Player* player = passenger->ToPlayer())
                player->SetFallInformation(0, me->GetPositionZ());
            me->DespawnOrUnsummon(1s);
            return;
        }

        if (me->GetEntry() == NPC_TIME_WARDEN)
            me->GetMotionMaster()->MoveSmoothPath(1, PathToShuma, std::size(PathToShuma), false, true, 52.0f);
        else
            me->GetMotionMaster()->MoveSmoothPath(1, PathToGorath, std::size(PathToGorath), false, true, 52.0f);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == 1)
            me->GetVehicleKit()->RemoveAllPassengers();
    }
};
}

void AddSC_instance_dragon_soul()
{
    using namespace DragonSoul;
    new instance_dragon_soul();
    RegisterDragonSoulCreatureAI(npc_ds_transport_drake);
    RegisterDragonSoulCreatureAI(npc_ds_wyrmrest_drake);
    RegisterDragonSoulCreatureAI(npc_ds_lord_afrasastrasz);
}
