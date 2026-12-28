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
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "uldum_scene.h"

namespace Uldum::Nahom
{
enum Nahom
{
    QUEST_NAHOM_MUST_HOLD       = 28561,
    QUEST_THE_CYPHER_OF_KESET   = 28500,
    QUEST_THE_DEFENSE_OF_NAHOM  = 28501,
    NPC_SERGEANT                = 49228,
    NPC_CHAMPION                = 45643,
    NPC_ARCHER                  = 45679,
    NPC_NEFERSET_SOUTH          = 45543,
    NPC_NEFERSET_EAST           = 48462,
    NPC_NEFERSET_NORTH          = 48463,
    NPC_ENSORCELED_COLOSSUS     = 45586,
    NPC_GREATER_COLOSSUS        = 48490,
    NPC_ARROW_TARGET            = 48313,
    NPC_LIGHT_TARGET            = 48466,

    SPELL_SUMMON_CAMERA         = 85208,
    SPELL_BATTLE_RIDE           = 89573,
    SPELL_MOVE_INFANTRY         = 85188,
    SPELL_FLAME_ARROWS          = 92721,
    SPELL_EXPLOSIVE_ARROWS      = 89805,
    SPELL_SUNS_RADIANCE         = 92728,
    SPELL_RADIANCE              = 90113,
    SPELL_RADIANCE_EFFECT       = 90118,
    SPELL_DEATH_TRACKER         = 95182,
    SPELL_DEFENSE_FAILED        = 95231,
    SPELL_DEFENSE_CREDIT        = 91824,

    POINT_RAMP                  = 1,
    POINT_MOVE_CHAMPIONS        = 2
};

struct npc_uldum_nahom_salhet : PassiveAI
{
    npc_uldum_nahom_salhet(Creature* creature) : PassiveAI(creature) { }

    void QuestReward(Player* player, Quest const* quest, uint32 /*opt*/) override
    {
        ObjectGuid owner = player->GetGUID();
        switch (quest->GetQuestId())
        {
            case QUEST_NAHOM_MUST_HOLD:
                if (Creature* envoy = me->SummonCreature(NPC_SERGEANT, { -9788.f, -1712.f, 23.f, 3.9f },
                    TEMPSUMMON_TIMED_DESPAWN, 16s, 0, owner))
                {
                    envoy->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    envoy->GetMotionMaster()->MovePoint(0, -9797.f, -1720.f, 25.45f);
                    envoy->m_Events.AddEventAtOffset([envoy]() { envoy->AI()->Talk(0); }, 3s);
                    SayAfter(owner, 0, 8s);
                    SayAfter(owner, 1, 12s);
                }
                break;
            case QUEST_THE_CYPHER_OF_KESET:
                SayAfter(owner, 2, 1s);
                SayAfter(owner, 3, 6s);
                break;
            default:
                break;
        }
    }

    void SayAfter(ObjectGuid owner, uint8 line, Milliseconds delay)
    {
        _events.Schedule(delay, [this, owner, line](TaskContext)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, owner))
                if (me->IsWithinDistInMap(player, 40.f))
                    Talk(line, player);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
    }

private:
    TaskScheduler _events;
};

struct npc_uldum_nahom_sergeant : PassiveAI
{
    npc_uldum_nahom_sergeant(Creature* creature) : PassiveAI(creature) { }

    bool GossipHello(Player* player) override
    {
        if (!me->IsSummon() && !player->GetVehicle() && player->GetQuestStatus(QUEST_THE_DEFENSE_OF_NAHOM) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, SPELL_SUMMON_CAMERA, true);
        return true;
    }
};

static bool IsDefender(uint32 entry)
{
    return entry == NPC_CHAMPION || entry == NPC_ARCHER;
}

static bool IsInvader(uint32 entry)
{
    return entry == NPC_NEFERSET_SOUTH || entry == NPC_NEFERSET_EAST || entry == NPC_NEFERSET_NORTH
        || entry == NPC_ENSORCELED_COLOSSUS || entry == NPC_GREATER_COLOSSUS;
}

// The two formations mirror the guards outside the playable phase.
Position const Champions[] =
{
    { -9766.11f, -1692.51f, 22.34f, 0.75f }, { -9764.04f, -1695.19f, 22.34f, 0.75f },
    { -9761.76f, -1692.58f, 22.34f, 0.75f }, { -9763.82f, -1690.30f, 22.34f, 0.75f },
    { -9762.35f, -1697.43f, 22.34f, 0.75f }, { -9759.74f, -1694.91f, 22.34f, 0.75f }
};

Position const Archers[] =
{
    { -9777.06f, -1701.87f, 22.34f, 0.79f }, { -9774.87f, -1699.71f, 22.34f, 0.70f },
    { -9774.22f, -1704.90f, 22.34f, 0.75f }, { -9771.89f, -1702.69f, 22.34f, 0.75f },
    { -9771.30f, -1707.67f, 22.34f, 0.75f }, { -9768.83f, -1705.43f, 22.34f, 0.79f }
};

struct npc_uldum_nahom_soldier : ScriptedAI
{
    npc_uldum_nahom_soldier(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        if (me->GetEntry() == NPC_ARCHER)
            SetCombatMovement(false);
    }

    bool CanAIAttack(Unit const* victim) const override
    {
        if (!victim || !victim->IsAlive() || !me->IsPrivateObject() || victim->GetPrivateObjectOwner() != me->GetPrivateObjectOwner())
            return false;

        return IsDefender(me->GetEntry()) ? IsInvader(victim->GetEntry()) : IsDefender(victim->GetEntry());
    }

    void DoAction(int32 action) override
    {
        if (action == POINT_MOVE_CHAMPIONS)
            _scanTimer = 2s;
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != POINT_MOTION_TYPE)
            return;
        if (point == POINT_RAMP)
            _onPlatform = true;
        if (point == POINT_MOVE_CHAMPIONS)
            _scanTimer = 0ms;
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_FLEEING))
            return;

        if (CanAIAttack(me->GetVictim()))
        {
            DoMeleeAttackIfReady();
            return;
        }

        _scanTimer -= Milliseconds(diff);
        if (_scanTimer > 0ms)
            return;
        _scanTimer = 400ms;

        bool defender = IsDefender(me->GetEntry());
        float range = me->GetEntry() == NPC_ARCHER ? 4.f : (_onPlatform ? 65.f : 9.f);
        std::list<Creature*> targets;
        if (defender)
        {
            for (uint32 entry : { NPC_NEFERSET_SOUTH, NPC_NEFERSET_EAST, NPC_NEFERSET_NORTH, NPC_ENSORCELED_COLOSSUS, NPC_GREATER_COLOSSUS })
                me->GetCreatureListWithEntryInGrid(targets, entry, range);
        }
        else
        {
            me->GetCreatureListWithEntryInGrid(targets, NPC_CHAMPION, range);
            me->GetCreatureListWithEntryInGrid(targets, NPC_ARCHER, range);
        }

        Creature* nearest = nullptr;
        for (Creature* target : targets)
            if (CanAIAttack(target) && (!nearest || me->GetDistance(target) < me->GetDistance(nearest)))
                nearest = target;
        if (nearest)
        {
            if (!defender)
                _onPlatform = true;
            AttackStart(nearest);
        }
    }

private:
    Milliseconds _scanTimer = 0ms;
    bool _onPlatform = false;
};

// 45670 - Fight from above the courtyard. The infantry protects the
// archers while the player directs volleys and calls down the sun.
struct npc_uldum_nahom_camera : SceneCameraAI
{
    npc_uldum_nahom_camera(Creature* creature) : SceneCameraAI(creature, QUEST_THE_DEFENSE_OF_NAHOM, SPELL_BATTLE_RIDE, Complete),
        _units(creature) { }

    void OnCharmed(bool /*isNew*/) override { }

    void Start(Player* /*player*/) override
    {
        At(500ms, [this](Player* player)
        {
            me->NearTeleportTo(-9782.f, -1712.f, 53.f, 0.8f);
            me->SetControlled(true, UNIT_STATE_ROOT);
            DoCastSelf(SPELL_DEATH_TRACKER, true);
            for (Position const& pos : Champions)
                Summon(NPC_CHAMPION, pos);
            for (Position const& pos : Archers)
                Summon(NPC_ARCHER, pos);
            Talk(0, player);
        });
        At(6s, [this](Player*) { Wave(NPC_NEFERSET_SOUTH); });
        At(10s, [this](Player* player) { Talk(1, player); });
        At(16s, [this](Player*) { Wave(NPC_NEFERSET_EAST); });
        At(25s, [this](Player*) { Wave(NPC_NEFERSET_NORTH); });
        At(33s, [this](Player* player)
        {
            Talk(2, player);
            Wave(NPC_NEFERSET_SOUTH);
            Wave(NPC_NEFERSET_NORTH);
        });
        At(44s, [this](Player*) { Wave(NPC_NEFERSET_EAST); });
        At(53s, [this](Player*)
        {
            Wave(NPC_NEFERSET_EAST);
            Wave(NPC_NEFERSET_SOUTH);
        });
        At(62s, [this](Player*) { Wave(NPC_NEFERSET_NORTH); });
        At(72s, [this](Player*)
        {
            Wave(NPC_ENSORCELED_COLOSSUS);
            Wave(NPC_ENSORCELED_COLOSSUS, true);
        });
        At(85s, [this](Player*) { Wave(NPC_GREATER_COLOSSUS); });
        At(590s, [this](Player* player) { Fail(player); });
    }

    Creature* Summon(uint32 entry, Position const& pos, Milliseconds lifetime = 10min)
    {
        return me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, lifetime, 0, me->GetPrivateObjectOwner());
    }

    void JustSummoned(Creature* unit) override
    {
        _units.Summon(unit);
        if (IsDefender(unit->GetEntry()))
            ++_defenders;
        if (IsInvader(unit->GetEntry()))
            ++_attackers;
    }

    void SummonedCreatureDespawn(Creature* unit) override
    {
        _units.Despawn(unit);
    }

    void SummonedCreatureDies(Creature* unit, Unit* /*killer*/) override
    {
        if (IsDefender(unit->GetEntry()) && _defenders && !--_defenders)
            At(100ms, [this](Player* player) { Fail(player); });

        if (IsInvader(unit->GetEntry()) && _attackers)
        {
            --_attackers;
            if (unit->GetEntry() == NPC_GREATER_COLOSSUS)
                _greaterSlain = true;
            if (_greaterSlain && !_attackers && _defenders)
                DoCastSelf(SPELL_DEFENSE_CREDIT, true);
        }
        unit->DespawnOrUnsummon(1500ms);
    }

    void Fail(Player* player)
    {
        player->CastSpell(player, SPELL_DEFENSE_FAILED, true);
    }

    void Wave(uint32 entry, bool opposite = false)
    {
        Position start;
        Position ramp;
        if (entry == NPC_NEFERSET_SOUTH || (entry == NPC_ENSORCELED_COLOSSUS && !opposite))
        {
            start.Relocate(-9761.f, -1641.f, 12.f, 4.71f);
            ramp.Relocate(-9761.f, -1680.f, 22.34f);
        }
        else if (entry == NPC_NEFERSET_EAST || opposite)
        {
            // The outside of the eastern gate has no navigable connection
            // across its sill. Enter the courtyard on the inside of the gate.
            start.Relocate(-9751.f, -1721.f, 22.34f, 1.57f);
            ramp.Relocate(-9758.f, -1705.f, 22.34f);
        }
        else
        {
            start.Relocate(-9695.f, -1693.f, 12.f, 3.14f);
            ramp.Relocate(-9744.f, -1693.f, 22.34f);
        }

        bool colossus = entry == NPC_ENSORCELED_COLOSSUS || entry == NPC_GREATER_COLOSSUS;
        for (uint8 i = 0; i < (colossus ? 1 : 8); ++i)
        {
            float offset = colossus ? 0.f : (float(i % 4) - 1.5f) * 2.f;
            Position pos = start;
            if (entry == NPC_NEFERSET_NORTH)
                pos.m_positionY += offset;
            else
                pos.m_positionX += offset;
            pos.m_positionX -= 3.f * (i / 4) * std::cos(start.GetOrientation());
            pos.m_positionY -= 3.f * (i / 4) * std::sin(start.GetOrientation());
            me->UpdateGroundPositionZ(pos.m_positionX, pos.m_positionY, pos.m_positionZ);
            if (Creature* unit = Summon(entry, pos))
                unit->GetMotionMaster()->MovePoint(POINT_RAMP, ramp, true, colossus ? 3.5f : 5.f);
        }
    }

    void Order(uint32 spell, Position const& dest)
    {
        if (dest.GetExactDist2d(-9759.f, -1696.f) > 85.f)
            return;

        if (spell == SPELL_SUNS_RADIANCE)
        {
            if (Creature* light = Summon(NPC_LIGHT_TARGET, dest, 5s))
                light->CastSpell(light, SPELL_RADIANCE, true);
            return;
        }

        Creature* marker = nullptr;
        if (spell == SPELL_FLAME_ARROWS)
            marker = Summon(NPC_ARROW_TARGET, dest, 4s);

        uint8 index = 0;
        for (ObjectGuid guid : _units)
        {
            Creature* unit = ObjectAccessor::GetCreature(*me, guid);
            if (!unit || !unit->IsAlive())
                continue;

            if (marker && unit->GetEntry() == NPC_ARCHER && !unit->GetVictim())
            {
                unit->SetFacingToObject(marker);
                unit->CastSpell(marker, SPELL_EXPLOSIVE_ARROWS, true);
            }
            else if (spell == SPELL_MOVE_INFANTRY && unit->GetEntry() == NPC_CHAMPION)
            {
                Position pos(dest);
                pos.m_positionX += (float(index % 3) - 1.f) * 3.f;
                pos.m_positionY += index < 3 ? -1.5f : 1.5f;
                me->UpdateGroundPositionZ(pos.m_positionX, pos.m_positionY, pos.m_positionZ);
                unit->AttackStop();
                unit->AI()->DoAction(POINT_MOVE_CHAMPIONS);
                unit->GetMotionMaster()->MovePoint(POINT_MOVE_CHAMPIONS, pos, true, 11.f);
                ++index;
            }
        }
    }

    void ClearActors() override
    {
        if (Player* owner = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()))
            owner->RemoveAurasDueToSpell(SPELL_DEATH_TRACKER);
        _units.DespawnAll();
        SceneCameraAI::ClearActors();
    }

    static void Complete(Player* player)
    {
        player->NearTeleportTo(-9756.55f, -1688.55f, 22.34f, 0.79f);
    }

private:
    SummonList _units;
    uint8 _defenders = 0;
    uint8 _attackers = 0;
    bool _greaterSlain = false;
};

class spell_uldum_nahom_order : public SpellScript
{
    void Order(SpellEffIndex /*index*/)
    {
        if (Creature* camera = GetCaster()->ToCreature())
            if (WorldLocation const* dest = GetHitDest())
                if (npc_uldum_nahom_camera* ai = CAST_AI(npc_uldum_nahom_camera, camera->AI()))
                    ai->Order(GetSpellInfo()->Id, *dest);
    }

    void Register() override
    {
        OnEffectHit.Register(&spell_uldum_nahom_order::Order, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Both spells use area-entry targets. Restrict them to this camera so
// simultaneous defenses cannot heal or damage one another's armies.
class spell_uldum_nahom_impact : public SpellScript
{
    void FilterEnemies(std::list<WorldObject*>& targets)
    {
        Filter(targets, false);
    }

    void FilterAllies(std::list<WorldObject*>& targets)
    {
        Filter(targets, true);
    }

    void Filter(std::list<WorldObject*>& targets, bool allies)
    {
        ObjectGuid owner = GetCaster()->GetPrivateObjectOwner();
        targets.remove_if([owner, allies](WorldObject* target)
        {
            if (!owner || owner != target->GetPrivateObjectOwner() || !target->IsCreature())
                return true;
            return allies ? !IsDefender(target->GetEntry()) : !IsInvader(target->GetEntry());
        });
    }

    void Heal(SpellEffIndex /*index*/)
    {
        // The client defines a three-second percentage heal with zero base points.
        SetEffectValue(20);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_uldum_nahom_impact::FilterEnemies, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        if (m_scriptSpellId == SPELL_RADIANCE_EFFECT)
        {
            OnObjectAreaTargetSelect.Register(&spell_uldum_nahom_impact::FilterEnemies, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
            OnObjectAreaTargetSelect.Register(&spell_uldum_nahom_impact::FilterAllies, EFFECT_2, TARGET_UNIT_SRC_AREA_ENTRY);
            OnEffectHitTarget.Register(&spell_uldum_nahom_impact::Heal, EFFECT_2, SPELL_EFFECT_HEAL_PCT);
        }
    }
};
}

void AddSC_uldum_nahom()
{
    using namespace Uldum::Nahom;
    RegisterCreatureAI(npc_uldum_nahom_salhet);
    RegisterCreatureAI(npc_uldum_nahom_sergeant);
    RegisterCreatureAI(npc_uldum_nahom_camera);
    RegisterCreatureAI(npc_uldum_nahom_soldier);
    RegisterSpellScript(spell_uldum_nahom_order);
    RegisterSpellScript(spell_uldum_nahom_impact);
}
