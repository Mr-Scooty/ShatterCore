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
#include "PassiveAI.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"

namespace ZulAman::Halazzi
{
enum Spells
{
    SPELL_ENRAGE            = 43139,
    SPELL_WATER_TOTEM       = 97499,
    SPELL_REFRESHING_STREAM = 97502,
    SPELL_TRANSFIGURE       = 44054,
    SPELL_WORSHIPPER        = 43573,
    SPELL_SUMMON_LYNX       = 43143,
    SPELL_LIGHTNING_TOTEM   = 43302,
    SPELL_LIGHTNING         = 43301,
    SPELL_FLAME_SHOCK       = 43303,
    SPELL_EARTH_SHOCK       = 43305,
    SPELL_SHRED_ARMOR       = 43243,
    SPELL_LYNX_FLURRY       = 43290,
    SPELL_FLURRY_IMMUNITY   = 97922,
    SPELL_FIXATE            = 97486,
    SPELL_BERSERK           = 45078
};

enum Events
{
    EVENT_ENRAGE = 1,
    EVENT_WATER_TOTEM,
    EVENT_LIGHTNING_TOTEM,
    EVENT_SHOCK,
    EVENT_BERSERK,
    EVENT_SHRED,
    EVENT_FIXATE,
    EVENT_END_FIXATE,
    EVENT_FLURRY
};

enum Misc
{
    NPC_LYNX             = 24143,
    NPC_LIGHTNING_TOTEM  = 24224,
    NPC_WATER_TOTEM      = 52755,
    WORLD_TUNNEL_VISION  = 5861,
    EVENT_TUNNEL_VISION  = 15872,
    ACTION_REUNITE       = 1
};

struct boss_halazzi : public BossAI
{
    boss_halazzi(Creature* creature) : BossAI(creature, DATA_HALAZZI) { }

    void Reset() override
    {
        _Reset();
        if (_avatarHealth)
            me->SetMaxHealth(_avatarHealth);
        me->RemoveAurasDueToSpell(SPELL_WORSHIPPER);
        _split = false;
        _splits = 0;
        _final = false;
        instance->DoUpdateWorldState(WORLD_TUNNEL_VISION, 0);
    }

    void ScheduleTasks() override
    {
        Talk(0);
        instance->TriggerGameEvent(EVENT_TUNNEL_VISION);
        _avatarHealth = me->GetMaxHealth();
        ScheduleAvatar();
        events.ScheduleEvent(EVENT_BERSERK, 10min);
    }

    void ScheduleAvatar()
    {
        events.ScheduleEvent(EVENT_ENRAGE, 8s, 12s);
        events.ScheduleEvent(EVENT_WATER_TOTEM, 5s);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (_split)
        {
            if (me->HealthBelowPctDamaged(20, damage))
            {
                damage = 0;
                DoAction(ACTION_REUNITE);
            }
            return;
        }

        if (_splits < 2 && me->HealthBelowPctDamaged(_splits ? 30 : 60, damage))
        {
            // The triggering hit is consumed by the transformation. Count its avatar
            // damage toward loot eligibility even when a large hit skips to the split.
            uint32 threshold = me->CountPctFromMaxHealth(_splits ? 30 : 60);
            if (attacker && attacker->IsControlledByPlayer() && me->GetHealth() > threshold)
                me->LowerPlayerDamageReq(me->GetHealth() - threshold);
            damage = 0;
            ++_splits;
            _split = true;
            me->InterruptNonMeleeSpells(true);
            events.CancelEvent(EVENT_WATER_TOTEM);
            events.CancelEvent(EVENT_ENRAGE);
            me->RemoveAurasDueToSpell(SPELL_ENRAGE);
            Talk(3);
            // The worshipper and the spirit each have half the avatar's maximum health.
            me->SetMaxHealth(_avatarHealth / 2);
            me->SetFullHealth();
            DoCastSelf(SPELL_TRANSFIGURE, true);
            DoCastSelf(SPELL_WORSHIPPER, true);
            DoCastSelf(SPELL_SUMMON_LYNX, true);
            events.ScheduleEvent(EVENT_SHOCK, 3s);
            events.ScheduleEvent(EVENT_LIGHTNING_TOTEM, 5s);
        }
        else if (_splits == 2 && !_final && me->HealthBelowPctDamaged(25, damage))
        {
            _final = true;
            Talk(2);
            events.ScheduleEvent(EVENT_LIGHTNING_TOTEM, 1s);
        }
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_REUNITE || !_split)
            return;

        _split = false;
        Talk(4);
        events.CancelEvent(EVENT_SHOCK);
        events.CancelEvent(EVENT_LIGHTNING_TOTEM);
        me->InterruptNonMeleeSpells(true);
        me->RemoveAurasDueToSpell(SPELL_WORSHIPPER);
        me->SetMaxHealth(_avatarHealth);
        me->SetHealth(me->CountPctFromMaxHealth(_splits == 1 ? 60 : 30));
        summons.DespawnEntry(NPC_LYNX);
        ScheduleAvatar();
    }

    void SummonedCreatureDies(Creature* summon, Unit*) override
    {
        if (summon->GetEntry() == NPC_LIGHTNING_TOTEM || summon->GetEntry() == NPC_WATER_TOTEM)
            instance->DoUpdateWorldState(WORLD_TUNNEL_VISION, 1);
        else if (summon->GetEntry() == NPC_LYNX)
            DoAction(ACTION_REUNITE);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_ENRAGE:
                DoCastSelf(SPELL_ENRAGE);
                events.Repeat(15s, 20s);
                break;
            case EVENT_WATER_TOTEM:
                DoCastSelf(SPELL_WATER_TOTEM);
                events.Repeat(30s);
                break;
            case EVENT_LIGHTNING_TOTEM:
                DoCastSelf(SPELL_LIGHTNING_TOTEM);
                events.Repeat(12s, 15s);
                break;
            case EVENT_SHOCK:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    DoCast(target, target->IsNonMeleeSpellCast(false) ? SPELL_EARTH_SHOCK : SPELL_FLAME_SHOCK);
                events.Repeat(6s, 8s);
                break;
            case EVENT_BERSERK:
                DoCastSelf(SPELL_BERSERK);
                break;
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(1);
    }

    void JustDied(Unit*) override
    {
        _JustDied();
        Talk(5);
    }

private:
    uint32 _avatarHealth = 0;
    uint8 _splits = 0;
    bool _split = false;
    bool _final = false;
};

struct npc_halazzi_spirit_lynx : public ScriptedAI
{
    npc_halazzi_spirit_lynx(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit*) override
    {
        _events.ScheduleEvent(EVENT_SHRED, 2s);
        _events.ScheduleEvent(EVENT_FIXATE, 1s);
        _events.ScheduleEvent(EVENT_FLURRY, 6s);
    }

    void DamageTaken(Unit*, uint32& damage) override
    {
        if (me->HealthBelowPctDamaged(20, damage))
            if (Creature* boss = me->ToTempSummon()->GetSummonerCreatureBase())
                boss->AI()->DoAction(ACTION_REUNITE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHRED:
                    DoCastVictim(SPELL_SHRED_ARMOR);
                    _events.Repeat(4s);
                    break;
                case EVENT_FIXATE:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    {
                        DoCast(target, SPELL_FIXATE, true);
                        me->GetThreatManager().FixateTarget(target);
                        _events.ScheduleEvent(EVENT_END_FIXATE, 6s);
                    }
                    _events.Repeat(10s);
                    break;
                case EVENT_END_FIXATE:
                    me->GetThreatManager().ClearFixate();
                    break;
                case EVENT_FLURRY:
                    DoCastSelf(SPELL_LYNX_FLURRY, true);
                    DoCastSelf(SPELL_FLURRY_IMMUNITY, true);
                    _events.Repeat(15s);
                    break;
            }
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

// Both Halazzi and Daakara use the lightning totem.
struct npc_zulaman_totem : public PassiveAI
{
    npc_zulaman_totem(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit*) override
    {
        // These are creature summons. Their health is encoded in the summoning spell.
        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(me->GetUInt32Value(UNIT_CREATED_BY_SPELL)))
        {
            me->SetMaxHealth(spell->Effects[EFFECT_0].CalcValue());
            me->SetFullHealth();
        }
        if (me->GetEntry() == NPC_WATER_TOTEM)
            DoCastSelf(SPELL_REFRESHING_STREAM, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->GetEntry() != NPC_LIGHTNING_TOTEM)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        if (Creature* boss = me->ToTempSummon()->GetSummonerCreatureBase())
            if (Unit* target = boss->AI()->SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                DoCast(target, SPELL_LIGHTNING);
        _timer = 2500;
    }

private:
    uint32 _timer = 1500;
};
}

void AddSC_boss_halazzi()
{
    using namespace ZulAman;
    using namespace ZulAman::Halazzi;
    RegisterZulAamanCreatureAI(boss_halazzi);
    RegisterZulAamanCreatureAI(npc_halazzi_spirit_lynx);
    RegisterZulAamanCreatureAI(npc_zulaman_totem);
}
