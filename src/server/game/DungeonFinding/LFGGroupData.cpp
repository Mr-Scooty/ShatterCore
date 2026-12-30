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

#include "LFG.h"
#include "LFGGroupData.h"

namespace lfg
{

LfgGroupData::LfgGroupData(): m_State(LFG_STATE_NONE), m_OldState(LFG_STATE_NONE),
    m_Leader(), m_Dungeon(0), m_KicksLeft(LFG_GROUP_MAX_KICKS), m_VoteKickActive(false)
{ }

LfgGroupData::~LfgGroupData()
{ }

bool LfgGroupData::IsLfgGroup()
{
    return m_OldState != LFG_STATE_NONE;
}

void LfgGroupData::SetState(LfgState state)
{
    switch (state)
    {
        case LFG_STATE_NONE:
            m_Dungeon = 0;
            m_QueueOrigins.clear();
            m_KicksLeft = LFG_GROUP_MAX_KICKS;
            [[fallthrough]];
        case LFG_STATE_FINISHED_DUNGEON:
        case LFG_STATE_DUNGEON:
            m_OldState = state;
            [[fallthrough]];
        default:
            m_State = state;
    }
}

void LfgGroupData::RestoreState()
{
    m_State = m_OldState;
}

void LfgGroupData::AddPlayer(ObjectGuid guid)
{
    m_Players.insert(guid);
}

uint8 LfgGroupData::RemovePlayer(ObjectGuid guid)
{
    m_QueueOrigins.erase(guid);
    GuidSet::iterator it = m_Players.find(guid);
    if (it != m_Players.end())
        m_Players.erase(it);
    return uint8(m_Players.size());
}

void LfgGroupData::RemoveAllPlayers()
{
    m_Players.clear();
    m_QueueOrigins.clear();
}

void LfgGroupData::SetLeader(ObjectGuid guid)
{
    m_Leader = guid;
}

void LfgGroupData::SetDungeon(uint32 dungeon)
{
    if (m_Dungeon != dungeon)
        m_QueueOrigins.clear();
    m_Dungeon = dungeon;
}

void LfgGroupData::SetQueueOrigin(ObjectGuid player, ObjectGuid party, uint32 randomId)
{
    m_QueueOrigins[player] = { party ? party : player, randomId };
}

void LfgGroupData::SetQueueOrigins(QueueOrigins origins, ObjectGuid continuingGroup)
{
    // Replacements see all survivors as a single party. Retain their original
    // premades and random selections, including any personal save exemptions.
    for (auto& [player, origin] : origins)
    {
        if (!origin.party)
            origin.party = player;
        else if (origin.party == continuingGroup)
            if (QueueOrigin const* previous = GetQueueOrigin(player))
                origin = *previous;
    }
    m_QueueOrigins.swap(origins);
}

LfgGroupData::QueueOrigin const* LfgGroupData::GetQueueOrigin(ObjectGuid player) const
{
    auto itr = m_QueueOrigins.find(player);
    return itr != m_QueueOrigins.end() ? &itr->second : nullptr;
}

uint8 LfgGroupData::GetLuckOfTheDrawStacks(ObjectGuid player) const
{
    auto itr = m_QueueOrigins.find(player);
    if (itr == m_QueueOrigins.end())
        return 0;

    uint8 stacks = 0;
    for (auto const& member : m_QueueOrigins)
        if (member.second.party != itr->second.party && ++stacks == 3)
            break;
    return stacks;
}

void LfgGroupData::DecreaseKicksLeft()
{
    if (m_KicksLeft)
      --m_KicksLeft;
}

LfgState LfgGroupData::GetState() const
{
    return m_State;
}

LfgState LfgGroupData::GetOldState() const
{
    return m_OldState;
}

GuidSet const& LfgGroupData::GetPlayers() const
{
    return m_Players;
}

uint8 LfgGroupData::GetPlayerCount() const
{
    return m_Players.size();
}

ObjectGuid LfgGroupData::GetLeader() const
{
    return m_Leader;
}

uint32 LfgGroupData::GetDungeon(bool asId /* = true */) const
{
    if (asId)
        return (m_Dungeon & 0x00FFFFFF);
    else
        return m_Dungeon;
}

uint8 LfgGroupData::GetKicksLeft() const
{
    return m_KicksLeft;
}

void LfgGroupData::SetVoteKick(bool active)
{
    m_VoteKickActive = active;
}

bool LfgGroupData::IsVoteKickActive() const
{
    return m_VoteKickActive;
}

} // namespace lfg
