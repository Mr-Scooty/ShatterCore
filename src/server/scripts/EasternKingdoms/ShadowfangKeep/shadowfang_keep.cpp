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
#include "shadowfang_keep.h"
#include "DBCStructure.h"
#include "EventMap.h"
#include "GridNotifiersImpl.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "ScriptedEscortAI.h"
#include "Player.h"
#include "InstanceScript.h"

namespace ShadowfangKeep
{
enum GargoyleEvents
{
    EVENT_GARGOYLE_STRIKE = 1,
    EVENT_FEAR
};

enum GargoyleSpells
{
    SPELL_GARGOYLE_STRIKE = 91611, // Lesser Gargoyles only spawn on Heroic
    SPELL_FEAR            = 30615,
    SPELL_FEAR_H          = 12542
};

enum Texts
{
    // Packleader Ivar Bloodfang
    SAY_IVAR_WALDEN_INTRO           = 7,

    // Bloodfang Berserker
    SAY_SHOW_COMMANDER_SPRINGVALE   = 1,

    // DEBUG Announcer
    SAY_ANNOUNCE_GARGOYLES          = 0
};

enum ShadowfangKeepSpells
{
    SPELL_SUMMON_HAUNTING_SPIRIT    = 7067,
    SPELL_SHIELD_OF_BONES_TRIGGERED = 91631
};

// 7057, 91293 - Haunting Spirits
class spell_sfk_haunting_spirits : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_HAUNTING_SPIRIT });
    }

    void CalcPeriodic(AuraEffect const* /*aurEff*/, bool& isPeriodic, int32& amplitude)
    {
        isPeriodic = true;
        amplitude = 5 * IN_MILLISECONDS;
    }

    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        // The spirit appears beside the cursed player even if the servitor has died.
        if (GetTarget()->IsAlive())
            GetTarget()->CastSpell(GetTarget(), SPELL_SUMMON_HAUNTING_SPIRIT, true);
    }

    void Register() override
    {
        DoEffectCalcPeriodic.Register(&spell_sfk_haunting_spirits::CalcPeriodic, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectPeriodic.Register(&spell_sfk_haunting_spirits::OnPeriodic, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

class spell_sfk_shield_of_bones : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHIELD_OF_BONES_TRIGGERED });
    }

    void OnAuraRemoveHandler(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (aurEff->GetAmount() <= 0 && GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::ByEnemySpell))
            if (Unit* caster = GetCaster())
                caster->CastSpell(caster, SPELL_SHIELD_OF_BONES_TRIGGERED, true);
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_sfk_shield_of_bones::OnAuraRemoveHandler, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

class at_sfk_baron_silverlaine_post_floor : public OnlyOnceAreaTriggerScript
{
public:
    at_sfk_baron_silverlaine_post_floor() : OnlyOnceAreaTriggerScript("at_sfk_baron_silverlaine_post_floor") { }

    bool _OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (Creature* berserker = player->FindNearestCreature(NPC_BLOODFANG_BERSERKER, 15.f, true))
            if (berserker->IsAIEnabled())
                berserker->AI()->Talk(SAY_SHOW_COMMANDER_SPRINGVALE, player);

        return true;
    }
};

class at_sfk_outside_troups : public OnlyOnceAreaTriggerScript
{
public:
    at_sfk_outside_troups() : OnlyOnceAreaTriggerScript("at_sfk_outside_troups") { }

    bool _OnTrigger(Player* player, AreaTriggerEntry const* areaTrigger) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
        {
            if (instance->GetBossState(DATA_COMMANDER_SPRINGVALE) != DONE)
                ResetAreaTriggerDone(player, areaTrigger);
            else
                instance->SetData(DATA_OUTSIDE_TROUPS_SPAWN, DONE);
        }

        return true;
    }
};

class at_sfk_outside_ivar_bloodfang : public OnlyOnceAreaTriggerScript
{
public:
    at_sfk_outside_ivar_bloodfang() : OnlyOnceAreaTriggerScript("at_sfk_outside_ivar_bloodfang") { }

    bool _OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (Creature* ivar = player->FindNearestCreature(NPC_PACKLEADER_IVAR_BLOODFANG, 15.f))
            if (ivar->IsAIEnabled())
                ivar->AI()->Talk(SAY_IVAR_WALDEN_INTRO, player);

        return true;
    }
};

class at_sfk_godfrey_intro : public OnlyOnceAreaTriggerScript
{
public:
    at_sfk_godfrey_intro() : OnlyOnceAreaTriggerScript("at_sfk_godfrey_intro") { }

    bool _OnTrigger(Player* player, AreaTriggerEntry const* areaTrigger) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
        {
            if (instance->GetBossState(DATA_LORD_WALDEN) != DONE)
                ResetAreaTriggerDone(player, areaTrigger);
            else
                instance->SetData(DATA_GODFREY_INTRO_SPAWN, DONE);
        }

        return true;
    }
};

// Both groups wait on the parapet above the entrance. Walking underneath them
// must not wake them, even though their templates can fly.
struct npc_sfk_gargoyle : public ScriptedAI
{
    explicit npc_sfk_gargoyle(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (me->GetEntry() == NPC_LESSER_GARGOYLE)
            _events.ScheduleEvent(EVENT_GARGOYLE_STRIKE, 2s, 4s);
        else
            _events.ScheduleEvent(EVENT_FEAR, 5s, 9s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_GARGOYLE_STRIKE:
                DoCastVictim(SPELL_GARGOYLE_STRIKE);
                _events.Repeat(4s, 6s);
                break;
            case EVENT_FEAR:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 20.f, true))
                    DoCast(target, IsHeroic() ? SPELL_FEAR_H : SPELL_FEAR);
                _events.Repeat(15s, 20s);
                break;
            default:
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

class at_sfk_gargoyle_event : public AreaTriggerScript
{
public:
    at_sfk_gargoyle_event() : AreaTriggerScript("at_sfk_gargoyle_event") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger) override
    {
        if (!player->IsAlive() || player->IsGameMaster())
            return false;

        // Triggers 255 and 256 each cover one group of statues. Measure from the
        // trigger centre so the same group wakes from either direction.
        bool awakened = false;
        for (uint32 entry : { NPC_LESSER_GARGOYLE, NPC_STONE_SLEEPER })
        {
            std::list<Creature*> gargoyles;
            player->GetCreatureListWithEntryInGrid(gargoyles, entry, 35.0f);
            for (Creature* gargoyle : gargoyles)
            {
                if (!gargoyle->IsAlive() || gargoyle->IsInEvadeMode() || !gargoyle->HasReactState(REACT_PASSIVE))
                    continue;
                if (!gargoyle->GetHomePosition().IsInDist(trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z, 25.0f))
                    continue;

                gargoyle->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                gargoyle->SetReactState(REACT_AGGRESSIVE);
                gargoyle->EngageWithTarget(player);
                awakened = true;
            }
        }

        if (awakened)
            if (InstanceScript* instance = player->GetInstanceScript())
                if (Creature* announcer = instance->GetCreature(DATA_DEBUG_ANNOUNCER))
                    if (announcer->IsAIEnabled())
                        announcer->AI()->Talk(SAY_ANNOUNCE_GARGOYLES);

        return true;
    }
};
}

void AddSC_shadowfang_keep()
{
    using namespace ShadowfangKeep;
    RegisterShadowfangKeepCreatureAI(npc_sfk_gargoyle);
    RegisterSpellScript(spell_sfk_haunting_spirits);
    RegisterSpellScript(spell_sfk_shield_of_bones);
    new at_sfk_outside_troups();
    new at_sfk_outside_ivar_bloodfang();
    new at_sfk_godfrey_intro();
    new at_sfk_baron_silverlaine_post_floor();
    new at_sfk_gargoyle_event();
}
