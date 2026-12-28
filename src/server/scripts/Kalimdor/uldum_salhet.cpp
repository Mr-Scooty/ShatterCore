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
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace Uldum::Salhet
{
enum ShapingUp
{
    AREA_SUNWATCHERS_RIDGE      = 5665,
    QUEST_SHAPING_UP            = 28210,
    QUEST_SALHETS_SECRET        = 28276,
    NPC_SALHET                  = 48022,
    NPC_BLOODSNARL_HYENA        = 45353,
    SPELL_SALHET                = 89298,
    SPELL_SALHET_CHARGE         = 89516,
    SPELL_SALHET_MISS           = 89709
};

// Kamses' "weakest link" follows the player on Sunwatcher's Ridge.
// The actual hyena kills also count if Salhet misses or falls behind.
struct npc_uldum_salhet : ScriptedAI
{
    npc_uldum_salhet(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* owner) override
    {
        me->SetReactState(REACT_DEFENSIVE);
        DoCastSelf(SPELL_SALHET_MISS, true);
        Talk(0, owner);
        me->GetMotionMaster()->MoveFollow(owner, 2.f, DEFAULT_FOLLOW_ANGLE);
    }

    bool CanAIAttack(Unit const* victim) const override
    {
        return victim->GetEntry() == NPC_BLOODSNARL_HYENA;
    }

    void AttackStart(Unit* victim) override
    {
        if (!CanAIAttack(victim))
            return;

        ScriptedAI::AttackStart(victim);
        if (me->GetVictim() == victim && !me->IsWithinMeleeRange(victim))
            DoCast(victim, SPELL_SALHET_CHARGE);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(1);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!UpdateVictim())
            return;
        DoMeleeAttackIfReady();
    }
};

// Rejoin the player after a long flight or a grid unload. A guardian
// must remain in reach to offer the next quest after the last kill.
class spell_uldum_salhet : public AuraScript
{
    void CheckGuardian(AuraEffect const* /*effect*/)
    {
        Unit* owner = GetTarget();
        std::list<Creature*> guardians;
        owner->GetAllMinionsByEntry(guardians, NPC_SALHET);
        for (Creature* salhet : guardians)
            if (salhet->IsAlive())
            {
                _missedPings = 0;
                if (owner->IsAlive() && !owner->IsFlying() && !salhet->IsWithinDistInMap(owner, 45.f))
                {
                    salhet->CombatStop();
                    salhet->NearTeleportTo(owner->GetNearPosition(2.f, DEFAULT_FOLLOW_ANGLE));
                    salhet->GetMotionMaster()->MoveFollow(owner, 2.f, DEFAULT_FOLLOW_ANGLE);
                }
                return;
            }

        if (++_missedPings < 15 || !owner->IsAlive())
            return;

        // Remove the old guardian and his aura before the replacement
        // claims the same summon slot. Both operations affect that slot.
        if (Player* player = owner->ToPlayer())
            player->m_Events.AddEventAtOffset([player]()
            {
                if (player->IsAlive() && !player->HasAura(SPELL_SALHET) && player->GetAreaId() == AREA_SUNWATCHERS_RIDGE
                    && player->GetQuestStatus(QUEST_SHAPING_UP) != QUEST_STATUS_NONE
                    && player->GetQuestStatus(QUEST_SALHETS_SECRET) == QUEST_STATUS_NONE)
                    player->CastSpell(player, SPELL_SALHET, true);
            }, 250ms);
        Remove();
    }

    void RemoveGuardian(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAllMinionsByEntry(NPC_SALHET);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_uldum_salhet::CheckGuardian, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove.Register(&spell_uldum_salhet::RemoveGuardian, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }

    uint8 _missedPings = 0;
};
}

void AddSC_uldum_salhet()
{
    using namespace Uldum::Salhet;
    RegisterCreatureAI(npc_uldum_salhet);
    RegisterSpellScript(spell_uldum_salhet);
}
