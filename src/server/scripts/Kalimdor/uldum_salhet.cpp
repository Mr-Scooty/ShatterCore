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
#include "uldum_scene.h"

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

enum SalhetTheTactician
{
    QUEST_SALHET_THE_TACTICIAN = 28277,
    GOSSIP_MENU_SALHET         = 12408,

    NPC_LION                   = 48169,
    NPC_SCAVENGER_LEFT         = 48199,
    NPC_SCAVENGER_RIGHT        = 48209,

    SPELL_START_BATTLE         = 89665,
    SPELL_BATTLE_RIDE          = 89573,
    SPELL_SCAVENGER_CREDIT     = 89608,
    SPELL_CLAW_FLURRY          = 92796,
    SPELL_FIERCE_ROAR          = 89599,

    POINT_ATTACK_RIDGE         = 1,
    POINT_MOVE_LIONS           = 2
};

Position const LionPositions[] =
{
    { -10631.f, -1055.33f, 136.f, 1.52f },
    { -10620.5f, -1053.64f, 137.f, 1.45f },
    { -10626.3f, -1047.47f, 136.f, 1.52f }
};

struct npc_uldum_salhet_tactician : ScriptedAI
{
    npc_uldum_salhet_tactician(Creature* creature) : ScriptedAI(creature) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != GOSSIP_MENU_SALHET || option != 0)
            return false;

        CloseGossipMenuFor(player);
        if (!player->GetVehicle() && player->GetQuestStatus(QUEST_SALHET_THE_TACTICIAN) == QUEST_STATUS_INCOMPLETE)
            me->CastSpell(player, SPELL_START_BATTLE, true);
        return true;
    }
};

// Keep both sides of each player's battle together. The idle lions on
// the ridge and other players' troops are never valid combat targets.
static bool IsOpponent(Creature const* me, Unit const* target)
{
    if (!target || !target->IsAlive() || !me->IsPrivateObject() || target->GetPrivateObjectOwner() != me->GetPrivateObjectOwner())
        return false;

    if (me->GetEntry() == NPC_LION)
        return target->GetEntry() == NPC_SCAVENGER_LEFT || target->GetEntry() == NPC_SCAVENGER_RIGHT;

    return target->GetEntry() == NPC_LION;
}

struct npc_uldum_lion_battle : ScriptedAI
{
    npc_uldum_lion_battle(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
    }

    bool CanAIAttack(Unit const* victim) const override
    {
        return IsOpponent(me, victim);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == POINT_ATTACK_RIDGE && me->GetEntry() != NPC_LION && !me->GetVictim())
            me->DespawnOrUnsummon();
    }

    Creature* FindOpponent(float range, Unit* except = nullptr)
    {
        std::list<Creature*> targets;
        if (me->GetEntry() == NPC_LION)
        {
            me->GetCreatureListWithEntryInGrid(targets, NPC_SCAVENGER_LEFT, range);
            me->GetCreatureListWithEntryInGrid(targets, NPC_SCAVENGER_RIGHT, range);
        }
        else
            me->GetCreatureListWithEntryInGrid(targets, NPC_LION, range);

        Creature* nearest = nullptr;
        for (Creature* target : targets)
            if (target != except && IsOpponent(me, target) && (!nearest || me->GetDistance(target) < me->GetDistance(nearest)))
                nearest = target;
        return nearest;
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->HasUnitState(UNIT_STATE_FLEEING | UNIT_STATE_STUNNED))
            return;

        Unit* victim = me->GetVictim();
        if (!IsOpponent(me, victim))
        {
            _scanTimer -= Milliseconds(diff);
            if (_scanTimer > 0ms)
                return;
            _scanTimer = 250ms;
            if (Creature* target = FindOpponent(me->GetEntry() == NPC_LION ? 9.f : 6.f))
                AttackStart(target);
            return;
        }

        // The spell supplies the attack speed bonus. Its second benefit
        // is one extra weapon strike against a different nearby opponent.
        bool cleave = me->HasAura(SPELL_CLAW_FLURRY) && me->isAttackReady() && me->IsWithinMeleeRange(victim);
        DoMeleeAttackIfReady();
        if (cleave)
            if (Creature* second = FindOpponent(5.f, victim))
                if (me->IsWithinMeleeRange(second))
                    me->AttackerStateUpdate(second, BASE_ATTACK, true);
    }

private:
    Milliseconds _scanTimer = 0ms;
};

struct npc_uldum_lion_camera : SceneCameraAI
{
    npc_uldum_lion_camera(Creature* creature) : SceneCameraAI(creature, QUEST_SALHET_THE_TACTICIAN, SPELL_BATTLE_RIDE, Complete),
        _units(creature) { }

    // The rider controls the action bar. Keep this AI to run the waves.
    void OnCharmed(bool /*isNew*/) override { }

    void Start(Player* /*player*/) override
    {
        At(500ms, [this](Player* player)
        {
            me->NearTeleportTo(-10622.f, -1074.f, 161.f, 1.57f);
            me->SetControlled(true, UNIT_STATE_ROOT);
            for (Position const& pos : LionPositions)
                me->SummonCreature(NPC_LION, pos, TEMPSUMMON_TIMED_DESPAWN, 10min, 0, player->GetGUID());
            Talk(0, player);
        });
        At(5s, [this](Player* player) { Wave(player, 0); });
        EndAt(10min);
    }

    void JustSummoned(Creature* unit) override
    {
        _units.Summon(unit);
    }

    void SummonedCreatureDespawn(Creature* unit) override
    {
        _units.Despawn(unit);
    }

    void SummonedCreatureDies(Creature* unit, Unit* killer) override
    {
        if (unit->GetEntry() != NPC_LION && IsOpponent(unit, killer))
            DoCastSelf(SPELL_SCAVENGER_CREDIT, true);
        unit->DespawnOrUnsummon(2s);
    }

    void Flank(Player* player, bool left)
    {
        for (uint8 i = 0; i < 4; ++i)
        {
            float side = left ? -1.f : 1.f;
            Position pos(-10622.f + side * (33.f + i * 2.f), -1006.f + (i % 2) * 3.f, 130.f, 4.71f);
            me->UpdateGroundPositionZ(pos.m_positionX, pos.m_positionY, pos.m_positionZ);
            if (Creature* enemy = me->SummonCreature(left ? NPC_SCAVENGER_LEFT : NPC_SCAVENGER_RIGHT,
                pos, TEMPSUMMON_TIMED_DESPAWN, 90s, 0, player->GetGUID()))
            {
                Position end(-10622.f + side * (7.f + i), -1064.f, 143.f);
                me->UpdateGroundPositionZ(end.m_positionX, end.m_positionY, end.m_positionZ);
                enemy->GetMotionMaster()->MovePoint(POINT_ATTACK_RIDGE, end, true, 4.f);
            }
        }
    }

    void Wave(Player* player, uint8 wave)
    {
        if (wave < 3)
            Talk(wave + 1, player);
        if (wave != 1)
            Flank(player, true);
        if (wave != 0)
            Flank(player, false);
        At(18s, [this, wave](Player* player) { Wave(player, wave + 1); });
    }

    void MoveLions(Position const& destination)
    {
        if (destination.GetExactDist2d(-10622.f, -1040.f) > 55.f)
            return;

        uint8 i = 0;
        for (ObjectGuid guid : _units)
            if (Creature* lion = ObjectAccessor::GetCreature(*me, guid))
                if (lion->IsAlive() && lion->GetEntry() == NPC_LION)
                {
                    Position pos(destination);
                    pos.m_positionX += (float(i++) - 1.f) * 2.5f;
                    me->UpdateGroundPositionZ(pos.m_positionX, pos.m_positionY, pos.m_positionZ);
                    lion->AttackStop();
                    lion->GetMotionMaster()->MovePoint(POINT_MOVE_LIONS, pos, true, 12.f);
                }
    }

    void ClearActors() override
    {
        _units.DespawnAll();
        SceneCameraAI::ClearActors();
    }

    static void Complete(Player* player)
    {
        player->NearTeleportTo(-10607.f, -1084.f, 155.31f, 2.11f);
    }

private:
    SummonList _units;
};

class spell_uldum_move_lions : public SpellScript
{
    void Move(SpellEffIndex /*index*/)
    {
        if (Creature* camera = GetCaster()->ToCreature())
            if (WorldLocation const* dest = GetHitDest())
                if (npc_uldum_lion_camera* ai = CAST_AI(npc_uldum_lion_camera, camera->AI()))
                    ai->MoveLions(*dest);
    }

    void Register() override
    {
        OnEffectHit.Register(&spell_uldum_move_lions::Move, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// The camera is the force-cast target. Apply the roar to scavengers
// around the individual lions and pull them off the paths to the ridge.
class spell_uldum_fierce_roar : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIERCE_ROAR });
    }

    void Roar(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Creature* lion = GetHitCreature();
        if (!lion || lion->GetEntry() != NPC_LION || lion->GetPrivateObjectOwner() != GetCaster()->GetPrivateObjectOwner())
            return;

        std::list<Creature*> nearby;
        for (uint32 entry : { NPC_SCAVENGER_LEFT, NPC_SCAVENGER_RIGHT })
            lion->GetCreatureListWithEntryInGrid(nearby, entry, 10.f);

        for (Creature* target : nearby)
            if (IsOpponent(lion, target) && !target->HasAura(SPELL_FIERCE_ROAR))
            {
                target->AI()->AttackStart(lion);
                lion->AddAura(SPELL_FIERCE_ROAR, target);
            }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_fierce_roar::Roar, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

enum LegionOutpost
{
    NPC_RAMKAHEN_INFANTRY = 46334,
    NPC_SALHET_RECRUIT    = 46883
};

// The sergeant demonstrates three moves. Salhet gets Osadi wrong every time.
struct npc_uldum_legion_sergeant : PassiveAI
{
    npc_uldum_legion_sergeant(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        _timer -= Milliseconds(diff);
        if (_timer > 0ms)
            return;

        _timer = 3s;
        if (!me->SelectNearestPlayer(40.f))
        {
            _step = 0;
            return;
        }

        if (_step == 2)
        {
            _timer = 1800ms;
            if (Creature* recruit = me->FindNearestCreature(NPC_SALHET_RECRUIT, 20.f))
                recruit->AI()->Talk(0);
        }
        else
        {
            if (_step == 1)
                _timer = 1200ms;
            uint32 emote = _step == 3 ? EMOTE_ONESHOT_PARRY1H : EMOTE_ONESHOT_ATTACK1H;
            Talk(_step == 3 ? 2 : _step);
            me->HandleEmoteCommand(emote);
            std::list<Creature*> soldiers;
            me->GetCreatureListWithEntryInGrid(soldiers, NPC_RAMKAHEN_INFANTRY, 20.f);
            for (Creature* soldier : soldiers)
                soldier->HandleEmoteCommand(emote);
            if (Creature* recruit = me->FindNearestCreature(NPC_SALHET_RECRUIT, 20.f))
                recruit->HandleEmoteCommand(_step == 1 ? EMOTE_ONESHOT_ATTACK_OFF_PIERCE : emote);
        }
        if (++_step == 4)
        {
            _step = 0;
            _timer = 18s;
        }
    }

private:
    uint8 _step = 0;
    Milliseconds _timer = 2s;
};
}

void AddSC_uldum_salhet()
{
    using namespace Uldum::Salhet;
    RegisterCreatureAI(npc_uldum_salhet);
    RegisterSpellScript(spell_uldum_salhet);
    RegisterCreatureAI(npc_uldum_salhet_tactician);
    RegisterCreatureAI(npc_uldum_lion_battle);
    RegisterCreatureAI(npc_uldum_lion_camera);
    RegisterSpellScript(spell_uldum_move_lions);
    RegisterSpellScript(spell_uldum_fierce_roar);
    RegisterCreatureAI(npc_uldum_legion_sergeant);
}
