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
#include "AreaBoundary.h"
#include "Creature.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "CreatureAI.h"
#include "Map.h"
#include "Containers.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "zulgurub.h"

namespace ZulGurub
{
ObjectData const creatureData[] =
{
    { BOSS_HIGH_PRIEST_VENOXIS,         DATA_HIGH_PRIEST_VENOXIS                },
    { BOSS_BLOODLORD_MANDOKIR,          DATA_BLOODLORD_MANDOKIR                 },
    { BOSS_HIGH_PRIESTESS_KILNARA,      DATA_HIGH_PRIESTESS_KILNARA             },
    { BOSS_ZANZIL,                      DATA_ZANZIL                             },
    { BOSS_JINDO_THE_GODBREAKER,        DATA_JINDO_THE_GODBREAKER               },
    { NPC_GRILEK,                       DATA_CACHE_OF_MADNESS                   },
    { NPC_RENATAKI,                     DATA_CACHE_OF_MADNESS                   },
    { NPC_HAZZARAH,                     DATA_CACHE_OF_MADNESS                   },
    { NPC_WUSHOOLAY,                    DATA_CACHE_OF_MADNESS                   },
    { NPC_OHGAN,                        DATA_OHGAN                              },
    { NPC_SPIRIT_OF_HAKKAR,             DATA_SPIRIT_OF_HAKKAR                   },
    { NPC_SHADOW_OF_HAKKAR,             DATA_SHADOW_OF_HAKKAR                   },
    { NPC_JINDO_THE_GODBREAKER,         DATA_JINDO_THE_GODBREAKER_SPIRIT_WORLD  },
    { 0,                                0                                       }  // END
};

DoorData const doorData[] =
{
    { GO_VENOXIS_COIL,                  DATA_HIGH_PRIEST_VENOXIS,       DOOR_TYPE_ROOM },
    { GO_ARENA_DOOR_1,                  DATA_BLOODLORD_MANDOKIR,        DOOR_TYPE_ROOM },
    { GO_FORCEFIELD,                    DATA_HIGH_PRIESTESS_KILNARA,    DOOR_TYPE_ROOM },
    { GO_ZANZIL_DOOR,                   DATA_ZANZIL,                    DOOR_TYPE_ROOM },
    { GO_THE_CACHE_OF_MADNESS_DOOR,     DATA_CACHE_OF_MADNESS,          DOOR_TYPE_ROOM },
    { 0,                                0,                              DOOR_TYPE_ROOM }  // END
};

BossBoundaryData const boundaries =
{
    { DATA_HIGH_PRIEST_VENOXIS,  new CircleBoundary(Position(-12000.50f, -1695.389f), 38.0f) }
};

class instance_zulgurub : public InstanceMapScript
{
    public:
        instance_zulgurub() : InstanceMapScript(ZGScriptName, 859) { }

        struct instance_zulgurub_InstanceMapScript : public InstanceScript
        {
            instance_zulgurub_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
            {
                SetHeaders(DataHeader);
                SetBossNumber(EncounterCount);
                LoadObjectData(creatureData, nullptr);
                LoadDoorData(doorData);
                LoadBossBoundaries(boundaries);
            }

            void OnPlayerEnter(Player* player) override
            {
                if (_raptorBlessing && !player->HasAura(SPELL_CALL_O_DA_RAPTOR))
                    player->CastSpell(player, SPELL_CALL_O_DA_RAPTOR, true);
            }

            void OnCreatureCreate(Creature* creature) override
            {
                InstanceScript::OnCreatureCreate(creature);

                switch (creature->GetEntry())
                {
                    case NPC_VENOMOUS_EFFUSION:
                    case NPC_BLOODVENOM:
                        if (Creature* venoxis = GetCreature(DATA_HIGH_PRIEST_VENOXIS))
                            venoxis->AI()->JustSummoned(creature);
                        break;
                    case NPC_DEVASTATING_SLAM:
                        if (Creature* mandokir = GetCreature(DATA_BLOODLORD_MANDOKIR))
                            mandokir->AI()->JustSummoned(creature);
                        break;
                    case NPC_CAVE_IN_STALKER:
                        _caveInStalkerGUIDs.push_back(creature->GetGUID());
                        break;
                    case NPC_TOXIC_VENOMSPITTER:
                    case NPC_MUTATED_OVERGROWTH:
                        _poisonPlantGUIDs.push_back(creature->GetGUID());
                        if (GetBossState(DATA_HIGH_PRIEST_VENOXIS) != DONE)
                            creature->CastSpell(creature, SPELL_POISON_CLOUD);
                        break;
                    case BOSS_JINDO_THE_GODBREAKER:
                        creature->setActive(true);

                        if (JindoUnlocked())
                        {
                            creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_NOT_SELECTABLE);
                            creature->RemoveAurasDueToSpell(SPELL_COSMETIC_ALPHA_STATE_25_PCT);
                        }
                        break;
                    case NPC_JINDO_THE_GODBREAKER:
                    case NPC_SPIRIT_OF_HAKKAR:
                    case NPC_SHADOW_OF_HAKKAR:
                    case NPC_HAKKARS_CHAINS:
                    case NPC_TWISTED_SPIRIT:
                    case NPC_TWISTED_SHADOW:
                    case NPC_GURUBASHI_SPIRIT_WARRIOR:
                    case NPC_GURUBASHI_SHADOW:
                    case NPC_GURUBASHI_SPIRIT:
                    case NPC_SPIRIT_PORTAL:
                        if (Creature* jindo = GetCreature(DATA_JINDO_THE_GODBREAKER))
                            jindo->AI()->JustSummoned(creature);
                        break;
                    default:
                        break;
                }
            }

            bool JindoUnlocked() const
            {
                uint32 defeated = 0;
                for (uint32 i = DATA_HIGH_PRIEST_VENOXIS; i <= DATA_ZANZIL; ++i)
                    if (GetBossState(i) == DONE)
                        ++defeated;
                return defeated >= 2;
            }

            void Update(uint32 diff) override
            {
                if (!_cacheTimer)
                    return;
                if (diff < _cacheTimer)
                {
                    _cacheTimer -= diff;
                    return;
                }

                _cacheTimer = 0;
                if (!_cacheBoss || GetBossState(DATA_CACHE_OF_MADNESS) == DONE || GetCreature(DATA_CACHE_OF_MADNESS))
                    return;

                if (TempSummon* boss = instance->SummonCreature(_cacheBoss, CacheCenter))
                {
                    boss->SetTempSummonType(TEMPSUMMON_DEAD_DESPAWN);
                    boss->setActive(true);
                }
                else
                    _cacheTimer = 5000;
            }

            void OnUnitDeath(Unit* unit) override
            {
                if (unit->GetTypeId() != TYPEID_UNIT)
                    return;

                switch (unit->GetEntry())
                {
                    case NPC_HAKKARS_CHAINS:
                        if (Creature* jindo = GetCreature(DATA_JINDO_THE_GODBREAKER))
                            jindo->AI()->SummonedCreatureDies(unit->ToCreature(), nullptr);
                        break;
                    default:
                        break;
                }
            }

            bool SetBossState(uint32 type, EncounterState state) override
            {
                if (!InstanceScript::SetBossState(type, state))
                    return false;

                switch (type)
                {
                    case DATA_HIGH_PRIEST_VENOXIS:
                        if (state == DONE)
                            for (ObjectGuid guid : _poisonPlantGUIDs)
                                if (Creature* plant = instance->GetCreature(guid))
                                    plant->RemoveAurasDueToSpell(SPELL_POISON_CLOUD);
                        break;
                    default:
                        break;
                }

                if (state == DONE && type <= DATA_ZANZIL && JindoUnlocked())
                    if (Creature* jindo = GetCreature(DATA_JINDO_THE_GODBREAKER))
                        jindo->AI()->DoAction(ACTION_TRIGGER_JINDO_INTRO);

                return true;
            }

            void SetData(uint32 type, uint32 data) override
            {
                switch (type)
                {
                    case DATA_CALL_O_DA_RAPTOR:
                        if (!_raptorBlessing && data)
                        {
                            _raptorBlessing = true;
                            DoCastSpellOnPlayers(SPELL_CALL_O_DA_RAPTOR);
                            SaveToDB();
                        }
                        break;
                    case DATA_CACHE_ARTIFACTS:
                        if (data >= 4 || (_artifacts & (1u << data)) || GetBossState(DATA_CACHE_OF_MADNESS) == DONE)
                            return;

                        _artifacts |= 1u << data;
                        if (_artifacts == AllArtifacts)
                        {
                            _cacheBoss = Trinity::Containers::SelectRandomContainerElement(CacheBosses);
                            _cacheTimer = 5000;
                        }
                        SaveToDB();
                        break;
                    case DATA_CAST_CAVE_IN_VISUAL:
                        for (ObjectGuid guid : _caveInStalkerGUIDs)
                            if (Creature* stalker = instance->GetCreature(guid))
                                stalker->CastSpell(stalker, SPELL_CAVE_IN_VISUAL, false);
                        break;
                    case DATA_KILLED_GURUBASHI_SPIRIT_WARRIORS:
                        _killedGurubashiSpiritWarriorMask = data;
                        SaveToDB();
                        break;
                    default:
                        break;
                }
            }

            uint32 GetData(uint32 type) const override
            {
                switch (type)
                {
                    case DATA_KILLED_GURUBASHI_SPIRIT_WARRIORS:
                        return _killedGurubashiSpiritWarriorMask;
                    case DATA_CACHE_ARTIFACTS:
                        return _artifacts;
                    case DATA_CACHE_BOSS:
                        return _cacheBoss;
                    case DATA_CALL_O_DA_RAPTOR:
                        return _raptorBlessing;
                    default:
                        return 0;
                }
                return 0;
            }

            void Load(char const* data) override
            {
                // The previous five-encounter format appended two raw bytes.
                // A zero byte could truncate the string after the five states.
                if (data)
                {
                    std::istringstream input(data);
                    char first, second;
                    uint32 state;
                    if (input >> first >> second >> state >> state >> state >> state >> state)
                    {
                        auto end = input.tellg();
                        if (!(input >> state))
                        {
                            std::string converted(data);
                            uint32 warriors = 0;
                            if (end != std::streampos(-1))
                            {
                                size_t offset = size_t(end);
                                if (converted.size() == offset + 4 && uint8(converted[offset + 3]) <= 15)
                                    warriors = uint8(converted[offset + 3]);
                                converted.resize(offset);
                            }
                            converted += " 0 " + std::to_string(warriors) + " 0 0";
                            InstanceScript::Load(converted.c_str());
                            return;
                        }
                    }
                }
                InstanceScript::Load(data);
            }

            void WriteSaveDataMore(std::ostringstream& data) override
            {
                data << _killedGurubashiSpiritWarriorMask << ' ' << _artifacts << ' ' << _cacheBoss << ' ' << _raptorBlessing;
            }

            void ReadSaveDataMore(std::istringstream& data) override
            {
                data >> _killedGurubashiSpiritWarriorMask >> _artifacts >> _cacheBoss >> _raptorBlessing;
                if (_artifacts == AllArtifacts && std::find(std::begin(CacheBosses), std::end(CacheBosses), _cacheBoss) != std::end(CacheBosses))
                    _cacheTimer = 1000;
                else
                {
                    _cacheBoss = 0;
                    if (_artifacts >= AllArtifacts)
                        _artifacts = 0;
                }
            }

        private:
            GuidVector _caveInStalkerGUIDs;
            GuidVector _poisonPlantGUIDs;
            uint32 _killedGurubashiSpiritWarriorMask = 0;
            uint32 _artifacts = 0;
            uint32 _cacheBoss = 0;
            uint32 _cacheTimer = 0;
            bool _raptorBlessing = false;
        };

        InstanceScript* GetInstanceScript(InstanceMap* map) const override
        {
            return new instance_zulgurub_InstanceMapScript(map);
        }
};
}

void AddSC_instance_zulgurub()
{
    using namespace ZulGurub;
    new instance_zulgurub();
}
