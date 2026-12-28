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
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "uldum_scene.h"

namespace Uldum::Sun
{
enum Airfield
{
    QUEST_TAILGUNNER          = 27905,
    NPC_BURLY_SEA_TROOPER     = 46980,
    MENU_HARRISON             = 12170,
    SPELL_START_TAILGUNNER    = 87664
};

// The fight is still in progress when the player returns from the
// chamber. Harrison must remain available to talk to between punches.
struct npc_uldum_airfield_brawl : PassiveAI
{
    npc_uldum_airfield_brawl(Creature* creature) : PassiveAI(creature) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != MENU_HARRISON || option)
            return false;
        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QUEST_TAILGUNNER) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, SPELL_START_TAILGUNNER, true);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_swing > diff)
        {
            _swing -= diff;
            return;
        }

        _swing = 1500;
        if (Creature* opponent = me->FindNearestCreature(NPC_BURLY_SEA_TROOPER, 4.f))
        {
            me->SetFacingToObject(opponent);
            opponent->SetFacingToObject(me);
            me->HandleEmoteCommand(_attack ? EMOTE_ONESHOT_ATTACK_UNARMED : EMOTE_ONESHOT_PARRY_UNARMED);
            opponent->HandleEmoteCommand(_attack ? EMOTE_ONESHOT_PARRY_UNARMED : EMOTE_ONESHOT_ATTACK_UNARMED);
            _attack = !_attack;
        }
    }

private:
    uint32 _swing = 1000;
    bool _attack = true;
};

enum Ignition
{
    QUEST_IGNITION                 = 27903,
    NPC_TITANIC_GUARDIAN           = 47032,
    NPC_TITANIC_GUARDIAN_EYE       = 47037,
    NPC_BURNING_GAZE               = 47047,
    NPC_METEOR                     = 47058,
    NPC_METEOR_TARGET              = 47065,

    SPELL_STATUE_ANIM_KIT          = 87617,
    SPELL_GUARDIAN_FIREBALL        = 87620,
    SPELL_DECREPIT_RUIN            = 87656,
    SPELL_BURNING_ADRENALINE_RUSH  = 87657,
    SPELL_BURNING_GAZE             = 87659,
    SPELL_GAZE_LEFT                = 87663,
    SPELL_GAZE_RIGHT               = 87665,
    SPELL_SUMMON_METEOR            = 87694,
    SPELL_CHANNEL_METEOR           = 87698,
    SPELL_METEOR_IMPACT            = 87701,
    SPELL_SUMMON_METEOR_TARGET     = 87709,
    SPELL_LAUNCH_METEOR            = 87747,
    SPELL_BACKLASH                 = 87751,
    SPELL_BLAZING_ERUPTION         = 87753,
    SPELL_METEOR                   = 87796,

    SAY_USE_METEOR                 = 0,
    POINT_METEOR_IMPACT            = 1,
    POINT_METEOR_RETURN            = 2,
    SEAT_METEOR                    = 2
};

// 87623 - Interrupting the activation channel leaves the statue asleep.
class spell_uldum_activate_guardian : public AuraScript
{
    void Awaken(AuraEffect const*, AuraEffectHandleModes)
    {
        if (!GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired))
            return;

        Creature* guardian = GetTarget()->ToCreature();
        Unit* caster = GetCaster();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!guardian || guardian->GetEntry() != NPC_TITANIC_GUARDIAN || guardian->IsInEvadeMode() ||
            !player || !player->IsAlive() || player->GetQuestStatus(QUEST_IGNITION) != QUEST_STATUS_INCOMPLETE)
            return;

        guardian->AI()->SetGUID(player->GetGUID());
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_uldum_activate_guardian::Awaken, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// The third attachment on vehicle 1232 is the projectile. A ground
// marker snapshots the victim's position, leaving time to dodge.
struct npc_uldum_solar_meteor : PassiveAI
{
    npc_uldum_solar_meteor(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _guardian = summoner->GetGUID();
        me->SetDisableGravity(true);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        DoCastSelf(SPELL_GUARDIAN_FIREBALL, true);
        me->EnterVehicle(summoner, SEAT_METEOR);
        me->DespawnOrUnsummon(40s);
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (Creature* target = ObjectAccessor::GetCreature(*me, guid))
        {
            _marker = guid;
            Position start = me->GetPosition();
            if (Unit* base = me->GetVehicleBase())
            {
                start = base->GetPosition();
                start.m_positionZ += 22.f;
                me->ExitVehicle(&start);
            }

            target->CastSpell(target, SPELL_BURNING_ADRENALINE_RUSH, true);
            _scheduler.Schedule(200ms, [this](TaskContext)
            {
                if (Creature* marker = ObjectAccessor::GetCreature(*me, _marker))
                    Jump(marker->GetPosition(), 2.f, POINT_METEOR_IMPACT);
            });
        }
    }

    void Jump(Position const& destination, float seconds, uint32 point)
    {
        float speed = std::max(1.f, me->GetExactDist(destination) / seconds);
        me->GetMotionMaster()->MoveJumpWithGravity(destination, speed, 19.29f, point);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        Creature* guardian = ObjectAccessor::GetCreature(*me, _guardian);
        if (!guardian || !guardian->IsAlive() || !guardian->IsEngaged())
            return;

        if (point == POINT_METEOR_IMPACT)
        {
            if (Creature* marker = ObjectAccessor::GetCreature(*me, _marker))
            {
                marker->CastSpell(marker, SPELL_METEOR_IMPACT, _guardian);
                marker->DespawnOrUnsummon(1s);
            }

            me->RemoveAurasDueToSpell(SPELL_GUARDIAN_FIREBALL);
            DoCastSelf(SPELL_METEOR, true);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            guardian->AI()->Talk(SAY_USE_METEOR);
        }
        else if (point == POINT_METEOR_RETURN)
        {
            // Damage done by a projectile must count towards the thrower's
            // loot rights, even if the party only uses meteors.
            DoCastSelf(SPELL_BACKLASH, _thrower);
            me->DespawnOrUnsummon(100ms);
        }
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        Creature* guardian = ObjectAccessor::GetCreature(*me, _guardian);
        if (!player || !player->IsAlive() || !guardian || !guardian->IsAlive() || !guardian->IsEngaged() ||
            !guardian->isTappedBy(player) || !me->IsWithinDistInMap(player, 10.f) ||
            !player->CanSeeOrDetect(me) || !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK))
            return;

        result = true;
        _thrower = player->GetGUID();
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        player->CastSpell(me, SPELL_LAUNCH_METEOR, true);
        Position destination = guardian->GetPosition();
        destination.m_positionZ += 5.f;
        Jump(destination, 1.f, POINT_METEOR_RETURN);
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    TaskScheduler _scheduler;
    ObjectGuid _guardian;
    ObjectGuid _marker;
    ObjectGuid _thrower;
};

struct npc_uldum_titanic_guardian : ScriptedAI
{
    npc_uldum_titanic_guardian(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    enum Events
    {
        EVENT_BURNING_GAZE = 1,
        EVENT_BLAZING_ERUPTION,
        EVENT_METEOR,
        EVENT_THROW_METEOR
    };

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        DoCastSelf(SPELL_STATUE_ANIM_KIT, true);
        DoCastSelf(SPELL_DECREPIT_RUIN, true);
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (!me->IsImmuneToPC() || !me->IsAlive())
            return;

        if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
        {
            me->RemoveAurasDueToSpell(SPELL_STATUE_ANIM_KIT);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            me->SetImmuneToPC(false);
            me->SetReactState(REACT_DEFENSIVE);
            me->SetLootRecipient(player);
            me->EngageWithTarget(player);
            AttackStart(player);
        }
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        // The eyes must follow the head as the guardian chases its victim.
        for (int8 seat = 0; seat < 2; ++seat)
            if (Creature* eye = me->SummonCreature(NPC_TITANIC_GUARDIAN_EYE, me->GetPosition()))
            {
                eye->SetDisableGravity(true);
                eye->EnterVehicle(me, seat);
            }

        _events.ScheduleEvent(EVENT_BURNING_GAZE, 3s);
        _events.ScheduleEvent(EVENT_BLAZING_ERUPTION, 8s);
        _events.ScheduleEvent(EVENT_METEOR, 12s);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        if (summon->GetEntry() == NPC_METEOR_TARGET)
        {
            summon->DespawnOrUnsummon(8s);
            if (Vehicle* kit = me->GetVehicleKit())
                if (Unit* meteor = kit->GetPassenger(SEAT_METEOR))
                    meteor->GetAI()->SetGUID(summon->GetGUID());
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override { _summons.Despawn(summon); }
    void JustDied(Unit* /*killer*/) override { _summons.DespawnAll(); }

    void Gaze(Unit* target)
    {
        if (Creature* beam = me->SummonCreature(NPC_BURNING_GAZE, target->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 6s))
        {
            beam->CastSpell(beam, SPELL_BURNING_GAZE, true);
            beam->GetMotionMaster()->MoveFollow(target, 0.f, 0.f);
            if (Vehicle* kit = me->GetVehicleKit())
                for (int8 seat = 0; seat < 2; ++seat)
                    if (Unit* eye = kit->GetPassenger(seat))
                        eye->CastSpell(beam, seat ? SPELL_GAZE_RIGHT : SPELL_GAZE_LEFT, true);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BURNING_GAZE:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.f, true))
                        Gaze(target);
                    _events.Repeat(18s, 24s);
                    break;
                case EVENT_BLAZING_ERUPTION:
                    DoCastSelf(SPELL_BLAZING_ERUPTION);
                    _events.Repeat(16s, 19s);
                    break;
                case EVENT_METEOR:
                    DoCastSelf(SPELL_SUMMON_METEOR, true);
                    DoCastSelf(SPELL_CHANNEL_METEOR);
                    _events.Repeat(29s, 35s);
                    _events.ScheduleEvent(EVENT_THROW_METEOR, 3s);
                    break;
                case EVENT_THROW_METEOR:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.f, true))
                        DoCast(target, SPELL_SUMMON_METEOR_TARGET, true);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    SummonList _summons;
};

enum IgnitionScene
{
    NPC_LENS_TARGET            = 47122,

    SPELL_LENS_EFFECT          = 87817,
    SPELL_FIERY_EXPLOSION      = 87822,
    SPELL_IGNITION_AURA        = 93939,
    SPELL_SUMMON_SUN_CAMERA    = 93941,
    SPELL_RETURN_TO_HARRISON   = 93943,
    SPELL_CAMERA_ABOVE_OBELISK = 93944,
    SPELL_FADE_TO_BLACK        = 93949
};

// 93939 - Reward spell cast after installing the lens in the mechanism.
class spell_uldum_ignition : public AuraScript
{
    void Activate(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
            if (player->GetQuestStatus(QUEST_IGNITION) == QUEST_STATUS_REWARDED && !player->GetVehicle())
                player->CastSpell(player, SPELL_SUMMON_SUN_CAMERA, true);
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_uldum_ignition::Activate, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

static void ReturnToHarrison(Player* player)
{
    // 93943 targets the camera's summoner. A skipped scene may have
    // already removed the camera, so use its destination directly.
    if (SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(SPELL_RETURN_TO_HARRISON, EFFECT_0))
        player->NearTeleportTo(dest->target_X, dest->target_Y, dest->target_Z, dest->target_Orientation);
}

class player_uldum_ignition : public PlayerScript
{
public:
    player_uldum_ignition() : PlayerScript("player_uldum_ignition") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (!player->HasAura(SPELL_IGNITION_AURA) || player->GetVehicle())
            return;

        player->RemoveAurasDueToSpell(SPELL_IGNITION_AURA);
        if (player->GetMapId() == 1 && player->GetQuestStatus(QUEST_IGNITION) == QUEST_STATUS_REWARDED)
            ReturnToHarrison(player);
    }
};

struct npc_uldum_ignition_camera : SceneCameraAI
{
    npc_uldum_ignition_camera(Creature* creature) : SceneCameraAI(creature, QUEST_IGNITION, SPELL_IGNITION_AURA, ReturnToHarrison) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestStatus(QUEST_IGNITION) == QUEST_STATUS_REWARDED;
    }

    void Start(Player* /*player*/) override
    {
        Position const lens { -10413.6f, -381.641f, 288.393f };
        if (Creature* focus = Spawn(NPC_LENS_TARGET, lens))
        {
            focus->SetDisableGravity(true);
            focus->CastSpell(focus, SPELL_LENS_EFFECT, true);
            Focus(NPC_LENS_TARGET);
        }
        At(1s, [this](Player*)
        {
            me->GetMotionMaster()->MovePoint(0, -10414.f, -345.f, 296.f, false, 9.f);
        });
        At(4s, [this](Player*)
        {
            if (Creature* focus = Actor(NPC_LENS_TARGET))
                focus->CastSpell(focus, SPELL_FIERY_EXPLOSION, true);
        });
        At(6s, [this](Player*) { DoCastSelf(SPELL_FADE_TO_BLACK, true); });
        At(7500ms, [this](Player*)
        {
            me->CastStop();
            DoCastSelf(SPELL_CAMERA_ABOVE_OBELISK, true);
        });
        At(8s, [this](Player* player)
        {
            player->ChangeSeat(1);
            Position const beamPos { -10403.1f, -382.094f, 541.679f, 1.8675f };
            me->SetFacingTo(me->GetAngle(beamPos));
        });
        At(9s, [this](Player*)
        {
            me->GetMotionMaster()->MovePoint(0, -10443.f, -292.f, 522.f, false, 15.f);
        });
        At(14500ms, [this](Player*) { DoCastSelf(SPELL_FADE_TO_BLACK, true); });
        EndAt(16s);
    }
};
}

void AddSC_uldum_obelisk_of_the_sun()
{
    using namespace Uldum::Sun;
    new player_uldum_ignition();
    RegisterCreatureAI(npc_uldum_airfield_brawl);
    RegisterSpellScript(spell_uldum_activate_guardian);
    RegisterCreatureAI(npc_uldum_solar_meteor);
    RegisterCreatureAI(npc_uldum_titanic_guardian);
    RegisterSpellScript(spell_uldum_ignition);
    RegisterCreatureAI(npc_uldum_ignition_camera);
}
