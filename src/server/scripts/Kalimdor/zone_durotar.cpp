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
#include "CreatureAIImpl.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace Durotar
{
enum VoodooSpells
{
    SPELL_BREW      = 16712, // Special Brew
    SPELL_GHOSTLY   = 16713, // Ghostly
    SPELL_HEX1      = 16707, // Hex
    SPELL_HEX2      = 16708, // Hex
    SPELL_HEX3      = 16709, // Hex
    SPELL_GROW      = 16711, // Grow
    SPELL_LAUNCH    = 16716, // Launch (Whee!)
};

// 17009
class spell_voodoo : public SpellScriptLoader
{
    public:
        spell_voodoo() : SpellScriptLoader("spell_voodoo") { }

        class spell_voodoo_SpellScript : public SpellScript
        {
            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_BREW, SPELL_GHOSTLY, SPELL_HEX1, SPELL_HEX2, SPELL_HEX3, SPELL_GROW, SPELL_LAUNCH });
            }

            void HandleDummy(SpellEffIndex /*effIndex*/)
            {
                uint32 spellid = RAND(SPELL_BREW, SPELL_GHOSTLY, RAND(SPELL_HEX1, SPELL_HEX2, SPELL_HEX3), SPELL_GROW, SPELL_LAUNCH);
                if (Unit* target = GetHitUnit())
                    GetCaster()->CastSpell(target, spellid, false);
            }

            void Register() override
            {
                OnEffectHitTarget.Register(&spell_voodoo_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_voodoo_SpellScript();
        }
};

class spell_zuni_lvl_1_trigger_aura : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), GetSpellInfo()->Effects[EFFECT_0].BasePoints, true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_zuni_lvl_1_trigger_aura::HandleDummy, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

enum ValleyOfTrials
{
    QUEST_LAZY_PEONS       = 25134,
    SPELL_PEON_SLEEPING    = 17743,
    SPELL_AWAKEN_PEON      = 19938,
    GO_LUMBER_PILE         = 175784,
    POINT_LUMBER           = 1
};

struct npc_durotar_lazy_peon : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        _workTime = 0;
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
        DoCastSelf(SPELL_PEON_SLEEPING, true);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        Player* player = caster->ToPlayer();
        if (spell->Id != SPELL_AWAKEN_PEON || !player || _workTime ||
            player->GetQuestStatus(QUEST_LAZY_PEONS) != QUEST_STATUS_INCOMPLETE || !me->HasAura(SPELL_PEON_SLEEPING))
            return;

        _workTime = 60000;
        me->RemoveAurasDueToSpell(SPELL_PEON_SLEEPING);
        Talk(0, player);
        player->KilledMonsterCredit(me->GetEntry());
        if (GameObject* pile = me->FindNearestGameObject(GO_LUMBER_PILE, 35.0f))
            me->GetMotionMaster()->MovePoint(POINT_LUMBER, pile->GetNearPosition(1.0f, pile->GetRelativeAngle(me)));
        else
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_WORK_CHOPWOOD);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_LUMBER && _workTime)
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_WORK_CHOPWOOD);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_workTime)
        {
            if (_workTime <= diff)
            {
                _workTime = 0;
                me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
                me->GetMotionMaster()->MoveTargetedHome();
            }
            else
                _workTime -= diff;
        }
        else if (!me->isMoving() && !me->HasAura(SPELL_PEON_SLEEPING))
            DoCastSelf(SPELL_PEON_SLEEPING, true);
    }

private:
    uint32 _workTime = 0;
};
}

void AddSC_durotar()
{
    using namespace Durotar;
    new spell_voodoo();
    RegisterSpellScript(spell_zuni_lvl_1_trigger_aura);
    RegisterCreatureAI(npc_durotar_lazy_peon);
}
