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
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "zulaman.h"
#include "Containers.h"
#include "Map.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace ZulAman::Trash
{
enum Creatures
{
    NPC_AMANI_EAGLE    = 24159,
    NPC_WARRIOR        = 24225,
    NPC_HEALING_WARD   = 23757,
    NPC_REINFORCEMENT  = 23587,
    NPC_FOREST_FROG    = 24396,
    NPC_GUNTER         = 24408,
    NPC_KYREN          = 24409
};

enum Spells
{
    SPELL_THUNDERCLAP      = 44033,
    SPELL_HEALING_AURA     = 42374,
    SPELL_PROTECTIVE_AURA  = 42479,
    SPELL_REMOVE_CURSE     = 43732,
    SPELL_PUSH_MOJO        = 43923,
    SPELL_TREASURE_BOX     = 43835,
    SPELL_CHARM_BOX        = 43756
};

enum GauntletActions
{
    ACTION_PAUSE_WAVES = 1,
    ACTION_RESET_WAVES,
    ACTION_FINISH_WAVES
};

struct npc_zulaman_lookout : public PassiveAI
{
    npc_zulaman_lookout(Creature* creature) : PassiveAI(creature), _waves(creature) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_PAUSE_WAVES:
            case ACTION_FINISH_WAVES:
                _paused = true;
                if (action == ACTION_FINISH_WAVES)
                    me->setActive(false);
                break;
            case ACTION_RESET_WAVES:
                _waves.DespawnAll();
                _running = false;
                _paused = false;
                me->SetVisible(true);
                me->setActive(false);
                break;
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _waves.Despawn(summon);
    }

    void Spawn(uint32 id, Position const& pos, Player* target)
    {
        if (Creature* add = me->SummonCreature(id, pos, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 5s))
        {
            _waves.Summon(add);
            if (id == NPC_AMANI_EAGLE)
            {
                add->SetCanFly(true);
                add->SetDisableGravity(true);
            }
            add->EngageWithTarget(target);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_paused)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 1000;
        InstanceScript* instance = me->GetInstanceScript();
        if (instance->GetBossState(DATA_ALKILZON) == DONE)
            return;

        Creature* tempest = instance->GetCreature(DATA_GAUNTLET_TEMPEST);
        if (!tempest || !tempest->IsAlive() || tempest->IsEngaged())
            return;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, _running ? 165.0f : 25.0f);
        players.remove_if([](Player* player)
        {
            return !player->IsAlive() || player->IsGameMaster() || player->GetPositionX() < 180.0f || player->GetPositionZ() < 20.0f;
        });

        if (players.empty())
        {
            if (_running)
                DoAction(ACTION_RESET_WAVES);
            return;
        }

        if (!_running)
        {
            Talk(0);
            me->setActive(true);
            me->SetVisible(false);
            _running = true;
        }

        // Warriors come up the approach behind the party. Eagles descend from the steps.
        for (float offset : { -2.0f, 2.0f })
            Spawn(NPC_WARRIOR, { 208.0f + offset, 1471.0f, 26.0f }, Trinity::Containers::SelectRandomContainerElement(players));
        for (uint8 i = 0; i < 5; ++i)
            Spawn(NPC_AMANI_EAGLE, { 281.0f, 1374.0f + i * 4.0f, 60.0f }, Trinity::Containers::SelectRandomContainerElement(players));
        _timer = 20000;
    }

private:
    SummonList _waves;
    uint32 _timer = 500;
    bool _running = false;
    bool _paused = false;
};

struct npc_zulaman_tempest : public ScriptedAI
{
    npc_zulaman_tempest(Creature* creature) : ScriptedAI(creature) { }

    void Notify(int32 action)
    {
        if (Creature* lookout = me->GetInstanceScript()->GetCreature(DATA_EAGLE_GAUNTLET))
            lookout->AI()->DoAction(action);
    }

    void JustEngagedWith(Unit*) override
    {
        Notify(ACTION_PAUSE_WAVES);
        _timer = 5000;
    }

    void JustReachedHome() override { Notify(ACTION_RESET_WAVES); }
    void JustDied(Unit*) override { Notify(ACTION_FINISH_WAVES); }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (_timer <= diff)
        {
            DoCastAOE(SPELL_THUNDERCLAP);
            _timer = 15000;
        }
        else
            _timer -= diff;
        DoMeleeAttackIfReady();
    }

private:
    uint32 _timer = 5000;
};

struct npc_zulaman_ward : public PassiveAI
{
    npc_zulaman_ward(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit*) override
    {
        me->SetMaxHealth(me->GetEntry() == NPC_HEALING_WARD ? 10000 : 16000);
        me->SetFullHealth();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer <= diff)
        {
            DoCastAOE(me->GetEntry() == NPC_HEALING_WARD ? SPELL_HEALING_AURA : SPELL_PROTECTIVE_AURA, true);
            _timer = 2000;
        }
        else
            _timer -= diff;
    }

private:
    uint32 _timer = 1000;
};

class spell_zulaman_alert_drums : public AuraScript
{
    void HandlePeriodic(AuraEffect const*) { PreventDefaultAction(); }

    void SoundAlarm(AuraEffect const*, AuraEffectHandleModes)
    {
        Unit* scout = GetTarget();
        if (!GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired) || !scout->IsAlive() || !scout->IsInCombat())
            return;

        for (uint8 i = 0; i < 2; ++i)
            if (Creature* guard = scout->SummonCreature(NPC_REINFORCEMENT, scout->GetRandomNearPosition(5.0f), TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 10s))
                if (Unit* target = scout->GetVictim())
                    guard->EngageWithTarget(target);
    }

    void Register() override
    {
        OnEffectPeriodic.Register(&spell_zulaman_alert_drums::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove.Register(&spell_zulaman_alert_drums::SoundAlarm, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

struct HexVictim
{
    uint32 Entry;
    uint32 Credit;
};

HexVictim const Victims[] =
{
    { 24405, 97905 }, { 24397, 97906 }, { 24453, 97907 }, { 24448, 97908 },
    { 24407, 97909 }, { 24403, 97910 }, { 24406, 97911 }, { 24404, 97912 },
    { NPC_GUNTER, 97913 }, { 24455, 97914 }, { NPC_KYREN, 97915 }, { 24445, 97916 }
};

struct npc_zulaman_forest_frog : public PassiveAI
{
    npc_zulaman_forest_frog(Creature* creature) : PassiveAI(creature) { }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_REMOVE_CURSE || !caster->IsPlayer() || _freed || me->GetEntry() != NPC_FOREST_FROG)
            return;

        _freed = true;
        if (roll_chance_i(2))
        {
            me->CastSpell(caster->ToPlayer(), SPELL_PUSH_MOJO, true);
            me->DespawnOrUnsummon(1s);
            return;
        }

        HexVictim const& victim = Trinity::Containers::SelectRandomContainerElement(Victims);
        me->UpdateEntry(victim.Entry);
        me->GetMotionMaster()->MoveIdle();
        me->SetFacingToObject(caster);
        me->GetMap()->DoOnPlayers([&victim](Player* player)
        {
            player->CastSpell(player, victim.Credit, true);
        });

        if (victim.Entry == NPC_GUNTER || victim.Entry == NPC_KYREN)
            me->DespawnOrUnsummon(5min);
        else
        {
            DoCastSelf(roll_chance_i(20) ? SPELL_TREASURE_BOX : SPELL_CHARM_BOX, true);
            me->DespawnOrUnsummon(20s);
        }
    }

private:
    bool _freed = false;
};
}

void AddSC_zulaman_trash()
{
    using namespace ZulAman;
    using namespace ZulAman::Trash;
    RegisterZulAamanCreatureAI(npc_zulaman_lookout);
    RegisterZulAamanCreatureAI(npc_zulaman_tempest);
    RegisterZulAamanCreatureAI(npc_zulaman_ward);
    RegisterZulAamanCreatureAI(npc_zulaman_forest_frog);
    RegisterSpellScript(spell_zulaman_alert_drums);
}
