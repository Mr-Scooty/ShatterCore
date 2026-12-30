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
#include "Player.h"

class at_duskwither_spire_orb : public AreaTriggerScript
{
public:
    at_duskwither_spire_orb() : AreaTriggerScript("at_duskwither_spire_orb") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        // Only ghosts need the automatic teleport. Everyone else clicks the orb.
        return !player->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST);
    }
};

void AddSC_eversong_woods()
{
    new at_duskwither_spire_orb();
}
