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
#include "Containers.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace ZulAman::HexlordMalacrass
{
enum Creatures
{
    NPC_ALYSON     = 24240,
    NPC_SLITHER    = 24242,
    NPC_GAZAKROTH  = 24244,
    NPC_DARKHEART  = 24246,
    NPC_FIRE_NOVA  = 24320,
    NPC_BLOOD_WORM = 52827
};

enum Spells
{
    SPELL_BOLTS          = 43383,
    SPELL_DRAIN_POWER    = 44131,
    SPELL_SIPHON_SOUL    = 43501,
    SPELL_HEROIC_LEAP    = 97521,
    SPELL_SMOKE_BOMB     = 97643,
    SPELL_DECAY          = 61603,
    SPELL_BLOOD_WORMS    = 97628,
    SPELL_WORM_HEAL      = 97630,
    SPELL_NOVA           = 43464,
    SPELL_BACKLASH       = 43523,
    SPELL_FLASH_HEAL     = 43575,
    SPELL_TORRENT        = 33390,
    SPELL_SMITE          = 97510,
    SPELL_SPIT           = 43579,
    SPELL_FIREBOLT       = 43584,
    SPELL_PSYCHIC_WAIL   = 43590,
    SPELL_WAIL_OF_SOULS  = 97511
};

enum Events
{
    EVENT_SPIRIT_BOLTS = 1,
    EVENT_SIPHON,
    EVENT_STOLEN_SPELL,
    EVENT_ATTACK,
    EVENT_HEAL,
    EVENT_SILENCE,
    EVENT_FEAR
};

enum Target { SELF, VICTIM, RANDOM_PLAYER, GROUND, AREA, SINGLE_AREA };

struct StolenSpell
{
    uint32 Spell;
    Target Aim;
};

// Cycle through a shuffled class set during each 30 second siphon.
std::vector<StolenSpell> GetStolenSpells(uint8 playerClass)
{
    switch (playerClass)
    {
        case CLASS_WARRIOR:      return { { 43441, VICTIM }, { 43443, SELF }, { SPELL_HEROIC_LEAP, GROUND } };
        case CLASS_PALADIN:      return { { 43430, SELF }, { 43429, SELF }, { 43451, SELF } };
        case CLASS_HUNTER:       return { { 43444, SELF }, { 43447, SELF }, { 43449, SELF } };
        case CLASS_ROGUE:        return { { SPELL_SMOKE_BOMB, GROUND }, { 43461, VICTIM }, { 43547, SELF } };
        case CLASS_PRIEST:       return { { 43431, SELF }, { 43432, AREA }, { 97640, SINGLE_AREA }, { 97642, RANDOM_PLAYER } };
        case CLASS_DEATH_KNIGHT: return { { 61600, VICTIM }, { SPELL_DECAY, GROUND }, { SPELL_BLOOD_WORMS, SINGLE_AREA } };
        case CLASS_SHAMAN:       return { { 43435, RANDOM_PLAYER }, { 43436, SELF }, { 43548, SELF } };
        case CLASS_MAGE:         return { { 43426, AREA }, { 43428, RANDOM_PLAYER }, { 43427, RANDOM_PLAYER } };
        case CLASS_WARLOCK:      return { { 43439, RANDOM_PLAYER }, { 43522, RANDOM_PLAYER }, { 43440, RANDOM_PLAYER } };
        case CLASS_DRUID:        return { { 97636, SELF }, { 43545, RANDOM_PLAYER }, { 43421, SELF } };
        default:                 return { };
    }
}

Position const ServantPositions[] =
{
    { 109.309f, 923.050f, 33.9726f, 1.55334f },
    { 125.580f, 923.153f, 33.9725f, 1.58825f }
};

struct boss_hexlord_malacrass : public BossAI
{
    boss_hexlord_malacrass(Creature* creature) : BossAI(creature, DATA_HEXLORD_MALACRASS)
    {
        Trinity::Containers::RandomShuffle(_servants);
    }

    void Reset() override
    {
        _Reset();
        _stolen.clear();
        if (instance->GetBossState(DATA_HEXLORD_MALACRASS) != DONE)
            for (size_t i = 0; i < std::size(ServantPositions); ++i)
                me->SummonCreature(_servants[i], ServantPositions[i], TEMPSUMMON_CORPSE_DESPAWN);
    }

    void ScheduleTasks() override
    {
        Talk(0);
        summons.DoZoneInCombat();
        events.ScheduleEvent(EVENT_SPIRIT_BOLTS, 15s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SPIRIT_BOLTS:
                events.CancelEvent(EVENT_STOLEN_SPELL);
                Talk(2);
                DoCastSelf(SPELL_BOLTS);
                events.ScheduleEvent(EVENT_SIPHON, 5s);
                events.ScheduleEvent(EVENT_SPIRIT_BOLTS, 36s);
                break;
            case EVENT_SIPHON:
                DoCastAOE(SPELL_DRAIN_POWER, true);
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                {
                    Talk(3, target);
                    DoCast(target, SPELL_SIPHON_SOUL, true);
                    _stolen = GetStolenSpells(target->getClass());
                    Trinity::Containers::RandomShuffle(_stolen);
                    _next = 0;
                    if (!_stolen.empty())
                        events.ScheduleEvent(EVENT_STOLEN_SPELL, 2s);
                }
                break;
            case EVENT_STOLEN_SPELL:
                CastStolen(_stolen[_next++ % _stolen.size()]);
                events.Repeat(5s);
                break;
        }
    }

    void CastStolen(StolenSpell const& ability)
    {
        switch (ability.Aim)
        {
            case SELF:
                DoCastSelf(ability.Spell);
                break;
            case VICTIM:
                DoCastVictim(ability.Spell);
                break;
            case AREA:
                DoCastAOE(ability.Spell);
                break;
            case SINGLE_AREA:
                DoCastAOE(ability.Spell, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                break;
            case RANDOM_PLAYER:
            case GROUND:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                {
                    if (ability.Aim == GROUND)
                        me->CastSpell(target->GetPosition(), ability.Spell, false);
                    else
                        DoCast(target, ability.Spell);
                }
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit*) override
    {
        if (summon->GetEntry() == _servants[0] || summon->GetEntry() == _servants[1])
            Talk(4);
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
    std::array<uint32, 4> _servants = { NPC_ALYSON, NPC_SLITHER, NPC_GAZAKROTH, NPC_DARKHEART };
    std::vector<StolenSpell> _stolen;
    size_t _next = 0;
};

struct npc_malacrass_servant : public ScriptedAI
{
    npc_malacrass_servant(Creature* creature) : ScriptedAI(creature) { }

    void JustEngagedWith(Unit* who) override
    {
        if (Creature* boss = me->GetInstanceScript()->GetCreature(DATA_HEXLORD_MALACRASS))
            boss->EngageWithTarget(who);

        _events.Reset();
        _events.ScheduleEvent(EVENT_ATTACK, 1s);
        switch (me->GetEntry())
        {
            case NPC_ALYSON:
                _events.ScheduleEvent(EVENT_HEAL, 6s);
                _events.ScheduleEvent(EVENT_SILENCE, 10s);
                break;
            case NPC_DARKHEART:
                _events.ScheduleEvent(EVENT_FEAR, 8s);
                break;
        }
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
            case EVENT_ATTACK:
                if (me->GetEntry() == NPC_DARKHEART)
                    DoCastAOE(SPELL_WAIL_OF_SOULS);
                else if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    DoCast(target, me->GetEntry() == NPC_ALYSON ? SPELL_SMITE : me->GetEntry() == NPC_SLITHER ? SPELL_SPIT : SPELL_FIREBOLT);
                _events.Repeat(me->GetEntry() == NPC_GAZAKROTH ? 1s : me->GetEntry() == NPC_DARKHEART ? 6s : 3s);
                break;
            case EVENT_HEAL:
                if (Unit* target = DoSelectLowestHpFriendly(40.0f, 1))
                    DoCast(target, SPELL_FLASH_HEAL);
                _events.Repeat(8s);
                break;
            case EVENT_SILENCE:
                DoCastAOE(SPELL_TORRENT);
                _events.Repeat(15s);
                break;
            case EVENT_FEAR:
                DoCastAOE(SPELL_PSYCHIC_WAIL);
                _events.Repeat(12s);
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

struct npc_malacrass_summon : public PassiveAI
{
    npc_malacrass_summon(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (me->GetEntry() == NPC_FIRE_NOVA)
        {
            me->SetMaxHealth(20000);
            me->SetFullHealth();
            return;
        }

        me->SetWalk(true);
        me->GetMotionMaster()->MoveFollow(summoner, 0.0f, 0.0f);
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->GetEntry() == NPC_FIRE_NOVA)
        {
            if (_timer > diff)
            {
                _timer -= diff;
                return;
            }
            DoCastAOE(SPELL_NOVA, true);
        }
        else
        {
            Creature* boss = me->GetInstanceScript()->GetCreature(DATA_HEXLORD_MALACRASS);
            if (!boss || !me->IsWithinDistInMap(boss, 1.0f))
                return;
            DoCastAOE(SPELL_WORM_HEAL, true);
        }
        me->DespawnOrUnsummon();
    }

private:
    uint32 _timer = 5000;
};

struct npc_malacrass_snake : public ScriptedAI
{
    npc_malacrass_snake(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (Creature* boss = me->GetInstanceScript()->GetCreature(DATA_HEXLORD_MALACRASS))
            if (boss != summoner)
                boss->AI()->JustSummoned(me);

        DoZoneInCombat();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (_timer <= diff)
        {
            DoCastVictim(RAND(25809, 25810));
            _timer = 8000;
        }
        else
            _timer -= diff;
        DoMeleeAttackIfReady();
    }

private:
    uint32 _timer = 1000;
};

// The player carries the infection, but the worms belong to Malacrass.
class spell_malacrass_blood_worms : public AuraScript
{
    void Spawn(AuraEffect const*)
    {
        PreventDefaultAction();
        if (Unit* caster = GetCaster())
            caster->SummonCreature(NPC_BLOOD_WORM, GetTarget()->GetRandomNearPosition(3.0f), TEMPSUMMON_TIMED_DESPAWN, 30s);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_malacrass_blood_worms::Spawn, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_malacrass_unstable_affliction : public AuraScript
{
    void HandleDispel(DispelInfo* info)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(info->GetDispeller(), SPELL_BACKLASH, true);
    }

    void Register() override
    {
        AfterDispel.Register(&spell_malacrass_unstable_affliction::HandleDispel);
    }
};
}

void AddSC_boss_hex_lord_malacrass()
{
    using namespace ZulAman;
    using namespace ZulAman::HexlordMalacrass;
    RegisterZulAamanCreatureAI(boss_hexlord_malacrass);
    RegisterZulAamanCreatureAI(npc_malacrass_servant);
    RegisterZulAamanCreatureAI(npc_malacrass_summon);
    RegisterZulAamanCreatureAI(npc_malacrass_snake);
    RegisterSpellScript(spell_malacrass_blood_worms);
    RegisterSpellScript(spell_malacrass_unstable_affliction);
}
