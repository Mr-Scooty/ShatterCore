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
#include "CreatureAI.h"
#include "EventProcessor.h"
#include "firelands.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "TemporarySummon.h"

namespace Firelands
{
HeartOfFlameProgress GetHeartOfFlameProgress(Player const* player)
{
    for (uint32 quest : { QUEST_HEART_OF_FLAME_ALLIANCE, QUEST_HEART_OF_FLAME_HORDE })
        if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
            return player->GetReqKillOrCastCurrentCount(quest, NPC_SMOULDERING_ESSENCE) < REQUIRED_ESSENCES
                ? HeartOfFlameProgress::CollectingEssences : HeartOfFlameProgress::ReadyForRagnaros;

    return HeartOfFlameProgress::Inactive;
}

enum Progression
{
    NPC_PORTAL_AT_ENTRANCE      = 54348,
    NPC_PORTAL_AT_KEEP          = 54367,
    GO_SULFURON_BRIDGE          = 209251,
    GO_BRIDGE_BARRIER           = 209277,
    GO_KEEP_FIREWALL            = 208873,
    CINEMATIC_SULFURON_BRIDGE   = 197,
    SPAWN_GROUP_SHANNOX         = 460
};

ObjectData const creatureData[] =
{
    { BOSS_BETHTILAC,                           DATA_BETHTILAC                          },
    { BOSS_SHANNOX,                             DATA_SHANNOX,                           },
    { NPC_RIPLIMB,                              DATA_RIPLIMB                            },
    { NPC_RAGEFACE,                             DATA_RAGEFACE                           },
    { BOSS_LORD_RHYOLITH,                       DATA_LORD_RHYOLITH                      },
    { BOSS_ALYSRAZOR,                           DATA_ALYSRAZOR                          },
    { NPC_MAJORDOMO_STAGHELM_ALYSRAZOR,         DATA_MAJORDOMO_STAGHELM_ALYSRAZOR       },
    { BOSS_BALEROC,                             DATA_BALEROC                            },
    { BOSS_MAJORDOMO_STAGHELM,                  DATA_MAJORDOMO_STAGHELM                 },
    { BOSS_RAGNAROS,                            DATA_RAGNAROS                           },
    { NPC_MOVEMENT_CONTROLLER_LORD_RHYOLITH,    DATA_LORD_RHYOLITH_MOVEMENT_CONTROLLER  },
    { NPC_LEFT_FOOT,                            DATA_LEFT_FOOT                          },
    { NPC_RIGHT_FOOT,                           DATA_RIGHT_FOOT                         },
    { NPC_SULFURAS_SMASH_2,                     DATA_SULFURAS_SMASH                     },
    { NPC_SULFURAS_HAND_OF_RAGNAROS,            DATA_SULFURAS_HAND_OF_RAGNAROS          },
    { NPC_ARCHDRUID_HAMUUL_RUNETOTEM,           DATA_ARCHDRUID_HAMUUL_RUNETOTEM         },
    { NPC_DREADFLAME,                           DATA_DREADFLAME_CONTROLLER              },
    { NPC_CENARIUS,                             DATA_CENARIUS                           },
    { 0,                                        0,                                      } // END
};

ObjectData const gameObjectData[] =
{
    { GO_RAGNAROS_PLATFORM,     DATA_RAGNAROS_PLATFORM },
    { 0,                        0                       } // END
};

DoorData const doorData[] =
{
    { GO_LORD_RHYOLITH_BRIDGE,  DATA_LORD_RHYOLITH,         DOOR_TYPE_ROOM      },
    { GO_BETH_TILAC_DOOR,       DATA_BETHTILAC,             DOOR_TYPE_ROOM      },
    { GO_MAJORDOMO_FIREWALL,    DATA_MAJORDOMO_STAGHELM,    DOOR_TYPE_PASSAGE   },
    { GO_RAGNAROS_DOOR,         DATA_RAGNAROS,              DOOR_TYPE_ROOM      },
    { 0,                        0,                          DOOR_TYPE_ROOM      }, //END
};

DoorData const normalDoors[] =
{
    // All four passages must be satisfied, in any order.
    { GO_BALEROC_FIREWALL, DATA_BETHTILAC,          DOOR_TYPE_PASSAGE },
    { GO_BALEROC_FIREWALL, DATA_LORD_RHYOLITH,      DOOR_TYPE_PASSAGE },
    { GO_BALEROC_FIREWALL, DATA_SHANNOX,            DOOR_TYPE_PASSAGE },
    { GO_BALEROC_FIREWALL, DATA_ALYSRAZOR,          DOOR_TYPE_PASSAGE },
    { GO_KEEP_FIREWALL,    DATA_MAJORDOMO_STAGHELM, DOOR_TYPE_PASSAGE },
    { 0, 0, DOOR_TYPE_ROOM }
};

DoorData const heroicDoors[] =
{
    { GO_BALEROC_FIREWALL, DATA_BALEROC, DOOR_TYPE_PASSAGE },
    { 0, 0, DOOR_TYPE_ROOM }
};

enum Spells
{
    SPELL_MAGMA = 108773
};

BossBoundaryData const boundaries =
{
    { DATA_BETHTILAC,      new CircleBoundary(Position(55.0f, 390.0f), 110.f) },
    { DATA_LORD_RHYOLITH,  new CircleBoundary(Position(-371.577393f, -318.680725f), 60.f) },
    { DATA_ALYSRAZOR,      new CircleBoundary(Position(-37.66f, -279.50f), 95.f) },
    { DATA_BALEROC,        new CircleBoundary(Position(94.0f, -63.0f), 60.f) }
};

class DelayedAttackStartEvent : public BasicEvent
{
public:
    DelayedAttackStartEvent(Creature* owner) : _owner(owner) {}

    bool Execute(uint64 /*e_time*/, uint32 /*p_time*/) override
    {
        _owner->AI()->DoZoneInCombat(_owner);
        return true;
    }

private:
    Creature* _owner;
};

enum MajordomoStaghelmActions
{
    ACTION_BALEROC_DIED             = 2, // Action 0 and 1 used by encounter
    ACTION_DRUID_OF_THE_FLAME_DIED  = 3
};

enum Events
{
    EVENT_RESPAWN_MAJORDOMO_STAGHELM = 1,
    EVENT_RESET_ALYSRAZOR_INTRO,
    EVENT_COMPLETE_BRIDGE,
    EVENT_RESTORE_BRIDGE,
    EVENT_RESPAWN_SHANNOX
};

uint32 const AlysrazorWipeAuras[] =
{
    97128,  // Molten Feather
    101410, // Molten Feather Bar (alternate power UI)
    98624,  // Wings of Flame
    98619,  // Wings of Flame (fly carrier)
    99461,  // Blazing Power
    100029, // Alysra's Razor
    99308,  // Gushing Wound
    99389,  // Imprinted
    100640  // Harsh Winds
};

uint32 const MajordomoWipeAuras[] =
{
    98450,  // Searing Seeds (removal here is not AuraRemoveFlags::Expired, so it does not detonate)
    98229,  // Concentration (alternate power enabler - infinite duration on players)
    98254,  // Uncommon Concentration
    98253,  // Rare Concentration
    98252,  // Epic Concentration
    98245,  // Legendary Concentration
    98584,  // Burning Orb
    100209, // Burning Orb (25 player)
    100210, // Burning Orb (10 player heroic)
    100211  // Burning Orb (25 player heroic)
};

Position const MajordomoStaghelmSpawnPosition   = { 570.2274f, -61.82986f,  90.42272f, 3.1415927f };
Position const MajordomoStaghelmRespawnPosition = { 523.4965f, -61.987846f, 83.94701f, 3.1415927f };

class instance_firelands : public InstanceMapScript
{
    public:
        instance_firelands() : InstanceMapScript(FirelandsScriptName, 720) { }

        struct instance_firelands_InstanceScript : public InstanceScript
        {
            instance_firelands_InstanceScript(InstanceMap* map) : InstanceScript(map), _firstRagnarosSpawn(true)
            {
                SetHeaders(DataHeader);
                SetBossNumber(EncounterCount);
                LoadObjectData(creatureData, gameObjectData);
                LoadDoorData(doorData);
                LoadDoorData(map->IsHeroic() ? heroicDoors : normalDoors);
                LoadBossBoundaries(boundaries);
            }

            void Create() override
            {
                InstanceScript::Create();
                instance->SummonCreature(BOSS_MAJORDOMO_STAGHELM, MajordomoStaghelmSpawnPosition);
            }

            void Load(char const* data) override
            {
                InstanceScript::Load(data);
                _bridgeOpen = !instance->IsHeroic() && GetBossState(DATA_BALEROC) == DONE;
                if (_shannoxUnlocked && GetBossState(DATA_SHANNOX) != DONE)
                    instance->SpawnGroupSpawn(SPAWN_GROUP_SHANNOX, true);

                if (GetBossState(DATA_MAJORDOMO_STAGHELM) != DONE)
                    if (Creature* staghelm = instance->SummonCreature(BOSS_MAJORDOMO_STAGHELM, MajordomoStaghelmSpawnPosition))
                    {
                        // Restore the dead guards, including a partially cleared pack.
                        if (_bridgeOpen && staghelm->IsAIEnabled())
                        {
                            std::vector<RespawnInfo const*> respawns;
                            instance->GetRespawnInfo(respawns, SPAWN_TYPEMASK_CREATURE);
                            for (RespawnInfo const* info : respawns)
                                if (info->entry == NPC_DRUID_OF_THE_FLAME)
                                    staghelm->AI()->DoAction(ACTION_DRUID_OF_THE_FLAME_DIED);
                        }
                    }
            }

            void WriteSaveDataMore(std::ostringstream& data) override
            {
                if (!instance->IsHeroic())
                    data << _shannoxUnlocked;
            }

            void ReadSaveDataMore(std::istringstream& data) override
            {
                if (!instance->IsHeroic())
                    data >> _shannoxUnlocked;
            }

            void OnPlayerEnter(Player* /*player*/) override
            {
                // The entrance packs are outside the active Shannox counter's grid.
                if (!instance->IsHeroic() && !_shannoxUnlocked && GetBossState(DATA_SHANNOX) != DONE)
                    instance->LoadGrid(47.87847f, -66.979164f);
            }

            bool CheckRequiredBosses(uint32 boss, Player const* player = nullptr) const override
            {
                if (instance->IsHeroic() || _SkipCheckRequiredBosses(player))
                    return true;

                switch (boss)
                {
                    case DATA_BALEROC:
                        return GetBossState(DATA_BETHTILAC) == DONE && GetBossState(DATA_LORD_RHYOLITH) == DONE &&
                            GetBossState(DATA_SHANNOX) == DONE && GetBossState(DATA_ALYSRAZOR) == DONE;
                    case DATA_MAJORDOMO_STAGHELM:
                        return GetBossState(DATA_BALEROC) == DONE;
                    case DATA_RAGNAROS:
                        return GetBossState(DATA_MAJORDOMO_STAGHELM) == DONE;
                    default:
                        return true;
                }
            }

            void OnGameObjectCreate(GameObject* go) override
            {
                InstanceScript::OnGameObjectCreate(go);
                if (instance->IsHeroic())
                    return;

                if (go->GetEntry() == GO_SULFURON_BRIDGE)
                {
                    _bridge = go->GetGUID();
                    // UpdateModel needs an object that has finished entering the map.
                    if (_bridgeOpen)
                        _events.RescheduleEvent(EVENT_RESTORE_BRIDGE, 1ms);
                }
                else if (go->GetEntry() == GO_BRIDGE_BARRIER && go->GetSpawnId() == 200174)
                {
                    // The other four objects with this entry are unrelated perimeter walls.
                    _bridgeBarrier = go->GetGUID();
                    if (_bridgeOpen)
                        go->SetGoState(GO_STATE_ACTIVE);
                }
            }

            void OpenBridge()
            {
                _bridgeOpen = true;
                if (GameObject* bridge = instance->GetGameObject(_bridge))
                {
                    // DestructibleModelData 118 uses state 2 for the *complete*
                    // bridge. The default destroyed state disables its floor.
                    bridge->SetDestructibleState(GO_DESTRUCTIBLE_DESTROYED);
                    bridge->EnableCollision(true);
                }
                if (GameObject* barrier = instance->GetGameObject(_bridgeBarrier))
                    barrier->SetGoState(GO_STATE_ACTIVE);
                for (ObjectGuid guid : _portals)
                    if (Creature* portal = instance->GetCreature(guid))
                        portal->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            }

            void OnCreatureCreate(Creature* creature) override
            {
                InstanceScript::OnCreatureCreate(creature);

                switch (creature->GetEntry())
                {
                    case BOSS_SHANNOX:
                        if (!instance->IsHeroic() && !_shannoxUnlocked)
                        {
                            _shannoxUnlocked = true;
                            SaveToDB();
                        }
                        break;
                    case NPC_PORTAL_AT_ENTRANCE:
                    case NPC_PORTAL_AT_KEEP:
                        if (!instance->IsHeroic())
                        {
                            _portals[creature->GetEntry() == NPC_PORTAL_AT_KEEP] = creature->GetGUID();
                            if (!_bridgeOpen)
                                creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                        }
                        break;
                    case NPC_SMOULDERING_HATCHLING:
                        // Cannot directly start attacking here as the creature is not yet on map
                        creature->m_Events.AddEvent(new DelayedAttackStartEvent(creature), creature->m_Events.CalculateTime(500));
                        break;
                    case NPC_VORACIOUS_HATCHLING_1:
                    case NPC_VORACIOUS_HATCHLING_2:
                    case NPC_MOLTEN_EGG_1:
                    case NPC_MOLTEN_EGG_2:
                    case NPC_MOLTEN_FEATHER:
                    case NPC_BRUSHFIRE:
                        // Summoned indirectly (eggs by broodmother vehicle eject, hatchlings by eggs),
                        // funnel into Alysrazor's SummonList for wipe cleanup
                        if (Creature* alysrazor = GetCreature(DATA_ALYSRAZOR))
                            if (CreatureAI* ai = alysrazor->AI())
                                ai->JustSummoned(creature);
                        break;
                    case NPC_SULFURAS_SMASH_1:
                    case NPC_LAVA_WAVE:
                    case NPC_SULFURAS_HAND_OF_RAGNAROS:
                    case NPC_MOLTEN_ELEMENTAL:
                    case NPC_BLAZING_HEAT:
                    case NPC_ENTRAPPING_ROOTS:
                    case NPC_CLOUDBURST:
                    case NPC_BREADTH_OF_FROST:
                        if (Creature* ragnaros = GetCreature(DATA_RAGNAROS))
                            if (CreatureAI* ai = ragnaros->AI())
                                ai->JustSummoned(creature);
                        break;
                    case NPC_SPLITTING_BLOW:
                        _splittingBlowGUIDs.push_back(creature->GetGUID());
                        break;
                    case NPC_MAGMA:
                        _magmaGUIDs.push_back(creature->GetGUID());
                        break;
                    default:
                        break;
                }
            }

            void OnUnitDeath(Unit* unit) override
            {
                if (!unit->IsCreature())
                    return;

                switch (unit->GetEntry())
                {
                    case BOSS_BETHTILAC:
                    case NPC_LORD_RHYOLITH_PHASE_TWO:
                    case BOSS_SHANNOX:
                    case BOSS_ALYSRAZOR:
                    case BOSS_BALEROC:
                    case BOSS_MAJORDOMO_STAGHELM:
                        // The Runestaff requires this aura on the corpse itself.
                        if (instance->IsHeroic())
                            break;

                        for (auto const& ref : instance->GetPlayers())
                        {
                            Player* player = ref.GetSource();
                            if (player && GetHeartOfFlameProgress(player) == HeartOfFlameProgress::CollectingEssences)
                            {
                                unit->AddAura(SPELL_SMOULDERING_ESSENCE, unit);
                                break;
                            }
                        }
                        break;
                    case NPC_DRUID_OF_THE_FLAME:
                        if (Creature* majordomo = GetCreature(DATA_MAJORDOMO_STAGHELM))
                            if (majordomo->IsAIEnabled())
                                majordomo->AI()->DoAction(ACTION_DRUID_OF_THE_FLAME_DIED);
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
                    case DATA_SHANNOX:
                        if (!instance->IsHeroic())
                        {
                            if (state == FAIL)
                            {
                                // A dead hound otherwise keeps its two-hour trash respawn.
                                instance->SpawnGroupDespawn(SPAWN_GROUP_SHANNOX, true);
                                _events.RescheduleEvent(EVENT_RESPAWN_SHANNOX, 30s);
                            }
                            else if (state == DONE)
                                instance->SetSpawnGroupInactive(SPAWN_GROUP_SHANNOX);
                        }
                        break;
                    case DATA_BALEROC:
                        if (state == DONE)
                        {
                            if (!instance->IsHeroic())
                            {
                                for (auto const& ref : instance->GetPlayers())
                                    if (Player* player = ref.GetSource())
                                        player->SendCinematicStart(CINEMATIC_SULFURON_BRIDGE);

                                _events.ScheduleEvent(EVENT_COMPLETE_BRIDGE, 22s);
                            }
                            if (Creature* majordomo = GetCreature(DATA_MAJORDOMO_STAGHELM))
                                if (majordomo->IsAIEnabled())
                                    majordomo->AI()->DoAction(ACTION_BALEROC_DIED);
                        }
                        break;
                    case DATA_MAJORDOMO_STAGHELM:
                        if (state == FAIL || state == DONE)
                            for (uint32 spellId : MajordomoWipeAuras)
                                DoRemoveAurasDueToSpellOnPlayers(spellId);
                        if (state == FAIL)
                            _events.ScheduleEvent(EVENT_RESPAWN_MAJORDOMO_STAGHELM, 30s);
                        break;
                    case DATA_ALYSRAZOR:
                        if (state == FAIL || state == DONE)
                            for (uint32 spellId : AlysrazorWipeAuras)
                                DoRemoveAurasDueToSpellOnPlayers(spellId);
                        if (state == FAIL)
                            _events.ScheduleEvent(EVENT_RESET_ALYSRAZOR_INTRO, 30s);
                        break;
                    case DATA_RAGNAROS:
                        if (state == FAIL)
                        {
                            _splittingBlowGUIDs.clear();
                            _magmaGUIDs.clear();
                        }
                        break;
                    default:
                        break;
                }

                return true;
            }

            void Update(uint32 diff) override
            {
                _events.Update(diff);

                while (uint32 eventId = _events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_RESPAWN_SHANNOX:
                            instance->SpawnGroupSpawn(SPAWN_GROUP_SHANNOX, true);
                            break;
                        case EVENT_COMPLETE_BRIDGE:
                        case EVENT_RESTORE_BRIDGE:
                            OpenBridge();
                            break;
                        case EVENT_RESPAWN_MAJORDOMO_STAGHELM:
                            instance->SummonCreature(BOSS_MAJORDOMO_STAGHELM, MajordomoStaghelmRespawnPosition);
                            break;
                        case EVENT_RESET_ALYSRAZOR_INTRO:
                            if (Creature* staghelm = GetCreature(DATA_MAJORDOMO_STAGHELM_ALYSRAZOR))
                                if (staghelm->IsAIEnabled())
                                    staghelm->AI()->DoAction(ACTION_RESET_ALYSRAZOR_INTRO);
                            break;
                        default:
                            break;
                    }
                }
            }

            uint32 GetData(uint32 type) const override
            {
                switch (type)
                {
                    case DATA_FIRST_RAGNAROS_SPAWN:
                        return uint8(_firstRagnarosSpawn);
                }

                return 0;
            }

            void SetData(uint32 type, uint32 value) override
            {
                switch (type)
                {
                    case DATA_FIRST_RAGNAROS_SPAWN:
                        _firstRagnarosSpawn = value != 0;
                        break;
                    case DATA_MAGMA_KNOCKBACK:
                        for (ObjectGuid const& guid : _magmaGUIDs)
                        {
                            if (Creature* magma = instance->GetCreature(guid))
                            {
                                magma->CastSpell(magma, SPELL_MAGMA);
                                magma->DespawnOrUnsummon(100ms);
                            }
                        }
                        break;
                    default:
                        break;
                }
            }


            ObjectGuid GetGuidData(uint32 type) const override
            {
                switch (type)
                {
                    case DATA_RANDOM_SPLITTING_BLOW_GUID:
                        if (_splittingBlowGUIDs.empty())
                            return ObjectGuid::Empty;
                        return Trinity::Containers::SelectRandomContainerElement(_splittingBlowGUIDs);
                    default:
                        return InstanceScript::GetGuidData(type);
                }
            }

        private:
            bool _shannoxUnlocked = false;
            bool _bridgeOpen = false;
            ObjectGuid _bridge;
            ObjectGuid _bridgeBarrier;
            std::array<ObjectGuid, 2> _portals;
            bool _firstRagnarosSpawn;
            EventMap _events;
            GuidVector _splittingBlowGUIDs;
            GuidVector _magmaGUIDs;
        };

        InstanceScript* GetInstanceScript(InstanceMap* map) const override
        {
            return new instance_firelands_InstanceScript(map);
        }
};
}

void AddSC_instance_firelands()
{
    using namespace Firelands;
    new instance_firelands();
}
