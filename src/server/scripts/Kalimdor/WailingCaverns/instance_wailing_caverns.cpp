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
#include "Creature.h"
#include "InstanceScript.h"
#include "CreatureAI.h"
#include "wailing_caverns.h"

namespace WailingCaverns
{
ObjectData const creatureData[] =
{
    { NPC_MUYOH,   DATA_MUYOH   },
    { NPC_NARALEX, DATA_NARALEX },
    { 0,           0            }
};

enum Texts
{
    SAY_AT_LAST = 0
};

class instance_wailing_caverns : public InstanceMapScript
{
public:
    instance_wailing_caverns() : InstanceMapScript(WCScriptName, 43) { }

    struct instance_wailing_caverns_InstanceMapScript : public InstanceScript
    {
        instance_wailing_caverns_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, nullptr);
        }

        bool SetBossState(uint32 id, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(id, state))
                return false;

            if (state == DONE && id >= DATA_LORD_COBRAHN && id <= DATA_LORD_SERPENTIS && GetData(DATA_FANGLORDS_DEFEATED))
                if (Creature* muyoh = GetCreature(DATA_MUYOH))
                    muyoh->AI()->Talk(SAY_AT_LAST);

            return true;
        }

        uint32 GetData(uint32 type) const override
        {
            if (type == DATA_FANGLORDS_DEFEATED)
                return GetBossState(DATA_LORD_COBRAHN) == DONE && GetBossState(DATA_LORD_PYTHAS) == DONE &&
                    GetBossState(DATA_LADY_ANACONDRA) == DONE && GetBossState(DATA_LORD_SERPENTIS) == DONE;

            return 0;
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_wailing_caverns_InstanceMapScript(map);
    }

};
}

void AddSC_instance_wailing_caverns()
{
    using namespace WailingCaverns;
    new instance_wailing_caverns();
}
