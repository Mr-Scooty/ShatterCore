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
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "uldum_scene.h"

namespace Uldum::Khartut
{
enum PrematureExplosionation
{
    QUEST_TAKE_IT_TO_EM           = 27993,
    QUEST_PREMATURE_EXPLOSIONATION = 27141,

    NPC_MULE                      = 45141,
    NPC_HARRISON                  = 45143,
    NPC_CLONED_IMAGE              = 45144,
    NPC_BRAZIER_BUNNY             = 45135,
    NPC_BRAZIER                   = 45136,
    NPC_POWDER_KEG                = 45158,
    NPC_CHEST                     = 45164,
    NPC_NUKE                      = 45160,
    NPC_CHESTS_VEHICLE            = 45161,
    NPC_AMBUSHER                  = 50702,
    NPC_SAND_PYGMY                = 45181,

    SPELL_INVESTIGATE_TOMB        = 88270,
    SPELL_TOMB_PHASE              = 84293,
    SPELL_SUMMON_CAMERA           = 84294,
    SPELL_SUMMON_MULE             = 84267,
    SPELL_SUMMON_LADY_HUMPS       = 84268,
    SPELL_SUMMON_HARRISON         = 84278,
    SPELL_SUMMON_FOOTLOCKER_1     = 84279,
    SPELL_SUMMON_FOOTLOCKER_2     = 84280,
    SPELL_SUMMON_BRAZIER          = 84284,
    SPELL_SUMMON_CLONE            = 84285,
    SPELL_SUMMON_PYGMY            = 84291,
    SPELL_SUMMON_NUKE             = 84322,
    SPELL_SUMMON_CHESTS           = 84330,
    SPELL_CLONE_ME                = 45204,
    SPELL_LIT_FUSE                = 84299,
    SPELL_DUST_EXPLOSION          = 84277,
    SPELL_NUKE                    = 84321,
    SPELL_TELEPORT_CAMERA         = 84334,
    SPELL_TELEPORT_PLAYER         = 84338,
    SPELL_CHEST_CREDIT            = 84345
};

struct npc_uldum_harrison_khartut : PassiveAI
{
    npc_uldum_harrison_khartut(Creature* creature) : PassiveAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
            if (player->GetQuestStatus(QUEST_TAKE_IT_TO_EM) == QUEST_STATUS_INCOMPLETE &&
                me->IsWithinDistInMap(player, 20.f) && player->CanSeeOrDetect(me))
                player->CastSpell(player, SPELL_INVESTIGATE_TOMB, true);
    }
};

// 84265 - Wait for the full interaction with the keg. Walking away
// while the channel is active must not send the player into the scene.
class spell_uldum_powder_keg : public AuraScript
{
    void Finish(AuraEffect const*, AuraEffectHandleModes)
    {
        if (!GetTargetApplication()->GetRemoveMode().HasFlag(AuraRemoveFlags::Expired))
            return;

        if (Player* player = GetTarget()->ToPlayer())
            if (player->IsAlive() && !player->GetVehicle() && !player->HasAura(SPELL_TOMB_PHASE) &&
                player->GetQuestStatus(QUEST_PREMATURE_EXPLOSIONATION) == QUEST_STATUS_INCOMPLETE)
            {
                player->CastSpell(player, SPELL_TOMB_PHASE, true);
                if (player->CastSpell(player, SPELL_SUMMON_CAMERA, true) != SPELL_CAST_OK)
                    player->RemoveAurasDueToSpell(SPELL_TOMB_PHASE);
            }
    }

    void Register() override
    {
        AfterEffectRemove.Register(&spell_uldum_powder_keg::Finish, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_uldum_powder_keg_camera : SceneCameraAI
{
    npc_uldum_powder_keg_camera(Creature* creature) : SceneCameraAI(creature, QUEST_PREMATURE_EXPLOSIONATION, SPELL_TOMB_PHASE, Complete),
        _props(me) { }

    void Footlocker(uint32 spellId, uint8 index)
    {
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId);
        SpellTargetPosition const* target = sSpellMgr->GetSpellTargetPosition(spellId, EFFECT_0);
        if (!spell || !target)
            return;

        Position pos { target->target_X, target->target_Y, target->target_Z, target->target_Orientation };
        QuaternionData rotation = QuaternionData::fromEulerAnglesZYX(pos.GetOrientation(), 0.f, 0.f);
        if (GameObject* chest = me->SummonGameObject(spell->Effects[0].MiscValue, pos, rotation, 30))
        {
            chest->SetPrivateObjectOwner(me->GetPrivateObjectOwner());
            _footlockers[index] = chest->GetGUID();
        }
    }

    Creature* Prop(uint32 entry, Position const& pos)
    {
        Creature* unit = me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, 40s, 0, me->GetPrivateObjectOwner());
        if (unit)
        {
            unit->SetReactState(REACT_PASSIVE);
            unit->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            _props.Summon(unit);
        }
        return unit;
    }

    void Start(Player* player) override
    {
        SpawnAtSpell(SPELL_SUMMON_MULE);
        SpawnAtSpell(SPELL_SUMMON_LADY_HUMPS);
        SpawnAtSpell(SPELL_SUMMON_HARRISON);
        SpawnAtSpell(SPELL_SUMMON_PYGMY);
        SpawnAtSpell(SPELL_SUMMON_BRAZIER);
        Spawn(NPC_BRAZIER, { -8946.1f, -1544.62f, 94.45f, 3.73f });
        if (Creature* image = SpawnAtSpell(SPELL_SUMMON_CLONE))
        {
            player->CastSpell(image, SPELL_CLONE_ME, true);
            image->SetDisplayId(player->GetNativeDisplayId());
            image->HandleEmoteCommand(EMOTE_ONESHOT_KNEEL);
        }
        Footlocker(SPELL_SUMMON_FOOTLOCKER_1, 0);
        Footlocker(SPELL_SUMMON_FOOTLOCKER_2, 1);
        Prop(NPC_POWDER_KEG, { -8946.5f, -1543.f, 94.45f });
        for (uint8 i = 0; i < 6; ++i)
            Prop(NPC_POWDER_KEG, { -8948.f - (i % 3) * 1.4f, -1524.f - (i / 3) * 1.4f, 94.45f });
        Focus(NPC_MULE);

        At(2s, [this](Player*)
        {
            if (Creature* ambusher = Actor(NPC_AMBUSHER))
                if (Creature* mule = Actor(NPC_MULE))
                {
                    ambusher->SetFacingToObject(mule);
                    ambusher->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_RIFLE);
                    ambusher->CastSpell(mule, 7105, true); // Fake Shot
                }
        });
        At(3s, [this](Player* player)
        {
            Speak(NPC_HARRISON, 0, player);
            if (Creature* mule = Actor(NPC_MULE))
                mule->HandleEmoteCommand(EMOTE_ONESHOT_KICK);
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
                image->GetMotionMaster()->MoveJump({ -8946.f, -1546.f, 94.45f }, 5.f, 4.f);
        });
        At(4s, [this](Player*)
        {
            if (Creature* brazier = Actor(NPC_BRAZIER))
                brazier->KillSelf();
            Focus(NPC_BRAZIER_BUNNY);
            if (Creature* fuse = Actor(NPC_BRAZIER_BUNNY))
            {
                fuse->CastSpell(fuse, SPELL_LIT_FUSE, true);
                fuse->GetMotionMaster()->MovePoint(0, -8949.1f, -1524.9f, 94.45f, false, 2.f);
            }
        });
        At(6s, [this](Player* player)
        {
            Focus(NPC_HARRISON);
            Speak(NPC_HARRISON, 1, player);
            Move(NPC_HARRISON, { -8957.f, -1546.f, 94.6f }, 5.f);
            Move(NPC_CLONED_IMAGE, { -8956.5f, -1553.f, 94.6f }, 5.f);
            for (ObjectGuid const& guid : _footlockers)
                if (GameObject* chest = ObjectAccessor::GetGameObject(*me, guid))
                    chest->UseDoorOrButton();
        });
        At(9s, [this](Player*)
        {
            for (uint32 entry : { NPC_HARRISON, NPC_CLONED_IMAGE })
                if (Creature* unit = Actor(entry))
                    unit->SetVisible(false);
            for (ObjectGuid const& guid : _footlockers)
                if (GameObject* chest = ObjectAccessor::GetGameObject(*me, guid))
                    chest->ResetDoorOrButton();
            SpawnAtSpell(SPELL_SUMMON_NUKE);
            Focus(NPC_NUKE);
            me->GetMotionMaster()->MovePoint(0, -8943.f, -1567.f, 106.f, false, 5.f);
        });
        At(14s, [this](Player*)
        {
            if (Creature* nuke = Actor(NPC_NUKE))
                nuke->CastSpell(nuke, SPELL_NUKE, true);
            me->RemoveAllGameObjects();
            _props.DespawnAll();
            me->CastStop();
            me->GetMotionMaster()->MovePoint(0, -9003.f, -1567.f, 141.f, false, 36.f);
        });
        At(16s, [this](Player*)
        {
            if (Creature* carrier = SpawnAtSpell(SPELL_SUMMON_CHESTS))
            {
                carrier->SetDisableGravity(true);
                for (int8 seat = 0; seat < 2; ++seat)
                    if (Creature* chest = Prop(NPC_CHEST, carrier->GetPosition()))
                        chest->EnterVehicle(carrier, seat);
            }
            Focus(NPC_CHESTS_VEHICLE);
            Spawn(NPC_SAND_PYGMY, { -9213.2f, -1561.3f, 65.53f, 0.1f });
        });
        At(16500ms, [this](Player*)
        {
            if (Creature* carrier = Actor(NPC_CHESTS_VEHICLE))
                carrier->GetMotionMaster()->MoveJump({ -9211.f, -1557.f, 65.52f }, 31.f, 26.f);
        });
        At(19s, [this](Player*) { DoCastSelf(SPELL_TELEPORT_CAMERA, true); });
        At(20s, [this](Player*)
        {
            Focus(NPC_SAND_PYGMY);
            me->GetMotionMaster()->MovePoint(0, -9200.f, -1569.f, 70.f, false, 22.f);
            if (Creature* pygmy = Actor(NPC_SAND_PYGMY))
                pygmy->HandleEmoteCommand(EMOTE_ONESHOT_COWER);
        });
        At(23500ms, [this](Player* player)
        {
            if (Creature* pygmy = Actor(NPC_SAND_PYGMY))
            {
                pygmy->AI()->Talk(0, player);
                pygmy->CastSpell(pygmy, SPELL_DUST_EXPLOSION, true);
                pygmy->KillSelf();
            }
        });
        At(25s, [this](Player*)
        {
            if (Creature* harrison = Actor(NPC_HARRISON))
            {
                harrison->NearTeleportTo(-9210.f, -1557.f, 65.53f, 4.5f);
                harrison->SetVisible(true);
            }
            if (Creature* image = Actor(NPC_CLONED_IMAGE))
            {
                image->NearTeleportTo(-9210.f, -1564.f, 65.53f, 1.43f);
                image->SetVisible(true);
            }
        });
        EndAt(28s);
    }

    void ClearActors() override
    {
        me->RemoveAllGameObjects();
        _props.DespawnAll();
        SceneCameraAI::ClearActors();
    }

    static void Complete(Player* player)
    {
        player->CastSpell(player, SPELL_CHEST_CREDIT, true);
        player->CastSpell(player, SPELL_TELEPORT_PLAYER, true);
    }

private:
    SummonList _props;
    ObjectGuid _footlockers[2];
};

// A disconnected player can still have the disguise after the temporary
// camera was removed. Let them restart from the keg at Khartut's Tomb.
class player_uldum_khartut : public PlayerScript
{
public:
    player_uldum_khartut() : PlayerScript("player_uldum_khartut") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (!player->HasAura(SPELL_TOMB_PHASE) || player->GetVehicle())
            return;

        player->RemoveAurasDueToSpell(SPELL_TOMB_PHASE);
        if (player->GetMapId() == 1 && player->GetQuestStatus(QUEST_PREMATURE_EXPLOSIONATION) == QUEST_STATUS_INCOMPLETE)
            player->NearTeleportTo(-8949.8f, -1546.1f, 94.45f, 0.6f);
    }
};

// 84437 - The launch spell searches a 100-yard area. Only the party
// that tapped the hyena should receive a quest offer.
class spell_uldum_launch_hyena_quest : public SpellScript
{
    void Filter(std::list<WorldObject*>& targets)
    {
        Creature* hyena = GetCaster()->ToCreature();
        targets.remove_if([hyena](WorldObject* obj)
        {
            Player* player = obj->ToPlayer();
            return !hyena || !player || !hyena->isTappedBy(player);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_uldum_launch_hyena_quest::Filter, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

enum OnToSomething
{
    QUEST_ON_TO_SOMETHING          = 27196,
    MENU_HARRISON_AT_OBELISK       = 11967,
    SPELL_SEE_HARRISON             = 84347,
    SPELL_ESCORT_INITIALIZE        = 84473,
    SPELL_SUMMON_HARRISON_ESCORT   = 84475,
    SPELL_CREDIT_ESCORT            = 84565
};

struct npc_uldum_harrison_at_obelisk : PassiveAI
{
    npc_uldum_harrison_at_obelisk(Creature* creature) : PassiveAI(creature) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != MENU_HARRISON_AT_OBELISK || option != 0)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QUEST_ON_TO_SOMETHING) == QUEST_STATUS_INCOMPLETE &&
            player->HasAura(SPELL_SEE_HARRISON) && !player->HasAura(SPELL_ESCORT_INITIALIZE))
            player->CastSpell(player, SPELL_SUMMON_HARRISON_ESCORT, true);
        return true;
    }
};

struct npc_uldum_harrison_to_chamber : PassiveAI
{
    npc_uldum_harrison_to_chamber(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_ON_TO_SOMETHING) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        me->SetPrivateObjectOwner(player->GetGUID());
        // Hide only this player's stationary quest giver until the escort
        // reaches the entrance. An interrupted escort becomes available again.
        DoCast(player, SPELL_ESCORT_INITIALIZE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_DURATION, 8000));
        Talk(0, player);
        _scheduler.Schedule(1s, [this](TaskContext)
        {
            me->GetMotionMaster()->MovePoint(1, -9206.f, -1544.f, 65.45f, false, 5.f);
        });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != 1)
            return;

        _scheduler.Schedule(300ms, [this](TaskContext)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner());
            if (!player || !me->IsWithinDistInMap(player, 40.f) ||
                player->GetQuestStatus(QUEST_ON_TO_SOMETHING) != QUEST_STATUS_INCOMPLETE)
            {
                if (player)
                    player->RemoveAurasDueToSpell(SPELL_ESCORT_INITIALIZE);
                me->DespawnOrUnsummon();
                return;
            }

            Talk(1, player);
            DoCastSelf(SPELL_CREDIT_ESCORT, true);
            me->SetFacingTo(0.05f);
            me->HandleEmoteCommand(EMOTE_ONESHOT_KNEEL);
            _scheduler.Schedule(4s, [this](TaskContext)
            {
                Talk(2);
                me->GetMotionMaster()->MoveJumpWithGravity({ -9183.f, -1548.f, 24.f }, 18.f, 19.29f);
                me->DespawnOrUnsummon(2600ms);
            });
        });
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    TaskScheduler _scheduler;
};
}

void AddSC_uldum_khartut()
{
    using namespace Uldum::Khartut;
    RegisterCreatureAI(npc_uldum_harrison_khartut);
    RegisterSpellScript(spell_uldum_powder_keg);
    RegisterCreatureAI(npc_uldum_powder_keg_camera);
    new player_uldum_khartut();
    RegisterSpellScript(spell_uldum_launch_hyena_quest);
    RegisterCreatureAI(npc_uldum_harrison_at_obelisk);
    RegisterCreatureAI(npc_uldum_harrison_to_chamber);
}
