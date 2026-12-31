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
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "zulaman.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "ThreatManager.h"

namespace ZulAman::Daakara
{
enum Spells
{
    SPELL_RING_CHECK       = 97697,
    SPELL_WHIRLWIND        = 17207,
    SPELL_GRIEVOUS_THROW   = 43093,
    SPELL_BEAR             = 42594,
    SPELL_LYNX             = 42607,
    SPELL_EAGLE            = 42606,
    SPELL_DRAGONHAWK       = 42608,
    SPELL_SURGE            = 42402,
    SPELL_OVERPOWER        = 43456,
    SPELL_PARALYSIS        = 43095,
    SPELL_SUMMON_LYNX      = 97686,
    SPELL_FERAL_SWIPE      = 43357,
    SPELL_LYNX_RUSH        = 43153,
    SPELL_CLAW_RAGE        = 43149,
    SPELL_CLAW_HIT         = 43150,
    SPELL_LIGHTNING_TOTEM  = 97930,
    SPELL_FEATHER_CYCLONE  = 43120,
    SPELL_ENERGY_STORM     = 43983,
    SPELL_ZAP              = 43137,
    SPELL_SWEEPING_WINDS   = 97647,
    SPELL_FLAME_WHIRL      = 43213,
    SPELL_FLAME_BREATH     = 43140,
    SPELL_PILLAR           = 43216,
    SPELL_PILLAR_AURA      = 43218
};

enum Events
{
    EVENT_WHIRLWIND = 1,
    EVENT_THROW,
    EVENT_PARALYSIS,
    EVENT_OVERPOWER,
    EVENT_SURGE,
    EVENT_CLAW_RAGE,
    EVENT_STOP_RAGE,
    EVENT_RUSH,
    EVENT_TOTEM,
    EVENT_WINDS,
    EVENT_WHIRL,
    EVENT_BREATH,
    EVENT_PILLAR
};

enum Misc
{
    NPC_CYCLONE     = 24136,
    NPC_PILLAR      = 24187,
    WORLD_RING_OUT  = 5846,
    START_RING_OUT  = 15863
};

// Bounds marked by the four Quad Stalkers on the arena floor.
Position const ArenaCenter = { 120.17f, 706.47f, 45.19f, 1.57f };

struct boss_daakara : public BossAI
{
    boss_daakara(Creature* creature) : BossAI(creature, DATA_DAAKARA) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_intro && who->IsPlayer() && me->IsWithinDistInMap(who, 60.0f))
        {
            _intro = true;
            Talk(0);
        }
        BossAI::MoveInLineOfSight(who);
    }

    void Reset() override
    {
        _Reset();
        _form = 0;
        _ringFailed = false;
        SetCombatMovement(true);
        instance->DoUpdateWorldState(WORLD_RING_OUT, 0);
    }

    void ScheduleTasks() override
    {
        Talk(1);
        instance->TriggerGameEvent(START_RING_OUT);
        events.ScheduleEvent(EVENT_THROW, 5s);
        events.ScheduleEvent(EVENT_WHIRLWIND, 10s);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_RING_CHECK && target->IsPlayer() && me->IsEngaged())
            CheckRing(target);

        if (spell->Id == SPELL_SWEEPING_WINDS && target->GetEntry() == NPC_CYCLONE)
            if (Unit* player = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                target->ToCreature()->GetMotionMaster()->MovePoint(0, player->GetPosition(), false, 10.0f);
    }

    void CheckRing(WorldObject* player)
    {
        if (!_ringFailed && !player->IsWithinBox(ArenaCenter, 10.5f, 17.75f, 6.0f))
        {
            _ringFailed = true;
            instance->DoUpdateWorldState(WORLD_RING_OUT, 1);
        }
    }

    void DamageTaken(Unit*, uint32& damage) override
    {
        if (damage >= me->GetHealth())
        {
            me->GetMap()->DoOnPlayers([this](Player* player)
            {
                if (!player->IsGameMaster() && player->IsAlive())
                    CheckRing(player);
            });
            return;
        }

        if (!_form && me->HealthBelowPctDamaged(80, damage))
            Transform(RAND(SPELL_BEAR, SPELL_LYNX));
        else if ((_form == SPELL_BEAR || _form == SPELL_LYNX) && me->HealthBelowPctDamaged(40, damage))
            Transform(RAND(SPELL_EAGLE, SPELL_DRAGONHAWK));
    }

    void Transform(uint32 form)
    {
        events.Reset();
        me->InterruptNonMeleeSpells(true);
        me->RemoveAurasDueToSpell(SPELL_CLAW_RAGE);
        me->GetThreatManager().ClearFixate();
        if (_form)
            me->RemoveAurasDueToSpell(_form);
        _form = form;
        DoCastSelf(form, true);
        switch (form)
        {
            case SPELL_BEAR:
                Talk(8);
                Talk(13);
                events.ScheduleEvent(EVENT_PARALYSIS, 2500ms);
                events.ScheduleEvent(EVENT_OVERPOWER, 5s);
                events.ScheduleEvent(EVENT_SURGE, 8500ms);
                break;
            case SPELL_LYNX:
                Talk(10);
                Talk(4);
                DoCastSelf(SPELL_SUMMON_LYNX, true);
                events.ScheduleEvent(EVENT_CLAW_RAGE, 4s);
                events.ScheduleEvent(EVENT_RUSH, 12s);
                _rush = 0;
                break;
            case SPELL_EAGLE:
                Talk(9);
                Talk(3);
                SetCombatMovement(false);
                me->GetMotionMaster()->MovePoint(0, ArenaCenter);
                me->GetMap()->DoOnPlayers([this](Player* player)
                {
                    if (player->IsAlive() && !player->IsGameMaster())
                        me->SummonCreature(NPC_CYCLONE, player->GetRandomNearPosition(8.0f), TEMPSUMMON_MANUAL_DESPAWN);
                });
                DoCastSelf(SPELL_ENERGY_STORM, true);
                events.ScheduleEvent(EVENT_WINDS, 1s);
                events.ScheduleEvent(EVENT_TOTEM, 10s);
                break;
            case SPELL_DRAGONHAWK:
                Talk(11);
                Talk(5);
                events.ScheduleEvent(EVENT_BREATH, 2s);
                events.ScheduleEvent(EVENT_PILLAR, 6s);
                events.ScheduleEvent(EVENT_WHIRL, 9s);
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_CYCLONE || summon->GetEntry() == NPC_PILLAR)
        {
            summons.Summon(summon);
            summon->SetReactState(REACT_PASSIVE);
            summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            summon->CastSpell(summon, summon->GetEntry() == NPC_PILLAR ? SPELL_PILLAR_AURA : SPELL_FEATHER_CYCLONE, true);
        }
        else
            BossAI::JustSummoned(summon);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_WHIRLWIND:
                DoCastSelf(SPELL_WHIRLWIND);
                events.Repeat(15s);
                break;
            case EVENT_THROW:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    DoCast(target, SPELL_GRIEVOUS_THROW);
                events.Repeat(15s);
                break;
            case EVENT_PARALYSIS:
                DoCastAOE(SPELL_PARALYSIS);
                events.Repeat(27s);
                break;
            case EVENT_OVERPOWER:
                DoCastVictim(SPELL_OVERPOWER);
                events.Repeat(8s);
                break;
            case EVENT_SURGE:
                if (Unit* target = SelectTarget(SELECT_TARGET_MAXDISTANCE, 0, 0.0f, true))
                    DoCast(target, SPELL_SURGE);
                events.Repeat(8500ms);
                break;
            case EVENT_CLAW_RAGE:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                {
                    me->GetThreatManager().FixateTarget(target);
                    me->GetMotionMaster()->MoveCharge(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
                    DoCastSelf(SPELL_CLAW_RAGE, true);
                    events.ScheduleEvent(EVENT_STOP_RAGE, 5100ms);
                }
                events.ScheduleEvent(EVENT_CLAW_RAGE, 20s);
                break;
            case EVENT_STOP_RAGE:
                me->GetThreatManager().ClearFixate();
                break;
            case EVENT_RUSH:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    DoCast(target, SPELL_LYNX_RUSH);
                _rush = (_rush + 1) % 5;
                events.Repeat(_rush ? 1s : 16s);
                break;
            case EVENT_TOTEM:
                DoCastSelf(SPELL_LIGHTNING_TOTEM);
                events.Repeat(17s);
                break;
            case EVENT_WINDS:
                DoCastAOE(SPELL_SWEEPING_WINDS);
                events.Repeat(9s);
                break;
            case EVENT_BREATH:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                {
                    me->SetFacingToObject(target);
                    DoCast(target, SPELL_FLAME_BREATH);
                }
                events.Repeat(10s);
                break;
            case EVENT_WHIRL:
                DoCastSelf(SPELL_FLAME_WHIRL);
                events.Repeat(12s);
                break;
            case EVENT_PILLAR:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    me->CastSpell(target->GetPosition(), SPELL_PILLAR, false);
                events.Repeat(10s);
                break;
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(2);
    }

    void JustDied(Unit*) override
    {
        _JustDied();
        Talk(12);
    }

private:
    uint32 _form = 0;
    uint8 _rush = 0;
    bool _ringFailed = false;
    bool _intro = false;
};

struct npc_daakara_lynx : public ScriptedAI
{
    npc_daakara_lynx(Creature* creature) : ScriptedAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        if (_timer <= diff)
        {
            DoCastVictim(SPELL_FERAL_SWIPE);
            _timer = 6000;
        }
        else
            _timer -= diff;
        DoMeleeAttackIfReady();
    }

private:
    uint32 _timer = 2000;
};

class spell_daakara_claw_rage : public AuraScript
{
    void Strike(AuraEffect const*)
    {
        PreventDefaultAction();
        Unit* boss = GetTarget();
        if (Unit* target = boss->GetThreatManager().GetFixateTarget())
            boss->CastSpell(target, SPELL_CLAW_HIT, true);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_daakara_claw_rage::Strike, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_daakara_energy_storm : public AuraScript
{
    void Zap(AuraEffect const*, ProcEventInfo&)
    {
        PreventDefaultAction();
        if (Creature* cyclone = GetTarget()->FindNearestCreature(NPC_CYCLONE, 99.0f))
            cyclone->CastSpell(GetTarget(), SPELL_ZAP, true);
    }

    void Register() override
    {
        OnEffectProc.Register(&spell_daakara_energy_storm::Zap, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

class spell_daakara_grievous_throw : public AuraScript
{
    void CheckHealth(AuraEffect const*)
    {
        if (GetTarget()->IsFullHealth())
        {
            PreventDefaultAction();
            Remove();
        }
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_daakara_grievous_throw::CheckHealth, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};
}

void AddSC_boss_daakara()
{
    using namespace ZulAman;
    using namespace ZulAman::Daakara;
    RegisterZulAamanCreatureAI(boss_daakara);
    RegisterZulAamanCreatureAI(npc_daakara_lynx);
    RegisterSpellScript(spell_daakara_claw_rage);
    RegisterSpellScript(spell_daakara_energy_storm);
    RegisterSpellScript(spell_daakara_grievous_throw);
}
