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

/* ScriptData
SDName: Azuremyst_Isle
SD%Complete: 75
SDComment: Quest support: 9283, 9537, 9582, 9554, ? (special flight path, proper model for mount missing). 9582.
SDCategory: Azuremyst Isle
EndScriptData */

/* ContentData
npc_draenei_survivor
npc_engineer_spark_overgrind
npc_geezle
npc_injured_draenei
npc_magwin
go_ravager_cage
npc_death_ravager
EndContentData */

#include "ScriptMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace AzuremstIsle
{
/*######
## npc_draenei_survivor
######*/

enum draeneiSurvivor
{
    SAY_HEAL            = 0,
    SAY_HELP            = 1,
    SPELL_IRRIDATION    = 35046,
    SPELL_STUNNED       = 28630
};

class npc_draenei_survivor : public CreatureScript
{
public:
    npc_draenei_survivor() : CreatureScript("npc_draenei_survivor") { }

    struct npc_draenei_survivorAI : public ScriptedAI
    {
        npc_draenei_survivorAI(Creature* creature) : ScriptedAI(creature)
        {
            Initialize();
        }

        void Initialize()
        {
            pCaster.Clear();

            SayThanksTimer = 0;
            RunAwayTimer = 0;
            SayHelpTimer = 10000;

            CanSayHelp = true;
        }

        ObjectGuid pCaster;

        uint32 SayThanksTimer;
        uint32 RunAwayTimer;
        uint32 SayHelpTimer;

        bool CanSayHelp;

        void Reset() override
        {
            Initialize();

            DoCast(me, SPELL_IRRIDATION, true);

            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);
            me->SetHealth(me->CountPctFromMaxHealth(10));
            me->SetStandState(UNIT_STAND_STATE_SLEEP);
        }

        void JustEngagedWith(Unit* /*who*/) override { }

        void MoveInLineOfSight(Unit* who) override
        {
            if (CanSayHelp && who->GetTypeId() == TYPEID_PLAYER && me->IsFriendlyTo(who) && me->IsWithinDistInMap(who, 25.0f))
            {
                //Random switch between 4 texts
                Talk(SAY_HELP, who);

                SayHelpTimer = 20000;
                CanSayHelp = false;
            }
        }

        void SpellHit(WorldObject* caster, SpellInfo const* Spell) override
        {
            if (Spell->SpellFamilyFlags[2] & 0x080000000)
            {
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED);
                me->SetStandState(UNIT_STAND_STATE_STAND);

                DoCast(me, SPELL_STUNNED, true);

                pCaster = caster->GetGUID();

                SayThanksTimer = 5000;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (SayThanksTimer)
            {
                if (SayThanksTimer <= diff)
                {
                    me->RemoveAurasDueToSpell(SPELL_IRRIDATION);

                    if (Player* player = ObjectAccessor::GetPlayer(*me, pCaster))
                    {
                        Talk(SAY_HEAL, player);

                        player->TalkedToCreature(me->GetEntry(), me->GetGUID());
                    }

                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MovePoint(0, -4115.053711f, -13754.831055f, 73.508949f);

                    RunAwayTimer = 10000;
                    SayThanksTimer = 0;
                } else SayThanksTimer -= diff;

                return;
            }

            if (RunAwayTimer)
            {
                if (RunAwayTimer <= diff)
                    me->DespawnOrUnsummon();
                else
                    RunAwayTimer -= diff;

                return;
            }

            if (SayHelpTimer <= diff)
            {
                CanSayHelp = true;
                SayHelpTimer = 20000;
            } else SayHelpTimer -= diff;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_draenei_survivorAI(creature);
    }
};

/*######
## npc_engineer_spark_overgrind
######*/

enum Overgrind
{
    SAY_TEXT        = 0,
    SAY_EMOTE       = 1,
    ATTACK_YELL     = 2,

    MENU_SPARK      = 7426,
    QUEST_GNOMERCY  = 9537,
    SPELL_DYNAMITE  = 7978
};

class npc_engineer_spark_overgrind : public CreatureScript
{
public:
    npc_engineer_spark_overgrind() : CreatureScript("npc_engineer_spark_overgrind") { }

    struct npc_engineer_spark_overgrindAI : public ScriptedAI
    {
        npc_engineer_spark_overgrindAI(Creature* creature) : ScriptedAI(creature)
        {
            Initialize();
            NormFaction = creature->GetFaction();
            NpcFlags = creature->GetUInt32Value(UNIT_NPC_FLAGS);
        }

        void Initialize()
        {
            DynamiteTimer = 8000;
            EmoteTimer = urand(120000, 150000);

            IsTreeEvent = me->IsSummon();
        }

        void Reset() override
        {
            Initialize();

            me->SetFaction(NormFaction);
            me->SetUInt32Value(UNIT_NPC_FLAGS, NpcFlags);
        }

        void JustEngagedWith(Unit* who) override
        {
            Talk(ATTACK_YELL, who);
        }

        bool GossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
        {
            if (IsTreeEvent || menuId != MENU_SPARK || gossipListId != 0 || me->IsInCombat() ||
                player->GetQuestStatus(QUEST_GNOMERCY) != QUEST_STATUS_INCOMPLETE)
                return false;

            CloseGossipMenuFor(player);
            me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            me->SetFaction(FACTION_MONSTER);
            AttackStart(player);
            return true;
        }

        void UpdateAI(uint32 diff) override
        {
            if (!me->IsInCombat() && !IsTreeEvent)
            {
                if (EmoteTimer <= diff)
                {
                    Talk(SAY_TEXT);
                    Talk(SAY_EMOTE);
                    EmoteTimer = urand(120000, 150000);
                } else EmoteTimer -= diff;
            }
            else if (IsTreeEvent)
                return;

            if (!UpdateVictim())
                return;

            if (DynamiteTimer <= diff)
            {
                DoCastVictim(SPELL_DYNAMITE);
                DynamiteTimer = 8000;
            } else DynamiteTimer -= diff;

            DoMeleeAttackIfReady();
        }

    private:
        uint32 NormFaction;
        uint32 NpcFlags;
        uint32 DynamiteTimer;
        uint32 EmoteTimer;
        bool   IsTreeEvent;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_engineer_spark_overgrindAI(creature);
    }
};

/*######
## npc_injured_draenei
######*/

class npc_injured_draenei : public CreatureScript
{
public:
    npc_injured_draenei() : CreatureScript("npc_injured_draenei") { }

    struct npc_injured_draeneiAI : public ScriptedAI
    {
        npc_injured_draeneiAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _recoveryTimer = 0;
            me->setRegeneratingHealth(false);
            me->SetHealth(me->CountPctFromMaxHealth(15));
            switch (urand(0, 1))
            {
                case 0:
                    me->SetStandState(UNIT_STAND_STATE_SIT);
                    break;

                case 1:
                    me->SetStandState(UNIT_STAND_STATE_SLEEP);
                    break;
            }
        }

        void JustEngagedWith(Unit* /*who*/) override { }

        void MoveInLineOfSight(Unit* /*who*/) override { }

        void SpellHit(WorldObject* caster, SpellInfo const* spell) override
        {
            if (spell->Id == SPELL_FLASH_HEAL)
                if (Player* player = caster->ToPlayer())
                    if (player->GetQuestStatus(QUEST_AIDING_THE_INJURED) == QUEST_STATUS_INCOMPLETE)
                    {
                        player->KilledMonsterCredit(NPC_PRACTICE_CREDIT);
                        if (!_recoveryTimer)
                            _recoveryTimer = 20000;
                    }
        }

        void UpdateAI(uint32 diff) override
        {
            if (!_recoveryTimer)
                return;

            if (_recoveryTimer <= diff)
                Reset();
            else
                _recoveryTimer -= diff;
        }

    private:
        enum
        {
            SPELL_FLASH_HEAL         = 2061,
            QUEST_AIDING_THE_INJURED = 26970,
            NPC_PRACTICE_CREDIT      = 44175
        };

        uint32 _recoveryTimer = 0;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_injured_draeneiAI(creature);
    }
};

/*######
## npc_magwin
######*/

enum Magwin
{
    SAY_START                   = 0,
    SAY_AGGRO                   = 1,
    SAY_PROGRESS                = 2,
    SAY_END1                    = 3,
    SAY_END2                    = 4,
    EMOTE_HUG                   = 5,
    NPC_COWLEN                  = 17311,
    SAY_COWLEN                  = 0,
    EVENT_ACCEPT_QUEST          = 1,
    EVENT_START_ESCORT          = 2,
    EVENT_STAND                 = 3,
    EVENT_TALK_END              = 4,
    EVENT_COWLEN_TALK           = 5,
    QUEST_A_CRY_FOR_HELP        = 9528
};

class npc_magwin : public CreatureScript
{
public:
    npc_magwin() : CreatureScript("npc_magwin") { }

    struct npc_magwinAI : public EscortAI
    {
        npc_magwinAI(Creature* creature) : EscortAI(creature) { }

        void Reset() override
        {
            _events.Reset();
        }

        void JustEngagedWith(Unit* who) override
        {
            Talk(SAY_AGGRO, who);
        }

        void QuestAccept(Player* player, Quest const* quest) override
        {
            if (quest->GetQuestId() == QUEST_A_CRY_FOR_HELP)
            {
                _player = player->GetGUID();
                _events.ScheduleEvent(EVENT_ACCEPT_QUEST, Seconds(2));
            }
        }

        void WaypointReached(uint32 waypointId, uint32 /*pathId*/) override
        {
            if (Player* player = GetPlayerForEscort())
            {
                switch (waypointId)
                {
                    case 17:
                        Talk(SAY_PROGRESS, player);
                        break;
                    case 28:
                        player->GroupEventHappens(QUEST_A_CRY_FOR_HELP, me);
                        _events.ScheduleEvent(EVENT_TALK_END, Seconds(2));
                        SetRun(true);
                        break;
                    case 29:
                        if (Creature* cowlen = me->FindNearestCreature(NPC_COWLEN, 50.0f, true))
                            Talk(EMOTE_HUG, cowlen);
                        Talk(SAY_END2, player);
                        break;
                }
            }
        }

        void UpdateEscortAI(uint32 diff) override
        {
            _events.Update(diff);

            if (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_ACCEPT_QUEST:
                        if (Player* player = ObjectAccessor::GetPlayer(*me, _player))
                            Talk(SAY_START, player);
                        me->SetFaction(FACTION_ESCORTEE_N_NEUTRAL_PASSIVE);
                        _events.ScheduleEvent(EVENT_START_ESCORT, Seconds(1));
                        break;
                    case EVENT_START_ESCORT:
                        if (Player* player = ObjectAccessor::GetPlayer(*me, _player))
                            EscortAI::Start(true, false, player->GetGUID());
                        _events.ScheduleEvent(EVENT_STAND, Seconds(2));
                        break;
                    case EVENT_STAND: // Remove kneel standstate. Using a separate delayed event because it causes unwanted delay before starting waypoint movement.
                        me->SetByteValue(UNIT_FIELD_BYTES_1, 0, 0);
                        break;
                    case EVENT_TALK_END:
                        if (Player* player = ObjectAccessor::GetPlayer(*me, _player))
                            Talk(SAY_END1, player);
                        _events.ScheduleEvent(EVENT_COWLEN_TALK, Seconds(2));
                        break;
                    case EVENT_COWLEN_TALK:
                        if (Creature* cowlen = me->FindNearestCreature(NPC_COWLEN, 50.0f, true))
                            cowlen->AI()->Talk(SAY_COWLEN);
                        break;
                }
            }

            EscortAI::UpdateEscortAI(diff);
        }

    private:
        EventMap _events;
        ObjectGuid _player;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_magwinAI(creature);
    }
};

/*######
## npc_geezle
######*/

enum Geezle
{
    QUEST_TREES_COMPANY = 9531,

    SPELL_TREE_DISGUISE = 30298,

    GEEZLE_SAY_1    = 0,
    SPARK_SAY_2     = 3,
    SPARK_SAY_3     = 4,
    GEEZLE_SAY_4    = 1,
    SPARK_SAY_5     = 5,
    SPARK_SAY_6     = 6,
    GEEZLE_SAY_7    = 2,

    EMOTE_SPARK     = 7,

    NPC_GEEZLE      = 17318,
    NPC_SPARK       = 17243,
    GO_NAGA_FLAG    = 181694
};

Position const SparkPos = {-5029.91f, -11291.79f, 8.096f, 0.0f};

class npc_geezle : public CreatureScript
{
public:
    npc_geezle() : CreatureScript("npc_geezle") { }

    struct npc_geezleAI : public ScriptedAI
    {
        explicit npc_geezleAI(Creature* creature) : ScriptedAI(creature) { }

        ObjectGuid SparkGUID;
        uint8 Step = 0;
        uint32 SayTimer = 0;

        void JustAppeared() override
        {
            // The disguise sends event 10675 for each onlooker. Share the meeting.
            std::list<Creature*> actors;
            me->GetCreatureListWithEntryInGrid(actors, NPC_GEEZLE, 100.0f);
            for (Creature* actor : actors)
                if (actor->IsAlive() && actor->GetGUID() < me->GetGUID())
                {
                    me->DespawnOrUnsummon();
                    return;
                }

            me->SetReactState(REACT_PASSIVE);
            me->SetImmuneToAll(true);
            me->setActive(true);

            if (Creature* spark = me->SummonCreature(NPC_SPARK, SparkPos, TEMPSUMMON_TIMED_DESPAWN, 85s))
            {
                SparkGUID = spark->GetGUID();
                spark->SetReactState(REACT_PASSIVE);
                spark->SetImmuneToAll(true);
                spark->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            }
            else
                me->DespawnOrUnsummon();
        }

        uint32 NextStep(uint8 step)
        {
            Creature* Spark = ObjectAccessor::GetCreature(*me, SparkGUID);
            if (!Spark)
            {
                me->DespawnOrUnsummon();
                return 0;
            }

            switch (step)
            {
                case 0:
                    Spark->GetMotionMaster()->MovePoint(0, -5080.70f, -11253.61f, 0.56f);
                    me->GetMotionMaster()->MovePoint(0, -5092.26f, -11252, 0.71f);
                    return 9000;
                case 1:
                    if (GameObject* flag = me->FindNearestGameObject(GO_NAGA_FLAG, 15.0f))
                        flag->DespawnOrUnsummon(0ms, 56s);
                    Spark->AI()->Talk(EMOTE_SPARK);
                    return 1000;
                case 2:
                    Talk(GEEZLE_SAY_1, Spark);
                    Spark->SetOrientationTowards(me);
                    me->SetOrientationTowards(Spark);
                    return 5000;
                case 3:
                    Spark->AI()->Talk(SPARK_SAY_2);
                    return 7000;
                case 4:
                    Spark->AI()->Talk(SPARK_SAY_3);
                    return 8000;
                case 5:
                    Talk(GEEZLE_SAY_4, Spark);
                    return 8000;
                case 6:
                    Spark->AI()->Talk(SPARK_SAY_5);
                    return 9000;
                case 7:
                    Spark->AI()->Talk(SPARK_SAY_6);
                    return 8000;
                case 8:
                    Talk(GEEZLE_SAY_7, Spark);
                    return 2000;
                case 9:
                    me->GetMotionMaster()->MoveTargetedHome();
                    Spark->GetMotionMaster()->MovePoint(0, SparkPos);
                    CompleteQuest();
                    return 9000;
                case 10:
                    Spark->DespawnOrUnsummon();
                    me->DespawnOrUnsummon();
                    return 0;
                default:
                    return 0;
            }
        }

        void CompleteQuest()
        {
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 50.0f);
            for (Player* player : players)
                if (player->GetQuestStatus(QUEST_TREES_COMPANY) == QUEST_STATUS_INCOMPLETE && player->HasAura(SPELL_TREE_DISGUISE))
                    player->KilledMonsterCredit(NPC_SPARK);
        }

        void UpdateAI(uint32 diff) override
        {
            if (SayTimer <= diff)
                SayTimer = NextStep(Step++);
            else
                SayTimer -= diff;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_geezleAI(creature);
    }
};

enum RavegerCage
{
    NPC_DEATH_RAVAGER       = 17556,

    SPELL_REND              = 13443,
    SPELL_ENRAGING_BITE     = 30736,

    QUEST_STRENGTH_ONE      = 9582
};

class go_ravager_cage : public GameObjectScript
{
    public:
        go_ravager_cage() : GameObjectScript("go_ravager_cage") { }

        struct go_ravager_cageAI : public GameObjectAI
        {
            go_ravager_cageAI(GameObject* go) : GameObjectAI(go) { }

            bool GossipHello(Player* player) override
            {
                me->UseDoorOrButton();
                if (player->GetQuestStatus(QUEST_STRENGTH_ONE) == QUEST_STATUS_INCOMPLETE)
                {
                    if (Creature* ravager = me->FindNearestCreature(NPC_DEATH_RAVAGER, 5.0f, true))
                    {
                        ravager->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                        ravager->SetReactState(REACT_AGGRESSIVE);
                        ravager->AI()->AttackStart(player);
                    }
                }
                return true;
            }
        };

        GameObjectAI* GetAI(GameObject* go) const override
        {
            return new go_ravager_cageAI(go);
        }
};

class npc_death_ravager : public CreatureScript
{
public:
    npc_death_ravager() : CreatureScript("npc_death_ravager") { }

    struct npc_death_ravagerAI : public ScriptedAI
    {
        npc_death_ravagerAI(Creature* creature) : ScriptedAI(creature)
        {
            Initialize();
        }

        void Initialize()
        {
            RendTimer = 30000;
            EnragingBiteTimer = 20000;
        }

        uint32 RendTimer;
        uint32 EnragingBiteTimer;

        void Reset() override
        {
            Initialize();

            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->SetReactState(REACT_PASSIVE);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            if (RendTimer <= diff)
            {
                DoCastVictim(SPELL_REND);
                RendTimer = 30000;
            }
            else RendTimer -= diff;

            if (EnragingBiteTimer <= diff)
            {
                DoCastVictim(SPELL_ENRAGING_BITE);
                EnragingBiteTimer = 15000;
            }
            else EnragingBiteTimer -= diff;

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_death_ravagerAI(creature);
    }
};

// 29528 - Inoculation
class spell_inoculate_nestlewood_owlkin : public AuraScript
{
    enum
    {
        QUEST_INOCULATION     = 9303,
        NPC_NESTLEWOOD_OWLKIN = 16518,
        NPC_INOCULATED_OWLKIN = 16534
    };

    void OnApply(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            if (GetTarget()->GetEntry() == NPC_NESTLEWOOD_OWLKIN)
                GetTarget()->SetFacingToObject(caster);
    }

    void OnRemove(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        if (!GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired))
            return;

        Creature* owlkin = GetTarget()->ToCreature();
        if (!owlkin || !owlkin->IsAlive() || owlkin->GetEntry() != NPC_NESTLEWOOD_OWLKIN)
            return;

        Player* player = ObjectAccessor::GetPlayer(*owlkin, GetCasterGUID());
        if (!player || player->GetQuestStatus(QUEST_INOCULATION) != QUEST_STATUS_INCOMPLETE)
            return;

        if (!owlkin->UpdateEntry(NPC_INOCULATED_OWLKIN))
            return;

        owlkin->SetImmuneToPC(true);
        owlkin->AI()->Talk(0, player);
        owlkin->GetMotionMaster()->MoveRandom(15.0f);
        owlkin->DespawnOrUnsummon(15s);
        player->RewardPlayerAndGroupAtEvent(NPC_INOCULATED_OWLKIN, owlkin);
    }

    void Register() override
    {
        AfterEffectApply.Register(&spell_inoculate_nestlewood_owlkin::OnApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove.Register(&spell_inoculate_nestlewood_owlkin::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

enum ProphecyOfAkida
{
    QUEST_PROPHECY_OF_AKIDA = 9544,
    NPC_STILLPINE_CAPTIVE   = 17375,
    GO_BRISTLELIMB_CAGE     = 181714,
    POINT_OUTSIDE_CAGE      = 1
};

struct npc_stillpine_captive : PassiveAI
{
    using PassiveAI::PassiveAI;

    void JustAppeared() override
    {
        _rescuer.Clear();
        if (GameObject* cage = me->FindNearestGameObject(GO_BRISTLELIMB_CAGE, 5.0f))
            cage->ResetDoorOrButton();
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        if (!_rescuer.IsEmpty())
            return;

        _rescuer = guid;
        if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
            Talk(0, player);

        me->GetMotionMaster()->MovePoint(POINT_OUTSIDE_CAGE, me->GetNearPosition(3.0f, 0.0f));
        me->DespawnOrUnsummon(10s); // Also clear a prisoner whose route was interrupted.
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_OUTSIDE_CAGE)
            return;

        if (Player* player = ObjectAccessor::GetPlayer(*me, _rescuer))
            player->RewardPlayerAndGroupAtEvent(NPC_STILLPINE_CAPTIVE, me);

        me->DespawnOrUnsummon(3500ms);
    }

private:
    ObjectGuid _rescuer;
};

struct go_bristlelimb_cage : GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool GossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QUEST_PROPHECY_OF_AKIDA) != QUEST_STATUS_INCOMPLETE || me->GetGoState() != GO_STATE_READY)
            return true;

        if (Creature* captive = me->FindNearestCreature(NPC_STILLPINE_CAPTIVE, 5.0f))
        {
            me->UseDoorOrButton(0, false, player);
            captive->AI()->SetGUID(player->GetGUID());
        }

        return true;
    }
};

// 17587 - A Hearty Thanks! Keep the youngling's SmartAI combat dialogue.
struct npc_azuremyst_draenei_youngling : SmartAI
{
    using SmartAI::SmartAI;

    void JustAppeared() override
    {
        SmartAI::JustAppeared();
        _opponent.Clear();
        _offerTimer = 0;
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        SmartAI::SpellHit(caster, spell);

        // All seven class versions of Gift of the Naaru share this family flag.
        if (!caster->IsPlayer() || !(spell->SpellFamilyFlags[2] & 0x80000000) || me->IsFullHealth() || _offerTimer)
            return;

        if (Unit* victim = me->GetVictim())
            if (victim->IsCreature() && !victim->IsControlledByPlayer())
                _opponent = victim->GetGUID();
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);

        if (_offerTimer)
        {
            if (_offerTimer <= diff)
            {
                _offerTimer = 0;
                me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            }
            else
                _offerTimer -= diff;
        }

        // The player may land the killing blow. A different creature dying
        // nearby or the original opponent evading must not unlock the quest.
        if (_opponent.IsEmpty())
            return;

        Creature* opponent = ObjectAccessor::GetCreature(*me, _opponent);
        if (opponent && opponent->IsAlive() && me->IsInCombatWith(opponent))
            return;

        _opponent.Clear();
        if (opponent && opponent->isDead() && me->IsAlive())
        {
            me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            _offerTimer = 60 * IN_MILLISECONDS;
        }
    }

private:
    ObjectGuid _opponent;
    uint32 _offerTimer = 0;
};
}

void AddSC_azuremyst_isle()
{
    using namespace AzuremstIsle;
    new npc_draenei_survivor();
    new npc_engineer_spark_overgrind();
    new npc_geezle();
    new npc_injured_draenei();
    new npc_magwin();
    new npc_death_ravager();
    new go_ravager_cage();
    RegisterSpellScript(spell_inoculate_nestlewood_owlkin);
    RegisterCreatureAI(npc_stillpine_captive);
    RegisterGameObjectAI(go_bristlelimb_cage);
    RegisterCreatureAI(npc_azuremyst_draenei_youngling);
}
