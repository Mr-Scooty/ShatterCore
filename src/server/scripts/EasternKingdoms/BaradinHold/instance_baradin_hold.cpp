/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 3 of the License, or (at your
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

#include "CreatureAI.h"
#include "Battlefield/BattlefieldTB.h"
#include "BattlefieldMgr.h"
#include "ScriptMgr.h"
#include "baradin_hold.h"
#include "Creature.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MapManager.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "World.h"
#include "WorldSession.h"

namespace BaradinHold
{
using namespace Battlefields::TB;

ObjectData const creatureData[] =
{
    { BOSS_ARGALOTH,    DATA_ARGALOTH },
    { BOSS_OCCUTHAR,    DATA_OCCUTHAR },
    { BOSS_ALIZABAL,    DATA_ALIZABAL },
    { 0,                0             }  // END
};

DoorData const doorData[] =
{
    { GO_ARGALOTH_DOOR,  DATA_ARGALOTH, DOOR_TYPE_ROOM },
    { GO_OCCUTHAR_DOOR,  DATA_OCCUTHAR, DOOR_TYPE_ROOM },
    { GO_ALIZABAL_DOOR,  DATA_ALIZABAL, DOOR_TYPE_ROOM },
    { 0,                 0,             DOOR_TYPE_ROOM }  // END
};

class instance_baradin_hold: public InstanceMapScript
{
    public:
        instance_baradin_hold() : InstanceMapScript(BHScriptName, BARADIN_HOLD_MAPID) { }

        void OnPlayerLeave(InstanceMap* /*map*/, Player* player) override
        {
            player->RemoveAurasDueToSpell(SPELL_BARADIN_HOLD_CLOSURE_WARNING);
        }

        struct instance_baradin_hold_InstanceMapScript: public InstanceScript
        {
            instance_baradin_hold_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
            {
                SetHeaders(DataHeader);
                SetBossNumber(EncounterCount);
                LoadObjectData(creatureData, nullptr);
                LoadDoorData(doorData);
            }

            void OnPlayerEnter(Player* player) override
            {
                // A direct login after a realm restart may be the first player
                // on either map. Ensure the battlefield clock is running.
                if (sWorld->getBoolConfig(CONFIG_TOLBARAD_ENABLE) && !sMapMgr->FindMap(BATTLEFIELD_TB_MAPID, 0))
                    sMapMgr->CreateMap(BATTLEFIELD_TB_MAPID, player);
            }

            void OnCreatureCreate(Creature* creature) override
            {
                InstanceScript::OnCreatureCreate(creature);

                switch (creature->GetEntry())
                {
                    case NPC_FEL_FLAMES:
                        // Argaloth already receives JustSummoned for his own
                        // flames. The targeted ones are summoned by players.
                        if (TempSummon* flame = creature->ToTempSummon())
                            if (Creature* argaloth = GetCreature(DATA_ARGALOTH))
                                if (flame->GetSummonerGUID() != argaloth->GetGUID())
                                    argaloth->AI()->JustSummoned(flame);
                        break;
                    default:
                        break;
                }
            }
        };

        InstanceScript* GetInstanceScript(InstanceMap* map) const override
        {
            return new instance_baradin_hold_InstanceMapScript(map);
        }
};

// 6664 - Baradin Hold entrance in Tol Barad
class at_baradin_hold_entrance : public AreaTriggerScript
{
public:
    at_baradin_hold_entrance() : AreaTriggerScript("at_baradin_hold_entrance") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        Battlefield* battlefield = sBattlefieldMgr->GetBattlefieldByBattleId(player->GetMap(), BATTLEFIELD_BATTLEID_TB);
        if (!battlefield || !battlefield->IsEnabled() || player->IsGameMaster())
            return false;

        if (battlefield->IsWarTime())
            player->GetSession()->SendAreaTriggerMessage("Baradin Hold is closed during the battle for Tol Barad.");
        else if (battlefield->GetDefenderTeam() != player->GetTeamId())
            player->GetSession()->SendAreaTriggerMessage("Your faction must control Tol Barad to enter Baradin Hold.");
        else
            return false;

        return true;
    }
};
}

void AddSC_instance_baradin_hold()
{
    using namespace BaradinHold;
    new instance_baradin_hold();
    new at_baradin_hold_entrance();
}
