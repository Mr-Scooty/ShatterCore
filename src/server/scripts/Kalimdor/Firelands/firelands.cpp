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

#include "firelands.h"
#include "Containers.h"
#include "Creature.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellScript.h"

namespace Firelands
{
// 101140 - The Runestaff consumes Smouldering on the corpse. Resolve the
// credit at the removal effect so two casters cannot both drain one boss.
class spell_firelands_siphon_essence : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->IsPlayer() && GetCaster()->GetMapId() == 720;
    }

    bool CanDrain(Unit const* target) const
    {
        if (!target || !target->IsCreature() || target->IsAlive() || !target->HasAura(SPELL_SMOULDERING_ESSENCE))
            return false;

        return GetHeartOfFlameProgress(GetCaster()->ToPlayer()) == HeartOfFlameProgress::CollectingEssences;
    }

    SpellCastResult CheckCast()
    {
        return CanDrain(GetExplTargetUnit()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Drain(SpellEffIndex effIndex)
    {
        if (!CanDrain(GetHitUnit()))
        {
            PreventHitDefaultEffect(effIndex);
            return;
        }

        Player* player = GetCaster()->ToPlayer();
        Map const* map = player->GetMap();
        uint32 const count = map->IsHeroic() ? (map->Is25ManRaid() ? urand(9, 11) : urand(6, 8))
            : (map->Is25ManRaid() ? urand(7, 9) : urand(3, 5));
        for (uint32 i = 0; i < count; ++i)
            player->KilledMonsterCredit(NPC_SMOULDERING_ESSENCE);
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_firelands_siphon_essence::CheckCast);
        OnEffectHitTarget.Register(&spell_firelands_siphon_essence::Drain, EFFECT_0, SPELL_EFFECT_REMOVE_AURA);
    }
};

enum TrashSpells
{
    SPELL_IGNITE_ELEMENTAL  = 99916,
    SPELL_FIERY_TORMENT     = 100802
};

// 99916 - Each health threshold should ignite a different member of the
// Pyrelord's pack, even when the first one is still standing next to it.
class spell_firelands_ignite_elemental : public SpellScript
{
    void SelectElemental(WorldObject*& target)
    {
        std::list<Creature*> pack;
        GetCaster()->GetCreatureListWithEntryInGrid(pack, 53732, 30.0f);
        pack.remove_if([](Creature* elemental)
        {
            return !elemental->IsAlive() || elemental->HasAura(SPELL_IGNITE_ELEMENTAL);
        });

        target = pack.empty() ? nullptr : *std::min_element(pack.begin(), pack.end(), [this](Creature* left, Creature* right)
        {
            return GetCaster()->GetExactDistSq(left) < GetCaster()->GetExactDistSq(right);
        });
    }

    void Register() override
    {
        OnObjectTargetSelect.Register(&spell_firelands_ignite_elemental::SelectElemental, EFFECT_0, TARGET_UNIT_TARGET_ALLY);
    }
};

// 100799 - The Flame Archon's channel lashes the closest player on each
// pulse, allowing another player to take over as the fire debuff stacks.
class spell_firelands_fiery_torment : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_FIERY_TORMENT });
    }

    void SelectTarget(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !target->IsPlayer(); });
        if (!targets.empty())
        {
            WorldObject* nearest = *std::min_element(targets.begin(), targets.end(), [this](WorldObject* left, WorldObject* right)
            {
                return GetCaster()->GetExactDistSq(left) < GetCaster()->GetExactDistSq(right);
            });
            targets.assign(1, nearest);
        }
    }

    void Lash(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_FIERY_TORMENT, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_firelands_fiery_torment::SelectTarget, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget.Register(&spell_firelands_fiery_torment::Lash, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 99503 - The Lava stalkers face across the walkway. Activating every
// stalker together leaves no safe section of the bridge.
class spell_firelands_raise_lava : public SpellScript
{
    void SelectSections(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, 3);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_firelands_raise_lava::SelectSections, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class at_fl_ragnaros_spawn : public OnlyOnceAreaTriggerScript
{
public:
    at_fl_ragnaros_spawn() : OnlyOnceAreaTriggerScript("at_fl_ragnaros_spawn") { }

    bool _OnTrigger(Player* player, AreaTriggerEntry const* areaTrigger) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
        {
            if (!instance->CheckRequiredBosses(DATA_RAGNAROS, player))
            {
                ResetAreaTriggerDone(player, areaTrigger);
                return false;
            }

            if (instance->GetBossState(DATA_RAGNAROS) != DONE && instance->GetGuidData(DATA_RAGNAROS).IsEmpty())
                instance->instance->SpawnGroupSpawn(SPAWN_GROUP_ID_RAGNAROS);
        }

        return true;
    }
};
}

void AddSC_firelands()
{
    using namespace Firelands;
    RegisterSpellScript(spell_firelands_siphon_essence);
    RegisterSpellScript(spell_firelands_ignite_elemental);
    RegisterSpellScript(spell_firelands_fiery_torment);
    RegisterSpellScript(spell_firelands_raise_lava);
    new at_fl_ragnaros_spawn();
}
