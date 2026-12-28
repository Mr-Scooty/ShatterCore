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
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"

namespace Uldum::Landing
{
enum Gobbles
{
    QUEST_GOBBLES                 = 27950,
    NPC_COMMANDER_SCHNOTTZ        = 47159,
    NPC_RITUAL_SCHNOTTZ           = 47249,
    NPC_RITUAL_BELLOC             = 47251,
    NPC_RITUAL_GOBBLES            = 47255,
    SPELL_SUMMON_SCHNOTTZ         = 88108,
    SPELL_SUMMON_BELLOC           = 88109,
    SPELL_RITUAL_PHASE            = 88111,
    SPELL_SEE_IDOLS               = 88112
};

// 88107 - Both actors are personal summons. The existing SmartAI
// waypoints and action lists run the ritual once the player is phased.
class spell_gobbles_initialize : public SpellScript
{
    void HandleScript(SpellEffIndex /*index*/)
    {
        Player* player = GetHitPlayer();
        if (!player || player->GetQuestStatus(QUEST_GOBBLES) != QUEST_STATUS_INCOMPLETE ||
            player->HasAura(SPELL_RITUAL_PHASE) || !player->IsAlive())
            return;

        if (player->CastSpell(player, SPELL_SUMMON_SCHNOTTZ, true) == SPELL_CAST_OK)
        {
            player->CastSpell(player, SPELL_SUMMON_BELLOC, true);
            player->CastSpell(player, SPELL_RITUAL_PHASE, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_gobbles_initialize::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 88108 - Begin at the quest giver's actual location.
class spell_summon_schnottz : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        if (Creature* schnottz = GetCaster()->FindNearestCreature(NPC_COMMANDER_SCHNOTTZ, 10.f))
            dest.Relocate(schnottz->GetPosition());
    }

    void Register() override
    {
        OnDestinationTargetSelect.Register(&spell_summon_schnottz::SetDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

// 88111 - The normal camp is conditional on the absence of this aura.
// Refresh that condition without requiring a subzone change.
class spell_uldum_gobbles_phase : public AuraScript
{
    void Refresh(AuraEffect const*, AuraEffectHandleModes)
    {
        if (GetTarget()->IsInWorld())
            PhasingHandler::OnConditionChange(GetTarget());
    }

    void Cleanup(AuraEffect const*, AuraEffectHandleModes)
    {
        Unit* owner = GetTarget();
        owner->RemoveAurasDueToSpell(SPELL_SEE_IDOLS);
        if (!owner->IsInWorld())
            return;

        // Stop outstanding timed actions before another attempt can start.
        for (uint32 entry : { NPC_RITUAL_SCHNOTTZ, NPC_RITUAL_BELLOC, NPC_RITUAL_GOBBLES })
        {
            std::list<Creature*> actors;
            owner->GetCreatureListWithEntryInGrid(actors, entry, 150.f);
            for (Creature* actor : actors)
                if (actor->GetPrivateObjectOwner() == owner->GetGUID())
                    actor->DespawnOrUnsummon(1ms);
        }
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_uldum_gobbles_phase::Refresh, EFFECT_0, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove.Register(&spell_uldum_gobbles_phase::Cleanup, EFFECT_0, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove.Register(&spell_uldum_gobbles_phase::Refresh, EFFECT_0, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
    }
};

class player_uldum_landing : public PlayerScript
{
public:
    player_uldum_landing() : PlayerScript("player_uldum_landing") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        player->RemoveAurasDueToSpell(SPELL_RITUAL_PHASE);
    }
};
}

void AddSC_uldum_schnottz_landing()
{
    using namespace Uldum::Landing;
    new player_uldum_landing();
    RegisterSpellScript(spell_gobbles_initialize);
    RegisterSpellScript(spell_summon_schnottz);
    RegisterSpellScript(spell_uldum_gobbles_phase);
}
