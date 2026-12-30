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
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedEscortAI.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "WaypointManager.h"
#include <limits>

namespace TheScarletEnclave::Chapter2
{
// Chapter II - Havenshire and New Avalon
enum NewAvalonAssault
{
    SPELL_CHAPTER_II        = 52597,
    SPELL_GHOULPLOSION      = 52672,
    SPELL_SCARLET_GHOUL     = 52683,
    SPELL_SCOURGE_GRYPHON   = 52685,

    NPC_ACHERUS_NECROMANCER = 28889,
    NPC_GOTHIK_CHAPTER_II   = 28890,
    NPC_SCARLET_GRYPHON     = 28893,
    NPC_SCARLET_GHOUL       = 28897,
    NPC_GLUTTONOUS_GEIST    = 28905,
    NPC_SCOURGE_GRYPHON     = 28906,

    PATH_GHOUL_FIRST        = 2889700,
    PATH_GHOUL_LAST         = 2889706,
    PATH_GRYPHON_FIRST      = 2890600,
    PATH_GRYPHON_LAST       = 2890604
};

// 52597 - Chapter II. A player can log in at the inn, several grids away
// from the bodies. Keep the original patrols moving for the whole chapter.
class spell_scarlet_enclave_chapter_two : public AuraScript
{
    void ActivatePatrols(AuraEffect const*, AuraEffectHandleModes)
    {
        Map* map = GetTarget()->FindMap();
        if (!map || map->GetId() != 609 || !GetTarget()->IsPlayer())
            return;

        for (uint32 spawn : { 16668, 16669, 82879, 130118, 130119, 130120, 130121 })
        {
            CreatureData const* data = sObjectMgr->GetCreatureData(spawn);
            if (!data || data->mapId != map->GetId() || (data->id != NPC_ACHERUS_NECROMANCER && data->id != NPC_GOTHIK_CHAPTER_II))
                continue;

            map->LoadGrid(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());
            if (Creature* caster = map->GetCreatureBySpawnId(spawn))
                caster->setActive(true);
        }
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_scarlet_enclave_chapter_two::ActivatePatrols, EFFECT_0, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 28889, 28890 - Acherus Necromancers and Gothik the Harvester
struct npc_acherus_necromancer : public PassiveAI
{
    npc_acherus_necromancer(Creature* creature) : PassiveAI(creature), _gothik(creature->GetEntry() == NPC_GOTHIK_CHAPTER_II) { }

    enum Events
    {
        EVENT_FIND_BODY = 1,
        EVENT_CLEAR_GEIST,
        EVENT_RAISE_DEAD,
        EVENT_RESUME_PATROL,
        POINT_BODY
    };

    void Reset() override
    {
        _events.Reset();
        if (_body)
            me->ResumeMovement();
        _body.Clear();
        _geist.Clear();
        if (_gothik)
            _events.ScheduleEvent(EVENT_FIND_BODY, 50s, 60s);
        else
            _events.ScheduleEvent(EVENT_FIND_BODY, 20s, 30s);
    }

    Creature* FindBody() const
    {
        // The fallen Scarlet troops are living spawns with permanent feign death.
        static constexpr uint32 bodies[] = { 28886, 28891, 28892, 28895, 28896, 28898, NPC_SCARLET_GRYPHON };
        Creature* nearest = nullptr;
        float range = 60.0f;
        for (uint32 entry : bodies)
        {
            if (entry == NPC_SCARLET_GRYPHON && !_gothik)
                continue;

            if (Creature* body = me->FindNearestCreature(entry, range))
            {
                nearest = body;
                range = me->GetDistance(body);
            }
        }
        return nearest;
    }

    void StartRitual()
    {
        bool occupied = false;
        for (auto const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource(); player && player->HasAura(SPELL_CHAPTER_II))
            {
                occupied = true;
                break;
            }

        if (!occupied)
        {
            me->setActive(false);
            Reset();
            return;
        }

        Creature* body = FindBody();
        if (!body)
        {
            _events.ScheduleEvent(EVENT_FIND_BODY, 5s, 10s);
            return;
        }

        _body = body->GetGUID();
        me->PauseMovement();
        float x, y, z;
        body->GetClosePoint(x, y, z, me->GetCombatReach());
        me->GetMotionMaster()->MovePoint(POINT_BODY, x, y, z);
        // An interrupted approach must not stall the patrol.
        _events.ScheduleEvent(EVENT_RESUME_PATROL, 30s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_BODY || !_body)
            return;

        Creature* body = ObjectAccessor::GetCreature(*me, _body);
        if (!body || !me->IsWithinDistInMap(body, 5.0f))
        {
            Reset();
            return;
        }

        me->SetFacingToObject(body);
        if (_gothik)
            Talk(body->GetEntry() == NPC_SCARLET_GRYPHON ? 0 : 1);

        if (Creature* geist = me->FindNearestCreature(NPC_GLUTTONOUS_GEIST, 3.0f))
        {
            _geist = geist->GetGUID();
            _events.ScheduleEvent(EVENT_CLEAR_GEIST, 3s);
        }
        _events.ScheduleEvent(EVENT_RAISE_DEAD, _geist ? 6s : 3s);
        _events.RescheduleEvent(EVENT_RESUME_PATROL, _geist ? 9s : 6s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_FIND_BODY:
                StartRitual();
                break;
            case EVENT_CLEAR_GEIST:
                if (Creature* geist = ObjectAccessor::GetCreature(*me, _geist))
                {
                    if (_gothik)
                        Talk(2);
                    me->SetFacingToObject(geist);
                    DoCast(geist, SPELL_GHOULPLOSION);
                }
                break;
            case EVENT_RAISE_DEAD:
                if (Creature* body = ObjectAccessor::GetCreature(*me, _body))
                {
                    me->SetFacingToObject(body);
                    DoCast(body, body->GetEntry() == NPC_SCARLET_GRYPHON ? SPELL_SCOURGE_GRYPHON : SPELL_SCARLET_GHOUL);
                }
                break;
            case EVENT_RESUME_PATROL:
                Reset();
                break;
        }
    }

private:
    bool const _gothik;
    ObjectGuid _body;
    ObjectGuid _geist;
    EventMap _events;
};

// 28897, 28906 - Scarlet Ghouls and Scourge Gryphons
struct npc_new_avalon_reinforcement : public ScriptedAI
{
    npc_new_avalon_reinforcement(Creature* creature) : ScriptedAI(creature) { }

    enum Events
    {
        EVENT_TALK = 1,
        EVENT_ADVANCE,
        EVENT_PATROL,
        EVENT_ROAM,
        POINT_ABOVE_GATE
    };

    void IsSummonedBy(Unit*) override
    {
        me->setActive(true);
        me->DespawnOrUnsummon(5min);
        if (me->GetEntry() == NPC_SCARLET_GHOUL)
        {
            me->m_CombatDistance = 30.0f;
            _events.ScheduleEvent(EVENT_TALK, 2s);
            _events.ScheduleEvent(EVENT_ADVANCE, 5s);
        }
        else
        {
            me->SetReactState(REACT_PASSIVE);
            _events.ScheduleEvent(EVENT_ADVANCE, 3s);
        }
    }

    void Advance()
    {
        if (me->GetEntry() == NPC_SCOURGE_GRYPHON)
        {
            static Position const gates[] = { { 1805.06f, -5810.82f, 128.38f }, { 1831.77f, -5913.56f, 129.329f } };
            me->GetMotionMaster()->MovePoint(POINT_ABOVE_GATE, gates[urand(0, 1)], false);
            return;
        }

        // Join the nearest approach from this body, including the two paths
        // that climb from Light's Point up to the battlefield.
        float best = std::numeric_limits<float>::max();
        uint32 route = 0;
        for (uint32 id = PATH_GHOUL_FIRST; id <= PATH_GHOUL_LAST; ++id)
            if (WaypointPath const* path = sWaypointMgr->GetPath(id); path && !path->Nodes.empty())
            {
                WaypointNode const& start = path->Nodes.front();
                float distance = me->GetExactDistSq(start.X, start.Y, start.Z);
                if (distance < best)
                {
                    best = distance;
                    route = id;
                }
            }

        if (route)
            me->GetMotionMaster()->MovePath(route, false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_ABOVE_GATE)
            _events.ScheduleEvent(EVENT_PATROL, 1ms);
    }

    void WaypointPathEnded(uint32, uint32 pathId) override
    {
        if (pathId >= PATH_GHOUL_FIRST && pathId <= PATH_GHOUL_LAST)
            _events.ScheduleEvent(EVENT_ROAM, 1ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
            switch (eventId)
            {
                case EVENT_TALK:
                    Talk(0);
                    break;
                case EVENT_ADVANCE:
                    Advance();
                    break;
                case EVENT_PATROL:
                    me->SetReactState(REACT_AGGRESSIVE);
                    me->GetMotionMaster()->MovePath(urand(PATH_GRYPHON_FIRST, PATH_GRYPHON_LAST), true);
                    break;
                case EVENT_ROAM:
                    me->SetHomePosition(me->GetPosition());
                    me->GetMotionMaster()->MoveRandom(30.0f);
                    break;
            }

        ScriptedAI::UpdateAI(diff);
    }

private:
    EventMap _events;
};

/*######
## npc_koltira_deathweaver
######*/

enum Koltira
{
    SAY_BREAKOUT1                   = 0,
    SAY_BREAKOUT2                   = 1,
    SAY_BREAKOUT3                   = 2,
    SAY_BREAKOUT4                   = 3,
    SAY_BREAKOUT5                   = 4,
    SAY_BREAKOUT6                   = 5,
    SAY_BREAKOUT7                   = 6,
    SAY_BREAKOUT8                   = 7,
    SAY_BREAKOUT9                   = 8,
    SAY_BREAKOUT10                  = 9,

    SPELL_KOLTIRA_TRANSFORM         = 52899,
    SPELL_ANTI_MAGIC_ZONE           = 52894,

    QUEST_BREAKOUT                  = 12727,

    NPC_CRIMSON_ACOLYTE             = 29007,
    NPC_HIGH_INQUISITOR_VALROTH     = 29001,

    //not sure about this id
    //NPC_DEATH_KNIGHT_MOUNT        = 29201,
    MODEL_DEATH_KNIGHT_MOUNT        = 25278
};

class npc_koltira_deathweaver : public CreatureScript
{
public:
    npc_koltira_deathweaver() : CreatureScript("npc_koltira_deathweaver") { }

    struct npc_koltira_deathweaverAI : public EscortAI
    {
        npc_koltira_deathweaverAI(Creature* creature) : EscortAI(creature)
        {
            Initialize();
            me->SetReactState(REACT_DEFENSIVE);
        }

        void Initialize()
        {
            wave = 0;
            waveTimer = 3000;
            valrothGUID.Clear();
        }

        void Reset() override
        {
            if (!HasEscortState(STATE_ESCORT_ESCORTING))
            {
                Initialize();
                me->LoadEquipment(0, true);
                me->RemoveAurasDueToSpell(SPELL_ANTI_MAGIC_ZONE);
                me->RemoveAurasDueToSpell(SPELL_KOLTIRA_TRANSFORM);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            }
        }

        void WaypointReached(uint32 waypointId, uint32 /*pathId*/) override
        {
            switch (waypointId)
            {
                case 0:
                    Talk(SAY_BREAKOUT1);
                    break;
                case 1:
                    me->SetStandState(UNIT_STAND_STATE_KNEEL);
                    break;
                case 2:
                    me->SetStandState(UNIT_STAND_STATE_STAND);
                    DoCast(me, SPELL_KOLTIRA_TRANSFORM);
                    me->LoadEquipment();
                    break;
                case 3:
                    SetEscortPaused(true);
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    me->SetStandState(UNIT_STAND_STATE_KNEEL);
                    Talk(SAY_BREAKOUT2);
                    DoCastSelf(SPELL_ANTI_MAGIC_ZONE, true);
                    break;
                case 4:
                    SetRun(true);
                    break;
                case 9:
                    me->Mount(MODEL_DEATH_KNIGHT_MOUNT);
                    break;
                case 10:
                    me->Dismount();
                    break;
            }
        }

        void JustSummoned(Creature* summoned) override
        {
            summoned->SetFullPower(POWER_MANA);
            summoned->SetImmuneToPC(false);
            if (Player* player = GetPlayerForEscort())
                summoned->AI()->AttackStart(player);

            if (summoned->GetEntry() == NPC_HIGH_INQUISITOR_VALROTH)
                valrothGUID = summoned->GetGUID();
        }

        void SummonAcolyte(uint32 uiAmount)
        {
            for (uint32 i = 0; i < uiAmount; ++i)
                me->SummonCreature(NPC_CRIMSON_ACOLYTE, 1642.329f, -6045.818f, 127.583f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 5000);
        }

        void UpdateAI(uint32 uiDiff) override
        {
            EscortAI::UpdateAI(uiDiff);

            if (HasEscortState(STATE_ESCORT_PAUSED))
            {
                if (waveTimer <= uiDiff)
                {
                    switch (wave)
                    {
                        case 0:
                            Talk(SAY_BREAKOUT3);
                            SummonAcolyte(3);
                            waveTimer = 20000;
                            break;
                        case 1:
                            Talk(SAY_BREAKOUT4);
                            SummonAcolyte(3);
                            waveTimer = 20000;
                            break;
                        case 2:
                            Talk(SAY_BREAKOUT5);
                            SummonAcolyte(4);
                            waveTimer = 20000;
                            break;
                        case 3:
                            Talk(SAY_BREAKOUT6);
                            me->SummonCreature(NPC_HIGH_INQUISITOR_VALROTH, 1642.329f, -6045.818f, 127.583f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 1000);
                            waveTimer = 1000;
                            break;
                        case 4:
                        {
                            Creature* temp = ObjectAccessor::GetCreature(*me, valrothGUID);

                            if (!temp || !temp->IsAlive())
                            {
                                Talk(SAY_BREAKOUT8);
                                waveTimer = 5000;
                            }
                            else
                            {
                                waveTimer = 2500;
                                return;
                            }
                            break;
                        }
                        case 5:
                            Talk(SAY_BREAKOUT9);
                            me->RemoveAurasDueToSpell(SPELL_ANTI_MAGIC_ZONE);
                            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                            waveTimer = 2500;
                            break;
                        case 6:
                            Talk(SAY_BREAKOUT10);
                            SetEscortPaused(false);
                            break;
                    }

                    ++wave;
                }
                else
                    waveTimer -= uiDiff;
            }
        }

        void QuestAccept(Player* player, const Quest* quest) override
        {
            if (quest->GetQuestId() == QUEST_BREAKOUT && !HasEscortState(STATE_ESCORT_ESCORTING))
            {
                me->SetReactState(REACT_PASSIVE);
                me->RemoveAurasDueToSpell(SPELL_ANTI_MAGIC_ZONE);
                me->SetStandState(UNIT_STAND_STATE_STAND);
                Start(false, false, player->GetGUID());
                // Start clears template immunity. Guards upstairs must not pin Koltira to the rack.
                me->SetImmuneToNPC(true);
            }
        }

    private:
        uint8 wave;
        uint32 waveTimer;
        ObjectGuid valrothGUID;

    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_koltira_deathweaverAI(creature);
    }
};

//Scarlet courier
enum ScarletCourierEnum
{
    SAY_TREE1                          = 0,
    SAY_TREE2                          = 1,
    SPELL_SHOOT                        = 52818,
    GO_INCONSPICUOUS_TREE              = 191144,
    NPC_SCARLET_COURIER                = 29076
};

class npc_scarlet_courier : public CreatureScript
{
public:
    npc_scarlet_courier() : CreatureScript("npc_scarlet_courier") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_scarlet_courierAI(creature);
    }

    struct npc_scarlet_courierAI : public ScriptedAI
    {
        npc_scarlet_courierAI(Creature* creature) : ScriptedAI(creature)
        {
            Initialize();
        }

        void Initialize()
        {
            uiStage = 1;
            uiStage_timer = 3000;
        }

        uint32 uiStage;
        uint32 uiStage_timer;

        void Reset() override
        {
            me->Mount(14338); // not sure about this id
            Initialize();
        }

        void JustEngagedWith(Unit* /*who*/) override
        {
            Talk(SAY_TREE2);
            me->Dismount();
            uiStage = 0;
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type != POINT_MOTION_TYPE)
                return;

            if (id == 1)
                uiStage = 2;
        }

        void UpdateAI(uint32 diff) override
        {
            if (uiStage && !me->IsInCombat())
            {
                if (uiStage_timer <= diff)
                {
                    switch (uiStage)
                    {
                    case 1:
                        me->SetWalk(true);
                        if (GameObject* tree = me->FindNearestGameObject(GO_INCONSPICUOUS_TREE, 40.0f))
                        {
                            Talk(SAY_TREE1);
                            float x, y, z;
                            tree->GetContactPoint(me, x, y, z);
                            me->GetMotionMaster()->MovePoint(1, x, y, z);
                        }
                        break;
                    case 2:
                        if (GameObject* tree = me->FindNearestGameObject(GO_INCONSPICUOUS_TREE, 40.0f))
                            if (Unit* unit = tree->GetOwner())
                                AttackStart(unit);
                        break;
                    }
                    uiStage_timer = 3000;
                    uiStage = 0;
                } else uiStage_timer -= diff;
            }

            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };

};

// 53099 - Portal Effect: Acherus
class spell_q12757_portal_to_acherus : public SpellScript
{
    bool Validate(SpellInfo const* info) override
    {
        return ValidateSpellInfo({ uint32(info->Effects[EFFECT_0].CalcValue()) });
    }

    void HandlePortal(SpellEffIndex /*effIndex*/)
    {
        if (Player* player = GetHitPlayer())
            if (player->GetQuestStatus(GetSpellInfo()->Effects[EFFECT_1].CalcValue()) == QUEST_STATUS_COMPLETE)
                player->CastSpell(player, GetEffectValue(), true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_q12757_portal_to_acherus::HandlePortal, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

//Koltira & Valroth- Breakout

enum valroth
{
  //SAY_VALROTH1                      = 0, Unused
    SAY_VALROTH_AGGRO                 = 1,
    SAY_VALROTH_RAND                  = 2,
    SAY_VALROTH_DEATH                 = 3,
    SPELL_RENEW                       = 38210,
    SPELL_INQUISITOR_PENANCE          = 52922,
    SPELL_VALROTH_SMITE               = 52926,
    SPELL_SUMMON_VALROTH_REMAINS      = 52929
};

class npc_high_inquisitor_valroth : public CreatureScript
{
public:
    npc_high_inquisitor_valroth() : CreatureScript("npc_high_inquisitor_valroth") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_high_inquisitor_valrothAI(creature);
    }

    struct npc_high_inquisitor_valrothAI : public ScriptedAI
    {
        npc_high_inquisitor_valrothAI(Creature* creature) : ScriptedAI(creature)
        {
            Initialize();
        }

        void Initialize()
        {
            uiRenew_timer = 1000;
            uiInquisitor_Penance_timer = 2000;
            uiValroth_Smite_timer = 1000;
        }

        uint32 uiRenew_timer;
        uint32 uiInquisitor_Penance_timer;
        uint32 uiValroth_Smite_timer;

        void Reset() override
        {
            Initialize();
        }

        void JustEngagedWith(Unit* who) override
        {
            Talk(SAY_VALROTH_AGGRO);
            DoCast(who, SPELL_VALROTH_SMITE);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uiRenew_timer <= diff)
            {
                Shout();
                DoCast(me, SPELL_RENEW);
                uiRenew_timer = urand(1000, 6000);
                return;
            } else uiRenew_timer -= diff;

            if (uiInquisitor_Penance_timer <= diff)
            {
                Shout();
                DoCastVictim(SPELL_INQUISITOR_PENANCE);
                uiInquisitor_Penance_timer = urand(2000, 7000);
                return;
            } else uiInquisitor_Penance_timer -= diff;

            if (uiValroth_Smite_timer <= diff)
            {
                Shout();
                DoCastVictim(SPELL_VALROTH_SMITE);
                uiValroth_Smite_timer = urand(1000, 6000);
            } else uiValroth_Smite_timer -= diff;

            DoMeleeAttackIfReady();
        }

        void Shout()
        {
            if (rand32() % 100 < 15)
                Talk(SAY_VALROTH_RAND);
        }

        void JustDied(Unit* killer) override
        {
            Talk(SAY_VALROTH_DEATH);
            if (killer)
                killer->CastSpell(me, SPELL_SUMMON_VALROTH_REMAINS, true);
        }
    };

};

/*######
## npc_a_special_surprise
######*/
enum SpecialSurprise
{
    SAY_EXEC_START            = 0,
    SAY_EXEC_PROG             = 1,
    SAY_EXEC_NAME             = 2,
    SAY_EXEC_RECOG            = 3,
    SAY_EXEC_NOREM            = 4,
    SAY_EXEC_THINK            = 5,
    SAY_EXEC_LISTEN           = 6,
    SAY_EXEC_TIME             = 7,
    SAY_EXEC_WAITING          = 8,
    EMOTE_DIES                = 9,
    SAY_HARFORD_PAIN          = 10,

    NPC_LORD_HARFORD          = 49355,
    NPC_GALLY_LUMPSTAIN       = 49356,

    SAY_PLAGUEFIST            = 0,
    NPC_PLAGUEFIST            = 29053
};

class npc_a_special_surprise : public CreatureScript
{
public:
    npc_a_special_surprise() : CreatureScript("npc_a_special_surprise") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_a_special_surpriseAI(creature);
    }

    struct npc_a_special_surpriseAI : public ScriptedAI
    {
        npc_a_special_surpriseAI(Creature* creature) : ScriptedAI(creature) { }

        uint32 ExecuteSpeech_Timer = 0;
        uint32 ExecuteSpeech_Counter = 0;
        ObjectGuid PlayerGUID;

        void Reset() override
        {
            ExecuteSpeech_Timer = 0;
            ExecuteSpeech_Counter = 0;
            PlayerGUID.Clear();
            me->SetStandState(UNIT_STAND_STATE_KNEEL);
            me->SetImmuneToPC(true);
        }

        bool MeetQuestCondition(Player const* player) const
        {
            switch (me->GetEntry())
            {
                case 29061: return player->GetQuestStatus(12742) == QUEST_STATUS_INCOMPLETE; // Ellen Stanbridge
                case 29072: return player->GetQuestStatus(12748) == QUEST_STATUS_INCOMPLETE; // Kug Ironjaw
                case 29067: return player->GetQuestStatus(12744) == QUEST_STATUS_INCOMPLETE; // Donovan Pulfrost
                case 29065: return player->GetQuestStatus(12743) == QUEST_STATUS_INCOMPLETE; // Yazmina Oakenthorn
                case 29071: return player->GetQuestStatus(12750) == QUEST_STATUS_INCOMPLETE; // Antoine Brack
                case 29032: return player->GetQuestStatus(12739) == QUEST_STATUS_INCOMPLETE; // Malar Bravehorn
                case 29068: return player->GetQuestStatus(12745) == QUEST_STATUS_INCOMPLETE; // Goby Blastenheimer
                case 29073: return player->GetQuestStatus(12749) == QUEST_STATUS_INCOMPLETE; // Iggy Darktusk
                case 29074: return player->GetQuestStatus(12747) == QUEST_STATUS_INCOMPLETE; // Lady Eonys
                case 29070: return player->GetQuestStatus(12746) == QUEST_STATUS_INCOMPLETE; // Valok the Righteous
                case NPC_LORD_HARFORD:    return player->GetQuestStatus(28649) == QUEST_STATUS_INCOMPLETE;
                case NPC_GALLY_LUMPSTAIN: return player->GetQuestStatus(28650) == QUEST_STATUS_INCOMPLETE;
                default: return false;
            }
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (PlayerGUID || who->GetTypeId() != TYPEID_PLAYER || !who->IsWithinDist(me, INTERACTION_DISTANCE))
                return;

            if (MeetQuestCondition(who->ToPlayer()))
                PlayerGUID = who->GetGUID();
        }

        void UpdateAI(uint32 diff) override
        {
            if (PlayerGUID && !me->GetVictim() && me->IsAlive())
            {
                if (ExecuteSpeech_Timer <= diff)
                {
                    Player* player = ObjectAccessor::GetPlayer(*me, PlayerGUID);

                    if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 30.0f) || !MeetQuestCondition(player))
                    {
                        Reset();
                        return;
                    }

                    switch (ExecuteSpeech_Counter)
                    {
                        case 0:
                            Talk(SAY_EXEC_START, player);
                            break;
                        case 1:
                            me->SetStandState(UNIT_STAND_STATE_STAND);
                            break;
                        case 2:
                            Talk(SAY_EXEC_PROG, player);
                            break;
                        case 3:
                            Talk(SAY_EXEC_NAME, player);
                            break;
                        case 4:
                            Talk(SAY_EXEC_RECOG, player);
                            break;
                        case 5:
                            Talk(SAY_EXEC_NOREM, player);
                            if (me->GetEntry() != NPC_LORD_HARFORD)
                                ++ExecuteSpeech_Counter;
                            break;
                        case 6:
                            Talk(SAY_HARFORD_PAIN, player);
                            break;
                        case 7:
                            Talk(SAY_EXEC_THINK, player);
                            break;
                        case 8:
                            Talk(SAY_EXEC_LISTEN, player);
                            break;
                        case 9:
                            if (Creature* Plaguefist = GetClosestCreatureWithEntry(me, NPC_PLAGUEFIST, 85.0f))
                                Plaguefist->AI()->Talk(SAY_PLAGUEFIST, player);
                            break;
                        case 10:
                            Talk(SAY_EXEC_TIME, player);
                            me->SetStandState(UNIT_STAND_STATE_KNEEL);
                            me->SetImmuneToPC(false);
                            break;
                        case 11:
                            Talk(SAY_EXEC_WAITING, player);
                            break;
                        case 12:
                            Talk(EMOTE_DIES);
                            me->KillSelf();
                            return;
                    }

                    if (me->GetEntry() == NPC_LORD_HARFORD && (ExecuteSpeech_Counter == 5 || ExecuteSpeech_Counter == 6))
                        ExecuteSpeech_Timer = 3500;
                    else if (ExecuteSpeech_Counter >= 10)
                        ExecuteSpeech_Timer = 15000;
                    else
                        ExecuteSpeech_Timer = 7000;

                    ++ExecuteSpeech_Counter;
                }
                else
                    ExecuteSpeech_Timer -= diff;
            }
        }
    };
};
}

void AddSC_the_scarlet_enclave_chapter_2()
{
    using namespace TheScarletEnclave::Chapter2;
    RegisterSpellScript(spell_scarlet_enclave_chapter_two);
    RegisterCreatureAI(npc_acherus_necromancer);
    RegisterCreatureAI(npc_new_avalon_reinforcement);
    RegisterSpellScript(spell_q12757_portal_to_acherus);
    new npc_scarlet_courier();
    new npc_koltira_deathweaver();
    new npc_high_inquisitor_valroth();
    new npc_a_special_surprise();
}
