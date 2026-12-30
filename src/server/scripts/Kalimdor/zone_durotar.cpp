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
#include "CombatAI.h"
#include "CreatureAIImpl.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace Durotar
{
enum VoodooSpells
{
    SPELL_BREW      = 16712, // Special Brew
    SPELL_GHOSTLY   = 16713, // Ghostly
    SPELL_HEX1      = 16707, // Hex
    SPELL_HEX2      = 16708, // Hex
    SPELL_HEX3      = 16709, // Hex
    SPELL_GROW      = 16711, // Grow
    SPELL_LAUNCH    = 16716, // Launch (Whee!)
};

// 17009
class spell_voodoo : public SpellScriptLoader
{
    public:
        spell_voodoo() : SpellScriptLoader("spell_voodoo") { }

        class spell_voodoo_SpellScript : public SpellScript
        {
            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_BREW, SPELL_GHOSTLY, SPELL_HEX1, SPELL_HEX2, SPELL_HEX3, SPELL_GROW, SPELL_LAUNCH });
            }

            void HandleDummy(SpellEffIndex /*effIndex*/)
            {
                uint32 spellid = RAND(SPELL_BREW, SPELL_GHOSTLY, RAND(SPELL_HEX1, SPELL_HEX2, SPELL_HEX3), SPELL_GROW, SPELL_LAUNCH);
                if (Unit* target = GetHitUnit())
                    GetCaster()->CastSpell(target, spellid, false);
            }

            void Register() override
            {
                OnEffectHitTarget.Register(&spell_voodoo_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_voodoo_SpellScript();
        }
};

class spell_zuni_lvl_1_trigger_aura : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), GetSpellInfo()->Effects[EFFECT_0].BasePoints, true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_zuni_lvl_1_trigger_aura::HandleDummy, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

enum ValleyOfTrials
{
    QUEST_LAZY_PEONS       = 25134,
    SPELL_PEON_SLEEPING    = 17743,
    SPELL_AWAKEN_PEON      = 19938,
    GO_LUMBER_PILE         = 175784,
    POINT_LUMBER           = 1
};

struct npc_durotar_lazy_peon : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        _workTime = 0;
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
        DoCastSelf(SPELL_PEON_SLEEPING, true);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        Player* player = caster->ToPlayer();
        if (spell->Id != SPELL_AWAKEN_PEON || !player || _workTime ||
            player->GetQuestStatus(QUEST_LAZY_PEONS) != QUEST_STATUS_INCOMPLETE || !me->HasAura(SPELL_PEON_SLEEPING))
            return;

        _workTime = 60000;
        me->RemoveAurasDueToSpell(SPELL_PEON_SLEEPING);
        Talk(0, player);
        player->KilledMonsterCredit(me->GetEntry());
        if (GameObject* pile = me->FindNearestGameObject(GO_LUMBER_PILE, 35.0f))
            me->GetMotionMaster()->MovePoint(POINT_LUMBER, pile->GetNearPosition(1.0f, pile->GetRelativeAngle(me)));
        else
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_WORK_CHOPWOOD);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_LUMBER && _workTime)
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_WORK_CHOPWOOD);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_workTime)
        {
            if (_workTime <= diff)
            {
                _workTime = 0;
                me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
                me->GetMotionMaster()->MoveTargetedHome();
            }
            else
                _workTime -= diff;
        }
        else if (!me->isMoving() && !me->HasAura(SPELL_PEON_SLEEPING))
            DoCastSelf(SPELL_PEON_SLEEPING, true);
    }

private:
    uint32 _workTime = 0;
};

enum DarkspearTraining
{
    NPC_TIKI_TARGET           = 38038,
    NPC_CAPTIVE_SCOUT         = 38142,
    NPC_JAILOR                = 39062,
    NPC_PRACTICE_CREDIT       = 44175,
    GO_DARKSPEAR_CAGE         = 201968,
    SPELL_TIKI_DEATH          = 71240,
    SPELL_REJUVENATION        = 774,
    SPELL_FLASH_HEAL          = 2061
};

struct npc_darkspear_tiki_target : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void JustAppeared() override
    {
        DoCastSelf(urand(71064, 71066), true);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        Player* player = caster->ToPlayer();
        if (!player)
            return;

        // Charge, Arcane Missiles, Primal Strike, Eviscerate, Steady Shot and Immolate.
        for (auto [quest, ability] : { std::pair{24640u, 100u}, {24752u, 5143u}, {24760u, 73899u},
                                      {24772u, 2098u}, {24778u, 56641u}, {26274u, 348u} })
            if (spell->Id == ability && player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                player->KilledMonsterCredit(NPC_PRACTICE_CREDIT);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_TIKI_DEATH, true);
        me->DespawnOrUnsummon(1s, 5s);
    }
};

struct npc_wounded_darkspear_watcher : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void Reset() override
    {
        me->setRegeneratingHealth(false);
        me->SetHealth(me->CountPctFromMaxHealth(25));
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        if (Player* player = caster->ToPlayer())
            if ((spell->Id == SPELL_REJUVENATION && player->GetQuestStatus(24766) == QUEST_STATUS_INCOMPLETE) ||
                (spell->Id == SPELL_FLASH_HEAL && player->GetQuestStatus(24784) == QUEST_STATUS_INCOMPLETE))
            {
                player->KilledMonsterCredit(NPC_PRACTICE_CREDIT);
                if (!_recover)
                    _recover = 20000;
            }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_recover)
            return;
        if (_recover <= diff)
        {
            _recover = 0;
            me->SetHealth(me->CountPctFromMaxHealth(25));
        }
        else
            _recover -= diff;
    }

private:
    uint32 _recover = 0;
};

struct npc_darkspear_jailor : public PassiveAI
{
    using PassiveAI::PassiveAI;

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 10974 || option != 1)
            return false;
        CloseGossipMenuFor(player);
        for (uint32 quest : { 24642, 24754, 24762, 24768, 24774, 24780, 24786, 26276 })
            if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
            {
                Creature* scout = me->FindNearestCreature(NPC_CAPTIVE_SCOUT, 22.0f);
                if (!scout || scout->IsInEvadeMode() || !scout->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC))
                    break;

                player->KilledMonsterCredit(NPC_JAILOR);
                if (GameObject* cage = scout->FindNearestGameObject(GO_DARKSPEAR_CAGE, 5.0f))
                    cage->UseDoorOrButton(10000);

                scout->AI()->SetGUID(player->GetGUID());
                break;
            }
        return true;
    }
};

struct npc_captive_spitescale_scout : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        me->SetImmuneToAll(true);
        me->SetReactState(REACT_PASSIVE);
        _release = 0;
        _player.Clear();
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _player = guid;
        me->SetImmuneToAll(false);
        me->Say(urand(39089, 39092), nullptr);
        _release = 1500;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_player.IsEmpty())
            return;

        // Both pits have their own cage. Stop the challenge if the player
        // leaves the arena, including after the initial release.
        Player* challenger = ObjectAccessor::GetPlayer(*me, _player);
        if (!challenger || !challenger->IsAlive() || me->GetHomePosition().GetExactDist(challenger) > 26.0f)
        {
            EnterEvadeMode(EVADE_REASON_BOUNDARY);
            return;
        }

        if (_release)
        {
            if (_release > diff)
            {
                _release -= diff;
                return;
            }

            _release = 0;
            me->SetReactState(REACT_AGGRESSIVE);
            AttackStart(challenger);
        }
        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(3s, 8s);
    }

private:
    uint32 _release = 0;
    ObjectGuid _player;
};

enum DarkspearHold
{
    NPC_ZUNI_RECRUIT       = 37988,
    NPC_ZUNI_BRIDGE        = 38930,
    NPC_ZUNI_CAVERN        = 38932,
    NPC_VISION_GARROSH     = 38938,
    NPC_VISION_VOLJIN      = 38953,
    QUEST_TRUEST_COMPANION = 24622,
    QUEST_BREAKING_LINE    = 25035,
    QUEST_NO_MORE_MERCY    = 24812,
    QUEST_TERRITORIAL      = 24813,
    QUEST_ANCIENT_ENEMY    = 24814
};

Creature* FindCompanion(Player* player, uint32 entry, float distance)
{
    std::list<Creature*> creatures;
    player->GetCreatureListWithEntryInGrid(creatures, entry, distance);
    for (Creature* creature : creatures)
        if (creature->IsSummon() && creature->ToTempSummon()->GetSummonerGUID() == player->GetGUID())
            return creature;
    return nullptr;
}

// Calm of the Novice normally provides Zuni on first login. A player who
// returns later still needs the introduction when speaking to Jin'thala.
class spell_darkspear_introduction : public SpellScript
{
    void Introduce()
    {
        Player* player = GetHitPlayer();
        if (!player)
            return;
        if (!FindCompanion(player, NPC_ZUNI_RECRUIT, 50.0f))
            player->CastSpell(player, 91404, true);
        player->RemoveAurasDueToSpell(71033);
        player->m_Events.AddEventAtOffset([player]
        {
            if (player->IsInWorld())
                player->CastSpell(player, 93342, true);
        }, 500ms);
    }

    void Register() override
    {
        AfterHit.Register(&spell_darkspear_introduction::Introduce);
    }
};

struct npc_darkspear_voljin : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void JustAppeared() override { SetVision(_playing); }

    void QuestReward(Player* player, Quest const* quest, uint32 /*option*/) override
    {
        switch (quest->GetQuestId())
        {
            case 24643: case 24755: case 24763: case 24769:
            case 24775: case 24781: case 24787: case 26277:
                StartVision(player);
                break;
            case QUEST_ANCIENT_ENEMY:
                SpeakWithThrall();
                break;
            default:
                break;
        }
    }

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 11126 || option > 1)
            return false;
        CloseGossipMenuFor(player);
        if (option == 0)
            StartVision(player);
        else if (player->GetQuestRewardStatus(QUEST_ANCIENT_ENEMY))
            SpeakWithThrall();
        return true;
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    void SpeakWithThrall()
    {
        if (_playing)
            return;

        _playing = true;
        me->Say(38876, nullptr);
        _scheduler.Schedule(6s, [this](TaskContext) { me->Say(38878, nullptr); });
        _scheduler.Schedule(13s, [this](TaskContext) { me->Say(38877, nullptr); });
        _scheduler.Schedule(19s, [this](TaskContext)
        {
            if (Creature* thrall = me->SummonCreature(38939, Position(-1321.6f, -5610.0f, 25.5f, 0.0f), TEMPSUMMON_TIMED_DESPAWN, 80s))
            {
                thrall->SetFacingToObject(me);
                me->SetFacingToObject(thrall);
            }
        });
        struct Speech { uint32 Text; bool Thrall; Seconds Duration; };
        static constexpr Speech dialogue[] =
        {
            { 42871, true, 4s }, { 38880, false, 5s }, { 38879, true, 7s }, { 38882, false, 12s },
            { 38881, true, 6s }, { 38883, true, 8s }, { 38884, true, 9s }, { 43775, true, 10s },
            { 43776, true, 6s }, { 38885, false, 6s }, { 38888, true, 4s }, { 38887, false, 5s },
            { 38889, false, 5s }, { 38890, false, 8s }, { 43777, false, 6s }, { 43778, false, 6s }
        };
        Seconds delay = 20s;
        for (Speech const& line : dialogue)
        {
            _scheduler.Schedule(delay, [this, line](TaskContext)
            {
                if (Creature* actor = line.Thrall ? me->FindNearestCreature(38939, 20.0f) : me)
                    actor->Say(line.Text, nullptr);
            });
            delay += line.Duration;
        }
        _scheduler.Schedule(delay, [this](TaskContext)
        {
            me->SetFacingTo(me->GetHomePosition().GetOrientation());
            _playing = false;
        });
    }

    void SetVision(bool visible)
    {
        for (uint32 entry : { NPC_VISION_GARROSH, NPC_VISION_VOLJIN })
            if (Creature* actor = me->FindNearestCreature(entry, 20.0f))
                actor->SetVisible(visible);
    }

    void StartVision(Player* player)
    {
        if (_playing)
            return;
        _playing = true;
        me->Say(38892, player);
        SetVision(true);
        static constexpr uint32 lines[] = { 38897, 38898, 43773, 38903, 38899, 38904, 38900, 38905, 38944, 38901, 38947 };
        Seconds delay = 4s;
        for (uint32 line : lines)
        {
            _scheduler.Schedule(delay, [this, line](TaskContext)
            {
                bool garrosh = line == 38897 || line == 38903 || line == 38904 || line == 38901;
                if (Creature* actor = me->FindNearestCreature(garrosh ? NPC_VISION_GARROSH : NPC_VISION_VOLJIN, 20.0f))
                {
                    actor->Say(line, nullptr);
                    if (line == 38901)
                        actor->TextEmote(38906, nullptr);
                }
            });
            delay += (line == 38947 || line == 38901) ? 3s : 7s;
        }
        _scheduler.Schedule(delay, [this](TaskContext)
        {
            SetVision(false);
            me->Say(43774, nullptr);
            _playing = false;
        });
    }

    TaskScheduler _scheduler;
    bool _playing = false;
};

// The two personal appearances between Jin'thala's introduction and the
// battle are tied to the south bridge and the Spitescale cavern entrance.
struct npc_echo_isles_zuni_trigger : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 20.0f))
            return;

        if (me->GetAreaId() == 368 && player->FindQuestSlot(QUEST_TRUEST_COMPANION) < MAX_QUEST_LOG_SIZE &&
            !FindCompanion(player, NPC_ZUNI_BRIDGE, 100.0f))
            player->CastSpell(player, 73302, true);
        else if ((me->GetAreaId() == 4913 || me->GetAreaId() == 4867) &&
            (player->GetQuestStatus(QUEST_NO_MORE_MERCY) == QUEST_STATUS_INCOMPLETE ||
             player->GetQuestStatus(QUEST_TERRITORIAL) == QUEST_STATUS_INCOMPLETE) &&
            !FindCompanion(player, NPC_ZUNI_CAVERN, 100.0f))
            player->CastSpell(player, 73131, true);
    }
};

struct npc_echo_isles_zuni : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MoveFollow(summoner, 2.5f, 2.35f, false, true, false, MOTION_SLOT_ACTIVE);
        if (me->GetEntry() == NPC_ZUNI_BRIDGE)
        {
            me->Say(39066, summoner);
            _scheduler.Schedule(4s, [this](TaskContext) { me->Say(39067, nullptr); });
            _scheduler.Schedule(10s, [this](TaskContext) { me->Say(39068, nullptr); });
            _scheduler.Schedule(16s, [this](TaskContext) { me->Say(39069, nullptr); });
        }
        else
            me->Say(39070, summoner);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        bool cavern = me->GetEntry() == NPC_ZUNI_CAVERN;
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 90.0f) ||
            (!cavern && player->FindQuestSlot(QUEST_TRUEST_COMPANION) >= MAX_QUEST_LOG_SIZE) ||
            (cavern && player->GetQuestStatus(QUEST_NO_MORE_MERCY) != QUEST_STATUS_INCOMPLETE &&
             player->GetQuestStatus(QUEST_TERRITORIAL) != QUEST_STATUS_INCOMPLETE))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (cavern && !me->GetVictim())
            if (Unit* target = player->GetVictim())
                if ((target->GetEntry() == 38300 || target->GetEntry() == 38301) && me->IsValidAttackTarget(target))
                    AttackStart(target);
        if (me->GetVictim() && me->GetVictim()->IsAlive())
            DoMeleeAttackIfReady();
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _owner;
};

enum Bloodtalon
{
    NPC_LOST_HATCHLING          = 39157,
    NPC_SWIFTCLAW               = 37989,
    NPC_TAMED_SWIFTCLAW         = 38002,
    NPC_BLOODTALON_THRASHER     = 38991,
    QUEST_SAVING_THE_YOUNG      = 24623,
    QUEST_YOUNG_AND_VICIOUS     = 24626,
    SPELL_BLOODTALON_WHISTLE    = 70874,
    SPELL_ROPE_THROW            = 70918,
    SPELL_ROPE_CREDIT           = 70943,
    SPELL_RAPTOR_DELIVERED      = 70941,
    SPELL_SUMMON_SWIFTCLAW      = 70898
};

struct npc_lost_bloodtalon : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void Reset() override { _rescued = false; }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        Player* player = caster->ToPlayer();
        if (_rescued || spell->Id != SPELL_BLOODTALON_WHISTLE || !player ||
            player->GetQuestStatus(QUEST_SAVING_THE_YOUNG) != QUEST_STATUS_INCOMPLETE)
            return;

        _rescued = true;
        player->KilledMonsterCredit(NPC_LOST_HATCHLING);
        me->GetMotionMaster()->MoveFollow(player, 1.5f, frand(1.5f, 4.5f));
        me->DespawnOrUnsummon(5s, 20s);
    }

private:
    bool _rescued = false;
};

// Raptor Rope. Keep the rope effect and replace the rope bunny with the ride.
class spell_echo_isles_raptor_rope : public SpellScript
{
    SpellCastResult CheckTarget()
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* target = GetExplTargetUnit();
        if (!player || !target || target->GetEntry() != NPC_SWIFTCLAW || player->GetVehicle() ||
            player->GetQuestStatus(QUEST_YOUNG_AND_VICIOUS) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void Capture(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* raptor = GetHitCreature();
        if (!player || !raptor || raptor->GetEntry() != NPC_SWIFTCLAW || !raptor->IsAlive())
            return;

        player->CastSpell(player, SPELL_SUMMON_SWIFTCLAW, true);
        raptor->DespawnOrUnsummon(1s, 12s);
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_echo_isles_raptor_rope::CheckTarget);
        OnEffectHitTarget.Register(&spell_echo_isles_raptor_rope::Capture, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

struct npc_echo_isles_swiftclaw : public VehicleAI
{
    using VehicleAI::VehicleAI;

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();
        summoner->EnterVehicle(me, 1);
        me->CastSpell(me, SPELL_ROPE_THROW, true);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (!apply)
        {
            me->DespawnOrUnsummon(500ms);
            return;
        }
        if (passenger->GetGUID() == _owner)
        {
            passenger->CastSpell(passenger, SPELL_ROPE_CREDIT, true);
            me->TextEmote(37757, passenger);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 500;
        Player* rider = ObjectAccessor::GetPlayer(*me, _owner);
        if (!rider || rider->GetVehicleBase() != me || rider->GetQuestStatus(QUEST_YOUNG_AND_VICIOUS) == QUEST_STATUS_NONE)
        {
            me->DespawnOrUnsummon();
            return;
        }

        // The objective marker is in the pens, south of Moraya.
        if (me->GetDistance2d(-1280.0f, -5456.0f) < 16.0f)
        {
            me->CastSpell(rider, SPELL_RAPTOR_DELIVERED, true);
            rider->ExitVehicle();
        }
    }

private:
    ObjectGuid _owner;
    uint32 _timer = 1500;
};

// Keep the ride on the upper bridge across the water, then descend to the
// mouth of Spitescale Cavern. The path ends outside the cave next to Morakki.
Position const BloodtalonPath[] =
{
    { -1322.7f, -5568.0f, 21.2f }, { -1301.3f, -5568.0f, 21.5f }, { -1280.0f, -5568.0f, 21.0f },
    { -1258.7f, -5565.6f, 21.5f }, { -1247.5f, -5556.5f, 20.4f }, { -1238.9f, -5554.7f, 15.1f },
    { -1218.7f, -5568.0f, 14.0f }, { -1194.7f, -5577.3f, 12.2f }, { -1173.3f, -5589.3f, 12.2f },
    { -1152.0f, -5589.3f, 12.2f }, { -1130.7f, -5606.1f, 12.4f }, { -1121.6f, -5605.6f, 12.4f },
    { -1113.1f, -5609.9f, 15.3f }, { -1088.0f, -5610.7f, 14.6f }, { -1066.7f, -5610.7f, 15.1f },
    { -1055.7f, -5614.4f, 15.8f }, { -1024.0f, -5610.7f, 14.7f }, { -981.3f, -5610.7f, 15.5f },
    { -960.0f, -5612.3f, 14.2f }, { -939.2f, -5612.0f, 12.6f }, { -917.3f, -5611.7f, 9.6f },
    { -896.0f, -5612.5f, 6.2f }, { -874.7f, -5612.8f, 4.0f }, { -853.3f, -5610.7f, 1.4f },
    { -832.0f, -5589.3f, 3.8f }, { -816.5f, -5572.8f, 3.5f }, { -808.8f, -5563.7f, 4.8f }
};

Position const RazorHillPath[] =
{
    { -810.7f, -4885.3f, 19.2f }, { -768.0f, -4885.3f, 20.3f }, { -725.3f, -4885.3f, 21.1f },
    { -704.0f, -4885.3f, 25.1f }, { -682.7f, -4885.3f, 31.5f }, { -661.3f, -4885.3f, 34.7f },
    { -618.7f, -4885.3f, 29.4f }, { -576.0f, -4885.3f, 34.4f }, { -533.3f, -4885.3f, 36.6f },
    { -492.3f, -4882.7f, 42.8f }, { -448.0f, -4864.0f, 38.8f }, { -426.7f, -4842.7f, 38.0f },
    { -384.0f, -4842.7f, 37.5f }, { -362.7f, -4821.3f, 32.4f }, { -320.0f, -4816.3f, 30.8f },
    { -298.7f, -4800.0f, 29.7f }, { -234.7f, -4800.0f, 26.3f }, { -213.3f, -4800.0f, 24.4f },
    { -170.7f, -4800.0f, 25.7f }, { -106.7f, -4800.0f, 24.9f }, { -42.7f, -4800.0f, 26.9f },
    { 0.0f, -4799.2f, 25.7f }, { 21.3f, -4778.7f, 27.6f }, { 64.0f, -4778.7f, 26.2f },
    { 106.7f, -4778.7f, 18.2f }, { 149.3f, -4778.7f, 15.9f }, { 189.3f, -4778.4f, 14.8f },
    { 213.3f, -4757.3f, 12.1f }, { 234.7f, -4736.0f, 10.2f }, { 250.0f, -4732.0f, 10.4f }
};

struct npc_durotar_quest_mount : public VehicleAI
{
    using VehicleAI::VehicleAI;

    void IsSummonedBy(Unit* summoner) override
    {
        if (Player* player = summoner->ToPlayer())
        {
            player->Dismount();
            // Summon property 161 applies Ride Vehicle after IsSummonedBy.
            me->DespawnOrUnsummon(100s);
        }
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (!apply)
        {
            me->DespawnOrUnsummon(500ms);
            return;
        }

        me->SetImmuneToAll(true);
        me->SetReactState(REACT_PASSIVE);
        _scheduler.Schedule(800ms, [this](TaskContext)
        {
            if (me->GetEntry() == NPC_BLOODTALON_THRASHER)
                me->GetMotionMaster()->MoveSmoothPath(1, BloodtalonPath, std::size(BloodtalonPath), false, false, 15.0f);
            else
                me->GetMotionMaster()->MoveSmoothPath(1, RazorHillPath, std::size(RazorHillPath), false, false, 16.0f);
        });

        if (me->GetEntry() == NPC_BLOODTALON_THRASHER)
            if (Creature* zuni = passenger->FindNearestCreature(38931, 15.0f))
                zuni->Say(39064, passenger);
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (id == 1)
            me->GetVehicleKit()->RemoveAllPassengers();
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// Only an unmarked flag may receive a fetish. The original spell has
// unconditional caster credit, even if no flag is within range.
class spell_spitescale_territorial_fetish : public SpellScript
{
    SpellCastResult CheckFlag()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_TERRITORIAL) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_BAD_TARGETS;
        if (Creature* flag = player->FindNearestCreature(38560, 8.0f))
            if (!flag->HasAura(72072))
            {
                _flag = flag->GetGUID();
                return SPELL_CAST_OK;
            }
        return SPELL_FAILED_NOT_HERE;
    }

    void Mark(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Player* player = GetCaster()->ToPlayer();
        if (Creature* flag = ObjectAccessor::GetCreature(*player, _flag))
            if (!flag->HasAura(72072) && player->IsWithinDistInMap(flag, 8.0f))
            {
                flag->CastSpell(flag, 72072, true);
                flag->DespawnOrUnsummon(15s, 1s);
                player->KilledMonsterCredit(38560);
            }
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_spitescale_territorial_fetish::CheckFlag);
        OnEffectHitTarget.Register(&spell_spitescale_territorial_fetish::Mark, EFFECT_1, SPELL_EFFECT_KILL_CREDIT2);
    }

    ObjectGuid _flag;
};

enum SeaWitch
{
    NPC_VOLJIN_BATTLE       = 38225,
    NPC_ZARJIRA             = 38306,
    NPC_MANIFESTATION       = 38302,
    NPC_VANIRA              = 38437,
    NPC_ZUNI_BATTLE         = 38423,
    NPC_SEA_FIRE            = 38542,
    GO_FIRST_BRAZIER        = 202215,
    SPELL_FIRE_OF_THE_SEAS  = 72250,
    SPELL_FREEZING_TOUCH    = 73004,
    SPELL_ENERGY_BEAM       = 73294,
    SPELL_STAMP_OUT         = 73296,
    SPELL_VANIRA_RECALL     = 73334
};

// Keep the encounter on Vol'jin so that the epilogue continues after Zar'jira dies.
struct npc_voljin_sea_witch : public PassiveAI
{
    explicit npc_voljin_sea_witch(Creature* creature) : PassiveAI(creature), _summons(me) { }

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 11020 || option != 0)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QUEST_ANCIENT_ENEMY) != QUEST_STATUS_INCOMPLETE)
            return true;

        if (_phase == Idle && Actor(NPC_ZARJIRA) && Actor(NPC_ZUNI_BATTLE) && Actor(NPC_VANIRA))
        {
            _phase = Intro;
            me->setActive(true);
            me->Yell(38318, player);
            _scheduler.Schedule(7s, [this](TaskContext)
            {
                if (Creature* witch = Actor(NPC_ZARJIRA))
                    witch->Yell(38294, nullptr);
            });
            _scheduler.Schedule(13s, [this](TaskContext)
            {
                Approach(me, -714.0f, -5587.0f);
                Approach(Actor(NPC_VANIRA), -724.0f, -5596.0f);
                Approach(Actor(NPC_ZUNI_BATTLE), -719.0f, -5599.0f);
            });
            _scheduler.Schedule(19s, [this](TaskContext)
            {
                _phase = Fighting;
                if (Creature* witch = Actor(NPC_ZARJIRA))
                    witch->SetImmuneToAll(false);
            });
            _scheduler.Schedule(24s, [this](TaskContext)
            {
                if (Creature* vanira = Actor(NPC_VANIRA))
                    vanira->Yell(38826, nullptr);
                for (float x : { -717.0f, -726.0f })
                    if (Creature* spirit = me->SummonCreature(NPC_MANIFESTATION, Position(x, -5591.0f, 25.6f, 0.0f), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 60s))
                    {
                        _summons.Summon(spirit);
                        if (Player* target = Participant())
                            spirit->AI()->AttackStart(target);
                    }
            });
            _scheduler.Schedule(32s, [this](TaskContext)
            {
                _phase = Fires;
                Freeze(Actor(NPC_ZUNI_BATTLE));
                Ignite(true);
                me->Yell(38825, nullptr);
            });
        }

        if (_phase != Idle && _phase != Finished)
            player->KilledMonsterCredit(NPC_VOLJIN_BATTLE);
        return true;
    }

    void DoAction(int32 action) override
    {
        if (_phase != Fires || action < GO_FIRST_BRAZIER || action >= GO_FIRST_BRAZIER + 3)
            return;

        ObjectGuid& guid = _fires[action - GO_FIRST_BRAZIER];
        if (guid.IsEmpty())
            return;
        if (Creature* fire = ObjectAccessor::GetCreature(*me, guid))
            fire->DespawnOrUnsummon();
        guid.Clear();

        uint32 remaining = 0;
        for (ObjectGuid const& fire : _fires)
            if (!fire.IsEmpty())
                ++remaining;

        if (remaining)
        {
            if (Creature* witch = Actor(NPC_ZARJIRA))
                witch->Yell(remaining == 2 ? 38821 : 38819, nullptr);
            return;
        }

        Thaw();
        _phase = Weakened;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_phase == Idle)
            return;

        _scheduler.Update(diff);
        if (_phase == Idle || _phase == Finished)
            return;

        _elapsed += diff;
        if (_tick > diff)
        {
            _tick -= diff;
            return;
        }

        _tick = 2000;
        Creature* witch = Actor(NPC_ZARJIRA);
        if (!witch || !Participant() || _elapsed >= 300000)
        {
            EndBattle();
            return;
        }

        if (_phase != Fighting && _phase != Weakened && _phase != FinalBlow)
            return;

        me->SetFacingToObject(witch);
        me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
        witch->SetFacingToObject(me);
        witch->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
        // Vol'jin is level 83 and the witch is level 5. Scale his blows so
        // that the player can fight the spirits and both freezes can play.
        if (_phase == FinalBlow)
        {
            _phase = Finished;
            witch->SetUnkillable(false);
            Unit::Kill(me, witch);
            Victory();
            return;
        }

        Unit::DealDamage(me, witch, witch->CountPctFromMaxHealth(6));
        if (_phase == Weakened && witch->HealthBelowPct(20))
            ZuniSacrifice();
    }

private:
    enum Stage { Idle, Intro, Fighting, Fires, Weakened, Sacrifice, FinalBlow, Finished };

    Creature* Actor(uint32 entry) const { return me->FindNearestCreature(entry, 85.0f); }

    Player* Participant() const
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 85.0f);
        for (Player* player : players)
            if (player->IsAlive() && player->GetQuestStatus(QUEST_ANCIENT_ENEMY) == QUEST_STATUS_INCOMPLETE)
                return player;
        return nullptr;
    }

    static void Approach(Creature* actor, float x, float y)
    {
        if (actor)
        {
            actor->SetWalk(false);
            actor->GetMotionMaster()->MovePoint(1, x, y, 25.5f, false);
        }
    }

    void Freeze(Creature* actor)
    {
        if (actor)
            if (Creature* witch = Actor(NPC_ZARJIRA))
                witch->AddAura(SPELL_FREEZING_TOUCH, actor);
    }

    void Ignite(bool clickable)
    {
        if (Creature* witch = Actor(NPC_ZARJIRA))
            witch->SetImmuneToAll(true, true);
        Freeze(Actor(NPC_VANIRA));
        for (uint32 i = 0; i < 3; ++i)
            if (GameObject* brazier = me->FindNearestGameObject(GO_FIRST_BRAZIER + i, 80.0f))
                if (Creature* fire = me->SummonCreature(NPC_SEA_FIRE, *brazier, TEMPSUMMON_MANUAL_DESPAWN))
                {
                    _summons.Summon(fire);
                    _fires[i] = fire->GetGUID();
                    fire->SetImmuneToAll(true);
                    if (!clickable)
                        fire->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    fire->CastSpell(fire, SPELL_FIRE_OF_THE_SEAS, true);
                    fire->CastSpell(fire, SPELL_ENERGY_BEAM, true);
                }
    }

    void Thaw()
    {
        for (Creature* ally : { me, Actor(NPC_VANIRA), Actor(NPC_ZUNI_BATTLE) })
            if (ally)
                ally->RemoveAurasDueToSpell(SPELL_FREEZING_TOUCH);
        if (Creature* witch = Actor(NPC_ZARJIRA))
        {
            witch->RemoveAurasDueToSpell(SPELL_ENERGY_BEAM);
            witch->SetImmuneToAll(false);
        }
    }

    void ZuniSacrifice()
    {
        _phase = Sacrifice;
        Freeze(me);
        Ignite(false);
        if (Creature* zuni = Actor(NPC_ZUNI_BATTLE))
        {
            zuni->Yell(39043, nullptr);
            Approach(zuni, -709.0f, -5577.0f);
        }
        _scheduler.Schedule(3s, [this](TaskContext)
        {
            if (Creature* witch = Actor(NPC_ZARJIRA))
                witch->Yell(39045, nullptr);
        });
        _scheduler.Schedule(5s, [this](TaskContext)
        {
            if (Creature* zuni = Actor(NPC_ZUNI_BATTLE))
                zuni->SetStandState(UNIT_STAND_STATE_DEAD);
            if (Creature* vanira = Actor(NPC_VANIRA))
                vanira->Yell(39044, nullptr);
            _summons.DespawnAll();
            Thaw();
            _phase = FinalBlow;
        });
    }

    void Victory()
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 85.0f);
        for (Player* player : players)
            if (player->GetQuestStatus(QUEST_ANCIENT_ENEMY) == QUEST_STATUS_INCOMPLETE)
            {
                player->KilledMonsterCredit(NPC_VOLJIN_BATTLE);
                player->KilledMonsterCredit(NPC_ZARJIRA);
            }

        me->Say(38829, nullptr);
        Approach(Actor(NPC_VANIRA), -710.0f, -5578.0f);
        _scheduler.Schedule(5s, [this](TaskContext)
        {
            me->Say(38833, nullptr);
            if (Creature* vanira = Actor(NPC_VANIRA))
                vanira->SetStandState(UNIT_STAND_STATE_KNEEL);
        });
        _scheduler.Schedule(12s, [this](TaskContext) { me->Say(38834, nullptr); });
        _scheduler.Schedule(17s, [this](TaskContext) { me->GetMotionMaster()->MoveTargetedHome(); });
        Seconds delay = 18s;
        for (uint32 line : { 38835, 38836, 38837 })
        {
            _scheduler.Schedule(delay, [this, line](TaskContext)
            {
                if (Creature* vanira = Actor(NPC_VANIRA))
                    vanira->Say(line, nullptr);
            });
            delay += 6s;
        }
        _scheduler.Schedule(42s, [this](TaskContext) { EndBattle(); });
    }

    void EndBattle()
    {
        _scheduler.CancelAll();
        _summons.DespawnAll();
        _fires = {};
        Thaw();
        if (Creature* witch = Actor(NPC_ZARJIRA))
        {
            witch->SetImmuneToAll(true);
            witch->CombatStop(true);
            witch->SetFullHealth();
        }
        for (Creature* ally : { me, Actor(NPC_VANIRA), Actor(NPC_ZUNI_BATTLE) })
            if (ally)
            {
                ally->SetStandState(UNIT_STAND_STATE_STAND);
                ally->GetMotionMaster()->MoveTargetedHome();
            }

        me->setActive(false);
        _phase = Idle;
        _elapsed = 0;
    }

    Stage _phase = Idle;
    uint32 _tick = 0;
    uint32 _elapsed = 0;
    std::array<ObjectGuid, 3> _fires;
    SummonList _summons;
    TaskScheduler _scheduler;
};

struct npc_zarjira : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void JustAppeared() override
    {
        me->SetUnkillable(true);
        me->SetFullHealth();
        me->SetImmuneToAll(true);
    }

    void JustDied(Unit*) override { me->DespawnOrUnsummon(5s, 40s); }
};

struct npc_fire_of_the_seas : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_STAMP_OUT || !caster->IsPlayer() ||
            caster->ToPlayer()->GetQuestStatus(QUEST_ANCIENT_ENEMY) != QUEST_STATUS_INCOMPLETE)
            return;
        if (Creature* leader = me->FindNearestCreature(NPC_VOLJIN_BATTLE, 80.0f))
            for (uint32 i = 0; i < 3; ++i)
                if (me->FindNearestGameObject(GO_FIRST_BRAZIER + i, 1.0f))
                {
                    leader->AI()->DoAction(GO_FIRST_BRAZIER + i);
                    return;
                }
    }
};

struct go_spitescale_brazier : public GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool GossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QUEST_ANCIENT_ENEMY) == QUEST_STATUS_INCOMPLETE)
            if (Creature* fire = me->FindNearestCreature(NPC_SEA_FIRE, 1.0f))
                player->CastSpell(fire, SPELL_STAMP_OUT, true);
        return true;
    }
};

struct npc_vanira_recall : public PassiveAI
{
    using PassiveAI::PassiveAI;

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 11107 || option != 0 || player->GetQuestStatus(QUEST_ANCIENT_ENEMY) != QUEST_STATUS_COMPLETE)
            return false;
        CloseGossipMenuFor(player);
        me->CastSpell(player, SPELL_VANIRA_RECALL, true);
        return true;
    }
};

struct npc_injured_razor_hill_grunt : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void JustAppeared() override
    {
        if (!me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER))
            return;

        _scheduler.CancelAll();
        _owner.Clear();
        _scheduler.Schedule(2s, 5s, [this](TaskContext context)
        {
            Talk(0);
            context.Repeat(6s, 25s);
        });
    }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == 25179)
            Rescue(player);
    }

    bool GossipHello(Player* player) override
    {
        if (player->GetQuestStatus(25179) != QUEST_STATUS_INCOMPLETE)
            return false;
        Rescue(player);
        return true;
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    void Rescue(Player* player)
    {
        if (!_owner.IsEmpty())
            return;
        _owner = player->GetGUID();
        _scheduler.CancelAll();
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        player->CastSpell(me, 73705, true);
        me->RemoveAurasDueToSpell(75511);
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->Say(urand(39299, 39302), player);
        player->KilledMonsterCredit(me->GetEntry());
        me->GetMotionMaster()->MoveFollow(player, 2.0f, frand(1.6f, 4.6f));
        _scheduler.Schedule(20s, [this](TaskContext)
        {
            if (Player* rescuer = ObjectAccessor::GetPlayer(*me, _owner))
                me->Say(urand(39303, 39306), rescuer);
            me->GetMotionMaster()->MovePoint(1, 238.0f, -4838.0f, 15.0f);
            me->DespawnOrUnsummon(8s, 10s);
        });
    }

    TaskScheduler _scheduler;
    ObjectGuid _owner;
};

enum Southfury
{
    QUEST_LOST_IN_THE_FLOODS = 25187,
    QUEST_WATERSHED_PATROL   = 25188,
    QUEST_SPIRITS_BE_PRAISED = 25189,
    QUEST_UNBIDDEN_VISITORS  = 25194,
    NPC_THONK                = 39323,
    NPC_TEKLA               = 39325,
    NPC_RAGGARAN             = 39326,
    NPC_SCARED_PLAINSTRIDER  = 39336,
    SPELL_PERISCOPE          = 95486,
    SPELL_WATER_WALK         = 73887,
    SPELL_AIR_SPIRIT_BOON    = 73889
};

struct SpyglassView
{
    uint32 SummonSpell;
    uint32 Camera;
    uint32 Credit;
    Position View;
};

SpyglassView const SpyglassViews[] =
{
    { 73741, 39320, 39357, { 61.2f, -4232.2f, 40.3f, 2.36f } },
    { 73763, 39345, 39358, { 553.5f, -4116.2f, 22.1f, 0.99f } },
    { 73764, 39346, 39359, { 713.3f, -4260.5f, 24.1f, 0.27f } },
    { 73765, 39347, 39360, { 361.7f, -3870.4f, 25.5f, 2.33f } }
};

class spell_thonks_spyglass : public SpellScript
{
    SpellCastResult CheckTower()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_LOST_IN_THE_FLOODS) != QUEST_STATUS_INCOMPLETE ||
            player->GetViewpoint() || player->GetVehicle() || !player->FindNearestCreature(NPC_THONK, 30.0f))
            return SPELL_FAILED_NOT_HERE;
        return SPELL_CAST_OK;
    }

    void Look(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        for (SpyglassView const& view : SpyglassViews)
            if (!player->GetReqKillOrCastCurrentCount(QUEST_LOST_IN_THE_FLOODS, view.Credit))
            {
                player->CastSpell(player, view.SummonSpell, true);
                return;
            }
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_thonks_spyglass::CheckTower);
        OnEffectHitTarget.Register(&spell_thonks_spyglass::Look, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Move the seer, not the player. Bind sight unwinds on aura removal and
// teleport. A cancelled view does not advance the next use of the item.
struct npc_watershed_telescope : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        me->DespawnOrUnsummon(12s);
        if (!player || player->GetViewpoint())
            return;

        for (SpyglassView const& view : SpyglassViews)
            if (view.Camera == me->GetEntry())
            {
                me->SetCanFly(true);
                me->SetDisableGravity(true);
                me->SetImmuneToAll(true);
                _owner = player->GetGUID();
                _start = *player;
                _view = &view;
                player->AddAura(SPELL_PERISCOPE, me);
                break;
            }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_view)
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || player->GetViewpoint() != me || !player->IsAlive() || player->IsInCombat() ||
            player->GetQuestStatus(QUEST_LOST_IN_THE_FLOODS) != QUEST_STATUS_INCOMPLETE || !player->IsWithinDist3d(&_start, 2.0f))
        {
            Finish();
            return;
        }

        _elapsed += diff;
        if (_elapsed >= 6500)
        {
            player->KilledMonsterCredit(_view->Credit);
            Finish();
        }
        else if (_elapsed >= 600 && !_moving)
        {
            _moving = true;
            me->GetMotionMaster()->MovePoint(1, _view->View, false, me->GetExactDist(&_view->View) / 3.5f);
        }
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (_view && id == 1)
            me->SetFacingTo(_view->View.GetOrientation());
    }

private:
    void Finish()
    {
        _view = nullptr;
        me->RemoveAurasDueToSpell(SPELL_PERISCOPE);
        me->DespawnOrUnsummon();
    }

    SpyglassView const* _view = nullptr;
    ObjectGuid _owner;
    Position _start;
    uint32 _elapsed = 0;
    bool _moving = false;
};

struct npc_thonk : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_WATERSHED_PATROL)
            return;

        // These four quest lines can also be finished before meeting Thonk.
        static constexpr uint32 rescues[] = { QUEST_SPIRITS_BE_PRAISED, 25192, 25193, 25195 };
        for (uint32 i = 0; i < std::size(rescues); ++i)
            if (player->GetQuestRewardStatus(rescues[i]))
                player->CastSpell(player, 73750 + i, true);
    }
};

struct npc_grandmatron_tekla : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_SPIRITS_BE_PRAISED)
            StartEscort(player);
    }

    bool GossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QUEST_SPIRITS_BE_PRAISED) != QUEST_STATUS_INCOMPLETE)
            return false;
        StartEscort(player);
        return true;
    }

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        me->SetImmuneToAll(true);
        me->Say(39456, summoner);
        Follow(summoner);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_owner.IsEmpty())
            return;

        _scheduler.Update(diff);
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 500;
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 90.0f) ||
            player->GetQuestStatus(QUEST_SPIRITS_BE_PRAISED) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (_resting)
            return;
        if (!_water && (player->IsInWater() || me->IsInWater() || me->GetPositionX() < 520.0f))
        {
            _water = true;
            me->Say(39452, player);
            me->AddAura(SPELL_WATER_WALK, player);
            me->AddAura(SPELL_WATER_WALK, me);
            _scheduler.Schedule(4s, [this](TaskContext) { me->Say(39453, nullptr); });
        }

        if (!_air && me->GetPositionX() < 315.0f)
        {
            _resting = true;
            me->GetMotionMaster()->Clear();
            me->SetStandState(UNIT_STAND_STATE_KNEEL);
            me->Say(39457, player);
            _scheduler.Schedule(3s, [this](TaskContext) { me->Yell(39458, nullptr); });
            _scheduler.Schedule(5s, [this](TaskContext)
            {
                _resting = false;
                _air = true;
                me->SetStandState(UNIT_STAND_STATE_STAND);
                me->SetCanFly(true);
                me->SetDisableGravity(true);
                me->CastSpell(me, SPELL_AIR_SPIRIT_BOON, true);
                me->Say(39459, nullptr);
                if (Player* owner = ObjectAccessor::GetPlayer(*me, _owner))
                    Follow(owner);
            });
            return;
        }

        if (Creature* raggaran = me->FindNearestCreature(NPC_RAGGARAN, 12.0f))
            if (player->IsWithinDistInMap(raggaran, 20.0f))
            {
                _owner.Clear();
                me->GetMotionMaster()->Clear();
                me->RemoveAurasDueToSpell(SPELL_AIR_SPIRIT_BOON);
                me->SetDisableGravity(false);
                me->SetCanFly(false);
                me->SetFacingToObject(raggaran);
                me->Say(39454, raggaran);
                raggaran->Say(39455, me);
                player->AreaExploredOrEventHappens(QUEST_SPIRITS_BE_PRAISED);
                me->DespawnOrUnsummon(6s);
            }
    }

private:
    void StartEscort(Player* player)
    {
        if (!me->IsSummon() && !FindCompanion(player, NPC_TEKLA, 100.0f))
            player->SummonCreature(NPC_TEKLA, *me, TEMPSUMMON_TIMED_DESPAWN, 15min, 0, player->GetGUID());
    }

    void Follow(Unit* owner)
    {
        me->GetMotionMaster()->MoveFollow(owner, 2.5f, 2.3f, false, true, false, MOTION_SLOT_ACTIVE);
    }

    TaskScheduler _scheduler;
    ObjectGuid _owner;
    uint32 _timer = 500;
    bool _water = false;
    bool _resting = false;
    bool _air = false;
};

struct npc_wayward_plainstrider : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustAppeared() override
    {
        _fleeing = false;
        me->CastSpell(me, 73757, true);
    }

    void JustEngagedWith(Unit*) override
    {
        if (!_fleeing)
            DoCastSelf(6268);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (_fleeing)
        {
            damage = 0;
            return;
        }

        Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || player->GetQuestStatus(QUEST_UNBIDDEN_VISITORS) != QUEST_STATUS_INCOMPLETE ||
            !me->HealthBelowPctDamaged(30, damage))
            return;

        _fleeing = true;
        damage = 0;
        player->KilledMonsterCredit(NPC_SCARED_PLAINSTRIDER);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->CombatStop(true);
        me->GetMotionMaster()->MovePoint(1, me->GetPositionX(), me->GetPositionY() + 60.0f, me->GetPositionZ(), false);
        me->DespawnOrUnsummon(7s, 15s);
    }

private:
    bool _fleeing = false;
};

enum ThunderRidge
{
    QUEST_THUNDER_DOWN_UNDER = 25236,
    QUEST_FIZZLED            = 25260,
    ITEM_MAGEWEAVE_TETHER    = 52574,
    ITEM_FIZZLES_ORB         = 52580,
    SPELL_REMOVE_HAND        = 74024,
    SPELL_ATTACH_TETHER      = 73945,
    SPELL_LIFT_LIZARD        = 73951,
    SPELL_DISCHARGE          = 73958,
    NPC_LABORER              = 39465
};

struct npc_fizzle_darkclaw : public PassiveAI
{
    using PassiveAI::PassiveAI;

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 11239)
            return false; // Let the core follow the first page's ActionMenuID.

        CloseGossipMenuFor(player);
        if (option == 0 && player->GetQuestStatus(QUEST_FIZZLED) == QUEST_STATUS_INCOMPLETE &&
            !player->HasItemCount(ITEM_FIZZLES_ORB))
            player->CastSpell(player, SPELL_REMOVE_HAND, true);
        return true;
    }
};

struct npc_drowned_thunder_lizard : public PassiveAI
{
    using PassiveAI::PassiveAI;

    void JustAppeared() override
    {
        _lifted = false;
        _timer = urand(4000, 7000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_lifted)
            return;
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = urand(8000, 12000);
        me->CastSpell(me, SPELL_DISCHARGE, true);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!result || _lifted || !player || !player->IsWithinDistInMap(me, 6.0f) || player->HasUnitState(UNIT_STATE_STUNNED) ||
            player->GetQuestStatus(QUEST_THUNDER_DOWN_UNDER) != QUEST_STATUS_INCOMPLETE ||
            !player->HasItemCount(ITEM_MAGEWEAVE_TETHER))
            return;

        _lifted = true;
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        player->CastSpell(player, SPELL_ATTACH_TETHER, true);
        if (Creature* laborer = me->FindNearestCreature(NPC_LABORER, 8.0f))
        {
            Position shore = me->GetPosition();
            shore.m_positionZ += 25.0f;
            laborer->SetDisableGravity(true);
            laborer->NearTeleportTo(shore);
            laborer->CastSpell(me, SPELL_LIFT_LIZARD, true);
            laborer->DespawnOrUnsummon(6s);
        }
        me->SetDisableGravity(true);
        me->GetMotionMaster()->MovePoint(1, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 24.0f, false, 5.0f);
        me->DespawnOrUnsummon(5s, 20s);
    }

private:
    uint32 _timer = 0;
    bool _lifted = false;
};

enum DeadeyeShore
{
    NPC_GHISLANIA           = 39351,
    NPC_GAUR_ICEHORN        = 39352,
    NPC_GRISWOLD_HANNISTON  = 39353,
    SPELL_STATIC_BURST      = 76429,
    SPELL_CHAIN_LIGHTNING   = 79913,
    SPELL_TAUNKA_RAGE       = 76423,
    SPELL_FLURRY_OF_CLAWS   = 76490
};

struct npc_deadeye_gladiator : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    uint32 ChallengeQuest() const
    {
        switch (me->GetEntry())
        {
            case NPC_GHISLANIA: return 25257;
            case NPC_GRISWOLD_HANNISTON: return 25258;
            default: return 25259;
        }
    }

    void Reset() override
    {
        _challenger.Clear();
        _enraged = false;
        _scheduler.CancelAll();
        me->RestoreFaction();
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->SetImmuneToAll(true);
        me->SetFullHealth();
    }

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != me->GetCreatureTemplate()->GossipMenuId || option != 0)
            return false;
        CloseGossipMenuFor(player);
        if (!_challenger.IsEmpty() || player->GetQuestStatus(ChallengeQuest()) != QUEST_STATUS_INCOMPLETE)
            return true;

        _challenger = player->GetGUID();
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->SetFaction(14);
        me->SetImmuneToAll(false);
        AttackStart(player);
        switch (me->GetEntry())
        {
            case NPC_GHISLANIA:
                _scheduler.Schedule(1s, [this](TaskContext context)
                {
                    DoCastVictim(SPELL_STATIC_BURST);
                    context.Repeat(4s);
                });
                _scheduler.Schedule(5s, [this](TaskContext context)
                {
                    DoCastVictim(SPELL_CHAIN_LIGHTNING);
                    context.Repeat(10s);
                });
                break;
            case NPC_GRISWOLD_HANNISTON:
                Talk(0, player);
                _scheduler.Schedule(5s, 8s, [this](TaskContext context)
                {
                    DoCastSelf(SPELL_FLURRY_OF_CLAWS);
                    context.Repeat(10s);
                });
                break;
        }
        return true;
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || player->GetGUID() != _challenger)
        {
            damage = 0;
            return;
        }

        if (me->HealthBelowPctDamaged(10, damage))
        {
            damage = 0;
            player->KilledMonsterCredit(me->GetEntry());
            me->HandleEmoteCommand(EMOTE_ONESHOT_BEG);
            EnterEvadeMode(EVADE_REASON_OTHER);
        }
        else if (!_enraged && me->GetEntry() == NPC_GAUR_ICEHORN && me->HealthBelowPctDamaged(30, damage))
        {
            _enraged = true;
            Talk(0);
            DoCastSelf(SPELL_TAUNKA_RAGE, true);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_challenger.IsEmpty())
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _challenger);
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 45.0f) ||
            player->GetQuestStatus(ChallengeQuest()) != QUEST_STATUS_INCOMPLETE || !me->IsInCombat())
        {
            EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
            return;
        }
        _scheduler.Update(diff);
        DoMeleeAttackIfReady();
    }

private:
    ObjectGuid _challenger;
    TaskScheduler _scheduler;
    bool _enraged = false;
};

enum ShinStory
{
    QUEST_WOLF_AND_KODO = 25205,
    NPC_STORY_WOLF      = 39364,
    NPC_STORY_KODO      = 39365,
    SPELL_HUNTING       = 73841,
    SPELL_DASH          = 73851,
    SPELL_KODO_STUN     = 73866,
    SPELL_WOLF_PHASE    = 73919
};

struct npc_shin_stonepillar : public PassiveAI
{
    using PassiveAI::PassiveAI;

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 11209 || option != 0)
            return false;
        CloseGossipMenuFor(player);

        if (player->GetQuestStatus(QUEST_WOLF_AND_KODO) == QUEST_STATUS_INCOMPLETE &&
            !player->GetVehicle() && !player->IsInCombat() && !FindCompanion(player, NPC_STORY_WOLF, 30.0f))
        {
            player->Dismount();
            player->CastSpell(player, 73840, true);
        }
        return true;
    }
};

void RemoveStoryAuras(Player* player)
{
    player->RemoveAurasDueToSpell(SPELL_HUNTING);
    player->RemoveAurasDueToSpell(SPELL_WOLF_PHASE);
}

class player_durotar_story : public PlayerScript
{
public:
    player_durotar_story() : PlayerScript("player_durotar_story") { }

#if __has_include("ScriptDefines/PlayerScript.h")
    void OnPlayerLogin(Player* player) override
#else
    void OnLogin(Player* player, bool /*firstLogin*/) override
#endif
    {
        if (!player->GetVehicleBase() || player->GetVehicleBase()->GetEntry() != NPC_STORY_WOLF)
            RemoveStoryAuras(player);
    }
};

// The player steers the wolf east. Only take over movement when the
// player reaches one of the pairs of kodos near Bladefist Bay.
struct npc_shins_wolf : public VehicleAI
{
    explicit npc_shins_wolf(Creature* creature) : VehicleAI(creature), _herd(me) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _origin = *summoner;
        _rider = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->DespawnOrUnsummon(5min);
    }

    void PassengerBoarded(Unit* passenger, int8, bool apply) override
    {
        Player* player = passenger->ToPlayer();
        if (!player)
            return;

        if (apply)
        {
            me->CastSpell(me, SPELL_WOLF_PHASE, true);
            player->CastSpell(player, SPELL_WOLF_PHASE, true);
            me->CastSpell(me, SPELL_HUNTING, true);
            me->TextEmote(39438, player);
        }
        else
        {
            _rider.Clear();
            _herd.DespawnAll();
            RemoveStoryAuras(player);
            me->DespawnOrUnsummon(500ms);
        }
    }

    void SpellHit(WorldObject*, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_DASH && !_watching)
            if (Player* player = Rider())
                me->TextEmote(urand(39444, 39451), player);
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);
        _scheduler.Update(diff);
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 500;
        Player* player = Rider();
        if (!player || player->GetQuestStatus(QUEST_WOLF_AND_KODO) != QUEST_STATUS_INCOMPLETE ||
            !player->IsAlive() || player->GetZoneId() != 14)
        {
            me->GetVehicleKit()->RemoveAllPassengers();
            me->DespawnOrUnsummon();
            return;
        }
        if (_watching)
            return;

        static Position const grounds[] =
        {
            { 1254.4f, -4779.5f, 17.3f }, { 1208.5f, -4857.9f, 15.8f }, { 1280.0f, -4906.7f, 10.5f }
        };

        for (Position const& spot : grounds)
        {
            if (me->GetExactDist2d(spot) > 75.0f)
                continue;
            if (_herd.empty())
                for (Position const& location : grounds)
                {
                    SummonKodo(location, -3.0f, 0.0f);
                    SummonKodo(location, 3.0f, float(M_PI));
                }

            if (me->GetExactDist2d(spot) < 30.0f)
            {
                BeginEnding(player, spot);
                break;
            }
        }
    }

private:
    Player* Rider() const
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _rider);
        return player && player->GetVehicleBase() == me ? player : nullptr;
    }

    void SummonKodo(Position const& center, float offset, float orientation)
    {
        Position pos(center.GetPositionX() + offset, center.GetPositionY(), center.GetPositionZ(), orientation);
        if (Creature* kodo = me->SummonCreature(NPC_STORY_KODO, pos, TEMPSUMMON_TIMED_DESPAWN, 5min, 0, _rider))
        {
            _herd.Summon(kodo);
            kodo->SetReactState(REACT_PASSIVE);
            kodo->SetImmuneToAll(true);
            kodo->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_ATTACK_UNARMED);
        }
    }

    void BeginEnding(Player* player, Position const& center)
    {
        Creature* loser = nullptr;
        Creature* winner = nullptr;
        for (ObjectGuid const& guid : _herd)
            if (Creature* kodo = ObjectAccessor::GetCreature(*me, guid))
                if (kodo->GetExactDist2d(center) < 8.0f)
                {
                    if (kodo->GetPositionX() < center.GetPositionX())
                        loser = kodo;
                    else
                        winner = kodo;
                }
        if (!loser || !winner)
            return;

        _watching = true;
        player->SetClientControl(me, false);
        me->StopMoving();
        me->SetFacingToObject(loser);
        me->TextEmote(39439, player);
        _scheduler.Schedule(6s, [this, guid = loser->GetGUID()](TaskContext)
        {
            if (Creature* kodo = ObjectAccessor::GetCreature(*me, guid))
            {
                kodo->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
                kodo->SetStandState(UNIT_STAND_STATE_DEAD);
                me->GetMotionMaster()->MovePoint(1, *kodo, false, 9.0f);
            }
            if (Player* rider = Rider())
                me->TextEmote(39440, rider);
        });
        _scheduler.Schedule(10s, [this, guid = winner->GetGUID()](TaskContext)
        {
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_EAT);
            if (Creature* kodo = ObjectAccessor::GetCreature(*me, guid))
            {
                kodo->CastSpell(kodo, SPELL_KODO_STUN, true);
                kodo->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
            }
            if (Player* rider = Rider())
                me->TextEmote(39441, rider);
        });
        _scheduler.Schedule(11s, [this](TaskContext)
        {
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
            me->SetStandState(UNIT_STAND_STATE_DEAD);
        });
        _scheduler.Schedule(14s, [this](TaskContext)
        {
            if (Player* rider = Rider())
            {
                if (rider->GetQuestStatus(QUEST_WOLF_AND_KODO) == QUEST_STATUS_INCOMPLETE)
                    rider->KilledMonsterCredit(NPC_STORY_KODO);
                rider->ExitVehicle();
                rider->NearTeleportTo(_origin);
            }
        });
    }

    ObjectGuid _rider;
    Position _origin;
    SummonList _herd;
    TaskScheduler _scheduler;
    uint32 _timer = 1500;
    bool _watching = false;
};

// The two elemental types share a faction. Their paired spawns spar until
// interrupted, using the same health floor as other sparring creatures.
struct npc_durotar_warring_elemental : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void Reset() override
    {
        _swing = urand(200, 900);
        _cast = urand(me->GetEntry() == 39595 ? 5000 : 4000, 6000);
        me->setRegeneratingHealth(true);
    }

    void UpdateAI(uint32 diff) override
    {
        bool earth = me->GetEntry() == 39595;
        if (!UpdateVictim())
        {
            if (_swing > diff)
            {
                _swing -= diff;
                return;
            }

            _swing = me->GetAttackTime(BASE_ATTACK);
            Creature* opponent = me->FindNearestCreature(earth ? 39596 : 39595, 6.0f);
            if (!opponent || opponent->IsInCombat() || me->IsInEvadeMode())
            {
                me->setRegeneratingHealth(true);
                return;
            }

            me->setRegeneratingHealth(false);
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
            if (float limit = me->GetNoNpcDamageBelowPctHealthValue())
            {
                uint32 minimum = me->CountPctFromMaxHealth(int32(limit));
                if (me->GetHealth() > minimum)
                    me->ModifyHealth(-int32(std::min(me->GetHealth() - minimum, me->CountPctFromMaxHealth(5))));
            }
            return;
        }

        if (_cast <= diff)
        {
            if (earth)
                DoCastVictim(80117); // Earth Spike
            else
                DoCastSelf(78542); // Splash
            _cast = earth ? urand(16000, 18000) : urand(24000, 26000);
        }
        else
            _cast -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _swing = 0;
    uint32 _cast = 0;
};
}

void AddSC_durotar()
{
    using namespace Durotar;
    new spell_voodoo();
    RegisterSpellScript(spell_zuni_lvl_1_trigger_aura);
    RegisterCreatureAI(npc_durotar_warring_elemental);
    RegisterCreatureAI(npc_shin_stonepillar);
    RegisterCreatureAI(npc_shins_wolf);
    new player_durotar_story();
    RegisterCreatureAI(npc_fizzle_darkclaw);
    RegisterCreatureAI(npc_drowned_thunder_lizard);
    RegisterCreatureAI(npc_deadeye_gladiator);
    RegisterSpellScript(spell_thonks_spyglass);
    RegisterCreatureAI(npc_watershed_telescope);
    RegisterCreatureAI(npc_thonk);
    RegisterCreatureAI(npc_grandmatron_tekla);
    RegisterCreatureAI(npc_wayward_plainstrider);
    RegisterCreatureAI(npc_injured_razor_hill_grunt);
    RegisterCreatureAI(npc_voljin_sea_witch);
    RegisterCreatureAI(npc_zarjira);
    RegisterCreatureAI(npc_fire_of_the_seas);
    RegisterGameObjectAI(go_spitescale_brazier);
    RegisterCreatureAI(npc_vanira_recall);
    RegisterCreatureAI(npc_lost_bloodtalon);
    RegisterSpellScript(spell_echo_isles_raptor_rope);
    RegisterCreatureAI(npc_echo_isles_swiftclaw);
    RegisterCreatureAI(npc_durotar_quest_mount);
    RegisterSpellScript(spell_spitescale_territorial_fetish);
    RegisterSpellScript(spell_darkspear_introduction);
    RegisterCreatureAI(npc_darkspear_voljin);
    RegisterCreatureAI(npc_echo_isles_zuni_trigger);
    RegisterCreatureAI(npc_echo_isles_zuni);
    RegisterCreatureAI(npc_darkspear_tiki_target);
    RegisterCreatureAI(npc_wounded_darkspear_watcher);
    RegisterCreatureAI(npc_darkspear_jailor);
    RegisterCreatureAI(npc_captive_spitescale_scout);
    RegisterCreatureAI(npc_durotar_lazy_peon);
}
