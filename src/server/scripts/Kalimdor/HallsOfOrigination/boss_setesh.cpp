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
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellScript.h"
#include "halls_of_origination.h"

namespace HallsOfOrigination::Setesh
{
enum Spells
{
    SPELL_CHAOS_BOLT               = 77069,
    SPELL_CHAOS_BLAST              = 76674,
    SPELL_CHAOS_BLAST_MISSILE      = 76676,
    SPELL_CHAOS_BLAST_AURA         = 76681,
    SPELL_SEED_OF_CHAOS            = 76888,
    SPELL_SEED_OF_CHAOS_VISUAL     = 76865,
    SPELL_SEED_OF_CHAOS_EXPLOSION  = 76870,
    SPELL_REIGN_OF_CHAOS           = 77023,
    SPELL_REIGN_OF_CHAOS_AURA      = 77026,
    SPELL_CHANNEL_CHAOS_PORTAL     = 76784,
    SPELL_NIGHTMARE_PORTAL_VISUAL  = 76714,
    SPELL_SUMMON_VOID_SENTINEL     = 77242,
    SPELL_SUMMON_VOID_SEEKER       = 77271,
    SPELL_SUMMON_VOID_WURM_1       = 77272,
    SPELL_SUMMON_VOID_WURM_2       = 79439,
    SPELL_VOID_BARRIER             = 76959,
    SPELL_CHARGED_FISTS            = 77238,
    SPELL_ANTI_MAGIC_PRISON        = 76903
};

enum Creatures
{
    NPC_REIGN_OF_CHAOS             = 41168,
    NPC_VOID_SENTINEL              = 41208,
    NPC_VOID_SEEKER                = 41148,
    NPC_VOID_WURM                  = 41212
};

enum Events
{
    EVENT_CHAOS_PORTAL = 1,
    EVENT_CHAOS_BLAST,
    EVENT_SEED_OF_CHAOS,
    EVENT_REIGN_OF_CHAOS,
    EVENT_SECOND_WAVE,
    EVENT_THIRD_WAVE,
    EVENT_EXTRA_WAVE,
    EVENT_CHARGED_FISTS,
    EVENT_ANTI_MAGIC_PRISON
};

enum Actions
{
    ACTION_OPEN_PORTAL = 1,
    ACTION_CLOSE_PORTAL
};

enum Texts
{
    SAY_AGGRO,
    SAY_SPECIAL,
    SAY_PLAYER_KILL,
    SAY_DEATH
};

enum Points
{
    POINT_PORTAL = 1,
    POINT_GROUND
};

struct boss_setesh : public BossAI
{
    boss_setesh(Creature* creature) : BossAI(creature, DATA_SETESH) { }

    void AttackStart(Unit* victim) override
    {
        AttackStartCaster(victim, 32.0f);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(SAY_AGGRO);
        events.ScheduleEvent(EVENT_CHAOS_PORTAL, 5s);
        events.ScheduleEvent(EVENT_CHAOS_BLAST, 15s);
        events.ScheduleEvent(EVENT_SEED_OF_CHAOS, 20s);
        events.ScheduleEvent(EVENT_REIGN_OF_CHAOS, 28s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        Disengage();
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        Disengage();
        _JustDied();
        Talk(SAY_DEATH);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_PLAYER_KILL, victim);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.RemoveNotExisting();
        summons.Summon(summon);
        if (summon->GetEntry() == NPC_SETESH_CHAOS_BLAST)
        {
            _blast = summon->GetGUID();
            DoCastSelf(SPELL_CHAOS_BLAST_MISSILE, true);
        }
    }

    ObjectGuid GetGUID(int32 id) const override
    {
        if (id == SPELL_CHANNEL_CHAOS_PORTAL)
            return _portal;
        if (id == SPELL_CHAOS_BLAST_MISSILE)
            return _blast;
        return ObjectGuid::Empty;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || !CheckInRoom())
            return;

        events.Update(diff);
        if (_portal)
        {
            UpdatePortal(diff);
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_CHAOS_PORTAL:
                if (me->HasUnitState(UNIT_STATE_ROOT) || !ChoosePortal())
                    events.Repeat(2s);
                return;
            case EVENT_CHAOS_BLAST:
                DoCastSelf(SPELL_CHAOS_BLAST);
                events.Repeat(18s, 23s);
                return;
            case EVENT_SEED_OF_CHAOS:
                DoCastSelf(SPELL_SEED_OF_CHAOS);
                events.Repeat(22s, 27s);
                return;
            case EVENT_REIGN_OF_CHAOS:
                DoCastSelf(SPELL_REIGN_OF_CHAOS);
                events.Repeat(42s, 48s);
                return;
        }

        // Setesh attacks random players with Chaos Bolt in place of swinging.
        if (me->isAttackReady())
        {
            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 40.0f, true))
            {
                me->SetFacingToObject(target);
                me->SetTarget(target->GetGUID());
                DoCast(target, SPELL_CHAOS_BOLT);
            }
            me->resetAttackTimer();
        }
    }

private:
    bool ChoosePortal()
    {
        // Dormant portals are static spawns and never appear on the threat list.
        std::list<Creature*> portals;
        me->GetCreatureListWithEntryInGrid(portals, NPC_SETESH_CHAOS_PORTAL, 100.0f);
        portals.remove_if([](Creature* portal) { return !portal->IsAlive() || portal->HasAura(SPELL_NIGHTMARE_PORTAL_VISUAL); });
        if (portals.empty())
            return false;

        if (portals.size() > 1)
            portals.remove_if([this](Creature* portal) { return portal->GetGUID() == _lastPortal; });

        Creature* portal = Trinity::Containers::SelectRandomContainerElement(portals);
        _portal = portal->GetGUID();
        _channeling = false;
        _portalTimer = 15s;
        Talk(SAY_SPECIAL);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveCloserAndStop(POINT_PORTAL, portal, 14.0f);
        return true;
    }

    void UpdatePortal(uint32 diff)
    {
        _portalTimer -= Milliseconds(diff);
        Creature* portal = ObjectAccessor::GetCreature(*me, _portal);
        if (portal && portal->IsAlive())
        {
            if (!_channeling && me->GetExactDist2d(portal) <= 15.0f)
            {
                me->GetMotionMaster()->Clear();
                me->StopMoving();
                me->SetFacingToObject(portal);
                if (DoCastSelf(SPELL_CHANNEL_CHAOS_PORTAL) == SPELL_CAST_OK)
                {
                    _channeling = true;
                    _portalTimer = 5s;
                }
            }

            if (_portalTimer > 0ms)
                return;

            if (_channeling)
            {
                portal->AI()->DoAction(ACTION_OPEN_PORTAL);
                _lastPortal = _portal;
            }
        }

        _portal.Clear();
        me->SetReactState(REACT_AGGRESSIVE);
        events.ScheduleEvent(EVENT_CHAOS_PORTAL, _channeling ? 24s : 2s);
    }

    void Disengage()
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        std::list<Creature*> portals;
        me->GetCreatureListWithEntryInGrid(portals, NPC_SETESH_CHAOS_PORTAL, 120.0f);
        for (Creature* portal : portals)
            if (portal->IsAlive())
                portal->AI()->DoAction(ACTION_CLOSE_PORTAL);
    }

    ObjectGuid _portal;
    ObjectGuid _lastPortal;
    ObjectGuid _blast;
    Milliseconds _portalTimer = 0ms;
    bool _channeling = false;
};

struct npc_setesh_chaos_portal : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void Reset() override
    {
        _events.Reset();
        me->RemoveAurasDueToSpell(SPELL_NIGHTMARE_PORTAL_VISUAL);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetImmuneToPC(true);
        me->SetFullHealth();
        me->SetCorpseDelay(1);
        me->SetRespawnDelay(1);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_CLOSE_PORTAL)
        {
            Reset();
            return;
        }

        if (action != ACTION_OPEN_PORTAL)
            return;

        DoCastSelf(SPELL_NIGHTMARE_PORTAL_VISUAL, true);
        if (me->GetMap()->IsHeroic())
        {
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            me->SetImmuneToPC(false);
            DoCastSelf(SPELL_SUMMON_VOID_SENTINEL, true);
            _events.ScheduleEvent(EVENT_SECOND_WAVE, 6s);
        }
        else
        {
            SummonWurms();
            _events.ScheduleEvent(EVENT_SECOND_WAVE, 12s);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void JustSummoned(Creature* summon) override
    {
        if (Creature* setesh = me->GetInstanceScript()->GetCreature(DATA_SETESH))
            setesh->AI()->JustSummoned(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_SECOND_WAVE:
                if (me->GetMap()->IsHeroic())
                {
                    SummonWurms();
                    _events.ScheduleEvent(EVENT_THIRD_WAVE, 10s);
                }
                else
                {
                    DoCastSelf(SPELL_SUMMON_VOID_SEEKER, true);
                    _events.ScheduleEvent(EVENT_THIRD_WAVE, 15s);
                }
                break;
            case EVENT_THIRD_WAVE:
                if (me->GetMap()->IsHeroic())
                {
                    DoCastSelf(SPELL_SUMMON_VOID_SEEKER, true);
                    _events.ScheduleEvent(EVENT_EXTRA_WAVE, 15s);
                }
                else
                {
                    DoCastSelf(SPELL_SUMMON_VOID_SENTINEL, true);
                    Reset();
                }
                break;
            case EVENT_EXTRA_WAVE:
                if (urand(0, 1))
                    DoCastSelf(SPELL_SUMMON_VOID_SEEKER, true);
                else
                    SummonWurms();
                _events.Repeat(15s);
                break;
        }
    }

private:
    void SummonWurms()
    {
        DoCastSelf(SPELL_SUMMON_VOID_WURM_1, true);
        DoCastSelf(SPELL_SUMMON_VOID_WURM_2, true);
    }

    EventMap _events;
};

struct npc_setesh_void_add : public ScriptedAI
{
    npc_setesh_void_add(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        if (me->GetEntry() == NPC_VOID_SENTINEL)
        {
            // The shield is permanent. Starting its indefinite channel would
            // prevent the sentinel from swinging or casting Charged Fists.
            me->AddAura(SPELL_VOID_BARRIER, me);
            _events.ScheduleEvent(EVENT_CHARGED_FISTS, 4s, 6s);
        }
        else if (me->GetEntry() == NPC_VOID_SEEKER)
        {
            me->MakeInterruptable(true);
            _events.ScheduleEvent(EVENT_ANTI_MAGIC_PRISON, 3s, 5s);
        }

        DoZoneInCombat();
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
            case EVENT_CHARGED_FISTS:
                DoCastSelf(SPELL_CHARGED_FISTS);
                _events.Repeat(22s, 26s);
                break;
            case EVENT_ANTI_MAGIC_PRISON:
                if (IsHeroic())
                {
                    DoCastVictim(SPELL_ANTI_MAGIC_PRISON);
                    _events.Repeat(14s, 18s);
                }
                else
                    _events.Repeat(DoCastVictim(SPELL_ANTI_MAGIC_PRISON) == SPELL_CAST_OK ? 30s : 2s);
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

// Force casts put some hazards under the targeted player. Keep those in
// the boss's summon list too so they disappear on a wipe or a kill.
static void TrackHazard(Creature* hazard, Unit* summoner)
{
    if (summoner->GetEntry() != BOSS_SETESH)
        if (Creature* setesh = hazard->GetInstanceScript()->GetCreature(DATA_SETESH))
            setesh->AI()->JustSummoned(hazard);
}

struct npc_setesh_chaos_blast : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        TrackHazard(me, summoner);
        me->m_Events.AddEventAtOffset([blast = me]()
        {
            blast->CastSpell(blast, SPELL_CHAOS_BLAST_AURA, true);
        }, 5s);
    }
};

struct npc_setesh_reign_of_chaos : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void IsSummonedBy(Unit* summoner) override
    {
        TrackHazard(me, summoner);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        DoCastSelf(SPELL_REIGN_OF_CHAOS_AURA, true);
        me->DespawnOrUnsummon(5s);
    }
};

struct npc_setesh_chaos_seed : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetDisableGravity(true);
        DoCastSelf(SPELL_SEED_OF_CHAOS_VISUAL, true);
        Position ground = me->GetPosition();
        ground.m_positionZ = me->GetMap()->GetHeight(me->GetPhaseShift(), ground, true, 30.0f);
        if (ground.GetPositionZ() <= INVALID_HEIGHT)
        {
            me->DespawnOrUnsummon();
            return;
        }
        me->GetMotionMaster()->MovePoint(POINT_GROUND, ground, false, 3.0f);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_GROUND)
        {
            me->SetDisableGravity(false);
            _armed = true;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_armed)
            return;

        _timer -= Milliseconds(diff);
        if (_timer > 0ms)
            return;

        _timer = 200ms;
        if (me->SelectNearestPlayer(3.0f))
        {
            _armed = false;
            me->SetFaction(14);
            me->RemoveAurasDueToSpell(SPELL_SEED_OF_CHAOS_VISUAL);
            DoCastSelf(SPELL_SEED_OF_CHAOS_EXPLOSION, true);
            me->DespawnOrUnsummon(15s);
        }
    }

private:
    bool _armed = false;
    Milliseconds _timer = 0ms;
};

// 76674 - Chaos Blast
class spell_setesh_chaos_blast : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target) { return !target->IsPlayer() || caster->GetExactDist2d(target) < 15.0f; });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_setesh_chaos_blast::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 76676 - Chaos Blast missile
// 76784 - Channel Chaos Portal
class spell_setesh_target : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (Creature* setesh = GetCaster()->ToCreature())
        {
            ObjectGuid guid = setesh->AI()->GetGUID(GetSpellInfo()->Id);
            targets.remove_if([guid](WorldObject* target) { return target->GetGUID() != guid; });
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_setesh_target::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 76888 - Seed of Chaos
class spell_setesh_seed_of_chaos : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        dest.RelocateOffset({ 0.0f, 0.0f, 15.0f, 0.0f });
    }

    void Register() override
    {
        OnDestinationTargetSelect.Register(&spell_setesh_seed_of_chaos::SetDest, EFFECT_0, TARGET_DEST_DEST_RANDOM);
    }
};

// 77061 - Reign of Chaos
class spell_setesh_reign_of_chaos : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The triggered search spell is limited to 20 yards, even when
        // Setesh has moved to a portal across the room from the party.
        targets.clear();
        if (Creature* setesh = GetCaster()->ToCreature())
            if (Unit* target = setesh->AI()->SelectTarget(SELECT_TARGET_RANDOM, 0, 80.0f, true))
                targets.push_back(target);
    }

    void PlaceBubble(SpellEffIndex effIndex)
    {
        // 77060 resolves an area of enemies relative to the forced caster,
        // putting the second bubble on Setesh instead of the chosen player.
        PreventHitDefaultEffect(effIndex);
        if (Player* player = GetHitPlayer())
            GetCaster()->SummonCreature(NPC_REIGN_OF_CHAOS, player->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 5s);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_setesh_reign_of_chaos::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget.Register(&spell_setesh_reign_of_chaos::PlaceBubble, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};
}

void AddSC_boss_setesh()
{
    using namespace HallsOfOrigination;
    using namespace HallsOfOrigination::Setesh;
    RegisterHallsOfOriginationCreatureAI(boss_setesh);
    RegisterHallsOfOriginationCreatureAI(npc_setesh_chaos_portal);
    RegisterHallsOfOriginationCreatureAI(npc_setesh_void_add);
    RegisterHallsOfOriginationCreatureAI(npc_setesh_chaos_blast);
    RegisterHallsOfOriginationCreatureAI(npc_setesh_chaos_seed);
    RegisterHallsOfOriginationCreatureAI(npc_setesh_reign_of_chaos);
    RegisterSpellScript(spell_setesh_chaos_blast);
    RegisterSpellScript(spell_setesh_target);
    RegisterSpellScript(spell_setesh_seed_of_chaos);
    RegisterSpellScript(spell_setesh_reign_of_chaos);
}
