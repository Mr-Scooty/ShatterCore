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

#ifndef DUNGEON_ARCHAEOLOGY_H
#define DUNGEON_ARCHAEOLOGY_H

#include "InstanceScript.h"
#include "Player.h"
#include <sstream>

// A single keystone unlocks the shrine for this copy of the dungeon. The
// reward spell also serves as the instance data key for the quest condition.
template<class Dungeon, uint32 RewardSpell>
struct DungeonArchaeology : public Dungeon
{
    using Dungeon::Dungeon;

    uint32 GetData(uint32 type) const override
    {
        if (type == RewardSpell)
            return _unlocked;

        return Dungeon::GetData(type);
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type != RewardSpell)
            return Dungeon::SetData(type, value);

        if (value && !_unlocked)
        {
            _unlocked = true;
            this->SaveToDB();
            this->DoCastSpellOnPlayers(RewardSpell);
        }
    }

    void OnPlayerEnter(Player* player) override
    {
        Dungeon::OnPlayerEnter(player);
        // The client data already specifies death persistence and removal on leaving the map.
        if (_unlocked && !player->HasAura(RewardSpell))
            player->CastSpell(player, RewardSpell, true);
    }

    void WriteSaveDataMore(std::ostringstream& data) override
    {
        Dungeon::WriteSaveDataMore(data);
        if (_unlocked)
            data << ' ' << RewardSpell;
    }

    void ReadSaveDataMore(std::istringstream& data) override
    {
        Dungeon::ReadSaveDataMore(data);
        // Older saves end after the dungeon's own fields.
        uint32 spell = 0;
        data >> spell;
        _unlocked = spell == RewardSpell;
    }

private:
    bool _unlocked = false;
};

#endif
