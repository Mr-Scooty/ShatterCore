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
                if (!scout || !scout->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC))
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
        if (_release)
        {
            if (_release > diff)
            {
                _release -= diff;
                return;
            }

            _release = 0;
            Player* challenger = ObjectAccessor::GetPlayer(*me, _player);
            if (!challenger || !challenger->IsAlive() || !me->IsWithinDistInMap(challenger, 40.0f))
            {
                Reset();
                return;
            }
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
            default:
                break;
        }
    }

    bool GossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 11126 || option != 0)
            return false;
        CloseGossipMenuFor(player);
        StartVision(player);
        return true;
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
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
}

void AddSC_durotar()
{
    using namespace Durotar;
    new spell_voodoo();
    RegisterSpellScript(spell_zuni_lvl_1_trigger_aura);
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
