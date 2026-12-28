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
#include "MoveSplineInit.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "uldum_scene.h"
#include <set>

namespace Uldum::Ramkahen
{
// 27623 - Colossal Guardians
struct npc_uldum_orsis_colossus : ScriptedAI
{
    npc_uldum_orsis_colossus(Creature* creature) : ScriptedAI(creature) { }

    enum
    {
        NPC_COLOSSUS_OF_THE_SUN = 46041,
        NPC_SUN_VEHICLE         = 46024,
        NPC_MOON_VEHICLE        = 46087,
        SPELL_THUNDERCLAP       = 85840,
        SPELL_SAND_BURST        = 85843,
        SAY_AWAKEN              = 0,
        EVENT_BURY              = 1,
        EVENT_AWAKEN,
        EVENT_THUNDERCLAP
    };

    void Reset() override
    {
        _events.Reset();
        _activator.Clear();
        me->RestoreFaction();
        me->SetReactState(REACT_PASSIVE);
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        _events.ScheduleEvent(EVENT_BURY, 200ms);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        // The spell-click conditions check the quest and the matching stone.
        Player* player = clicker->ToPlayer();
        if (!result || !player || !player->IsAlive() || !me->IsAlive() || !player->CanSeeOrDetect(me) ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK))
        {
            result = false;
            return;
        }

        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        _activator = player->GetGUID();
        me->ExitVehicle();

        // The normal dismount probes for ground at the base of the vehicle.
        // These seats are buried below the sand, so start the height search
        // above the statue and replace the fall with the seat's exit animation.
        Position surface = me->GetPosition();
        float ground = me->GetMapHeight(surface.GetPositionX(), surface.GetPositionY(), surface.GetPositionZ() + 12.f, true, 16.f);
        if (ground > surface.GetPositionZ())
        {
            surface.m_positionZ = ground;
            me->SetHomePosition(surface);
            Movement::MoveSplineInit rise(me);
            rise.MoveTo(surface.GetPositionX(), surface.GetPositionY(), ground, false);
            rise.SetTransportExit();
            rise.SetFacing(surface.GetOrientation());
            rise.SetVelocity(7.f);
            me->GetMotionMaster()->LaunchMoveSpline(std::move(rise), EVENT_VEHICLE_EXIT, MOTION_SLOT_CONTROLLED);
        }

        DoCastSelf(SPELL_SAND_BURST, true);
        Talk(SAY_AWAKEN, player);
        _events.ScheduleEvent(EVENT_AWAKEN, 3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BURY:
                {
                    if (me->IsInEvadeMode())
                    {
                        _events.Repeat(500ms);
                        break;
                    }

                    // Each statue has its own seat. The moon seat is four
                    // yards below its invisible vehicle's origin.
                    uint32 entry = me->GetEntry() == NPC_COLOSSUS_OF_THE_SUN ? NPC_SUN_VEHICLE : NPC_MOON_VEHICLE;
                    if (Creature* base = me->FindNearestCreature(entry, 10.f))
                        me->EnterVehicle(base, 0);
                    me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    break;
                }
                case EVENT_AWAKEN:
                {
                    Player* player = ObjectAccessor::GetPlayer(*me, _activator);
                    me->SetFaction(FACTION_MONSTER);
                    if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 60.f) ||
                        !player->CanSeeOrDetect(me) || !me->IsValidAttackTarget(player))
                    {
                        Reset();
                        break;
                    }

                    me->SetReactState(REACT_AGGRESSIVE);
                    AttackStart(player);
                    _events.ScheduleEvent(EVENT_THUNDERCLAP, 1s);
                    break;
                }
                case EVENT_THUNDERCLAP:
                    if (Unit* victim = me->GetVictim(); victim && me->IsWithinDistInMap(victim, 8.f))
                    {
                        DoCastSelf(SPELL_THUNDERCLAP);
                        _events.Repeat(15s, 17s);
                    }
                    else
                        _events.Repeat(1s);
                    break;
                default:
                    break;
            }
        }

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    ObjectGuid _activator;
};

enum SendWordToPhaoris
{
    QUEST_SEND_WORD_TO_PHAORIS = 27628,
    SPELL_PALACE_RIDE          = 89082,
    SPELL_FADE_TO_BLACK        = 89404,
    NPC_PHAORIS                = 48978,
    NPC_NADUN                  = 48987
};

// 91377 - Send Word to Phaoris plays upon reward. Nadun offers the
// three council quests outside the palace when the player returns.
struct npc_uldum_post_orsis_camera : SceneCameraAI
{
    npc_uldum_post_orsis_camera(Creature* creature) : SceneCameraAI(creature, QUEST_SEND_WORD_TO_PHAORIS, SPELL_PALACE_RIDE, Complete) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestRewardStatus(QUEST_SEND_WORD_TO_PHAORIS);
    }

    void Start(Player*) override
    {
        At(1s, [this](Player*)
        {
            Spawn(NPC_PHAORIS, { -9380.08f, -958.96f, 113.85f, 3.23f });
            Spawn(NPC_NADUN, { -9391.f, -960.f, 113.85f, 0.10f });
            me->NearTeleportTo(-9392.f, -954.f, 117.f, 5.9f);
            Focus(NPC_PHAORIS);
        });
        At(3s, [this](Player* player)
        {
            Speak(NPC_PHAORIS, 0, player);
            Move(NPC_NADUN, { -9386.f, -959.5f, 113.85f }, 1.6f);
        });
        At(10s, [this](Player* player)
        {
            Focus(NPC_NADUN);
            Speak(NPC_NADUN, 0, player);
            me->GetMotionMaster()->MovePoint(0, -9382.f, -953.f, 116.f, false, 1.3f);
        });
        At(18s, [this](Player* player)
        {
            Focus(NPC_PHAORIS);
            Speak(NPC_PHAORIS, 1, player);
        });
        At(26s, [this](Player* player)
        {
            Focus(NPC_NADUN);
            Speak(NPC_NADUN, 1, player);
            me->GetMotionMaster()->MovePoint(0, -9387.f, -952.f, 116.f, false, 1.f);
        });
        At(33s, [this](Player* player)
        {
            Focus(NPC_PHAORIS);
            Speak(NPC_PHAORIS, 2, player);
        });
        At(41s, [this](Player* player)
        {
            Focus(NPC_NADUN);
            Speak(NPC_NADUN, 2, player);
        });
        At(48s, [this](Player*)
        {
            Move(NPC_NADUN, { -9399.f, -959.f, 113.85f }, 3.f);
            DoCastSelf(SPELL_FADE_TO_BLACK, true);
        });
        EndAt(49s);
    }

    static void Complete(Player* player)
    {
        player->NearTeleportTo(-9385.f, -959.f, 113.85f, 0.f);
    }
};

enum NefersetPrison
{
    QUEST_NEFERSET_PRISON       = 27707,
    NPC_NEFERSET_ENFORCER       = 46432,
    NPC_NEFERSET_OVERLORD       = 46441,
    SPELL_PRISONER_CREDIT       = 86544,
    SPELL_DEMORALIZING_SHOUT    = 13730,
    SPELL_POUND                 = 74720,
    GOSSIP_MENU_PRISONER        = 12121
};

// Keep the encounter running while any of the players defending the
// prisoner is still here. The credit spell searches the camp, not just
// the group of the player who initiated the rescue.
static Player* FindParticipant(Creature* npc, uint32 quest, float range)
{
    std::list<Player*> players;
    npc->GetPlayerListInGrid(players, range);
    for (Player* player : players)
        if (player->IsAlive() && player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
            return player;

    return nullptr;
}

struct npc_uldum_ramkahen_prisoner : ScriptedAI
{
    npc_uldum_ramkahen_prisoner(Creature* creature) : ScriptedAI(creature), _summons(creature) { }

    enum Events
    {
        EVENT_WAVE = 1,
        EVENT_SHOUT,
        EVENT_ATTACK,
        EVENT_FREED,
        EVENT_WARNING,
        EVENT_LEAVE
    };

    void JustAppeared() override
    {
        _events.Reset();
        _wave = 0;
        _guards = 0;
        me->setActive(false);
        _checkTimer = 0ms;
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetReactState(REACT_DEFENSIVE);
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_KNEEL);
        SetCombatMovement(false);
    }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != GOSSIP_MENU_PRISONER || option != 0)
            return false;
        CloseGossipMenuFor(player);
        if (_wave || player->GetQuestStatus(QUEST_NEFERSET_PRISON) != QUEST_STATUS_INCOMPLETE)
            return true;

        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
        Talk(0, player);
        _wave = 1;
        me->setActive(true);
        _events.ScheduleEvent(EVENT_WAVE, 2500ms);
        _events.ScheduleEvent(EVENT_SHOUT, 5s);
        _events.ScheduleEvent(EVENT_ATTACK, 7s);
        return true;
    }

    void JustSummoned(Creature* guard) override
    {
        _summons.Summon(guard);
        ++_guards;
        guard->AI()->AttackStart(me);
        if (!me->GetVictim())
            AttackStartNoMove(guard);
    }

    void SummonedCreatureDies(Creature* guard, Unit*) override
    {
        _summons.Despawn(guard);
        if (!_guards || --_guards)
            return;

        if (_wave < 3)
        {
            ++_wave;
            _events.ScheduleEvent(EVENT_WAVE, 3s);
        }
        else
        {
            _wave = 4;
            _events.Reset();
            Talk(1);
            DoCastSelf(SPELL_PRISONER_CREDIT, true);
            _events.ScheduleEvent(EVENT_FREED, 1500ms);
            _events.ScheduleEvent(EVENT_WARNING, 7s);
            _events.ScheduleEvent(EVENT_LEAVE, 14s);
        }
    }

    void SummonedCreatureDespawn(Creature* guard) override
    {
        _summons.Despawn(guard);
        if (guard->IsAlive() && _wave && _wave < 4)
            Abort();
    }

    void JustDied(Unit*) override { Abort(); }

    void Abort()
    {
        _wave = 0;
        _events.Reset();
        _summons.DespawnAll();
        me->DespawnOrUnsummon(1s);
    }

    void SendGuard(uint32 entry, float distance, float angle)
    {
        Position pos = me->GetFirstCollisionPosition(distance, angle);
        me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 30s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_wave)
            return;
        if (_wave < 4 && (_checkTimer += Milliseconds(diff)) >= 10s)
        {
            _checkTimer = 0ms;
            if (!FindParticipant(me, QUEST_NEFERSET_PRISON, 55.f))
            {
                Abort();
                return;
            }
        }

        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_WAVE:
                    if (_wave == 3)
                        SendGuard(NPC_NEFERSET_OVERLORD, 12.f, 0.f);
                    else
                    {
                        float side = _wave == 1 ? 1.f : -1.f;
                        SendGuard(NPC_NEFERSET_ENFORCER, 12.f, side * 0.4f);
                        SendGuard(NPC_NEFERSET_ENFORCER, 14.f, side * 0.9f);
                    }
                    if (!_guards)
                        Abort();
                    break;
                case EVENT_SHOUT:
                    if (me->GetVictim())
                        DoCastSelf(SPELL_DEMORALIZING_SHOUT);
                    _events.Repeat(22s, 25s);
                    break;
                case EVENT_ATTACK:
                    if (me->GetVictim())
                        DoCastVictim(SPELL_POUND);
                    _events.Repeat(13500ms, 15700ms);
                    break;
                case EVENT_FREED:
                    Talk(2);
                    break;
                case EVENT_WARNING:
                    Talk(3);
                    break;
                case EVENT_LEAVE:
                    me->GetMotionMaster()->MovePoint(0, me->GetFirstCollisionPosition(18.f, 0.f));
                    me->DespawnOrUnsummon(4s);
                    break;
            }
        }

        if (_guards && UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    SummonList _summons;
    uint8 _wave = 0;
    uint8 _guards = 0;
    Milliseconds _checkTimer = 0ms;
};

enum PitOfScales
{
    QUEST_THE_PIT_OF_SCALES    = 27738,

    NPC_CAIMAS                 = 46276,
    NPC_GOREBITE               = 46278,
    NPC_THARTEP                = 46280,
    NPC_KHAMEN                 = 46281,
    NPC_YOUNG_CROCOLISK        = 46279,
    NPC_YOUNG_CROCOLISK_PIT    = 46477,
    GO_CROC_EGGS               = 206112,

    SPELL_TAHET_IMPRISONED     = 101422,
    SPELL_TAHET_FREED          = 86747,
    SPELL_TINY_TEETH           = 86569,
    SPELL_SHAKE_OFF_CROCS      = 86573,
    SPELL_RIDE_CROC            = 86577,
    SPELL_TINY_TEETH_CAIMAS    = 86593,
    SPELL_ACTIVATE_EGG         = 86594,
    SPELL_CAIMAS_PERIODIC      = 86595,

    ACTION_CAIMAS_JUMP         = 1,
    POINT_CAIMAS_LAND          = 1
};

struct npc_uldum_tahet : PassiveAI
{
    npc_uldum_tahet(Creature* creature) : PassiveAI(creature), _summons(creature) { }

    enum Stage
    {
        CHAINED,
        GOREBITE,
        PAIR,
        CAIMAS,
        FREED
    };

    enum Events
    {
        EVENT_FEEDING = 1,
        EVENT_GOREBITE,
        EVENT_PAIR,
        EVENT_JUMP,
        EVENT_CHECK_PIT,
        EVENT_LEAVE
    };

    void ResetPit()
    {
        _stage = CHAINED;
        _events.Reset();
        _beasts.clear();
        _summons.DespawnAll();
        _caimas.Clear();
        me->setActive(false);
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        if (!me->HasAura(SPELL_TAHET_IMPRISONED))
            DoCastSelf(SPELL_TAHET_IMPRISONED, true);
    }

    void JustAppeared() override { ResetPit(); }

    bool GossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QUEST_THE_PIT_OF_SCALES) != QUEST_STATUS_INCOMPLETE)
            return false;

        if (_stage != CHAINED)
            return true;

        Creature* caimas = me->SummonCreature(NPC_CAIMAS, { -11424.4f, -1170.67f, 1.07f, 3.14f }, TEMPSUMMON_MANUAL_DESPAWN);
        if (!caimas)
            return true;

        _caimas = caimas->GetGUID();
        _summons.Summon(caimas);
        _stage = GOREBITE;
        me->setActive(true);
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        me->RemoveAurasDueToSpell(SPELL_TAHET_IMPRISONED);
        me->SetStandState(UNIT_STAND_STATE_SLEEP);
        caimas->AI()->Talk(0, player);
        _events.ScheduleEvent(EVENT_FEEDING, 6500ms);
        _events.ScheduleEvent(EVENT_GOREBITE, 10s);
        _events.ScheduleEvent(EVENT_CHECK_PIT, 5s);
        return true;
    }

    void SendBeast(uint32 entry, Position const& pos, Player* player)
    {
        if (Creature* beast = me->SummonCreature(entry, pos, TEMPSUMMON_DEAD_DESPAWN))
        {
            _summons.Summon(beast);
            _beasts.insert(beast->GetGUID());
            beast->AI()->AttackStart(player);
        }
    }

    // Taming Gorebite despawns the original creature without a death event.
    void BeastGone(Creature* beast)
    {
        if (!_beasts.erase(beast->GetGUID()) || !_beasts.empty())
            return;

        if (Creature* caimas = ObjectAccessor::GetCreature(*me, _caimas))
        {
            if (_stage == GOREBITE)
            {
                _stage = PAIR;
                caimas->AI()->Talk(2);
                _events.ScheduleEvent(EVENT_PAIR, 3s);
            }
            else if (_stage == PAIR)
            {
                _stage = CAIMAS;
                caimas->AI()->Talk(3);
                _events.ScheduleEvent(EVENT_JUMP, 2500ms);
            }
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit*) override
    {
        _summons.Despawn(summon);
        if (summon->GetGUID() != _caimas)
        {
            BeastGone(summon);
            return;
        }

        if (_stage != CAIMAS)
        {
            ResetPit();
            return;
        }

        _stage = FREED;
        _events.Reset();
        me->SetStandState(UNIT_STAND_STATE_STAND);
        DoCastSelf(SPELL_TAHET_FREED, true);
        Talk(0);
        _events.ScheduleEvent(EVENT_LEAVE, 6s);
        summon->DespawnOrUnsummon(20s);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
        BeastGone(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == CHAINED)
            return;

        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_LEAVE)
            {
                me->DespawnOrUnsummon();
                return;
            }

            Creature* caimas = ObjectAccessor::GetCreature(*me, _caimas);
            Player* player = FindParticipant(me, QUEST_THE_PIT_OF_SCALES, 80.f);
            if (!caimas || !player)
            {
                ResetPit();
                return;
            }

            switch (eventId)
            {
                case EVENT_FEEDING:
                    caimas->AI()->Talk(1);
                    break;
                case EVENT_GOREBITE:
                    SendBeast(NPC_GOREBITE, { -11442.6f, -1191.65f, -2.64f, 1.92f }, player);
                    if (_beasts.empty())
                        ResetPit();
                    break;
                case EVENT_PAIR:
                    SendBeast(NPC_THARTEP, { -11423.2f, -1174.2f, 1.07f, 3.14f }, player);
                    SendBeast(NPC_KHAMEN, { -11423.2f, -1167.1f, 1.07f, 3.14f }, player);
                    if (_beasts.empty())
                        ResetPit();
                    break;
                case EVENT_JUMP:
                    caimas->AI()->DoAction(ACTION_CAIMAS_JUMP);
                    break;
                case EVENT_CHECK_PIT:
                    for (ObjectGuid const& guid : _beasts)
                        if (Creature* beast = ObjectAccessor::GetCreature(*me, guid))
                            if (beast->IsAlive() && !beast->IsInCombat())
                                beast->AI()->AttackStart(player);
                    _events.Repeat(5s);
                    break;
            }
        }
    }

private:
    EventMap _events;
    SummonList _summons;
    ObjectGuid _caimas;
    std::set<ObjectGuid> _beasts;
    Stage _stage = CHAINED;
};

struct npc_uldum_caimas : ScriptedAI
{
    npc_uldum_caimas(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _tahet = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_CAIMAS_JUMP)
            return;

        // The ledge vehicle has a single seat. Tiny Teeth supplies a
        // separate eight-seat kit for the young crocolisks in the arena.
        me->RemoveVehicleKit();
        me->GetMotionMaster()->MoveJump({ -11449.f, -1177.f, -2.56f }, 15.f, 12.f, POINT_CAIMAS_LAND);
        _land = 3500ms;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == POINT_CAIMAS_LAND && _land > 0ms)
            Land();
    }

    void Land()
    {
        _land = 0ms;
        _fighting = true;
        me->SetHomePosition(*me);
        me->SetImmuneToAll(false);
        me->SetReactState(REACT_AGGRESSIVE);
        DoCastSelf(SPELL_CAIMAS_PERIODIC, true);
        if (Creature* tahet = ObjectAccessor::GetCreature(*me, _tahet))
            if (Player* player = FindParticipant(tahet, QUEST_THE_PIT_OF_SCALES, 80.f))
            {
                Talk(4, player);
                AttackStart(player);
            }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_land > 0ms && (_land -= Milliseconds(diff)) <= 0ms)
            Land();

        if (!_fighting)
            return;

        if (_check <= Milliseconds(diff))
        {
            _check = 250ms;
            // Environmental traps normally only detect players. Caimas
            // also triggers the eggs, with his own damage and slow aura.
            if (GameObject* eggs = me->FindNearestGameObject(GO_CROC_EGGS, 2.f))
                if (eggs->isSpawned() && eggs->getLootState() == GO_READY)
                    DoCastSelf(SPELL_ACTIVATE_EGG, true);
        }
        else
            _check -= Milliseconds(diff);

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    ObjectGuid _tahet;
    Milliseconds _land = 0ms;
    Milliseconds _check = 0ms;
    bool _fighting = false;
};

// 86569 and 86593 - Tiny Teeth!
class spell_uldum_tiny_teeth : public AuraScript
{
    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_RIDE_CROC, SPELL_SHAKE_OFF_CROCS });
    }

    void CheckVehicle(AuraEffect const*, AuraEffectHandleModes)
    {
        // A rider with a vehicle kit of their own cannot take passengers
        // from the eggs. Don't replace or uninstall their existing kit.
        if (GetTarget()->GetVehicleKit())
        {
            _blocked = true;
            PreventDefaultAction();
        }
    }

    void Hatch(AuraEffect const*, AuraEffectHandleModes)
    {
        Unit* target = GetTarget();
        if (_blocked || !target->GetVehicleKit())
            return;

        bool player = target->IsPlayer();
        target->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_PLAYER_VEHICLE | UNIT_NPC_FLAG_SPELLCLICK);
        for (int8 seat = 0; seat < 4; ++seat)
            if (Creature* croc = target->SummonCreature(player ? NPC_YOUNG_CROCOLISK : NPC_YOUNG_CROCOLISK_PIT,
                *target, TEMPSUMMON_TIMED_DESPAWN, player ? 31s : 10s))
            {
                croc->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                if (player)
                {
                    if (!seat)
                        croc->AI()->Talk(0, target);
                    croc->CastSpell(target, SPELL_RIDE_CROC, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT2, seat + 1));
                }
                else
                    croc->EnterVehicle(target, seat);
            }
    }

    void CheckRemoval(AuraEffect const*, AuraEffectHandleModes)
    {
        if (_blocked)
            PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectApply.Register(&spell_uldum_tiny_teeth::CheckVehicle, EFFECT_0, SPELL_AURA_SET_VEHICLE_ID, AURA_EFFECT_HANDLE_REAL);
        AfterEffectApply.Register(&spell_uldum_tiny_teeth::Hatch, EFFECT_0, SPELL_AURA_SET_VEHICLE_ID, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove.Register(&spell_uldum_tiny_teeth::CheckRemoval, EFFECT_0, SPELL_AURA_SET_VEHICLE_ID, AURA_EFFECT_HANDLE_REAL);
    }

    bool _blocked = false;
};

struct npc_uldum_young_crocolisk : PassiveAI
{
    npc_uldum_young_crocolisk(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (Unit* host = me->GetVehicleBase())
        {
            if (host->IsPlayer() && host->IsFalling() && host->HasAura(SPELL_TINY_TEETH))
            {
                host->CastSpell(host, SPELL_SHAKE_OFF_CROCS, true);
                host->RemoveAurasDueToSpell(SPELL_TINY_TEETH);
            }
        }
        else if ((_unseated += Milliseconds(diff)) >= 1s)
            me->DespawnOrUnsummon();
    }

private:
    Milliseconds _unseated = 0ms;
};

enum HighCommander
{
    QUEST_PLOUGHSHARES_TO_SWORDS = 28201,
    QUEST_ANCIENT_WEAPONS        = 27839,
    SPELL_RECRUIT_LABORER        = 89278,
    NPC_NEFERSET_SMUGGLER        = 46884,
    NPC_RAMKAHEN_RECRUIT         = 46886,
    NPC_RAMKAHEN_RECRUIT_2       = 46887
};

struct npc_uldum_ramkahen_laborer : ScriptedAI
{
    npc_uldum_ramkahen_laborer(Creature* creature) : ScriptedAI(creature) { }

    bool GossipHello(Player* player) override
    {
        if (me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP)
            && player->GetQuestStatus(QUEST_PLOUGHSHARES_TO_SWORDS) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(me, SPELL_RECRUIT_LABORER, true);
        return true;
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_RECRUIT_LABORER || !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
            return;

        Player* player = caster->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_PLOUGHSHARES_TO_SWORDS) != QUEST_STATUS_INCOMPLETE)
            return;

        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
        me->SetFacingToObject(player);
        Talk(0, player);
        player->KilledMonsterCredit(me->GetEntry(), me->GetGUID());
        me->GetMotionMaster()->MovePoint(0, -9932.f, -1206.f, 47.63f);
        me->DespawnOrUnsummon(6s, 20s);
    }
};

// 87298 - the horn requires the Ancient Tol'vir Weapons focus. The
// recruits distract the smugglers while the player searches the crates.
class spell_uldum_horn_of_ramkahen : public SpellScript
{
    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_ANCIENT_WEAPONS) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void CallLaborers()
    {
        Unit* caster = GetCaster();
        if (caster->FindNearestCreature(NPC_RAMKAHEN_RECRUIT, 100.f)
            || caster->FindNearestCreature(NPC_RAMKAHEN_RECRUIT_2, 100.f))
            return;

        std::list<Creature*> smugglers;
        caster->GetCreatureListWithEntryInGrid(smugglers, NPC_NEFERSET_SMUGGLER, 100.f);
        smugglers.remove_if([](Creature* smuggler) { return !smuggler->IsAlive(); });
        if (smugglers.empty())
            return;

        auto target = smugglers.begin();
        for (uint8 i = 0; i < 8; ++i)
        {
            Position pos(-10418.f + 3.f * (i / 4), -1312.f + 4.f * (i % 4), 44.f, float(M_PI));
            caster->UpdateGroundPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
            if (Creature* recruit = caster->SummonCreature(i % 2 ? NPC_RAMKAHEN_RECRUIT : NPC_RAMKAHEN_RECRUIT_2,
                pos, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 90s))
                recruit->AI()->AttackStart(*target);

            if (++target == smugglers.end())
                target = smugglers.begin();
        }
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_uldum_horn_of_ramkahen::CheckCast);
        AfterCast.Register(&spell_uldum_horn_of_ramkahen::CallLaborers);
    }
};

enum HighCouncil
{
    QUEST_THE_HIGH_COUNCILS_DECISION = 28533,
    NPC_COUNCIL_PHAORIS              = 49170,
    NPC_COUNCIL_AMET                 = 49172,
    NPC_COUNCIL_KAMSES               = 49183,
    NPC_COUNCIL_TANOTEP              = 49175,
    NPC_RAMKAHEN_ENVOY               = 49202
};

struct npc_uldum_high_council_camera : SceneCameraAI
{
    npc_uldum_high_council_camera(Creature* creature) : SceneCameraAI(creature, QUEST_THE_HIGH_COUNCILS_DECISION, SPELL_PALACE_RIDE, Complete) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestRewardStatus(QUEST_THE_HIGH_COUNCILS_DECISION);
    }

    void Line(Milliseconds delay, uint32 actor, uint8 line)
    {
        At(delay, [this, actor, line](Player* player)
        {
            Focus(actor);
            Speak(actor, line, player);
        });
    }

    void Start(Player*) override
    {
        At(1s, [this](Player*)
        {
            Spawn(NPC_COUNCIL_PHAORIS, { -9380.08f, -958.96f, 113.85f, 3.14f });
            Spawn(NPC_COUNCIL_KAMSES, { -9388.f, -953.f, 113.85f, 5.64f });
            Spawn(NPC_COUNCIL_AMET, { -9391.f, -959.f, 113.85f, 0.f });
            Spawn(NPC_COUNCIL_TANOTEP, { -9388.f, -965.f, 113.85f, 0.64f });
            me->NearTeleportTo(-9385.f, -948.f, 119.f, 4.7f);
        });
        Line(3s, NPC_COUNCIL_PHAORIS, 0);
        Line(11s, NPC_COUNCIL_KAMSES, 0);
        Line(19s, NPC_COUNCIL_TANOTEP, 0);
        Line(24s, NPC_COUNCIL_AMET, 0);
        Line(29s, NPC_COUNCIL_AMET, 1);
        Line(38s, NPC_COUNCIL_AMET, 2);
        Line(46s, NPC_COUNCIL_AMET, 3);
        At(55s, [this](Player*)
        {
            Spawn(NPC_RAMKAHEN_ENVOY, { -9410.f, -960.f, 111.f, 0.f });
            Move(NPC_RAMKAHEN_ENVOY, { -9394.f, -956.f, 113.8f }, 6.f);
            Focus(NPC_RAMKAHEN_ENVOY);
        });
        Line(58s, NPC_RAMKAHEN_ENVOY, 0);
        Line(66s, NPC_RAMKAHEN_ENVOY, 1);
        Line(71s, NPC_COUNCIL_PHAORIS, 1);
        Line(76s, NPC_COUNCIL_PHAORIS, 2);
        Line(81s, NPC_COUNCIL_PHAORIS, 3);
        At(86s, [this](Player*) { DoCastSelf(SPELL_FADE_TO_BLACK, true); });
        EndAt(87s);
    }

    static void Complete(Player* player)
    {
        player->NearTeleportTo(-9385.f, -959.f, 113.85f, 0.f);
    }
};
}

void AddSC_uldum_ramkahen()
{
    using namespace Uldum::Ramkahen;
    RegisterCreatureAI(npc_uldum_orsis_colossus);
    RegisterCreatureAI(npc_uldum_post_orsis_camera);
    RegisterCreatureAI(npc_uldum_ramkahen_prisoner);
    RegisterCreatureAI(npc_uldum_tahet);
    RegisterCreatureAI(npc_uldum_caimas);
    RegisterCreatureAI(npc_uldum_young_crocolisk);
    RegisterSpellScript(spell_uldum_tiny_teeth);
    RegisterCreatureAI(npc_uldum_ramkahen_laborer);
    RegisterSpellScript(spell_uldum_horn_of_ramkahen);
    RegisterCreatureAI(npc_uldum_high_council_camera);
}
