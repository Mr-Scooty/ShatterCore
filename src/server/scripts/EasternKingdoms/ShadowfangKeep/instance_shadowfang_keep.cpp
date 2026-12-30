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
#include "shadowfang_keep.h"
#include "AreaBoundary.h"
#include "GameObject.h"
#include "Player.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Creature.h"
#include "EventMap.h"
#include "CreatureAI.h"

namespace ShadowfangKeep
{
ObjectData const creatureData[] =
{
    { BOSS_BARON_ASHBURY,               DATA_BARON_ASHBURY          },
    { BOSS_BARON_SILVERLAINE,           DATA_BARON_SILVERLAINE      },
    { BOSS_COMMANDER_SPRINGVALE,        DATA_COMMANDER_SPRINGVALE   },
    { BOSS_LORD_WALDEN,                 DATA_LORD_WALDEN            },
    { BOSS_LORD_GODFREY,                DATA_LORD_GODFREY           },
    { NPC_DEBUG_ANNOUNCER,              DATA_DEBUG_ANNOUNCER        },
    { 0,                                0                           } // END
};

ObjectData const gameobjectData[] =
{
    { GO_COURTYARD_DOOR,                DATA_COURTYARD_DOOR,        },
    { GO_SORCERERS_DOOR,                DATA_SORCERER_GATE,         },
    { GO_ARUGALS_LAIR,                  DATA_ARUGAL_DOOR,           },
    { 0,                                0                           } // END
};

DoorData const doorData[] =
{
    { GO_ARUGALS_LAIR,                   DATA_LORD_GODFREY,              DOOR_TYPE_ROOM    },
    { 0,                                 0,                              DOOR_TYPE_ROOM    } // END
};

BossBoundaryData const boundaries =
{
    { DATA_COMMANDER_SPRINGVALE,  new ParallelogramBoundary(Position(-222.75f, 2269.03f), Position(-217.60f, 2249.65f), Position(-267.47f, 2256.10f)) },
    { DATA_LORD_WALDEN,  new CircleBoundary(Position(-146.58f, 2173.037f), 17.0) },
};

enum SpawnGroups
{
    SPAWN_GROUP_ENTRANCE_ALLIANCE                       = 412, // Spawned by default when Baron Ashbury is not defeated for Alliance players
    SPAWN_GROUP_ENTRANCE_HORDE                          = 413, // Spawned by default when Baron Ashbury is not defeated for Horde players

    SPAWN_GROUP_DISEASE_CLOUDS_ENTRANCE                 = 414, // Spawned by default for Horde players
    SPAWN_GROUP_DISEASE_CLOUDS_BARON_ASHBURY            = 415, // Spawned for Horde players when Baron Ashbury has been defeated
    SPAWN_GROUP_DISEASE_CLOUDS_BARON_SILVERLAINE        = 416, // Spawned for Horde players when Baron Silverlaine has been defeated
    SPAWN_GROUP_DISEASE_CLOUDS_COMMANDER_SPRINGVALE     = 417, // Spawned for Horde players when Commander Springvale has been defeated
    SPAWN_GROUP_DISEASE_CLOUDS_LORD_WALDEN              = 418, // Spawned for Horde players when Lord Walden has been defeated

    SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_ALLIANCE       = 419, // Spawned for Alliance players when Lord Walden has been defeated
    SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_HORDE          = 420, // Spawned for Horde players when Lord Walden has been defeated

    SPAWN_GROUP_BARON_ASHBURY_TROUPS_ALLIANCE           = 421, // Spawned for Alliance players when Baron Ashbury has been defeated
    SPAWN_GROUP_BARON_ASHBURY_TROUPS_HORDE              = 422, // Spawned for Horde players when Baron Ashbury has been defeated

    SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_ALLIANCE       = 423, // Spawned for Alliance players when Baron Silverlaine has been defeated
    SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_HORDE          = 424, // Spawned for Horde players when Baron Silverlaine has been defeated

    SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_ALLIANCE    = 425, // Spawned for Alliance players when Commander Springvale has been defeated
    SPAWN_GROUP_OUTSIDE_TROUPS_ALLIANCE                 = 426, // Spawned for Alliance players when triggering an areatrigger after defeating Commander Springvale
    SPAWN_GROUP_LORD_WALDEN_TROUPS_ALLIANCE             = 427, // Spawned for Alliance players when Lord Walden has been defeated

    SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_HORDE       = 428, // Spawned for Horde players when Commander Springvale or Lord Walden has been defeated
    SPAWN_GROUP_COMMANDER_SPRINGVALE_BELMONT            = 429, // Spawned for Horde players when Commander Springvale has been defeated
    SPAWN_GROUP_LORD_WALDEN_BELMONT                     = 430, // Spawned for Horde players when Lord Walden has been defeated

    SPAWN_GROUP_LORD_GODFREY_IVAR_BLOODFANG             = 431, // Spawned for Alliance players when triggering an areatrigger near Lord Godfrey's room
    SPAWN_GROUP_LORD_GODFREY_BELMONT                    = 432  // Spawned for Horde players when triggering an areatrigger near Lord Godfrey's room
};

struct SpawnGroupInfo
{
    uint32 Boss;
    uint32 AllianceSpawnGroup;
    uint32 HordeSpawnGroup;
    uint32 DiseaseCloudsSpawnGroup;
};

// In route order. Killing a skipped boss later must not move the quest giver backwards.
SpawnGroupInfo const SpawnGroupsByBoss[] =
{
    { DATA_BARON_ASHBURY,        SPAWN_GROUP_BARON_ASHBURY_TROUPS_ALLIANCE,        SPAWN_GROUP_BARON_ASHBURY_TROUPS_HORDE,     SPAWN_GROUP_DISEASE_CLOUDS_BARON_ASHBURY        },
    { DATA_BARON_SILVERLAINE,    SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_ALLIANCE,    SPAWN_GROUP_BARON_SILVERLAINE_TROUPS_HORDE, SPAWN_GROUP_DISEASE_CLOUDS_BARON_SILVERLAINE    },
    { DATA_COMMANDER_SPRINGVALE, SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_ALLIANCE, SPAWN_GROUP_COMMANDER_SPRINGVALE_BELMONT,   SPAWN_GROUP_DISEASE_CLOUDS_COMMANDER_SPRINGVALE },
    { DATA_LORD_WALDEN,          SPAWN_GROUP_LORD_WALDEN_TROUPS_ALLIANCE,          SPAWN_GROUP_LORD_WALDEN_BELMONT,            SPAWN_GROUP_DISEASE_CLOUDS_LORD_WALDEN          }
};

class instance_shadowfang_keep : public InstanceMapScript
{
public:
    instance_shadowfang_keep() : InstanceMapScript(SKScriptName, 33) { }

    struct instance_shadowfang_keep_InstanceMapScript : public InstanceScript
    {
        instance_shadowfang_keep_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadDoorData(doorData);
            LoadBossBoundaries(boundaries);
            LoadObjectData(creatureData, gameobjectData);
        }

        void OnPlayerEnter(Player* player) override
        {
            if (_teamInInstance)
                return;

            _teamInInstance = instance->GetTeamIdInInstance() == TEAM_NEUTRAL ? player->GetTeam() : instance->GetTeamInInstance();
            UpdateFactionSpawns();
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_FORSAKEN_BLIGHTSPREADER:
                    creature->SetDisplayFromModel(0);
                    break;
                case NPC_HIGH_WARLORD_CROMUSH:
                    if (creature->ToTempSummon())
                        _cromushGUID = creature->GetGUID();
                    break;
                case NPC_PISTOL_BARRAGE_DUMMY:
                    if (Creature* godfrey = GetCreature(DATA_LORD_GODFREY))
                        if (godfrey->IsAIEnabled())
                            godfrey->AI()->JustSummoned(creature);
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            switch (go->GetEntry())
            {
                case GO_COURTYARD_DOOR:
                    if (GetBossState(DATA_BARON_ASHBURY) == DONE)
                        go->SetGoState(GO_STATE_ACTIVE);
                    break;
                case GO_SORCERERS_DOOR:
                    if (GetBossState(DATA_LORD_WALDEN) == DONE)
                        go->SetGoState(GO_STATE_ACTIVE);
                    break;
                case GO_ARUGALS_LAIR:
                    if (!_arugalDoorOpen && GetBossState(DATA_LORD_GODFREY) != DONE)
                        go->SetGoState(GO_STATE_READY);
                    break;
                default:
                    break;
            }
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            if (state == DONE && type <= DATA_LORD_GODFREY)
            {
                UpdateFactionSpawns();

                // The faction leaders open the doors during their dialogue. Also unlock
                // them if the movement or the timed action list was interrupted.
                if (type == DATA_BARON_ASHBURY)
                    events.ScheduleEvent(DATA_COURTYARD_DOOR, 60s);
                else if (type == DATA_LORD_WALDEN)
                    events.ScheduleEvent(DATA_SORCERER_GATE, 40s);
            }

            return true;
        }

        void Update(uint32 diff) override
        {
            events.Update(diff);
            while (uint32 door = events.ExecuteEvent())
                SetData(door, DONE);
        }

        void SetData(uint32 type, uint32 value) override
        {
            if (value != DONE)
                return;

            switch (type)
            {
                case DATA_OUTSIDE_TROUPS_SPAWN:
                    if (_activeGroup == SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_ALLIANCE)
                        SpawnGroup(SPAWN_GROUP_OUTSIDE_TROUPS_ALLIANCE);
                    break;
                case DATA_GODFREY_INTRO_SPAWN:
                    if (!_godfreyIntro && GetBossState(DATA_LORD_WALDEN) == DONE && GetBossState(DATA_LORD_GODFREY) != DONE)
                    {
                        _godfreyIntro = true;
                        UpdateFactionSpawns();
                        events.ScheduleEvent(DATA_ARUGAL_DOOR, 30s);
                    }
                    break;
                case DATA_COURTYARD_DOOR:
                case DATA_SORCERER_GATE:
                case DATA_ARUGAL_DOOR:
                    events.CancelEvent(type);
                    if (type == DATA_ARUGAL_DOOR)
                    {
                        _arugalDoorOpen = true;
                        if (GetBossState(DATA_LORD_GODFREY) == IN_PROGRESS)
                            break;
                    }
                    HandleGameObject(GetGuidData(type), true);
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            return type == DATA_TEAM_IN_INSTANCE ? _teamInInstance : 0;
        }

    private:
        void SpawnGroup(uint32 group)
        {
            if (!instance->IsSpawnGroupActive(group))
                instance->SpawnGroupSpawn(group);
        }

        void UpdateFactionSpawns()
        {
            if (!_teamInInstance)
                return;

            bool const alliance = _teamInInstance == ALLIANCE;
            uint32 nextGroup = alliance ? SPAWN_GROUP_ENTRANCE_ALLIANCE : SPAWN_GROUP_ENTRANCE_HORDE;

            if (!alliance)
                SpawnGroup(SPAWN_GROUP_DISEASE_CLOUDS_ENTRANCE);

            for (SpawnGroupInfo const& group : SpawnGroupsByBoss)
            {
                if (GetBossState(group.Boss) != DONE)
                    continue;

                nextGroup = alliance ? group.AllianceSpawnGroup : group.HordeSpawnGroup;
                if (!alliance)
                    SpawnGroup(group.DiseaseCloudsSpawnGroup);
            }

            if (GetBossState(DATA_LORD_WALDEN) == DONE)
                SpawnGroup(alliance ? SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_ALLIANCE : SPAWN_GROUP_LORD_GODFREY_DEAD_TROUPS_HORDE);

            if (_godfreyIntro || GetBossState(DATA_LORD_GODFREY) == DONE)
                nextGroup = alliance ? SPAWN_GROUP_LORD_GODFREY_IVAR_BLOODFANG : SPAWN_GROUP_LORD_GODFREY_BELMONT;

            if (_activeGroup == nextGroup)
                return;

            if (_activeGroup)
                instance->SpawnGroupDespawn(_activeGroup);
            if (_activeGroup == SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_ALLIANCE)
                instance->SpawnGroupDespawn(SPAWN_GROUP_OUTSIDE_TROUPS_ALLIANCE);

            if (!alliance)
            {
                // The first Cromush is summoned by Belmont. His later escort is
                // shared by the Springvale and Walden checkpoints.
                if (Creature* cromush = instance->GetCreature(_cromushGUID))
                    cromush->DespawnOrUnsummon();

                if (nextGroup == SPAWN_GROUP_COMMANDER_SPRINGVALE_BELMONT || nextGroup == SPAWN_GROUP_LORD_WALDEN_BELMONT)
                    SpawnGroup(SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_HORDE);
                else if (nextGroup == SPAWN_GROUP_LORD_GODFREY_BELMONT)
                    instance->SpawnGroupDespawn(SPAWN_GROUP_COMMANDER_SPRINGVALE_TROUPS_HORDE);
            }

            _activeGroup = nextGroup;
            SpawnGroup(_activeGroup);
        }

        EventMap events;
        uint32 _teamInInstance = 0;
        uint32 _activeGroup = 0;
        bool _godfreyIntro = false;
        bool _arugalDoorOpen = false;
        ObjectGuid _cromushGUID;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_shadowfang_keep_InstanceMapScript(map);
    }
};
}

void AddSC_instance_shadowfang_keep()
{
    using namespace ShadowfangKeep;
    new instance_shadowfang_keep();
}
