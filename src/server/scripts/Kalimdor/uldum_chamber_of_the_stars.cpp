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
#include "DBCStructure.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "uldum_scene.h"

namespace Uldum::Stars
{
enum Exploration
{
    QUEST_THE_THRILL_OF_DISCOVERY   = 27511,
    QUEST_LESSONS_FROM_THE_PAST     = 27541,

    AT_ANCIENT_MECHANISM            = 6284,
    AT_SOUTH_EAST                   = 6286,
    AT_NORTH_WEST                   = 6287,
    AT_NORTH_EAST                   = 6288,
    AT_SOUTH_WEST                   = 6289,

    SPELL_ANCIENT_MECHANISM         = 85362,
    SPELL_SOUTHERN_HIEROGLYPHS      = 85364,
    SPELL_NORTHERN_HIEROGLYPHS      = 85366,
    SPELL_CREATE_SCOUTS_JOURNAL     = 85796,
    SPELL_CREATE_BROKEN_SPECTACLES  = 85798,

    GOSSIP_MENU_SCHNOTTZ_SCOUT      = 12058,
    ITEM_SCOUTS_JOURNAL             = 61930,
    ITEM_BROKEN_SPECTACLES          = 61929
};

class at_uldum_chamber_of_the_stars : public AreaTriggerScript
{
public:
    at_uldum_chamber_of_the_stars() : AreaTriggerScript("at_uldum_chamber_of_the_stars") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger) override
    {
        if (!player->IsAlive() || player->GetQuestStatus(QUEST_THE_THRILL_OF_DISCOVERY) != QUEST_STATUS_INCOMPLETE)
            return false;

        switch (trigger->ID)
        {
            case AT_ANCIENT_MECHANISM:
                player->CastSpell(player, SPELL_ANCIENT_MECHANISM, true);
                break;
            case AT_SOUTH_EAST:
            case AT_SOUTH_WEST:
                player->CastSpell(player, SPELL_SOUTHERN_HIEROGLYPHS, true);
                break;
            case AT_NORTH_EAST:
            case AT_NORTH_WEST:
                player->CastSpell(player, SPELL_NORTHERN_HIEROGLYPHS, true);
                break;
            default:
                return false;
        }
        return true;
    }
};

struct npc_uldum_schnottz_scout : PassiveAI
{
    npc_uldum_schnottz_scout(Creature* creature) : PassiveAI(creature) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != GOSSIP_MENU_SCHNOTTZ_SCOUT || option > 1)
            return false;

        CloseGossipMenuFor(player);
        QuestStatus status = player->GetQuestStatus(QUEST_LESSONS_FROM_THE_PAST);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            return true;

        // The journal is optional and can still be taken after the spectacles.
        if (option == 0 && !player->HasItemCount(ITEM_SCOUTS_JOURNAL, 1, true))
            player->CastSpell(player, SPELL_CREATE_SCOUTS_JOURNAL, true);
        if (option == 1 && !player->HasItemCount(ITEM_BROKEN_SPECTACLES, 1, true))
            player->CastSpell(player, SPELL_CREATE_BROKEN_SPECTACLES, true);
        return true;
    }
};
}

void AddSC_uldum_chamber_of_the_stars()
{
    using namespace Uldum::Stars;
    new at_uldum_chamber_of_the_stars();
    RegisterCreatureAI(npc_uldum_schnottz_scout);
}
