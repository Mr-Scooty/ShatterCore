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
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "halls_of_origination.h"
#include <array>

namespace HallsOfOrigination::Isiset
{
enum Spells
{
    SPELL_SUPERNOVA                 = 74136,
    SPELL_SUPERNOVA_EFFECT          = 74137,
    SPELL_VEIL_OF_SKY_DAMAGE        = 79370,
    SPELL_MIRROR_IMAGE_STARRY_SKY   = 69941,
    SPELL_ASTRAL_SHIFT              = 74312,
    SPELL_ASTRAL_SHIFT_EXPLOSION    = 74333,
    SPELL_EXPLOSION_VISUAL          = 74331,
    SPELL_STARRY_SKY_VISUAL         = 74149,
    SPELL_IMAGE_EXPLOSION           = 74301,
    SPELL_ORB_VISUAL                = 74356,
    SPELL_ARCANE_BARRAGE           = 74374,
    SPELL_CALL_OF_SKY              = 90750,
    SPELL_ENERGY_FLUX              = 90735,
    SPELL_ENERGY_FLUX_TRIGGER      = 90741,
    SPELL_ENERGY_FLUX_PERIODIC     = 74044
};

enum Creatures
{
    NPC_STARRY_SKY                 = 39681,
    NPC_ASTRAL_RAIN                = 39720,
    NPC_CELESTIAL_CALL             = 39721,
    NPC_VEIL_OF_SKY                = 39722,
    NPC_ASTRAL_SHIFT_EXPLOSION     = 39787,
    NPC_CELESTIAL_FAMILIAR         = 39795,
    NPC_ISISET_SPATIAL_FLUX        = 48707,
    NPC_ISISET_ENERGY_FLUX         = 48709
};

enum Texts
{
    SAY_AGGRO,
    SAY_SUPERNOVA,
    SAY_SUPERNOVA_WARNING,
    SAY_PLAYER_KILL,
    SAY_DEATH
};

enum Events
{
    EVENT_ASTRAL_RAIN = 1,
    EVENT_CELESTIAL_CALL,
    EVENT_VEIL_OF_SKY,
    EVENT_SUPERNOVA,
    EVENT_REAPPEAR,
    EVENT_CHECK_IMAGES,
    EVENT_ACTIVATE,
    EVENT_IMAGE_ABILITY,
    EVENT_ARCANE_BARRAGE
};

struct Aspect
{
    uint32 Entry;
    uint32 Event;
    uint32 StarrySky;
    uint32 MirrorImage;
    uint32 Visual;
    std::array<uint32, 3> Spells;
};

// The direction of each spawn is relative to Isiset. Each successive
// split removes a row and advances the remaining abilities by one rank.
static constexpr Aspect Aspects[] =
{
    { NPC_ASTRAL_RAIN,    EVENT_ASTRAL_RAIN,    69939, 74262, 74265, { 74134, 74365, 74371 } },
    { NPC_CELESTIAL_CALL, EVENT_CELESTIAL_CALL, 69936, 74263, 74289, { 74362, 74355, 74364 } },
    { NPC_VEIL_OF_SKY,    EVENT_VEIL_OF_SKY,    69940, 74261, 74266, { 74133, 74372, 74373 } }
};

static Aspect const* GetAspect(uint32 entry)
{
    for (Aspect const& aspect : Aspects)
        if (aspect.Entry == entry)
            return &aspect;

    return nullptr;
}

struct boss_isiset : public BossAI
{
    boss_isiset(Creature* creature) : BossAI(creature, DATA_ISISET) { }

    void Reset() override
    {
        _Reset();
        _defeated.fill(0);
        _rank = 0;
        _splitting = false;
        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->RemoveAurasDueToSpell(SPELL_ASTRAL_SHIFT);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(SAY_AGGRO);
        if (IsHeroic())
            DoCastSelf(SPELL_CALL_OF_SKY, true);
        ScheduleAbilities();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        Disengage();
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_PLAYER_KILL, victim);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Disengage();
        _JustDied();
        Talk(SAY_DEATH);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_ISISET_PHASE ? _rank : 0;
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        switch (summon->GetEntry())
        {
            case NPC_STARRY_SKY:
                summon->CastSpell(summon, SPELL_STARRY_SKY_VISUAL, true);
                break;
            case NPC_ASTRAL_SHIFT_EXPLOSION:
                summon->CastSpell(summon, SPELL_EXPLOSION_VISUAL, true);
                break;
            case NPC_CELESTIAL_FAMILIAR:
                DoZoneInCombat(summon);
                break;
            default:
                if (GetAspect(summon->GetEntry()))
                {
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, summon, 1);
                    DoZoneInCombat(summon);
                }
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        // Only the first image killed by a simultaneous hit removes an
        // ability. Using death here also covers hits during the spawn visual.
        if (!_splitting || !GetAspect(summon->GetEntry()) || _rank >= _defeated.size() || _defeated[_rank])
            return;

        _defeated[_rank] = summon->GetEntry();
        summon->CastSpell(summon, SPELL_IMAGE_EXPLOSION, true);
        for (ObjectGuid guid : summons)
            if (Creature* image = ObjectAccessor::GetCreature(*me, guid))
                if (GetAspect(image->GetEntry()))
                {
                    image->SetReactState(REACT_PASSIVE);
                    image->InterruptNonMeleeSpells(false);
                    image->AttackStop();
                    image->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, image);
                }

        events.CancelEvent(EVENT_CHECK_IMAGES);
        events.ScheduleEvent(EVENT_REAPPEAR, 2s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        if (_splitting)
        {
            damage = 0;
            return;
        }

        if (_rank >= _defeated.size())
            return;

        uint32 threshold = me->CountPctFromMaxHealth(_rank ? 33 : 66);
        if (me->GetHealth() > threshold && damage < me->GetHealth() - threshold)
            return;

        damage = me->GetHealth() > threshold ? me->GetHealth() - threshold : 0;
        _splitting = true;
        events.Reset();
        me->InterruptNonMeleeSpells(false);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_UPDATE_PRIORITY, me, 0);

        for (Aspect const& aspect : Aspects)
            me->RemoveAurasDueToSpell(sSpellMgr->GetSpellIdForDifficulty(aspect.Spells[_rank], me));

        DoCastSelf(SPELL_ASTRAL_SHIFT_EXPLOSION, true);
        DoCastSelf(SPELL_MIRROR_IMAGE_STARRY_SKY, true);
        for (Aspect const& aspect : Aspects)
            if (HasAspect(aspect))
            {
                DoCastSelf(aspect.StarrySky, true);
                DoCastSelf(aspect.MirrorImage, true);
            }

        DoCastSelf(SPELL_ASTRAL_SHIFT, true);
        events.ScheduleEvent(EVENT_CHECK_IMAGES, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || !CheckInRoom())
            return;

        events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHECK_IMAGES:
                    // A missing or prematurely despawned set of images must
                    // not leave Isiset permanently hidden in combat.
                    if (!HasLivingImage())
                    {
                        EnterEvadeMode(EVADE_REASON_OTHER);
                        return;
                    }
                    events.Repeat(2s);
                    break;
                case EVENT_REAPPEAR:
                    for (Aspect const& aspect : Aspects)
                        summons.DespawnEntry(aspect.Entry);
                    ++_rank;
                    _splitting = false;
                    me->RemoveAurasDueToSpell(SPELL_ASTRAL_SHIFT);
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                    me->SetReactState(REACT_AGGRESSIVE);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_UPDATE_PRIORITY, me, 1);
                    ScheduleAbilities();
                    break;
                case EVENT_SUPERNOVA:
                    Talk(SAY_SUPERNOVA);
                    Talk(SAY_SUPERNOVA_WARNING);
                    DoCastSelf(SPELL_SUPERNOVA);
                    events.Repeat(45s, 50s);
                    break;
                case EVENT_ASTRAL_RAIN:
                case EVENT_CELESTIAL_CALL:
                case EVENT_VEIL_OF_SKY:
                    for (Aspect const& aspect : Aspects)
                        if (eventId == aspect.Event)
                            DoCastSelf(aspect.Spells[_rank]);
                    if (eventId == EVENT_ASTRAL_RAIN)
                        events.Repeat(15s, 19s);
                    else if (eventId == EVENT_CELESTIAL_CALL)
                        events.Repeat(26s, 30s);
                    else
                        events.Repeat(20s, 25s);
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }

        if (!_splitting)
            DoMeleeAttackIfReady();
    }

private:
    void Disengage()
    {
        for (ObjectGuid guid : summons)
            if (Creature* image = ObjectAccessor::GetCreature(*me, guid))
                if (GetAspect(image->GetEntry()))
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, image);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    bool HasLivingImage() const
    {
        for (ObjectGuid guid : summons)
            if (Creature* image = ObjectAccessor::GetCreature(*me, guid))
                if (GetAspect(image->GetEntry()) && image->IsAlive())
                    return true;
        return false;
    }

    bool HasAspect(Aspect const& aspect) const
    {
        return _defeated[0] != aspect.Entry && _defeated[1] != aspect.Entry;
    }

    void ScheduleAbilities()
    {
        for (Aspect const& aspect : Aspects)
        {
            if (!HasAspect(aspect))
                continue;

            if (aspect.Event == EVENT_ASTRAL_RAIN)
                events.ScheduleEvent(aspect.Event, 4s, 6s);
            else if (aspect.Event == EVENT_CELESTIAL_CALL)
                events.ScheduleEvent(aspect.Event, 7s);
            else
                events.ScheduleEvent(aspect.Event, 8s, 10s);
        }
        events.ScheduleEvent(EVENT_SUPERNOVA, 12s, 17s);
    }

    std::array<uint32, 2> _defeated = {};
    uint8 _rank = 0;
    bool _splitting = false;
};

struct npc_isiset_mirror_image : public ScriptedAI
{
    npc_isiset_mirror_image(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnkillable(false);
        if (Creature* isiset = summoner->ToCreature())
            _rank = isiset->AI()->GetData(DATA_ISISET_PHASE);

        if (Aspect const* aspect = GetAspect(me->GetEntry()))
            DoCastSelf(aspect->Visual, true);
        _events.ScheduleEvent(EVENT_ACTIVATE, 2s);
        _events.ScheduleEvent(EVENT_IMAGE_ABILITY, 4s, 6s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_ACTIVATE:
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
                break;
            case EVENT_IMAGE_ABILITY:
                if (me->GetEntry() == NPC_CELESTIAL_CALL)
                {
                    DoCastSelf(SPELL_ARCANE_BARRAGE);
                    _events.Repeat(8s, 10s);
                }
                else if (Aspect const* aspect = GetAspect(me->GetEntry()))
                {
                    DoCastSelf(aspect->Spells[_rank]);
                    if (aspect->Entry == NPC_ASTRAL_RAIN)
                        _events.Repeat(16s, 19s);
                }
                break;
        }

        if (me->HasReactState(REACT_AGGRESSIVE) && UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    uint32 _rank = 0;
};

struct npc_celestial_familiar : public ScriptedAI
{
    npc_celestial_familiar(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_ORB_VISUAL, true);
        _events.ScheduleEvent(EVENT_ARCANE_BARRAGE, 4s, 6s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_events.ExecuteEvent() == EVENT_ARCANE_BARRAGE)
        {
            DoCastSelf(SPELL_ARCANE_BARRAGE);
            _events.Repeat(6s, 7s);
        }
    }

private:
    EventMap _events;
};

// Heroic. The stationary portal selects a new player for each six-second
// beam. The moving endpoint deals damage to players close to it.
struct npc_isiset_spatial_flux : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void UpdateAI(uint32 diff) override
    {
        _timer -= Milliseconds(diff);
        if (_timer <= 0ms)
        {
            DoCastSelf(SPELL_ENERGY_FLUX);
            _timer = 15s;
        }
    }

private:
    Milliseconds _timer = 8s;
};

struct npc_isiset_energy_flux : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void IsSummonedBy(Unit* summoner) override
    {
        if (Creature* isiset = me->GetInstanceScript()->GetCreature(DATA_ISISET))
            isiset->AI()->JustSummoned(me);

        _target = summoner->GetGUID();
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetSpeedRate(MOVE_RUN, 0.6f);
        DoCastSelf(SPELL_ENERGY_FLUX_TRIGGER, true);
        DoCastSelf(SPELL_ENERGY_FLUX_PERIODIC, true);
    }

    void UpdateAI(uint32 diff) override
    {
        _timer -= Milliseconds(diff);
        if (_timer <= 0ms)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, _target))
                if (player->IsAlive() && me->GetExactDist2d(player) > 0.5f)
                    me->GetMotionMaster()->MovePoint(0, player->GetPosition());
            _timer = 400ms;
        }
    }

private:
    ObjectGuid _target;
    Milliseconds _timer = 0ms;
};

// 90755 - Call of Sky
class spell_isiset_call_of_sky : public SpellScript
{
    void OpenPortal(SpellEffIndex /*effIndex*/)
    {
        if (WorldLocation const* dest = GetHitDest())
            GetCaster()->SummonCreature(NPC_ISISET_SPATIAL_FLUX, *dest);
    }

    void Register() override
    {
        OnEffectHit.Register(&spell_isiset_call_of_sky::OpenPortal, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 74374, 89886 - Arcane Barrage
// 90735 - Energy Flux
class spell_isiset_random_player : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* object) { return !object->IsPlayer(); });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_isiset_random_player::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 74133, 74372, 74373 - Veil of Sky
class spell_isiset_veil_of_sky : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_VEIL_OF_SKY_DAMAGE });
    }

    void Reflect(AuraEffect* /*aurEff*/, DamageInfo& damageInfo, uint32& absorbAmount)
    {
        Unit* attacker = damageInfo.GetAttacker();
        if (!attacker || attacker == GetTarget() || damageInfo.GetDamageType() != SPELL_DIRECT_DAMAGE ||
            !(damageInfo.GetSchoolMask() & SPELL_SCHOOL_MASK_MAGIC) || !damageInfo.GetSpellInfo() || damageInfo.GetSpellInfo()->Id == SPELL_VEIL_OF_SKY_DAMAGE)
            return;

        int32 damage = CalculatePct(absorbAmount, GetSpellInfo()->Effects[EFFECT_1].BasePoints);
        if (damage)
            GetTarget()->CastSpell(attacker, SPELL_VEIL_OF_SKY_DAMAGE, CastSpellExtraArgs(true).AddSpellBP0(damage));
    }

    void Register() override
    {
        AfterEffectManaShield.Register(&spell_isiset_veil_of_sky::Reflect, EFFECT_0);
    }
};

// 74137 - Supernova disorient
// 76670, 90758 - Supernova damage
class spell_isiset_supernova_filter : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* object)
        {
            return !object->IsPlayer() || !object->isInFront(caster);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_isiset_supernova_filter::FilterTargets,
            m_scriptSpellId == SPELL_SUPERNOVA_EFFECT ? EFFECT_1 : EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};
}

void AddSC_boss_isiset()
{
    using namespace HallsOfOrigination;
    using namespace HallsOfOrigination::Isiset;
    RegisterHallsOfOriginationCreatureAI(boss_isiset);
    RegisterHallsOfOriginationCreatureAI(npc_celestial_familiar);
    RegisterHallsOfOriginationCreatureAI(npc_isiset_mirror_image);
    RegisterHallsOfOriginationCreatureAI(npc_isiset_spatial_flux);
    RegisterHallsOfOriginationCreatureAI(npc_isiset_energy_flux);
    RegisterSpellScript(spell_isiset_veil_of_sky);
    RegisterSpellScript(spell_isiset_supernova_filter);
    RegisterSpellScript(spell_isiset_call_of_sky);
    RegisterSpellScript(spell_isiset_random_player);
}
