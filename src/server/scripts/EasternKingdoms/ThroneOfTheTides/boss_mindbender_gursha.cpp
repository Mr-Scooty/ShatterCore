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
#include "throne_of_the_tides.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace ThroneOfTheTides::MindbenderGursha
{
enum Spells
{
    SPELL_ENSLAVE_ERUNAK        = 76616,
    SPELL_EMBERSTRIKE           = 76165,
    SPELL_MAGMA_SPLASH          = 76170,
    SPELL_LAVA_BOLT             = 76171,
    SPELL_EARTH_SHARDS          = 84931,
    SPELL_EARTH_SHARDS_PERIODIC = 84935,
    SPELL_PLAYER_VEHICLE        = 76206,
    SPELL_ENSLAVE               = 76207,
    SPELL_ENSLAVE_HEROIC        = 91413,
    SPELL_ENSLAVE_BUFF          = 76213,
    SPELL_DECAPITATION          = 91414,
    SPELL_ABSORB_MAGIC          = 76307,
    SPELL_ABSORB_MAGIC_HEAL     = 76308,
    SPELL_MIND_FOG              = 76234,
    SPELL_MIND_FOG_AURA         = 76230,
    SPELL_UNRELENTING_AGONY     = 76339
};

enum Creatures
{
    NPC_MIND_FOG     = 40861,
    NPC_EARTH_SHARDS = 45469
};

enum Events
{
    EVENT_EMBERSTRIKE = 1,
    EVENT_MAGMA_SPLASH,
    EVENT_LAVA_BOLT,
    EVENT_EARTH_SHARDS,
    EVENT_ENSLAVE,
    EVENT_ABSORB_MAGIC,
    EVENT_MIND_FOG,
    EVENT_UNRELENTING_AGONY
};

enum Actions
{
    ACTION_DETACH = 1,
    ACTION_RESCUED
};

enum Texts
{
    SAY_FREED    = 0,
    SAY_RESCUED  = 1,
    SAY_NEW_HOST = 0,
    SAY_DEATH    = 1,
    SAY_SLAY     = 2
};

// Erunak owns the vehicle. Ghur'sha is its database accessory in seat zero.
struct npc_tott_erunak_stonespeaker : public ScriptedAI
{
    explicit npc_tott_erunak_stonespeaker(Creature* creature) : ScriptedAI(creature), _instance(me->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        _freed = _instance->GetBossState(DATA_MINDBENDER_GURSHA) == DONE;
        if (_freed)
        {
            FreeErunak();
            me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            return;
        }

        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
        if (IsHeroic())
            me->SetCanDualWield(true);

        if (!me->HasAura(SPELL_ENSLAVE_ERUNAK))
            DoCastSelf(SPELL_ENSLAVE_ERUNAK, true);
        _instance->SetBossState(DATA_MINDBENDER_GURSHA, NOT_STARTED);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (_freed)
            return;

        _instance->SetBossState(DATA_MINDBENDER_GURSHA, IN_PROGRESS);
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        _events.ScheduleEvent(EVENT_LAVA_BOLT, 3s, 5s);
        _events.ScheduleEvent(EVENT_MAGMA_SPLASH, 7s, 9s);
        _events.ScheduleEvent(EVENT_EMBERSTRIKE, 11s, 13s);
        _events.ScheduleEvent(EVENT_EARTH_SHARDS, 15s, 17s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        if (_freed)
        {
            damage = 0;
            return;
        }

        uint32 const halfway = me->CountPctFromMaxHealth(50);
        if (me->GetHealth() > halfway && damage < me->GetHealth() - halfway)
            return;

        damage = me->GetHealth() > halfway ? me->GetHealth() - halfway : 0;
        _freed = true;
        _events.Reset();
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        if (Creature* gursha = _instance->GetCreature(DATA_MINDBENDER_GURSHA))
            gursha->AI()->DoAction(ACTION_DETACH);

        FreeErunak();
        Talk(SAY_FREED);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_RESCUED)
        {
            me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            Talk(SAY_RESCUED);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == BOSS_MINDBENDER_GURSHA)
        {
            if (_instance->GetBossState(DATA_MINDBENDER_GURSHA) == DONE)
                summon->DespawnOrUnsummon(1ms);
            return;
        }

        if (summon->GetEntry() == NPC_EARTH_SHARDS)
        {
            summon->CastSpell(summon, SPELL_EARTH_SHARDS_PERIODIC, true);
            summon->DespawnOrUnsummon(10s);
        }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_freed)
            return;

        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        ScriptedAI::EnterEvadeMode(why);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_freed || !UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_EMBERSTRIKE:
                DoCastVictim(SPELL_EMBERSTRIKE);
                _events.Repeat(13s, 16s);
                break;
            case EVENT_MAGMA_SPLASH:
                // These three spells share a recovery category. A cast
                // just finishing must not discard the next scheduled spell.
                if (DoCastVictim(SPELL_MAGMA_SPLASH) == SPELL_FAILED_NOT_READY)
                    _events.Repeat(500ms);
                else
                    _events.Repeat(12s, 16s);
                break;
            case EVENT_LAVA_BOLT:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 60.0f, true))
                    if (DoCast(target, SPELL_LAVA_BOLT) == SPELL_FAILED_NOT_READY)
                    {
                        _events.Repeat(500ms);
                        break;
                    }

                _events.Repeat(7s, 10s);
                break;
            case EVENT_EARTH_SHARDS:
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 60.0f, true))
                    if (DoCast(target, SPELL_EARTH_SHARDS) == SPELL_FAILED_NOT_READY)
                    {
                        _events.Repeat(500ms);
                        break;
                    }

                _events.Repeat(17s, 20s);
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    void FreeErunak()
    {
        me->SetReactState(REACT_PASSIVE);
        me->CombatStop(true);
        me->GetMotionMaster()->Clear();
        me->StopMoving();
        me->RemoveAurasDueToSpell(SPELL_ENSLAVE_ERUNAK);
        me->RemoveAurasOnEvade();
        me->SetFaction(35);
        me->SetStandState(UNIT_STAND_STATE_KNEEL);
    }

    InstanceScript* _instance;
    EventMap _events;
    bool _freed = false;
};

struct boss_mindbender_gursha : public BossAI
{
    explicit boss_mindbender_gursha(Creature* creature) : BossAI(creature, DATA_MINDBENDER_GURSHA) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->RemoveAurasDueToSpell(SPELL_UNRELENTING_AGONY);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_DETACH || _detached)
            return;

        _detached = true;
        me->ExitVehicle();
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(SAY_NEW_HOST);
        DoZoneInCombat();
        events.ScheduleEvent(EVENT_ENSLAVE, 3s);
        events.ScheduleEvent(EVENT_ABSORB_MAGIC, 6s);
        events.ScheduleEvent(EVENT_MIND_FOG, 9s);
        events.ScheduleEvent(EVENT_UNRELENTING_AGONY, 13s);
    }

    void JustEngagedWith(Unit* who) override
    {
        if (_detached)
            BossAI::JustEngagedWith(who);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        if (summon->GetEntry() == NPC_MIND_FOG)
        {
            summon->CastSpell(summon, SPELL_MIND_FOG_AURA, true);
            summon->DespawnOrUnsummon(20s);
        }
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (!_detached)
            return;

        _detached = false;
        ReleaseHost();
        _EnterEvadeMode();
        summons.DespawnAll();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->SetBossState(DATA_MINDBENDER_GURSHA, FAIL);
        if (Creature* erunak = instance->GetCreature(DATA_ERUNAK_STONESPEAKER))
            erunak->DespawnOrUnsummon(0s, 5s);
        me->DespawnOrUnsummon();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ReleaseHost();
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Talk(SAY_DEATH);
        if (Creature* erunak = instance->GetCreature(DATA_ERUNAK_STONESPEAKER))
            erunak->AI()->DoAction(ACTION_RESCUED);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_detached)
            return;

        if (_host)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _host);
            if (player && player->IsAlive() && player->HasAura(DUNGEON_MODE(SPELL_ENSLAVE, SPELL_ENSLAVE_HEROIC), me->GetGUID()) && player->HealthAbovePct(50))
                return;

            ReleaseHost();
        }

        if (!UpdateVictim())
            return;

        events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_ENSLAVE:
            {
                // Leave someone free to break the charm.
                std::list<Unit*> players;
                SelectTargetList(players, 2, SELECT_TARGET_RANDOM, 0, 60.0f, true);
                if (players.size() == 2)
                {
                    Unit* host = players.front();
                    if (!host->IsCharmed() && !host->GetVehicleKit() && !host->GetVehicle() && host->HealthAbovePct(50))
                    {
                        host->CastSpell(host, SPELL_PLAYER_VEHICLE, true);
                        if (host->GetVehicleKit() && DoCast(host, SPELL_ENSLAVE) == SPELL_CAST_OK)
                        {
                            _host = host->GetGUID();
                            me->AttackStop();
                            me->SetReactState(REACT_PASSIVE);
                        }
                        else
                            host->RemoveAurasDueToSpell(SPELL_PLAYER_VEHICLE);
                    }
                }

                events.Repeat(30s);
                break;
            }
            case EVENT_ABSORB_MAGIC:
                DoCastSelf(SPELL_ABSORB_MAGIC);
                events.Repeat(15s, 18s);
                break;
            case EVENT_MIND_FOG:
                DoCastSelf(SPELL_MIND_FOG);
                events.Repeat(20s, 24s);
                break;
            case EVENT_UNRELENTING_AGONY:
                DoCastSelf(SPELL_UNRELENTING_AGONY);
                events.Repeat(25s, 30s);
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    void ReleaseHost()
    {
        if (!_host)
            return;

        if (Player* player = ObjectAccessor::GetPlayer(*me, _host))
        {
            player->RemoveAurasDueToSpell(DUNGEON_MODE(SPELL_ENSLAVE, SPELL_ENSLAVE_HEROIC), me->GetGUID());
            player->RemoveAurasDueToSpell(SPELL_PLAYER_VEHICLE);
        }

        _host.Clear();
        me->ExitVehicle();
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    ObjectGuid _host;
    bool _detached = false;
};

class spell_tott_enslave : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_PLAYER_VEHICLE, SPELL_ENSLAVE_BUFF, SPELL_DECAPITATION });
    }

    void Apply(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_ENSLAVE_BUFF, true);
    }

    void RemoveBuff(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* host = GetTarget();
        bool const expired = GetSpellInfo()->Id == SPELL_ENSLAVE_HEROIC &&
            GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired) && host->HealthAbovePct(50);

        host->RemoveAurasDueToSpell(SPELL_ENSLAVE_BUFF);
        host->RemoveAurasDueToSpell(SPELL_PLAYER_VEHICLE);
        // Removing charm restores the party faction but leaves other units'
        // melee attacks running until they pick a new victim.
        host->ValidateAttackersAndOwnTarget();

        // Only a host still enslaved for the full heroic duration is killed.
        if (expired && host->IsAlive())
            if (Unit* gursha = GetCaster())
                gursha->CastSpell(host, SPELL_DECAPITATION, true);
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_tott_enslave::Apply, EFFECT_1, SPELL_AURA_MOD_CHARM, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove.Register(&spell_tott_enslave::RemoveBuff, EFFECT_1, SPELL_AURA_MOD_CHARM, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_tott_absorb_magic : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_ABSORB_MAGIC_HEAL });
    }

    void CalculateAmount(AuraEffect const* /*effect*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* /*effect*/, DamageInfo& damage, uint32& amount)
    {
        amount = damage.GetDamage();
    }

    void Heal(AuraEffect* effect, DamageInfo& /*damage*/, uint32& amount)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_ABSORB_MAGIC_HEAL, CastSpellExtraArgs(effect).AddSpellBP0(amount * 3));
    }

    void Register() override
    {
        DoEffectCalcAmount.Register(&spell_tott_absorb_magic::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb.Register(&spell_tott_absorb_magic::Absorb, EFFECT_0);
        AfterEffectAbsorb.Register(&spell_tott_absorb_magic::Heal, EFFECT_0);
    }
};
}

void AddSC_boss_mindbender_gursha()
{
    using namespace ThroneOfTheTides;
    using namespace ThroneOfTheTides::MindbenderGursha;
    RegisterThroneOfTheTidesCreatureAI(npc_tott_erunak_stonespeaker);
    RegisterThroneOfTheTidesCreatureAI(boss_mindbender_gursha);
    RegisterSpellScript(spell_tott_enslave);
    RegisterSpellScript(spell_tott_absorb_magic);
}
