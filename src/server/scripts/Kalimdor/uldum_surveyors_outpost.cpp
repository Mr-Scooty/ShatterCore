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
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace Uldum::SurveyorsOutpost
{
enum DisarmingDistraction
{
    QUEST_A_DISARMING_DISTRACTION = 27761,

    NPC_CURSED_ENGINEER           = 46617,
    NPC_PROJECTOR                 = 46681,
    NPC_EREDAR_MASTER             = 46682,
    NPC_EREDAR                    = 46683,
    NPC_MECHANOSTRIDER            = 46684,
    NPC_STRIDER_MASTER            = 46685,
    NPC_EPICUS                    = 46686,
    NPC_EPICUS_MASTER             = 46687,
    NPC_ROCKET                    = 46688,
    NPC_LASER                     = 46689,
    NPC_DINOSAUR                  = 46691,
    NPC_ROCK_ON                   = 46692,
    NPC_UNSTABLE_BOMB_BOT         = 46888,

    SPELL_DISTRACT_EREDAR         = 87122,
    SPELL_DISTRACT_STRIDER        = 87125,
    SPELL_DISTRACT_SHARK          = 87126,
    SPELL_PROJECT_SHARK           = 87316,
    SPELL_PROJECT_EREDAR          = 87317,
    SPELL_PROJECT_STRIDER         = 87318,
    SPELL_DISARM_BOMB_BOT         = 87365
};

// 87020 stores the three projector spells in the effect values and
// their respective probabilities (33, 33, 34) in MiscValue.
class spell_uldum_holographic_projector : public SpellScript
{
    bool Validate(SpellInfo const* spell) override
    {
        for (SpellEffectInfo const& effect : spell->Effects)
            if (!ValidateSpellInfo({ uint32(effect.BasePoints) }))
                return false;
        return true;
    }

    void Project()
    {
        int32 roll = irand(1, 100);
        for (SpellEffectInfo const& effect : GetSpellInfo()->Effects)
            if ((roll -= effect.MiscValue) <= 0)
            {
                GetCaster()->CastSpell(GetCaster(), effect.BasePoints, true);
                return;
            }
    }

    void Register() override
    {
        AfterCast.Register(&spell_uldum_holographic_projector::Project);
    }
};

struct npc_uldum_projector : PassiveAI
{
    npc_uldum_projector(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        // The item also works from a flying mount. Place the projector
        // on the floor of the tomb so the engineers can reach it.
        Position pos = me->GetPosition();
        float ground = me->GetMapHeight(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ() + 2.f, true, 150.f);
        if (ground > INVALID_HEIGHT)
        {
            pos.m_positionZ = ground;
            me->NearTeleportTo(pos);
        }
        Hologram(NPC_PROJECTOR, pos);
        pos.m_positionZ += 1.5f;
        switch (me->GetEntry())
        {
            case NPC_EREDAR_MASTER:
                if (Creature* eredar = Hologram(NPC_EREDAR, pos))
                    eredar->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_DANCE);
                Project(SPELL_PROJECT_EREDAR, SPELL_DISTRACT_EREDAR);
                break;
            case NPC_STRIDER_MASTER:
                Hologram(NPC_MECHANOSTRIDER, pos);
                Project(SPELL_PROJECT_STRIDER, SPELL_DISTRACT_STRIDER);
                break;
            case NPC_EPICUS_MASTER:
                if (Creature* shark = Hologram(NPC_EPICUS, pos))
                {
                    Hologram(NPC_ROCKET, pos, shark, 0);
                    Hologram(NPC_ROCKET, pos, shark, 1);
                    Hologram(NPC_LASER, pos, shark, 3);
                    if (Creature* dinosaur = Hologram(NPC_DINOSAUR, pos, shark, 4))
                        Hologram(NPC_ROCK_ON, pos, dinosaur, 0);
                }
                Project(SPELL_PROJECT_SHARK, SPELL_DISTRACT_SHARK);
                break;
            default:
                break;
        }
    }

    void Project(uint32 pulse, uint32 first)
    {
        DoCastSelf(first, true);
        me->AddAura(pulse, me);
    }

    Creature* Hologram(uint32 entry, Position const& pos, Creature* vehicle = nullptr, int8 seat = 0)
    {
        Creature* image = me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, 12s);
        if (image)
        {
            image->SetReactState(REACT_PASSIVE);
            image->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE);
            image->SetDisableGravity(true);
            if (vehicle && vehicle->GetVehicleKit())
                image->EnterVehicle(vehicle, seat);
        }
        return image;
    }
};

struct npc_uldum_cursed_engineer : ScriptedAI
{
    npc_uldum_cursed_engineer(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        _distracted = 0ms;
        me->RestoreFaction();
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        uint8 reaction;
        switch (spell->Id)
        {
            case SPELL_DISTRACT_EREDAR:  reaction = 0; break;
            case SPELL_DISTRACT_STRIDER: reaction = 1; break;
            case SPELL_DISTRACT_SHARK:   reaction = 2; break;
            default: return;
        }

        if (_distracted == 0ms)
        {
            me->SetReactState(REACT_PASSIVE);
            me->CombatStop(true);
            me->SetFaction(35);
            Talk(reaction);
            if (Unit* source = caster->ToUnit())
                me->GetMotionMaster()->MoveFollow(source, frand(3.f, 6.f), frand(0.f, float(2 * M_PI)));
        }
        _distracted = 1800ms;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_distracted > 0ms)
        {
            _distracted -= Milliseconds(diff);
            if (_distracted <= 0ms)
            {
                _distracted = 0ms;
                me->RestoreFaction();
                me->SetReactState(REACT_AGGRESSIVE);
                EnterEvadeMode();
            }
            return;
        }

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    Milliseconds _distracted = 0ms;
};

struct npc_uldum_unstable_bomb_bot : PassiveAI
{
    npc_uldum_unstable_bomb_bot(Creature* creature) : PassiveAI(creature) { }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_DISARM_BOMB_BOT || !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK))
            return;

        if (Player* player = caster->ToPlayer())
            if (player->GetQuestStatus(QUEST_A_DISARMING_DISTRACTION) == QUEST_STATUS_INCOMPLETE)
            {
                me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                player->KilledMonsterCredit(NPC_UNSTABLE_BOMB_BOT, me->GetGUID());
                me->DespawnOrUnsummon(500ms, 20s);
            }
    }
};

enum CoreAccessCodes
{
    QUEST_CORE_ACCESS_CODES       = 27777,
    NPC_EXPEDITION_MEMBER         = 46920,
    NPC_CURSED_EXPEDITION_MEMBER  = 46927,
    SPELL_MECH_CONTROL_SCRAMBLER  = 87368,
    SPELL_CURSE_OF_THE_TOMBS      = 87382
};

struct npc_uldum_twizzleflux : ScriptedAI
{
    npc_uldum_twizzleflux(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        _started = false;
        _reacted = false;
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_started && !me->IsInCombat() && me->IsWithinDistInMap(who, 38.f))
            if (Player* player = who->ToPlayer())
                if (player->GetQuestStatus(QUEST_CORE_ACCESS_CODES) == QUEST_STATUS_INCOMPLETE)
                    Start(player);

        ScriptedAI::MoveInLineOfSight(who);
    }

    void Start(Player* player)
    {
        _started = true;
        _player = player->GetGUID();
        // The three spawns are recorded in their final, cursed state.
        // Reuse the original spawns and leave any already engaged alone.
        std::list<Creature*> crew;
        me->GetCreatureListWithEntryInGrid(crew, NPC_CURSED_EXPEDITION_MEMBER, 18.f);
        for (Creature* member : crew)
            if (member->IsAlive() && !member->IsInCombat() && member->UpdateEntry(NPC_EXPEDITION_MEMBER))
            {
                member->SetReactState(REACT_PASSIVE);
                member->SetFaction(35);
                if (_crew.empty())
                    member->AI()->Talk(0);
                _crew.push_back(member->GetGUID());
            }

        if (!_crew.empty())
        {
            _events.ScheduleEvent(1, 5s);
            _events.ScheduleEvent(2, 7s);
            _events.ScheduleEvent(3, 14s);
            _events.ScheduleEvent(4, 19s);
        }
        else
            Talk(4, player);
    }

    void TransformCrew()
    {
        for (ObjectGuid const& guid : _crew)
            if (Creature* member = ObjectAccessor::GetCreature(*me, guid))
                if (member->IsAlive() && member->GetEntry() == NPC_EXPEDITION_MEMBER)
                    member->UpdateEntry(NPC_CURSED_EXPEDITION_MEMBER);
        _crew.clear();
    }

    void JustDied(Unit*) override
    {
        _events.Reset();
        TransformCrew();
    }

    void SpellHit(WorldObject*, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_MECH_CONTROL_SCRAMBLER && !_reacted)
        {
            _reacted = true;
            Talk(3);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 event = _events.ExecuteEvent())
            switch (event)
            {
                case 1:
                    Talk(0);
                    break;
                case 2:
                    Talk(1);
                    break;
                case 3:
                    for (ObjectGuid const& guid : _crew)
                        if (Creature* member = ObjectAccessor::GetCreature(*me, guid))
                        {
                            me->AddAura(SPELL_CURSE_OF_THE_TOMBS, member);
                            if (guid == _crew.front())
                                member->AI()->Talk(1);
                        }
                    break;
                case 4:
                    TransformCrew();
                    Talk(2);
                    if (Player* player = ObjectAccessor::GetPlayer(*me, _player))
                        if (me->IsWithinDistInMap(player, 60.f) && player->GetQuestStatus(QUEST_CORE_ACCESS_CODES) == QUEST_STATUS_INCOMPLETE)
                            Talk(4, player);
                    break;
                default:
                    break;
            }

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    bool _started = false;
    bool _reacted = false;
    EventMap _events;
    ObjectGuid _player;
    std::vector<ObjectGuid> _crew;
};

enum HackingTheWibson
{
    QUEST_HACKING_THE_WIBSON = 27778,
    ITEM_MAINTENANCE_AXE     = 62621,
    NPC_WIBSON_CREDIT        = 47028,

    SPELL_HACKING_VISUAL     = 87032,
    SPELL_HACKING_ANIM_KIT   = 87033,
    SPELL_HACKING_FX_1       = 87043,
    SPELL_HACKING_FX_2       = 87048,
    SPELL_HACKING_FX_3       = 87052,
    SPELL_CANCEL_HACKING     = 87072
};

struct npc_uldum_wibson_mainframe : PassiveAI
{
    npc_uldum_wibson_mainframe(Creature* creature) : PassiveAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8, bool apply) override
    {
        if (!apply)
        {
            _events.Reset();
            passenger->RemoveAurasDueToSpell(SPELL_HACKING_ANIM_KIT);
            passenger->CastSpell(me, SPELL_CANCEL_HACKING, true);
            me->RemoveAurasDueToSpell(SPELL_HACKING_FX_2);
            return;
        }

        passenger->CastSpell(me, SPELL_HACKING_VISUAL, true);
        passenger->CastSpell(passenger, SPELL_HACKING_ANIM_KIT, true);
        _events.ScheduleEvent(1, 2s);
        _events.ScheduleEvent(2, 5s);
        _events.ScheduleEvent(3, 9s);
        _events.ScheduleEvent(4, 10s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_events.Empty())
            return;

        Unit* passenger = me->GetVehicleKit()->GetPassenger(0);
        if (!passenger)
            return;

        Player* player = passenger->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_HACKING_THE_WIBSON) != QUEST_STATUS_INCOMPLETE ||
            !player->HasItemCount(ITEM_MAINTENANCE_AXE))
        {
            passenger->ExitVehicle();
            return;
        }

        while (uint32 event = _events.ExecuteEvent())
            switch (event)
            {
                case 1:
                    DoCastSelf(SPELL_HACKING_FX_1, true);
                    break;
                case 2:
                    DoCastSelf(SPELL_HACKING_FX_2, true);
                    break;
                case 3:
                    DoCastSelf(SPELL_HACKING_FX_3, true);
                    break;
                case 4:
                    player->KilledMonsterCredit(NPC_WIBSON_CREDIT);
                    player->ExitVehicle();
                    break;
                default:
                    break;
            }
    }

private:
    EventMap _events;
};
}

void AddSC_uldum_surveyors_outpost()
{
    using namespace Uldum::SurveyorsOutpost;
    RegisterSpellScript(spell_uldum_holographic_projector);
    RegisterCreatureAI(npc_uldum_projector);
    RegisterCreatureAI(npc_uldum_cursed_engineer);
    RegisterCreatureAI(npc_uldum_unstable_bomb_bot);
    RegisterCreatureAI(npc_uldum_twizzleflux);
    RegisterCreatureAI(npc_uldum_wibson_mainframe);
}
