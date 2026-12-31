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
#include "GameObject.h"
#include "GameTime.h"
#include "Player.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ScriptedCreature.h"
#include "MotionMaster.h"
#include "zulaman.h"

namespace ZulAman
{
ObjectData const creatureData[] =
{
    { BOSS_AKILZON,                     DATA_ALKILZON                   },
    { BOSS_NALORAKK,                    DATA_NALORAKK                   },
    { BOSS_JANALAI,                     DATA_JANALAI                    },
    { BOSS_HALAZZI,                     DATA_HALAZZI                    },
    { BOSS_HEXLORD_MALACRASS,           DATA_HEXLORD_MALACRASS          },
    { BOSS_DAAKARA,                     DATA_DAAKARA                    },
    { NPC_AMANISHI_LOOKOUT,             DATA_EAGLE_GAUNTLET              },
    { NPC_AMANISHI_TEMPEST,             DATA_GAUNTLET_TEMPEST            },
    { NPC_HEXLORD_MALACRASS_TRIGGER,    DATA_HEXLORD_MALACRASS_TRIGGER  },
    { 0,                                0                               } // END
};

ObjectData const gameobjectData[] =
{
    { GO_STRANGE_GONG,                  DATA_STRANGE_GONG               },
    { GO_MASSIVE_GATE,                  DATA_MASSIVE_GATE               },
    { 0,                                0                               } // END
};

DoorData const doorData[] =
{
    { GO_DOODAD_ZULAMAN_WIND_DOOR,      DATA_ALKILZON,      DOOR_TYPE_ROOM  },
    { GO_LYNX_ENTRANCE,                 DATA_HALAZZI,      DOOR_TYPE_ROOM  },
    { GO_LYNX_EXIT,                     DATA_HALAZZI,      DOOR_TYPE_PASSAGE },
    { GO_HEXLORD_ENTRANCE,              DATA_ALKILZON,     DOOR_TYPE_PASSAGE },
    { GO_HEXLORD_ENTRANCE,              DATA_NALORAKK,     DOOR_TYPE_PASSAGE },
    { GO_HEXLORD_ENTRANCE,              DATA_JANALAI,      DOOR_TYPE_PASSAGE },
    { GO_HEXLORD_ENTRANCE,              DATA_HALAZZI,      DOOR_TYPE_PASSAGE },
    { GO_HEXLORD_ENTRANCE,              DATA_HEXLORD_MALACRASS, DOOR_TYPE_ROOM },
    { GO_WOODEN_DOOR,                   DATA_HEXLORD_MALACRASS, DOOR_TYPE_PASSAGE },
    { GO_FIRE_DOOR,                     DATA_DAAKARA,      DOOR_TYPE_ROOM },
    { 0,                                0,                  DOOR_TYPE_ROOM  } // END
};

enum HexlordMalacrassTriggerTexts
{
    SAY_SPEEDRUN_STARTED = 0
};

Position const AmanishiGuardianDistanceCheckPos = { 120.223f, 1585.766f, 43.43f  };
Position const AmanishiSavageDistanceCheckPos   = { 122.176f, 1528.203f, 21.233f };

class instance_zulaman : public InstanceMapScript
{
public:
    instance_zulaman() : InstanceMapScript(ZulAmanScriptName, 568) { }

    struct instance_zulaman_InstanceScript : public InstanceScript
    {
        instance_zulaman_InstanceScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameobjectData);
            LoadDoorData(doorData);
        }

        void RefreshTimer()
        {
            if (_speedRunState == IN_PROGRESS && _deadline <= GameTime::GetGameTime())
            {
                _speedRunState = FAIL;
                for (uint32 i = 0; i < std::size(Scouts); ++i)
                    RefreshScout(i);
                SaveToDB();
            }

            uint32 minutes = _speedRunState == IN_PROGRESS ? uint32((_deadline - GameTime::GetGameTime() + 59) / MINUTE) : 0;
            if (_minutes != minutes)
            {
                _minutes = minutes;
                DoUpdateWorldState(WORLD_STATE_ZULAMAN_TIMER, minutes);
                DoUpdateWorldState(WORLD_STATE_ZULAMAN_TIMER_ENABLED, minutes != 0);
            }
        }

        void RefreshScout(uint32 index)
        {
            ScoutData const& scout = Scouts[index];
            bool released = (_released & (1u << index)) != 0;
            bool sacrificed = _speedRunState == FAIL && !_rewardOrder[index];

            if (Creature* prisoner = GetCreature(scout.Prisoner))
            {
                if (sacrificed)
                {
                    prisoner->UpdateEntry(scout.Corpse);
                    prisoner->SetStandState(UNIT_STAND_STATE_DEAD);
                }
                else if (_rewardOrder[index] && !released)
                    prisoner->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                else
                    prisoner->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            }

            if (GameObject* cage = GetGameObject(scout.Cage))
                cage->SetGoState(released || sacrificed ? GO_STATE_ACTIVE : GO_STATE_READY);

            if (GameObject* torch = GetGameObject(scout.Torch))
                torch->SetGoState(GetBossState(index) == DONE ? GO_STATE_ACTIVE : GO_STATE_READY);

            if (GameObject* reward = GetGameObject(scout.Reward))
                ShowReward(reward, index);
        }

        void ShowReward(GameObject* reward, uint32 index)
        {
            uint32 mask = 1u << index;
            if (!_rewardOrder[index] || !(_released & mask) || (_looted & mask))
                return;

            // Loot modes 1, 2, 4 and 8 select coins, the two equipment pools and the bear.
            reward->SetLootMode(1u << (_rewardOrder[index] - 1));
            reward->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_LOCKED | GO_FLAG_NOT_SELECTABLE);
            if (!reward->isSpawned())
                reward->SetRespawnTime(DAY);
        }

        void ReleaseScout(uint32 index)
        {
            if (index >= std::size(Scouts) || !_rewardOrder[index] || (_released & (1u << index)))
                return;

            _released |= 1u << index;
            RefreshScout(index);
            instance->DoOnPlayers([index](Player* player)
            {
                player->KilledMonsterCredit(Scouts[index].Prisoner);
            });
            SaveToDB();
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            // The second quest hub behind Malacrass must never receive the entrance gong event.
            if (creature->GetEntry() == NPC_VOLJIN && creature->GetPositionY() > 1500.0f)
                AddObject(creature, DATA_VOLJIN, true);

            for (uint32 i = 0; i < std::size(Scouts); ++i)
                if (creature->GetEntry() == Scouts[i].Prisoner)
                {
                    AddObject(creature, creature->GetEntry(), true);
                    RefreshScout(i);
                    return;
                }

            switch (creature->GetEntry())
            {
                case NPC_AMANISHI_GUARDIAN:
                    if (creature->GetExactDist2d(AmanishiGuardianDistanceCheckPos) < 30.0f)
                        _amanishiGuardianGUIDs.push_back(creature->GetGUID());
                    break;
                case NPC_AMANISHI_SAVAGE:
                    if (creature->GetExactDist2d(AmanishiSavageDistanceCheckPos) < 100.0f)
                        _amanishiSavageGUIDs.push_back(creature->GetGUID());
                    break;
                case NPC_AMANI_DRAGONHAWK_HATCHLING:
                    if (Creature* janalai = GetCreature(DATA_JANALAI))
                        if (janalai->IsAIEnabled())
                            janalai->AI()->JustSummoned(creature);
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            for (uint32 i = 0; i < std::size(Scouts); ++i)
            {
                ScoutData const& scout = Scouts[i];
                if (go->GetEntry() == scout.Reward)
                {
                    AddObject(go, scout.Reward, true);
                    go->SetSpawnedByDefault(false);
                    ShowReward(go, i);
                }
                else if (go->GetEntry() == scout.Cage)
                {
                    AddObject(go, scout.Cage, true);
                    if ((_released & (1u << i)) || (_speedRunState == FAIL && !_rewardOrder[i]))
                        go->SetGoState(GO_STATE_ACTIVE);
                }
                else if (go->GetEntry() == scout.Torch)
                {
                    AddObject(go, scout.Torch, true);
                    if (GetBossState(i) == DONE)
                        go->SetGoState(GO_STATE_ACTIVE);
                }
            }

            switch (go->GetEntry())
            {
                case GO_MASSIVE_GATE:
                    if (_speedRunState != NOT_STARTED)
                        go->SetGoState(GO_STATE_ACTIVE);
                    break;
                default:
                    break;
            }
        }

        void SetData(uint32 type, uint32 data) override
        {
            switch (type)
            {
                case DATA_ZULAMAN_SPEEDRUN_STATE:
                    if (data == IN_PROGRESS && _speedRunState == NOT_STARTED)
                    {
                        _deadline = GameTime::GetGameTime() + 15 * MINUTE;
                        _speedRunState = IN_PROGRESS;

                        if (Creature* trigger = GetCreature(DATA_HEXLORD_MALACRASS_TRIGGER))
                            if (trigger->IsAIEnabled())
                                trigger->AI()->Talk(SAY_SPEEDRUN_STARTED);

                        RefreshTimer();
                        SaveToDB();
                    }
                    break;
                case DATA_RELEASE_SCOUT:
                    ReleaseScout(data);
                    break;
                case DATA_REWARD_LOOTED:
                    if (data < std::size(Scouts) && (_released & (1u << data)))
                    {
                        _looted |= 1u << data;
                        SaveToDB();
                    }
                    break;
                case DATA_TRIGGER_AMANISHI_GUARDIANS:
                    for (ObjectGuid guid : _amanishiGuardianGUIDs)
                    {
                        if (Creature* guardian = instance->GetCreature(guid))
                            if (guardian->IsAIEnabled())
                                guardian->AI()->DoAction(ACTION_ALERT_AMANISHI_GUARDIANS);
                    }
                    break;
                case DATA_TRIGGER_AMANISHI_SAVAGES:
                    if (_savagesAtGateTriggered)
                        return;
                    for (ObjectGuid guid : _amanishiSavageGUIDs)
                    {
                        if (Creature* savage = instance->GetCreature(guid))
                            savage->GetMotionMaster()->MovePath(savage->GetSpawnId() * 10, false);
                    }
                    _savagesAtGateTriggered = true;
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            for (uint32 i = 0; i < std::size(Scouts); ++i)
                if (type == Scouts[i].Prisoner)
                    return _rewardOrder[i] && !(_released & (1u << i));

            switch (type)
            {
                case DATA_ZULAMAN_SPEEDRUN_STATE:
                    return _speedRunState;
                default:
                    break;
            }

            return 0;
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            if (type != DATA_ALKILZON && type != DATA_JANALAI)
                if (Creature* boss = GetCreature(type))
                    SendEncounterUnit(state == IN_PROGRESS ? ENCOUNTER_FRAME_ENGAGE : ENCOUNTER_FRAME_DISENGAGE, boss);

            if (state != DONE || type >= std::size(Scouts))
                return true;

            RefreshTimer();
            if (_speedRunState == IN_PROGRESS)
            {
                _rewardOrder[type] = 1 + std::count_if(_rewardOrder.begin(), _rewardOrder.end(), [](uint32 order) { return order != 0; });
                if (type == DATA_ALKILZON || type == DATA_NALORAKK)
                    _deadline += 5 * MINUTE;

                if (_rewardOrder[type] == std::size(Scouts))
                {
                    _speedRunState = DONE;
                    instance->DoOnPlayers([](Player* player)
                    {
                        player->CastSpell(player, SPELL_BEAR_LY_MADE_IT, true);
                    });
                }

                RefreshTimer();
                if (Creature* prisoner = GetCreature(Scouts[type].Prisoner))
                    if (type != DATA_HALAZZI)
                        prisoner->AI()->Talk(0);

                SaveToDB();
            }

            RefreshScout(type);
            return true;
        }

        void ProcessEvent(WorldObject* /*obj*/, uint32 eventId, WorldObject* /*invoker*/) override
        {
            switch (eventId)
            {
                case EVENT_RIUAL_OF_POWER:
                    if (Creature* voljin = GetCreature(DATA_VOLJIN))
                        if (voljin->IsAIEnabled())
                            voljin->AI()->DoAction(ACTION_OPEN_MASSIVE_GATES);
                    break;
                default:
                    break;
            }
        }

        void Update(uint32 /*diff*/) override
        {
            if (_speedRunState == IN_PROGRESS)
                RefreshTimer();
        }

        void WriteSaveDataMore(std::ostringstream& data) override
        {
            data << _speedRunState << ' ' << _minutes << ' ' << _deadline << ' ' << _released << ' ' << _looted;
            for (uint32 order : _rewardOrder)
                data << ' ' << order;
        }

        void ReadSaveDataMore(std::istringstream& data) override
        {
            uint32 minutes;
            data >> _speedRunState >> minutes;
            if (data >> _deadline >> _released >> _looted)
            {
                for (uint32& order : _rewardOrder)
                    if (!(data >> order) || order > std::size(Scouts))
                        order = 0;
            }
            else if (_speedRunState == IN_PROGRESS)
                _speedRunState = FAIL; // Older saves have no expiry timestamp.

            RefreshTimer();
        }

    private:
        GuidVector _amanishiGuardianGUIDs;
        GuidVector _amanishiSavageGUIDs;
        std::array<uint32, std::size(Scouts)> _rewardOrder = { };
        time_t _deadline = 0;
        uint32 _minutes = 0;
        uint32 _speedRunState = NOT_STARTED;
        uint32 _released = 0;
        uint32 _looted = 0;
        bool _savagesAtGateTriggered = false;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_zulaman_InstanceScript(map);
    }
};
}

void AddSC_instance_zulaman()
{
    using namespace ZulAman;
    new instance_zulaman();
}
