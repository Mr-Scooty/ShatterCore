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
#include "CreatureAI.h"
#include "Containers.h"
#include "bastion_of_twilight.h"
#include "GameObject.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "TemporarySummon.h"
#include <random>

namespace BastionOfTwilight
{
ObjectData const creatureData[] =
{
    { BOSS_HALFUS_WYRMBREAKER,          DATA_HALFUS_WYRMBREAKER             },
    { BOSS_THERALION,                   DATA_THERALION                      },
    { BOSS_VALIONA,                     DATA_VALIONA                        },
    { BOSS_IGNACIOUS,                   DATA_IGNACIOUS                      },
    { BOSS_FELUDIUS,                    DATA_FELUDIUS                       },
    { BOSS_TERRASTRA,                   DATA_TERRASTRA                      },
    { BOSS_ARION,                       DATA_ARION                          },
    { BOSS_ELEMENTIUM_MONSTROSITY,      DATA_ELEMENTIUM_MONSTROSITY         },
    { BOSS_CHOGALL,                     DATA_CHOGALL                        },
    { BOSS_SINESTRA,                    DATA_SINESTRA                       },
    { NPC_CALEN,                        DATA_CALEN                          },
    { NPC_SINESTRA_CHANNEL_TARGET,      DATA_SINESTRA_CHANNEL_TARGET        },
    { NPC_PROTO_BEHEMOTH,               DATA_PROTO_BEHEMOTH                 },
    { NPC_SLATE_DRAGON,                 DATA_SLATE_DRAGON                   },
    { NPC_NETHER_SCION,                 DATA_NETHER_SCION                   },
    { NPC_STORM_RIDER,                  DATA_STORM_RIDER                    },
    { NPC_TIME_WARDEN,                  DATA_TIME_WARDEN                    },
    { NPC_ASCENDANT_COUNCIL_CONTROLLER, DATA_ASCENDANT_COUNCIL_CONTROLLER   },
    { NPC_CORRUPTION,                   DATA_CORRUPTION                     },
    { NPC_CHOGALL,                      DATA_CHOGALL_EVENT                  },
    { 0,                                0                                   } // END
};

ObjectData const gameobjectData[] =
{
    { GO_GRIM_BATOL_RAID_TRAP_DOOR, DATA_GRIM_BATOL_RAID_TRAP_DOOR  },
    { GO_WHELP_CAGE,                DATA_WHELP_CAGE                 },
    { 0,                            0                               } // END
};

DoorData const doorData[] =
{
    { GO_HALFUS_ENTRANCE,                   DATA_HALFUS_WYRMBREAKER,        DOOR_TYPE_ROOM      },
    { GO_HALFUS_EXIT,                       DATA_HALFUS_WYRMBREAKER,        DOOR_TYPE_PASSAGE   },
    { GO_DRAGON_SIBLINGS_DOOR_ENTRANCE,     DATA_THERALION_AND_VALIONA,     DOOR_TYPE_ROOM      },
    { GO_DRAGON_SIBLINGS_DOOR_EXIT,         DATA_THERALION_AND_VALIONA,     DOOR_TYPE_PASSAGE   },
    { GO_ASCENDANT_COUNCIL_ENTRANCE,        DATA_ASCENDANT_COUNCIL,         DOOR_TYPE_ROOM      },
    { GO_ASCENDANT_COUNCIL_EXIT,            DATA_ASCENDANT_COUNCIL,         DOOR_TYPE_PASSAGE   },
    { GO_CHOGALL_ENTRANCE,                  DATA_CHOGALL,                   DOOR_TYPE_ROOM      },
    { 0,                                    0,                              DOOR_TYPE_ROOM      } // END
};

enum MapEvents
{
    EVENT_ID_NETHER_SCION_FREED = 26077,
    EVENT_ID_SLATE_DRAGON_FREED = 26078,
    EVENT_ID_STORM_RIDER_FREED  = 26079,
    EVENT_ID_TIME_WARDEN_FREED  = 26064
};

Position const BreathFlightTargetStalkerSortPos = { -740.677f, -592.328f, 859.455f };

class instance_bastion_of_twilight final : public InstanceMapScript
{
    public:
        instance_bastion_of_twilight() : InstanceMapScript(BoTScriptName, 671) { }

        struct instance_bastion_of_twilight_InstanceMapScript final : public InstanceScript
        {
            instance_bastion_of_twilight_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
            {
                SetHeaders(DataHeader);
                SetBossNumber(!map->IsHeroic() ? EncounterCountNormal : EncounterCountHeroic); // Sinestra only in heroic mode
                LoadDoorData(doorData);
                LoadObjectData(creatureData, gameobjectData);
                _activeDragonFlags = DRAGON_FLAG_ALL_ACTIVE;
                _fullHeroicCompleted = false;

                if (!map->IsHeroic())
                {
                    // Both normal sizes share a selection for the entire raid week, even after a grid or instance reload.
                    std::mt19937 rotation(uint32(sInstanceSaveMgr->GetResetTimeFor(map->GetId(), RAID_DIFFICULTY_10MAN_NORMAL)));
                    std::array dragons = { DRAGON_FLAG_NETHER_SCION, DRAGON_FLAG_SLATE_DRAGON, DRAGON_FLAG_STORM_RIDER, DRAGON_FLAG_TIME_WARDEN, DRAGON_FLAG_EMERALD_WHELPS };
                    std::shuffle(dragons.begin(), dragons.end(), rotation);
                    _activeDragonFlags = dragons[0] | dragons[1] | dragons[2];
                }

                if ((_activeDragonFlags & DRAGON_FLAG_TIME_WARDEN) != 0)
                    events.ScheduleEvent(EVENT_CAST_DANCING_FLAMES, 1s);
            }

            void OnCreatureCreate(Creature* creature) override
            {
                InstanceScript::OnCreatureCreate(creature);

                switch (creature->GetEntry())
                {
                    case NPC_INVISIBLE_STALKER:
                        if (creature->GetPositionZ() < 850.0f)
                            _dancingFlamesInvisibleStalkerGUIDs.insert(creature->GetGUID());
                        break;
                    case NPC_COLLAPSING_TWILIGHT_PORTAL:
                        if (Creature* valiona = GetCreature(DATA_VALIONA))
                            valiona->AI()->JustSummoned(creature);

                        _collapsingTwilightPortalGUIDs.insert(creature->GetGUID());
                        break;
                    case NPC_CONVECTIVE_FLAMES:
                    case NPC_TWILIGHT_FIEND:
                    case NPC_TWILIGHT_SENTRY:
                    case NPC_TWILIGHT_RIFT:
                        if (Creature* valiona = GetCreature(DATA_VALIONA))
                            valiona->AI()->JustSummoned(creature);
                        break;
                    case NPC_DAZZLING_DESTRUCTION_STALKER:
                    case NPC_FABULOUS_FLAMES:
                        if (Creature* theralion = GetCreature(DATA_THERALION))
                            theralion->AI()->JustSummoned(creature);
                        break;
                    case NPC_VALIONA_DUMMY:
                        // One of the breath markers is below the room and cannot host an exit portal.
                        if (creature->GetPositionZ() >= 830.0f)
                            _valionaDummyGUIDs.insert(creature->GetGUID());
                        if (creature->GetOrientation() == 0.0f) // Blizzard uses a single dummy with 0.0f orientation as aura target dummy
                            _valionaAuraDummyGUID = creature->GetGUID();
                        break;
                    case NPC_UNSTABLE_TWILIGHT:
                        _unstableTwilightGUIDs.insert(creature->GetGUID());
                        break;
                    case BOSS_FELUDIUS:
                    case BOSS_IGNACIOUS:
                    case BOSS_ARION:
                    case BOSS_TERRASTRA:
                        if (creature->isDead() && GetBossState(DATA_ASCENDANT_COUNCIL) != DONE)
                            creature->Respawn();
                        break;
                    case NPC_SPIKED_TENTACLE_TRIGGER:
                        if (Creature* chogall = GetCreature(DATA_CHOGALL))
                            chogall->AI()->JustSummoned(creature);
                        break;
                    case BOSS_SINESTRA:
                        UpdateSinestraAvailability(creature);
                        break;
                    case NPC_PULSING_TWILIGHT_EGG:
                        // Two permanent spawns, disambiguated by which side of the lair they sit on.
                        if (creature->GetPositionY() > -700.0f)
                            _eggLeftGUID = creature->GetGUID();
                        else
                            _eggRightGUID = creature->GetGUID();
                        break;
                    default:
                        break;
                }
            }

            void OnCreatureRemove(Creature* creature) override
            {
                InstanceScript::OnCreatureRemove(creature);
                switch (creature->GetEntry())
                {
                    case NPC_INVISIBLE_STALKER:
                        _dancingFlamesInvisibleStalkerGUIDs.erase(creature->GetGUID());
                        break;
                    case NPC_VALIONA_DUMMY:
                        _valionaDummyGUIDs.erase(creature->GetGUID());
                        if (_valionaAuraDummyGUID == creature->GetGUID())
                            _valionaAuraDummyGUID.Clear();
                        break;
                    case NPC_UNSTABLE_TWILIGHT:
                        _unstableTwilightGUIDs.erase(creature->GetGUID());
                        break;
                    case NPC_COLLAPSING_TWILIGHT_PORTAL:
                        _collapsingTwilightPortalGUIDs.erase(creature->GetGUID());
                        break;
                    default:
                        break;
                }
            }

            void OnGameObjectCreate(GameObject* go) override
            {
                InstanceScript::OnGameObjectCreate(go);

                // The trap door is broken open by Cho'gall's heroic death event; restore
                // that state when a saved instance is reloaded.
                if (go->GetEntry() == GO_GRIM_BATOL_RAID_TRAP_DOOR && instance->IsHeroic() && GetBossState(DATA_CHOGALL) == DONE)
                    go->SetGoState(GO_STATE_ACTIVE);
            }

            void OnUnitDeath(Unit* unit) override
            {
                if (instance->IsHeroic() && unit->IsPlayer() && GetBossState(DATA_SINESTRA) == IN_PROGRESS)
                    FailSinestraAttempt();
            }

            void WriteSaveDataMore(std::ostringstream& data) override
            {
                // A reload during combat also consumes the first attempt.
                if (instance->IsHeroic())
                    data << uint32(_sinestraAttemptFailed || GetBossState(DATA_SINESTRA) == IN_PROGRESS);
            }

            void ReadSaveDataMore(std::istringstream& data) override
            {
                uint32 failed;
                if (instance->IsHeroic() && data >> failed && failed)
                    FailSinestraAttempt();
            }

            bool SetBossState(uint32 type, EncounterState state) override
            {
                if (type == DATA_SINESTRA && state == FAIL && GetBossState(type) == IN_PROGRESS)
                    FailSinestraAttempt();

                if (!InstanceScript::SetBossState(type, state))
                    return false;

                switch (type)
                {
                    case DATA_HALFUS_WYRMBREAKER:
                        if (state == DONE)
                        {
                            if (Creature* chogall = GetCreature(DATA_CHOGALL_EVENT))
                                chogall->AI()->DoAction(ACTION_TALK_HALFUS_WYRMBREAKER_DEAD);
                        }
                        break;
                    case DATA_THERALION_AND_VALIONA:
                        if (state == FAIL || state == DONE)
                        {
                            // Despawning a creature can call OnCreatureRemove synchronously.
                            GuidSet dummies;
                            dummies.swap(_valionaDummyGUIDs);
                            dummies.merge(_unstableTwilightGUIDs);
                            for (ObjectGuid guid : dummies)
                                if (Creature* creature = instance->GetCreature(guid))
                                    creature->DespawnOrUnsummon(0ms, state == FAIL ? 30s : 0s);

                            _valionaAuraDummyGUID.Clear();
                            _collapsingTwilightPortalGUIDs.clear();
                        }
                        // The airborne sibling can retain a victim after the ground dragon evades.
                        if (state == FAIL)
                            for (uint32 sibling : { DATA_VALIONA, DATA_THERALION })
                                if (Creature* dragon = GetCreature(sibling); dragon && dragon->IsEngaged())
                                    dragon->AI()->EnterEvadeMode();

                        if (state == DONE)
                        {
                            events.ScheduleEvent(EVENT_CHOGALL_TALK_THERALION_AND_VALIONA_DEAD, 6s);
                            CheckFullHeroicCompleted();
                        }
                        break;
                    case DATA_CHOGALL:
                        if (state == DONE)
                        {
                            CheckFullHeroicCompleted();
                            if (instance->IsHeroic())
                            {
                                if (Creature* sinestra = GetCreature(DATA_SINESTRA))
                                    UpdateSinestraAvailability(sinestra);
                                if (GameObject* trapDoor = GetGameObject(DATA_GRIM_BATOL_RAID_TRAP_DOOR))
                                    trapDoor->SetGoState(GO_STATE_ACTIVE);
                            }
                        }
                        break;
                    case DATA_SINESTRA:
                        if (state == FAIL)
                            ResetSinestraEncounter();
                        break;
                    default:
                        break;
                }
                return true;
            }

            void SetData(uint32 type, uint32 /*data*/) override
            {
                switch (type)
                {
                    case DATA_AT_HALFUS_WYRMBREAKER_INTRO:
                        if (GetBossState(DATA_HALFUS_WYRMBREAKER) != DONE)
                            if (Creature* chogall = GetCreature(DATA_CHOGALL_EVENT))
                                chogall->AI()->DoAction(ACTION_TALK_HALFUS_WYRMBREAKER_INTRO);
                        break;
                    case DATA_AT_THERALION_AND_VALIONA_INTRO:
                        if (GetBossState(DATA_THERALION_AND_VALIONA) != DONE)
                        {
                            if (Creature* chogall = GetCreature(DATA_CHOGALL))
                                chogall->AI()->DoAction(ACTION_TALK_THERALION_AND_VALIONA_INTRO);

                            if (Creature* theralion = GetCreature(DATA_THERALION))
                                theralion->AI()->DoAction(ACTION_START_ARGUMENT_INTRO);

                            if (Creature* valiona = GetCreature(DATA_VALIONA))
                                valiona->AI()->DoAction(ACTION_START_ARGUMENT_INTRO);
                        }
                        break;
                    case DATA_AT_ASCENDANT_COUNCIL_INTRO_1:
                        if (GetBossState(DATA_ASCENDANT_COUNCIL) != DONE)
                            if (Creature* chogall = GetCreature(DATA_CHOGALL))
                                chogall->AI()->DoAction(ACTION_TALK_ASCENDANT_COUNCIL_INTRO_1);
                        break;
                    case DATA_AT_ASCENDANT_COUNCIL_INTRO_2:
                        if (GetBossState(DATA_ASCENDANT_COUNCIL) != DONE)
                            if (Creature* chogall = GetCreature(DATA_CHOGALL))
                                chogall->AI()->DoAction(ACTION_TALK_ASCENDANT_COUNCIL_INTRO_2);
                        break;
                    case DATA_AT_ASCENDANT_COUNCIL_INTRO_3:
                        if (GetBossState(DATA_ASCENDANT_COUNCIL) != DONE)
                            if (Creature* chogall = GetCreature(DATA_CHOGALL))
                                chogall->AI()->DoAction(ACTION_TALK_ASCENDANT_COUNCIL_INTRO_3);
                        break;
                    case DATA_AT_CHOGALL_INTRO:
                        if (GetBossState(DATA_CHOGALL) != DONE)
                            if (Creature* chogall = GetCreature(DATA_CHOGALL))
                                chogall->AI()->DoAction(ACTION_TALK_CHOGALL_INTRO);
                        break;
                    default:
                        break;
                }
            }

            ObjectGuid GetGuidData(uint32 type) const override
            {
                switch (type)
                {
                    case DATA_RANDOM_VALIONA_DUMMY:
                        return _valionaDummyGUIDs.empty() ? ObjectGuid::Empty : Trinity::Containers::SelectRandomContainerElement(_valionaDummyGUIDs);
                    case DATA_VALIONA_AURA_DUMMY:
                        return _valionaAuraDummyGUID;
                    case DATA_EGG_LEFT:
                        return _eggLeftGUID;
                    case DATA_EGG_RIGHT:
                        return _eggRightGUID;
                    default:
                        break;
                }

                return ObjectGuid::Empty;
            }

            uint32 GetData(uint32 type) const override
            {
                switch (type)
                {
                    case DATA_COLLAPSING_TWILIGHT_PORTAL_COUNT:
                    {
                        uint8 portalCount = 0;
                        for (ObjectGuid guid : _collapsingTwilightPortalGUIDs)
                            if (instance->GetCreature(guid))
                                portalCount++;
                        return portalCount;
                    }
                    case DATA_FULL_HEROIC_ID:
                        return _fullHeroicCompleted;
                    case DATA_ACTIVE_DRAGON_FLAGS:
                        return _activeDragonFlags;
                    default:
                        return 0;
                }
                return 0;
            }

            void Update(uint32 diff) override
            {
                events.Update(diff);

                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_CAST_DANCING_FLAMES:
                        {
                            if (_dancingFlamesInvisibleStalkerGUIDs.size() < 1)
                            {
                                events.Repeat(1s);
                                break;
                            }

                            // Between one and three stalkers cast the dancing flames at the same time. We now have to select a range within the guidset
                            uint32 castingStalkerNum = std::min<uint32>(urand(1, 3), _dancingFlamesInvisibleStalkerGUIDs.size());
                            GuidSet::const_iterator startIterator = _dancingFlamesInvisibleStalkerGUIDs.begin();
                            GuidSet::const_iterator endIterator = _dancingFlamesInvisibleStalkerGUIDs.begin();
                            std::advance(endIterator, castingStalkerNum);

                            if (_dancingFlamesInvisibleStalkerGUIDs.size() > (castingStalkerNum))
                            {
                                uint32 offset = urand(0, _dancingFlamesInvisibleStalkerGUIDs.size() - castingStalkerNum);
                                std::advance(startIterator, offset);
                                std::advance(endIterator, offset);
                            }

                            for (GuidSet::const_iterator itr = startIterator; itr != endIterator; ++itr)
                                if (Creature* cataclysmStalker = instance->GetCreature(*itr))
                                    cataclysmStalker->CastSpell(cataclysmStalker, SPELL_DANCING_FLAMES_VISUAL);

                            events.Repeat(500ms, 1s);
                            break;
                        }
                        case EVENT_CHOGALL_TALK_THERALION_AND_VALIONA_DEAD:
                            if (Creature* chogall = GetCreature(DATA_CHOGALL))
                                chogall->AI()->DoAction(ACTION_TALK_THERALION_AND_VALIONA_DEAD);
                            break;
                        default:
                            break;
                    }
                }
            }

            void ProcessEvent(WorldObject* objTarget, uint32 eventId, WorldObject* /*invoker*/) override
            {
                switch (eventId)
                {
                    // These events are sent by the Free Dragon spells in Halfus Wyrmbreaker's encounter. Though it makes zero sense to use them in this context, we will just
                    // do so to follow Blizzard's intention. Probably some intern's doing or so.
                    case EVENT_ID_SLATE_DRAGON_FREED:
                    case EVENT_ID_NETHER_SCION_FREED:
                    case EVENT_ID_STORM_RIDER_FREED:
                    case EVENT_ID_TIME_WARDEN_FREED:
                        if (objTarget && objTarget->IsCreature())
                            if (CreatureAI* ai = objTarget->ToCreature()->AI())
                                ai->DoAction(ACTION_DRAGON_FREED);
                        break;
                    default:
                        break;
                }
            }

            // Sinestra is only reachable once Cho'gall has fallen on heroic in this
            // instance save. Also guard spawns created outside the encounter group.
            void UpdateSinestraAvailability(Creature* sinestra)
            {
                if (instance->IsHeroic() && GetBossState(DATA_CHOGALL) == DONE)
                {
                    sinestra->SetVisible(true);
                    sinestra->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_NOT_SELECTABLE);
                    sinestra->SetReactState(REACT_AGGRESSIVE);
                }
                else
                {
                    sinestra->SetVisible(false);
                    sinestra->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_NOT_SELECTABLE);
                    sinestra->SetReactState(REACT_PASSIVE);
                }
            }

            void FailSinestraAttempt()
            {
                _sinestraAttemptFailed = true;
                DoUpdateWorldState(WORLD_STATE_ID_SINESTRA_ATTEMPT_FAILED, 1);
            }

            // Eggs and Calen are permanent spawns outside the boss summon list.
            void ResetSinestraEncounter()
            {
                for (ObjectGuid guid : { _eggLeftGUID, _eggRightGUID })
                {
                    if (Creature* egg = instance->GetCreature(guid))
                    {
                        if (egg->isDead())
                            egg->Respawn(true);
                        else if (egg->IsAIEnabled())
                            egg->AI()->DoAction(ACTION_EGG_RESET);
                    }
                }

                if (Creature* calen = GetCreature(DATA_CALEN))
                {
                    if (calen->isDead())
                        calen->Respawn(true);
                    else if (calen->IsAIEnabled())
                        calen->AI()->DoAction(ACTION_CALEN_RESET);
                }
            }

            void CheckFullHeroicCompleted()
            {
                if (!instance->IsHeroic())
                    return;

                // Check if all 4 normal bosses are defeated
                if (GetBossState(DATA_HALFUS_WYRMBREAKER) == DONE &&
                    GetBossState(DATA_THERALION_AND_VALIONA) == DONE &&
                    GetBossState(DATA_ASCENDANT_COUNCIL) == DONE &&
                    GetBossState(DATA_CHOGALL) == DONE)
                {
                    _fullHeroicCompleted = true;
                }
            }

        private:
            EventMap events;
            GuidSet _dancingFlamesInvisibleStalkerGUIDs;
            GuidSet _valionaDummyGUIDs;
            GuidSet _unstableTwilightGUIDs;
            GuidSet _collapsingTwilightPortalGUIDs;
            ObjectGuid _valionaAuraDummyGUID;
            ObjectGuid _eggLeftGUID;
            ObjectGuid _eggRightGUID;
            uint8 _activeDragonFlags;
            bool _fullHeroicCompleted;
            bool _sinestraAttemptFailed = false;
        };

        InstanceScript* GetInstanceScript(InstanceMap* map) const override
        {
            return new instance_bastion_of_twilight_InstanceMapScript(map);
        }
};
}

void AddSC_instance_bastion_of_twilight()
{
    using namespace BastionOfTwilight;
    new instance_bastion_of_twilight();
}
