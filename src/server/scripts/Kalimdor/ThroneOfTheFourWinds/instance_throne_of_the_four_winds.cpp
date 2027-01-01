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
#include "Containers.h"
#include "CreatureAI.h"
#include "DBCStores.h"
#include "EventMap.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "throne_of_the_four_winds.h"
#include "AreaBoundary.h"
#include "Map.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "Weather.h"
#include "Player.h"
#include "Creature.h"

namespace ThroneOfTheFourWinds
{
ObjectData const creatureData[] =
{
    { BOSS_ANSHAL,                      DATA_ANSHAL                     },
    { BOSS_NEZIR,                       DATA_NEZIR                      },
    { BOSS_ROHASH,                      DATA_ROHASH                     },
    { BOSS_ALAKIR,                      DATA_ALAKIR                     },
    { NPC_WORLD_TRIGGER_INFINITE_AOI,   DATA_WORLD_TRIGGER_INFINITE_AOI },
    { 0,                                0                               } // End
};

ObjectData const gameObjectData[] =
{
    { GO_SKYWALL_RAID_CENTER_PLATFORM,      DATA_SKYWALL_RAID_CENTER_PLATFORM       },
    { GO_SKYALL_DJIN_HEALING,               DATA_SKYWALL_DJIN_HEALING               },
    { GO_SKYALL_DJIN_FROST,                 DATA_SKYWALL_DJIN_FROST                 },
    { GO_SKYALL_DJIN_TORNADO,               DATA_SKYWALL_DJIN_TORNADO               },
    { GO_SKYWALL_WIND_DRAFT_EFFECT_CENTER,  DATA_SKYWALL_WIND_DRAFT_EFFECT_CENTER   },
    { 0,                                    0                                       } // End
};

enum Events
{
    EVENT_ENERGIZE = 1,
    EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH,
    EVENT_CONCLAVE_AT_FULL_STRENGTH,
    EVENT_ENABLE_JET_STREAMS,
    EVENT_BERSERK_CONCLAVE,
    EVENT_RECOVER_FALLEN_BODIES
};

Position const EnergizeWorldTriggerPos = { -287.795f, 816.681f, 199.5723f };
Position const ConclavePlatforms[] =
{
    { -48.0f, 1053.4f, 199.57f },
    { 189.4f,  812.6f, 199.57f },
    { -51.5f,  576.2f, 199.57f }
};

class instance_throne_of_the_four_winds : public InstanceMapScript
{
    public:
        instance_throne_of_the_four_winds() : InstanceMapScript(TotFWScriptName, 754) { }

        struct instance_throne_of_the_four_winds_InstanceMapScript : public InstanceScript
        {
            instance_throne_of_the_four_winds_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
            {
                SetHeaders(DataHeader);
                SetBossNumber(EncounterCount);
                LoadObjectData(creatureData, gameObjectData);
                events.ScheduleEvent(EVENT_RECOVER_FALLEN_BODIES, 500ms);
            }

            void OnCreatureCreate(Creature* creature) override
            {
                InstanceScript::OnCreatureCreate(creature);

                switch (creature->GetEntry())
                {

                    case BOSS_ALAKIR:
                        if (GetBossState(DATA_CONCLAVE_OF_WIND) != DONE)
                            creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                        break;
                    case NPC_RAVENOUS_CREEPER:
                    case NPC_SOOTHING_BREEZE:
                        // Creepers cast Breeze themselves. Register those
                        // indirect summons for cleanup alongside Anshal's own.
                        if (TempSummon* summon = creature->ToTempSummon())
                            if (Creature* anshal = GetCreature(DATA_ANSHAL))
                                if (summon->GetSummonerGUID() != anshal->GetGUID())
                                    anshal->AI()->JustSummoned(summon);
                        break;
                    case NPC_WORLD_TRIGGER:
                        if (creature->GetExactDist2d(EnergizeWorldTriggerPos) < 0.1f)
                        {
                            _energizeWorldTriggerGUID = creature->GetGUID();
                            creature->setActive(true);
                        }
                        break;
                    case NPC_HURRICANE:
                        _hurricaneGUIDs.push_back(creature->GetGUID());
                        break;
                    case NPC_LIGHTNING_STRIKE_TRIGGER_HEROIC_CHAIN_CASTER:
                    case NPC_ICE_STORM:
                    case NPC_SQUALL_LINE_SW:
                    case NPC_SQUALL_LINE_SE:
                    case NPC_STORMLING:
                    case NPC_LIGHTNING_CLOUDS_EXTRA_VISUALS:
                    case NPC_LIGHTNING_CLOUDS_EXTRA_VISUALS_BOTTOM:
                        if (Creature* alakir = GetCreature(DATA_ALAKIR))
                            alakir->AI()->JustSummoned(creature);
                        break;
                    case NPC_RELENTLESS_STORM_INITIAL_VEHICLE:
                        _relentlessStormInitialVehicleGUIDs.push_back(creature->GetGUID());
                        break;
                    case NPC_RELENTLESS_STORM:
                        _relentlessStormVehicleGUIDs.push_back(creature->GetGUID());
                        break;
                    case BOSS_ANSHAL:
                    case BOSS_NEZIR:
                    case BOSS_ROHASH:
                        // Every member participates even when a platform is empty.
                        creature->setActive(true);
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
                    case GO_SKYWALL_RAID_CENTER_PLATFORM:
                        if (GetBossState(DATA_ALAKIR) == DONE)
                            go->SetDestructibleState(GO_DESTRUCTIBLE_DESTROYED);
                        break;
                    case GO_SKYWALL_WIND_DRAFT_EFFECT_CENTER:
                        if (GetBossState(DATA_ALAKIR) == DONE)
                            go->UseDoorOrButton();
                        break;
                    default:
                        break;
                }
            }

            void OnCreatureRemove(Creature* creature) override
            {
                switch (creature->GetEntry())
                {
                    case NPC_HURRICANE:
                        std::erase(_hurricaneGUIDs, creature->GetGUID());
                        break;
                    case NPC_RELENTLESS_STORM_INITIAL_VEHICLE:
                        std::erase(_relentlessStormInitialVehicleGUIDs, creature->GetGUID());
                        break;
                    case NPC_RELENTLESS_STORM:
                        std::erase(_relentlessStormVehicleGUIDs, creature->GetGUID());
                        break;
                    default:
                        break;
                }
                InstanceScript::OnCreatureRemove(creature);
            }

            void OnPlayerEnter(Player* player) override
            {
                // The entrance grid does not include Nezir. Load the three
                // platforms before the first pull can start the shared timer.
                if (GetBossState(DATA_CONCLAVE_OF_WIND) != DONE)
                    for (Position const& platform : ConclavePlatforms)
                        instance->LoadGrid(platform.GetPositionX(), platform.GetPositionY());

                if (GetBossState(DATA_ALAKIR) == DONE)
                    player->CastSpell(player, SPELL_SERENITY, true);
            }

            uint32 GetData(uint32 type) const override
            {
                if (type == DATA_JET_STREAMS_DISABLED)
                    return _jetStreamsDisabled;

                return 0;
            }

            bool SetBossState(uint32 type, EncounterState state) override
            {
                if (!InstanceScript::SetBossState(type, state))
                    return false;

                switch (type)
                {
                    case DATA_CONCLAVE_OF_WIND:
                        if (state == IN_PROGRESS)
                        {
                            if (Creature* anshal = GetCreature(DATA_ANSHAL))
                                anshal->AI()->DoZoneInCombat();

                            if (Creature* nezir = GetCreature(DATA_NEZIR))
                                nezir->AI()->DoZoneInCombat();

                            if (Creature* rohash = GetCreature(DATA_ROHASH))
                                rohash->AI()->DoZoneInCombat();

                            events.ScheduleEvent(EVENT_ENERGIZE, 1ms);
                            events.ScheduleEvent(EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH, 80s);
                            events.ScheduleEvent(EVENT_CONCLAVE_AT_FULL_STRENGTH, 90s);
                            events.ScheduleEvent(EVENT_BERSERK_CONCLAVE, 8min);
                        }
                        else
                        {
                            if (GameObject* effect1 = GetGameObject(DATA_SKYWALL_DJIN_TORNADO))
                                effect1->SetGoState(GO_STATE_READY);
                            if (GameObject* effect2 = GetGameObject(DATA_SKYWALL_DJIN_FROST))
                                effect2->SetGoState(GO_STATE_READY);
                            if (GameObject* effect3 = GetGameObject(DATA_SKYWALL_DJIN_HEALING))
                                effect3->SetGoState(GO_STATE_READY);

                            events.CancelEvent(EVENT_ENERGIZE);
                            events.CancelEvent(EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH);
                            events.CancelEvent(EVENT_CONCLAVE_AT_FULL_STRENGTH);
                            events.CancelEvent(EVENT_BERSERK_CONCLAVE);
                            events.CancelEvent(EVENT_ENABLE_JET_STREAMS);
                            _jetStreamsDisabled = false;

                            if (state == FAIL)
                                for (uint32 id : { DATA_ANSHAL, DATA_NEZIR, DATA_ROHASH })
                                    if (Creature* member = GetCreature(id))
                                        if (member->IsEngaged())
                                            member->AI()->EnterEvadeMode(CreatureAI::EVADE_REASON_OTHER);

                            for (ObjectGuid guid : _hurricaneGUIDs)
                            {
                                if (Creature* hurricane = instance->GetCreature(guid))
                                    hurricane->DespawnOrUnsummon(0, 30s);
                            }

                            _hurricaneGUIDs.clear();

                            if (state == DONE)
                            {
                                if (Creature* alakir = GetCreature(DATA_ALAKIR))
                                {
                                    alakir->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                                    alakir->AI()->DoAction(ACTION_CONCLAVE_DEFEATED);
                                }
                            }
                        }
                        break;
                    case DATA_ALAKIR:
                        if (state == FAIL)
                        {
                            _relentlessStormVehicleGUIDs.clear();
                            instance->SetZoneWeather(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, WEATHER_STATE_FINE, 0.0f);
                            instance->SetZoneOverrideLight(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, LIGHT_OVERRIDE_ID_DEFAULT, LIGHT_OVERRIDE_ID_DEFAULT, 3000);
                            for (ObjectGuid guid : _relentlessStormInitialVehicleGUIDs)
                            {
                                if (Creature* vehicle = instance->GetCreature(guid))
                                    vehicle->DespawnOrUnsummon(0, 30s);
                            }
                        }
                        else if (state == DONE)
                        {
                            instance->SetZoneWeather(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, WEATHER_STATE_FOG, 0.0f);
                            instance->SetZoneOverrideLight(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, LIGHT_OVERRIDE_ID_DEFAULT, LIGHT_OVERRIDE_ID_DEFAULT, 3000);
                            for (ObjectGuid guid : _relentlessStormInitialVehicleGUIDs)
                            {
                                if (Creature* vehicle = instance->GetCreature(guid))
                                    vehicle->DespawnOrUnsummon(0);
                            }
                        }
                        break;
                    default:
                        break;
                }

                return true;
            }

            void SetData(uint32 data, uint32 value) override
            {
                switch (data)
                {
                    case DATA_ACID_RAIN_WEATHER:
                        instance->SetZoneWeather(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, value == IN_PROGRESS ? WEATHER_STATE_HEAVY_RAIN : WEATHER_STATE_FOG, value == IN_PROGRESS ? 1.0f : 0.0f);
                        instance->SetZoneOverrideLight(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, LIGHT_OVERRIDE_ID_DEFAULT, value == IN_PROGRESS ? LIGHT_OVERRIDE_ID_ACID_RAIN : LIGHT_OVERRIDE_ID_DEFAULT, 3000);
                        break;
                    default:
                        break;
                }
            }

            ObjectGuid GetGuidData(uint32 type) const override
            {
                switch (type)
                {
                    case DATA_FREE_HURRICANE_VEHICLE:
                        for (ObjectGuid guid : _hurricaneGUIDs)
                        {
                            if (Creature* hurricane = instance->GetCreature(guid))
                                if (hurricane->GetVehicleKit() && hurricane->GetVehicleKit()->GetAvailableSeatCount())
                                    return guid;
                        }
                        break;
                    case DATA_FREE_RELENTLESS_STORM_INITIAL_VEHICLE:
                        for (ObjectGuid guid : _relentlessStormInitialVehicleGUIDs)
                        {
                            if (Creature* storm = instance->GetCreature(guid))
                                if (storm->GetVehicleKit() && storm->GetVehicleKit()->GetAvailableSeatCount())
                                    return guid;
                        }
                        break;
                    case DATA_FREE_RELENTLESS_STORM_VEHICLE:
                        for (ObjectGuid guid : _relentlessStormVehicleGUIDs)
                        {
                            if (Creature* storm = instance->GetCreature(guid))
                                if (storm->GetVehicleKit() && storm->GetVehicleKit()->GetAvailableSeatCount())
                                    return guid;
                        }
                        break;
                    default:
                        break;
                }

                return ObjectGuid::Empty;
            }

            void RecoverFallenBodies()
            {
                // Catch Fall only carries living passengers. A body can also
                // enter below the trigger on login, without a new client event.
                AreaTriggerEntry const* catcher = sAreaTriggerStore.LookupEntry(6281);
                if (!catcher)
                    return;

                float const catchHeight = catcher->Pos.Z + catcher->Box_height * 0.5f;
                for (MapReference const& ref : instance->GetPlayers())
                {
                    Player* player = ref.GetSource();
                    if (!player || !player->IsInWorld() || player->getDeathState() != CORPSE ||
                        player->IsBeingTeleported() || player->GetPositionZ() >= catchHeight)
                        continue;

                    // Keep the body where it fell for battle resurrection. Over
                    // a gap, use the closest outer platform instead.
                    Position dest = player->GetPosition();
                    dest.m_positionZ = instance->GetHeight(player->GetPhaseShift(), dest.GetPositionX(), dest.GetPositionY(), 200.0f, true, 15.0f);
                    if (dest.GetPositionZ() < catchHeight)
                    {
                        dest = EnergizeWorldTriggerPos;
                        for (Position const& platform : ConclavePlatforms)
                            if (player->GetExactDist2dSq(platform) < player->GetExactDist2dSq(dest))
                                dest = platform;
                        dest.SetOrientation(player->GetOrientation());
                    }

                    player->NearTeleportTo(dest);
                }
            }

            void Update(uint32 diff) override
            {
                events.Update(diff);

                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_RECOVER_FALLEN_BODIES:
                            RecoverFallenBodies();
                            events.Repeat(500ms);
                            break;
                        case EVENT_ENERGIZE:
                            if (Creature* trigger = instance->GetCreature(_energizeWorldTriggerGUID))
                                trigger->CastSpell(trigger, SPELL_POWER_GAIN, true);
                            events.Repeat(1s);
                            break;
                        case EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH:
                            if (Creature* trigger = instance->GetCreature(_energizeWorldTriggerGUID))
                                if (trigger->IsAIEnabled())
                                    trigger->AI()->Talk(SAY_ANNOUNCE_ALMOST_FULL_STRENGTH);
                            break;
                        case EVENT_ENABLE_JET_STREAMS:
                            _jetStreamsDisabled = false;
                            break;
                        case EVENT_CONCLAVE_AT_FULL_STRENGTH:
                            _jetStreamsDisabled = true;
                            events.ScheduleEvent(EVENT_ENABLE_JET_STREAMS, 17s + 500ms);
                            if (Creature* anshal = GetCreature(DATA_ANSHAL))
                                anshal->AI()->DoAction(ACTION_CONCLAVE_AT_FULL_STRENGTH);

                            if (Creature* nezir = GetCreature(DATA_NEZIR))
                                nezir->AI()->DoAction(ACTION_CONCLAVE_AT_FULL_STRENGTH);

                            if (Creature* rohash = GetCreature(DATA_ROHASH))
                                rohash->AI()->DoAction(ACTION_CONCLAVE_AT_FULL_STRENGTH);

                            if (Creature* trigger = instance->GetCreature(_energizeWorldTriggerGUID))
                                trigger->CastSpell(trigger, SPELL_POWER_GAIN, true);

                            events.RescheduleEvent(EVENT_ENERGIZE, 23s + 500ms);
                            events.ScheduleEvent(EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH, 1min + 43s + 500ms);
                            events.Repeat(1min + 53s + 500ms);
                            break;
                        case EVENT_BERSERK_CONCLAVE:
                            if (Creature* anshal = GetCreature(DATA_ANSHAL))
                                anshal->CastSpell(anshal, SPELL_BERSERK, true);

                            if (Creature* nezir = GetCreature(DATA_NEZIR))
                                nezir->CastSpell(nezir, SPELL_BERSERK, true);

                            if (Creature* rohash = GetCreature(DATA_ROHASH))
                                rohash->CastSpell(rohash, SPELL_BERSERK, true);
                            break;
                        default:
                            break;
                    }
                }
            }

        protected:
            EventMap events;
            bool _jetStreamsDisabled = false;
            ObjectGuid _energizeWorldTriggerGUID;
            GuidVector _hurricaneGUIDs;
            GuidVector _relentlessStormInitialVehicleGUIDs;
            GuidVector _relentlessStormVehicleGUIDs;
        };

        void OnPlayerLeave(InstanceMap* /*map*/, Player* player) override
        {
            player->RemoveAurasDueToSpell(SPELL_SERENITY);
            player->RemoveAurasDueToSpell(SPELL_EYE_OF_THE_STORM);
        }

        InstanceScript* GetInstanceScript(InstanceMap* map) const override
        {
            return new instance_throne_of_the_four_winds_InstanceMapScript(map);
        }
};
}

void AddSC_instance_throne_of_the_four_winds()
{
    using namespace ThroneOfTheFourWinds;
    new instance_throne_of_the_four_winds();
}
