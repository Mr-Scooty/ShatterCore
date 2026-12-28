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
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "uldum_scene.h"

namespace Uldum
{
enum LostCity
{
    QUEST_TRAITORS                 = 27922,
    QUEST_SMOKE_IN_THEIR_EYES     = 27923,
    QUEST_ESCAPE                  = 28112,

    SPELL_SEE_RELEASED_ADARRAH     = 49417,
    SPELL_SUMMON_ADARRAH          = 89327,
    SPELL_SUMMON_CAGE             = 89382,
    SPELL_STEALTH                 = 1784,
    SPELL_BETRAYAL_RIDE           = 89400,
    SPELL_TRANSFORM_CHANNEL       = 88561,
    SPELL_MANTAUR_RIDE            = 89082,
    SPELL_TELEPORT_RAMKAHEN       = 89116,
    SPELL_FADE                    = 89404,

    NPC_RELEASED_ADARRAH          = 48028,
    NPC_NEFERSET_JAILER           = 48029,
    NPC_SIAMAT                    = 47451,
    NPC_TRAITOR_1                 = 47449,
    NPC_TRAITOR_2                 = 47450,
    NPC_TRAITOR_3                 = 47478,
    NPC_BETRAYAL_CREDIT           = 47466,
    NPC_NADUN                     = 47896,
    NPC_ADARRAH_ESCAPE            = 47912,
    NPC_MANTAUR_BUDD              = 47098,
    NPC_MANTAUR_ADARRAH           = 47112,
    NPC_MANTAUR_SMOKE             = 47916,

    GO_CAGE                       = 206954,
    GO_BALE_OF_HAY                = 206684
};

// 89328 - Easy Money reward spell
class spell_uldum_adarrah_breakout : public SpellScript
{
    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_ADARRAH, SPELL_SUMMON_CAGE });
    }

    void BreakOut(SpellEffIndex)
    {
        if (Player* player = GetHitPlayer())
        {
            player->CastSpell(player, SPELL_SUMMON_CAGE, true);
            player->CastSpell(player, SPELL_SUMMON_ADARRAH, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_adarrah_breakout::BreakOut, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

struct npc_uldum_adarrah_breakout : PassiveAI
{
    npc_uldum_adarrah_breakout(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (!summoner->IsPlayer())
            return;

        _owner = summoner->GetGUID();
        me->SetPrivateObjectOwner(_owner);
        me->SetFacingTo(1.57f);
        _scheduler.Schedule(500ms, [this](TaskContext)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
            {
                player->RemoveAurasDueToSpell(SPELL_SEE_RELEASED_ADARRAH);
                Talk(0, player);
                me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_USE_STANDING);
            }
        });
        _scheduler.Schedule(5s, [this](TaskContext)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
            {
                if (GameObject* cage = player->FindNearestGameObject(GO_CAGE, 8.f))
                    if (cage->GetPrivateObjectOwner() == _owner)
                        cage->UseDoorOrButton(0, false, player);
                me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
                Talk(1, player);
            }
        });
        _scheduler.Schedule(9s, [this](TaskContext)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
            {
                Talk(2, player);
                if (Creature* jailer = player->SummonCreature(NPC_NEFERSET_JAILER, { -11006.8f, -1265.6f, 13.3259f, 0.57f },
                    TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60s, 0, _owner))
                {
                    jailer->AI()->Talk(0, player);
                    jailer->AI()->AttackStart(player);
                }
                DoCastSelf(SPELL_STEALTH, true);
            }
        });
        _scheduler.Schedule(15s, [this](TaskContext)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
                player->UpdateAreaDependentAuras(player->GetAreaId());
        });
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    ObjectGuid _owner;
    TaskScheduler _scheduler;
};

struct npc_uldum_neferset_jailer : ScriptedAI
{
    npc_uldum_neferset_jailer(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit*) override
    {
        ObjectGuid owner = me->GetPrivateObjectOwner();
        if (Player* player = ObjectAccessor::GetPlayer(*me, owner))
        {
            player->UpdateAreaDependentAuras(player->GetAreaId());
            if (Creature* adarrah = player->FindNearestCreature(NPC_RELEASED_ADARRAH, 50.f))
            {
                adarrah->AI()->Talk(0, player);
                adarrah->m_Events.AddEventAtOffset([adarrah, owner]()
                {
                    if (Player* player = ObjectAccessor::GetPlayer(*adarrah, owner))
                        if (player->CanSeeOrDetect(adarrah))
                            adarrah->AI()->Talk(1, player);
                }, 5500ms);
            }
        }
    }
};

struct npc_uldum_betrayal_camera : SceneCameraAI
{
    npc_uldum_betrayal_camera(Creature* creature) : SceneCameraAI(creature, QUEST_TRAITORS, SPELL_BETRAYAL_RIDE, Complete) { }

    void Start(Player*) override
    {
        At(1s, [this](Player*)
        {
            Spawn(NPC_SIAMAT, { -10948.5f, -1400.04f, 35.57f, 2.36f });
            Spawn(NPC_TRAITOR_1, { -10957.f, -1397.f, 35.57f, 5.94f });
            Spawn(NPC_TRAITOR_2, { -10955.f, -1393.f, 35.57f, 5.46f });
            Spawn(NPC_TRAITOR_3, { -10951.f, -1391.f, 35.57f, 4.99f });
            Focus(NPC_SIAMAT);
            me->GetMotionMaster()->MovePoint(0, -10963.f, -1393.f, 39.f, false, 2.f);
        });
        At(3s, [this](Player* player) { Speak(NPC_SIAMAT, 0, player); });
        At(10s, [this](Player*)
        {
            Focus(NPC_TRAITOR_2);
            if (Creature* siamat = Actor(NPC_SIAMAT))
                for (uint32 entry : { NPC_TRAITOR_1, NPC_TRAITOR_2, NPC_TRAITOR_3 })
                    if (Creature* traitor = Actor(entry))
                        siamat->CastSpell(traitor, SPELL_TRANSFORM_CHANNEL, true);
        });
        At(15s, [this](Player* player)
        {
            for (uint32 entry : { NPC_TRAITOR_1, NPC_TRAITOR_2, NPC_TRAITOR_3 })
                if (Creature* traitor = Actor(entry))
                    traitor->SetDisplayId(entry == NPC_TRAITOR_2 ? 35542 : 35541); // Neferset sentinels
            Speak(NPC_SIAMAT, 1, player);
            me->GetMotionMaster()->MovePoint(0, -10953.f, -1386.f, 38.f, false, 2.f);
        });
        At(23s, [this](Player*) { DoCastSelf(SPELL_FADE, true); });
        EndAt(24s);
    }

    static void Complete(Player* player)
    {
        player->KilledMonsterCredit(NPC_BETRAYAL_CREDIT);
        player->NearTeleportTo(-10965.f, -1381.f, 35.53f, 5.45f);
    }
};

// 88646 - The torch can only be used near an unlit bale. Let the goober
// handle nearby group members, the activation cooldown and quest credit.
class spell_uldum_burn_hay : public SpellScript
{
    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_SMOKE_IN_THEIR_EYES) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_BAD_TARGETS;
        GameObject* bale = player->FindNearestGameObject(GO_BALE_OF_HAY, GetSpellInfo()->GetMaxRange(true));
        if (!bale || !bale->isSpawned() || bale->GetGoState() != GO_STATE_READY)
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void Register() override { OnCheckCast.Register(&spell_uldum_burn_hay::CheckCast); }
};

struct npc_uldum_escape_camera : SceneCameraAI
{
    npc_uldum_escape_camera(Creature* creature) : SceneCameraAI(creature, QUEST_ESCAPE, SPELL_MANTAUR_RIDE, Complete) { }

    bool CanStart(Player const* player) const override
    {
        // This is a delivery quest. It goes green as soon as Nadun offers it.
        QuestStatus status = player->GetQuestStatus(QUEST_ESCAPE);
        return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
    }

    void Start(Player*) override
    {
        At(1s, [this](Player*)
        {
            Spawn(NPC_NADUN, { -11002.9f, -1248.02f, 13.33f, 4.65f });
            Spawn(NPC_ADARRAH_ESCAPE, { -10993.4f, -1261.78f, 13.33f, 2.2f });
            Focus(NPC_NADUN);
            me->NearTeleportTo(-11003.5f, -1258.f, 16.f, 1.5f);
        });
        At(3s, [this](Player* player)
        {
            Speak(NPC_NADUN, 0, player);
            Move(NPC_ADARRAH_ESCAPE, { -10999.f, -1251.f, 13.33f }, 2.5f);
        });
        At(8s, [this](Player* player)
        {
            Focus(NPC_ADARRAH_ESCAPE);
            Speak(NPC_ADARRAH_ESCAPE, 0, player);
        });
        At(14s, [this](Player* player) { Speak(NPC_ADARRAH_ESCAPE, 1, player); });
        At(18s, [this](Player* player) { Speak(NPC_ADARRAH_ESCAPE, 2, player); });
        At(21s, [this](Player* player)
        {
            Focus(NPC_NADUN);
            Speak(NPC_NADUN, 1, player);
            Move(NPC_ADARRAH_ESCAPE, { -11001.f, -1266.f, 13.33f }, 2.5f);
            me->GetMotionMaster()->MovePoint(0, -11010.f, -1253.f, 16.f, false, 2.f);
        });
        At(27s, [this](Player*)
        {
            if (Creature* adarrah = Actor(NPC_ADARRAH_ESCAPE))
                adarrah->DespawnOrUnsummon();
            if (Creature* budd = Spawn(NPC_MANTAUR_BUDD, { -11006.f, -1266.f, 13.33f, 4.65f }))
            {
                budd->CastSpell(budd, 88059, true);
                budd->CastSpell(budd, 88062, true);
            }
            if (Creature* adarrah = Spawn(NPC_MANTAUR_ADARRAH, { -11001.f, -1266.f, 13.33f, 4.65f }))
            {
                adarrah->CastSpell(adarrah, 88069, true);
                adarrah->CastSpell(adarrah, 88070, true);
            }
            if (Creature* smoke = Spawn(NPC_MANTAUR_SMOKE, { -11004.f, -1273.f, 13.33f, 0.f }))
                smoke->CastSpell(smoke, 88997, true);
            Focus(NPC_MANTAUR_BUDD);
            Move(NPC_NADUN, { -11011.f, -1266.f, 13.33f }, 3.5f);
        });
        At(30s, [this](Player* player) { Speak(NPC_MANTAUR_BUDD, 0, player); });
        At(34s, [this](Player* player) { Speak(NPC_MANTAUR_ADARRAH, 3, player); });
        At(37s, [this](Player* player)
        {
            Speak(NPC_NADUN, 2, player);
            for (uint32 entry : { NPC_NADUN, NPC_MANTAUR_BUDD, NPC_MANTAUR_ADARRAH })
                if (Creature* actor = Actor(entry))
                    Move(entry, { actor->GetPositionX(), -1294.f, 13.33f }, 6.f);
        });
        At(41s, [this](Player*) { DoCastSelf(SPELL_FADE, true); });
        EndAt(42s);
    }

    static void Complete(Player* player)
    {
        player->CastSpell(player, SPELL_TELEPORT_RAMKAHEN, true);
    }
};
}

void AddSC_uldum_lost_city()
{
    using namespace Uldum;
    RegisterSpellScript(spell_uldum_adarrah_breakout);
    RegisterCreatureAI(npc_uldum_adarrah_breakout);
    RegisterCreatureAI(npc_uldum_neferset_jailer);
    RegisterCreatureAI(npc_uldum_betrayal_camera);
    RegisterSpellScript(spell_uldum_burn_hay);
    RegisterCreatureAI(npc_uldum_escape_camera);
}
