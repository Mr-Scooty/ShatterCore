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
#include "Group.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "uldum_scene.h"
#include <map>

namespace Uldum::ChamberOfTheMoon
{
enum Chamber
{
    QUEST_SCHNOTTZ_SO_FAST         = 28402,
    QUEST_BAD_DATAS               = 28403,
    QUEST_ILL_DO_IT_BY_HAND       = 28404,
    QUEST_SULLAHS_GIFT            = 28482,
    NPC_ANCESTRAL_GUARDIAN        = 48518,
    NPC_JONES_ARRIVAL             = 49462,
    SPELL_ESCORT_INITIALIZE        = 84473,
    SPELL_RIDE_CAMERA             = 94066,
    SPELL_TRACK_TARGET            = 86520,
    SPELL_SCHNOTTZ_SO_FAST        = 94189,
    SPELL_CAMERA_AT_CROSSROADS    = 94190,
    SPELL_SUMMON_JONES            = 94201,
    SPELL_FADE_TO_BLACK           = 94053,
    NPC_POOL_TARGET               = 51144,
    GO_OBELISK_BEAM               = 206986,
    SPELL_MOON_CAMERA             = 94238,
    SPELL_TARGET_POOL             = 94242,
    SPELL_SUMMON_IMAGE            = 94243,
    SPELL_MIRROR_IMAGE            = 93996,
    SPELL_JONES_AT_POOL           = 94249,
    SPELL_CAMERA_AT_OBELISK       = 94250,
    SPELL_SEE_POOL_BEAM           = 94259,
    SPELL_JONES_DEPARTS           = 90727
};

Position const SullahPosition = { -9097.f, -171.5f, 142.55f, 2.35f };
Position const Crossroads = { -8868.f, 199.f, -21.77f, 0.872665f };

// The chamber troopers have already been fighting for some time. The
// paired guardians are neutral and should never help a player kill one.
struct npc_uldum_chamber_trooper : SmartAI
{
    npc_uldum_chamber_trooper(Creature* creature) : SmartAI(creature) { }

    void JustAppeared() override
    {
        SmartAI::JustAppeared();
        me->ResetPlayerDamageReq();
    }

    void JustEngagedWith(Unit* enemy) override
    {
        SmartAI::JustEngagedWith(enemy);
        if (enemy->GetCharmerOrOwnerPlayerOrPlayerItself())
            FinishDuel();
    }

    void JustDied(Unit* killer) override
    {
        // A lethal opening hit can bypass JustEngagedWith.
        FinishDuel();
        SmartAI::JustDied(killer);
    }

    void FinishDuel()
    {
        if (Creature* guardian = me->FindNearestCreature(NPC_ANCESTRAL_GUARDIAN, 5.f, true))
            if (guardian->IsWithinDist3d(&me->GetHomePosition(), 5.f))
                Unit::Kill(me, guardian);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (me->IsEngaged() || me->IsInEvadeMode())
            return;

        if (_swing > diff)
        {
            _swing -= diff;
            return;
        }

        _swing = urand(900, 1500);
        if (Creature* guardian = me->FindNearestCreature(NPC_ANCESTRAL_GUARDIAN, 5.f, true))
            if (!guardian->IsEngaged())
            {
                if (_strike)
                    me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
                else
                    guardian->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED);
                _strike = !_strike;
            }
    }

private:
    uint32 _swing = urand(200, 1100);
    bool _strike = false;
};

class player_uldum_chamber_of_the_moon : public PlayerScript
{
public:
    player_uldum_chamber_of_the_moon() : PlayerScript("player_uldum_chamber_of_the_moon") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->GetQuestStatus(QUEST_BAD_DATAS) == QUEST_STATUS_INCOMPLETE)
            player->RemoveAurasDueToSpell(SPELL_ESCORT_INITIALIZE);

        // A disconnect can leave the player at the camera's position above the obelisk.
        if (player->HasAura(SPELL_MOON_CAMERA) && !player->GetVehicle())
        {
            player->RemoveAurasDueToSpell(SPELL_MOON_CAMERA);
            player->RemoveAurasDueToSpell(SPELL_SEE_POOL_BEAM);
            if (player->GetMapId() == 1 && player->GetExactDist2d(-8997.f, -10.f) < 180.f &&
                player->GetQuestStatus(QUEST_ILL_DO_IT_BY_HAND) == QUEST_STATUS_REWARDED && player->GetQuestStatus(QUEST_SULLAHS_GIFT) == QUEST_STATUS_NONE)
                player->NearTeleportTo(SullahPosition);
        }
    }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        if ((questId != QUEST_SCHNOTTZ_SO_FAST && questId != QUEST_BAD_DATAS && questId != QUEST_ILL_DO_IT_BY_HAND) || !player->IsInWorld() || player->GetZoneId() != 5034)
            return;

        if (questId == QUEST_SCHNOTTZ_SO_FAST && player->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && player->IsAlive() &&
            !player->GetVehicle() && !player->HasAura(SPELL_SCHNOTTZ_SO_FAST))
            player->CastSpell(player, SPELL_SCHNOTTZ_SO_FAST, true);

        PhasingHandler::OnConditionChange(player);
    }
};

struct npc_uldum_jones_arrival : SceneCameraAI
{
    npc_uldum_jones_arrival(Creature* creature) : SceneCameraAI(creature, QUEST_SCHNOTTZ_SO_FAST, SPELL_SCHNOTTZ_SO_FAST, MeetHarrison) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestStatus(QUEST_SCHNOTTZ_SO_FAST) == QUEST_STATUS_COMPLETE;
    }

    void Board(Player* player) override
    {
        player->CastSpell(me, SPELL_RIDE_CAMERA, true);
    }

    static void MeetHarrison(Player* player)
    {
        PhasingHandler::OnConditionChange(player);
        player->NearTeleportTo(Crossroads);
    }

    void Start(Player* /*player*/) override
    {
        me->NearTeleportTo(-8818.f, 296.f, -6.f, 0.79f);
        if (Creature* jones = SpawnAtSpell(SPELL_SUMMON_JONES))
            jones->GetMotionMaster()->MoveJump({ -8806.f, 304.f, -21.77f }, 21.f, 19.f);

        At(300ms, [this](Player*)
        {
            if (Creature* jones = Actor(NPC_JONES_ARRIVAL))
                me->CastSpell(jones, SPELL_TRACK_TARGET, true);
        });
        At(3s, [this](Player*)
        {
            if (Creature* jones = Actor(NPC_JONES_ARRIVAL))
                jones->GetMotionMaster()->MovePoint(0, Crossroads, true, 7.5f);
        });
        At(6500ms, [this](Player*)
        {
            me->CastStop();
            me->CastSpell(me, SPELL_CAMERA_AT_CROSSROADS, true);
        });
        At(7s, [this](Player*)
        {
            if (Creature* jones = Actor(NPC_JONES_ARRIVAL))
            {
                me->SetFacingToObject(jones);
                me->CastSpell(jones, SPELL_TRACK_TARGET, true);
            }
        });
        At(20s, [](Player* player) { player->CastSpell(player, SPELL_FADE_TO_BLACK, true); });
        EndAt(22s);
    }
};

enum BadDatas
{
    GOSSIP_MENU_JONES              = 12441,
    SPELL_SEE_JONES                = 90342,
    SPELL_SUMMON_JONES_ESCORT      = 90384,
    SPELL_SUMMON_THOKESH           = 90402,
    SPELL_BAD_DATAS_CREDIT         = 90430,
    POINT_CROSSROADS               = 1,
    POINT_CONSOLE                  = 2,
    POINT_STEP_BACK                = 3,
    POINT_TO_POOL                  = 4,
    POINT_JUMP_TO_LEDGE            = 5,
    POINT_AT_POOL                  = 6
};

struct npc_uldum_jones_at_crossroads : PassiveAI
{
    npc_uldum_jones_at_crossroads(Creature* creature) : PassiveAI(creature) { }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != GOSSIP_MENU_JONES || option != 0)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(QUEST_BAD_DATAS) == QUEST_STATUS_INCOMPLETE && player->HasAura(SPELL_SEE_JONES))
            player->CastSpell(player, SPELL_SUMMON_JONES_ESCORT, true);

        return true;
    }
};

struct npc_uldum_bad_datas : PassiveAI
{
    npc_uldum_bad_datas(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || !player->HasAura(SPELL_SEE_JONES) || player->GetQuestStatus(QUEST_BAD_DATAS) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon(1ms);
            return;
        }

        me->SetPrivateObjectOwner(player->GetGUID());
        me->setActive(true);
        DoCast(player, SPELL_ESCORT_INITIALIZE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_DURATION, 155000));
        Talk(0, player);
        _scheduler.Schedule(500ms, [this](TaskContext)
        {
            me->GetMotionMaster()->MovePoint(POINT_CROSSROADS, -8879.f, 188.f, -21.77f, true, 7.f);
        });
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == EFFECT_MOTION_TYPE && point == POINT_JUMP_TO_LEDGE)
        {
            _scheduler.Schedule(100ms, [this](TaskContext)
            {
                me->GetMotionMaster()->MovePoint(POINT_AT_POOL, -8988.87f, 26.19f, -18.03f, false, 6.f);
            });
            return;
        }
        if (type != POINT_MOTION_TYPE)
            return;

        switch (point)
        {
            case POINT_CROSSROADS:
                me->SetFacingTo(5.15f);
                _scheduler.Schedule(1500ms, [this](TaskContext)
                {
                    me->SetFacingTo(3.05f);
                    me->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
                    Talk(1);
                });
                _scheduler.Schedule(3s, [this](TaskContext)
                {
                    me->GetMotionMaster()->MovePoint(POINT_CONSOLE, -8996.f, 198.f, -21.76f, true, 7.f);
                });
                break;
            case POINT_CONSOLE:
                me->SetFacingTo(3.5f);
                Talk(2);
                me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_USE_STANDING);
                _scheduler.Schedule(4s, [this](TaskContext)
                {
                    me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
                    me->GetMotionMaster()->MovePoint(POINT_STEP_BACK, -8991.f, 201.f, -21.76f, true, 2.5f);
                });
                break;
            case POINT_STEP_BACK:
                ActivateConsole();
                break;
            case POINT_TO_POOL:
                // The last lip of the platform is above the walkable mesh.
                _scheduler.Schedule(100ms, [this](TaskContext)
                {
                    me->GetMotionMaster()->MoveJumpWithGravity({ -8990.f, 32.f, -17.95f }, 6.f, 19.29f, POINT_JUMP_TO_LEDGE);
                });
                break;
            case POINT_AT_POOL:
                _atPool = true;
                break;
        }
    }

    void ActivateConsole()
    {
        me->SetFacingTo(2.f);
        SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(SPELL_SUMMON_THOKESH, EFFECT_0);
        if (dest)
            if (Creature* thokesh = me->SummonCreature(48554, { dest->target_X, dest->target_Y, dest->target_Z, dest->target_Orientation },
                TEMPSUMMON_TIMED_DESPAWN, 16s, 0, me->GetPrivateObjectOwner()))
            {
                thokesh->SetDisableGravity(true);
                thokesh->AI()->Talk(0);
                _thokesh = thokesh->GetGUID();
            }

        _scheduler.Schedule(4s, [this](TaskContext) { Talk(3); });
        _scheduler.Schedule(7s, [this](TaskContext)
        {
            if (Creature* thokesh = ObjectAccessor::GetCreature(*me, _thokesh))
                thokesh->AI()->Talk(1);
        });
        _scheduler.Schedule(12s, [this](TaskContext) { Talk(4); });
        _scheduler.Schedule(15s, [this](TaskContext) { Talk(5); });
        _scheduler.Schedule(17s, [this](TaskContext)
        {
            me->GetMotionMaster()->MovePoint(POINT_TO_POOL, -8992.5f, 38.f, -21.54f, true, 7.f);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner());
        // The steps below the crossroads briefly report the surface area.
        // Keep the escort while the owner remains nearby and underground.
        if (!player || !player->IsAlive() || player->GetPositionZ() > 40.f || !me->IsWithinDist(player, 100.f) ||
            player->GetQuestStatus(QUEST_BAD_DATAS) != QUEST_STATUS_INCOMPLETE || _elapsed >= 150s)
        {
            if (player)
                player->RemoveAurasDueToSpell(SPELL_ESCORT_INITIALIZE, me->GetGUID());

            if (Creature* thokesh = ObjectAccessor::GetCreature(*me, _thokesh))
                thokesh->DespawnOrUnsummon();
            me->DespawnOrUnsummon();
            return;
        }

        if (!me->IsInPhase(player))
            PhasingHandler::InheritPhaseShift(me, player);

        _elapsed += Milliseconds(diff);
        _scheduler.Update(diff);
        if (_atPool && me->IsWithinDistInMap(player, 40.f))
        {
            DoCastSelf(SPELL_BAD_DATAS_CREDIT, true);
            player->RemoveAurasDueToSpell(SPELL_ESCORT_INITIALIZE, me->GetGUID());
            me->DespawnOrUnsummon();
        }
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _thokesh;
    Milliseconds _elapsed = 0ms;
    bool _atPool = false;
};

enum ByHand
{
    NPC_TITANIC_GUARDIAN           = 48437,
    NPC_LUNAR_CRYSTAL              = 48529,
    SPELL_LUNAR_CRYSTAL            = 90344,
    SPELL_LUNAR_HEART              = 90393,
    SPELL_LUNAR_STRIKE             = 90434,
    SPELL_RELEASE_ENERGY           = 90439
};

Position const GuardianPosition = { -9034.f, -68.f, -21.57f, 1.10f };
Position const Crystals[] =
{
    { -9026.f, -64.f, -21.57f, 1.1f },
    { -9036.f, -60.f, -21.56f, 1.1f },
    { -9040.f, -72.f, -21.59f, 1.1f }
};

bool InEncounter(WorldObject const* guardian, Player const* player)
{
    return player && guardian->CheckPrivateObjectOwnerVisibility(player) &&
        player->GetQuestStatus(QUEST_ILL_DO_IT_BY_HAND) == QUEST_STATUS_INCOMPLETE;
}

struct npc_uldum_jones_at_pool : PassiveAI
{
    npc_uldum_jones_at_pool(Creature* creature) : PassiveAI(creature) { }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_ILL_DO_IT_BY_HAND)
        {
            Talk(0, player);
            Start(player);
        }
    }

    void Start(Player* player)
    {
        ObjectGuid owner = player->GetGroup() ? player->GetGroup()->GetGUID() : player->GetGUID();
        // The accept hook can run in the same update as the proximity
        // check, before the new summon can be found by a grid search.
        auto itr = _guardians.find(owner);
        if (itr != _guardians.end())
            if (Creature* existing = ObjectAccessor::GetCreature(*me, itr->second))
                if (existing->IsAlive())
                    return;

        if (Creature* guardian = me->SummonCreature(NPC_TITANIC_GUARDIAN, GuardianPosition, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 7s, 0, owner))
            _guardians[owner] = guardian->GetGUID();
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        auto itr = _guardians.find(summon->GetPrivateObjectOwner());
        if (itr != _guardians.end() && itr->second == summon->GetGUID())
            _guardians.erase(itr);
    }

    // Players can return to the pool after dying, leaving the chamber or
    // logging in with the quest already in their log.
    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 3000;
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 150.f);
        for (Player* player : players)
            if (player->IsAlive() && player->GetQuestStatus(QUEST_ILL_DO_IT_BY_HAND) == QUEST_STATUS_INCOMPLETE)
                Start(player);
    }

private:
    std::map<ObjectGuid, ObjectGuid> _guardians;
    uint32 _check = 1000;
};

struct npc_uldum_guardian_of_the_moon : PassiveAI
{
    npc_uldum_guardian_of_the_moon(Creature* creature) : PassiveAI(creature), _crystals(me) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->setActive(true);
        me->SetControlled(true, UNIT_STATE_ROOT);
        DoCastSelf(SPELL_LUNAR_STRIKE, true);
        for (Position const& pos : Crystals)
            me->SummonCreature(NPC_LUNAR_CRYSTAL, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s, 0, me->GetPrivateObjectOwner());
    }

    void JustSummoned(Creature* crystal) override
    {
        _crystals.Summon(crystal);
        // Both templates are flagged unkillable. Use the death notifications
        // of these private summons to sever each link exactly once.
        crystal->SetUnkillable(false);
        crystal->CastSpell(crystal, SPELL_LUNAR_CRYSTAL, true);
        crystal->CastSpell(me, SPELL_LUNAR_HEART, true);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (!me->IsAlive() || summon->GetEntry() != NPC_LUNAR_CRYSTAL)
            return;

        // Each broken connection costs the construct 35% of its maximum
        // health, including a crystal pulled away from the platform.
        if (++_broken == std::size(Crystals))
            me->SetUnkillable(false);
        DoCastSelf(SPELL_RELEASE_ENERGY, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 150.f);
        for (Player* player : players)
            if (InEncounter(me, player) && (player->IsAlive() || !player->GetCorpse()))
                player->KilledMonsterCredit(NPC_TITANIC_GUARDIAN);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 1000;
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 160.f);
        if (std::none_of(players.begin(), players.end(), [this](Player* player) { return InEncounter(me, player) && player->IsAlive(); }))
        {
            _crystals.DespawnAll();
            me->DespawnOrUnsummon();
            return;
        }

        if (!me->HasAura(SPELL_LUNAR_STRIKE))
            DoCastSelf(SPELL_LUNAR_STRIKE, true);
    }

private:
    SummonList _crystals;
    uint8 _broken = 0;
    uint32 _check = 1000;
};

struct npc_uldum_lunar_crystal : ScriptedAI
{
    npc_uldum_lunar_crystal(Creature* creature) : ScriptedAI(creature) { }

    bool CanAIAttack(Unit const* target) const override
    {
        return InEncounter(me, target->GetCharmerOrOwnerPlayerOrPlayerItself());
    }

    void JustEngagedWith(Unit* target) override
    {
        std::list<Creature*> crystals;
        me->GetCreatureListWithEntryInGrid(crystals, NPC_LUNAR_CRYSTAL, 80.f);
        for (Creature* crystal : crystals)
            if (crystal != me && crystal->IsAlive() && !crystal->IsEngaged() && crystal->GetPrivateObjectOwner() == me->GetPrivateObjectOwner())
                crystal->EngageWithTarget(target);
    }
};

// Ground impacts from one party's encounter cannot hit another party.
class spell_uldum_lunar_strike : public SpellScript
{
    void Filter(std::list<WorldObject*>& targets)
    {
        Unit* guardian = GetCaster();
        targets.remove_if([guardian](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || !InEncounter(guardian, unit->GetCharmerOrOwnerPlayerOrPlayerItself());
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect.Register(&spell_uldum_lunar_strike::Filter, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 94237 - I'll Do It By Hand. The reward starts the scene, even if the
// player finishes the encounter a long time before returning to the pool.
class spell_uldum_activate_the_moon : public SpellScript
{
    void Activate(SpellEffIndex /*index*/)
    {
        if (Player* player = GetHitPlayer())
            if (player->GetQuestStatus(QUEST_ILL_DO_IT_BY_HAND) == QUEST_STATUS_REWARDED && !player->GetVehicle() && !player->HasAura(SPELL_MOON_CAMERA))
                player->CastSpell(player, SPELL_MOON_CAMERA, true);
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_activate_the_moon::Activate, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

struct npc_uldum_moon_activation : SceneCameraAI
{
    npc_uldum_moon_activation(Creature* creature) : SceneCameraAI(creature, QUEST_ILL_DO_IT_BY_HAND, SPELL_MOON_CAMERA, MeetSullah) { }

    bool CanStart(Player const* player) const override
    {
        return player->GetQuestStatus(QUEST_ILL_DO_IT_BY_HAND) == QUEST_STATUS_REWARDED;
    }

    void Board(Player* player) override
    {
        player->CastSpell(me, SPELL_RIDE_CAMERA, true);
    }

    void Start(Player* player) override
    {
        Creature* pool = SpawnAtSpell(SPELL_TARGET_POOL);
        if (Creature* image = SpawnAtSpell(SPELL_SUMMON_IMAGE))
        {
            player->CastSpell(image, SPELL_MIRROR_IMAGE, true);
            image->SetDisplayId(player->GetNativeDisplayId());
            if (pool)
                image->SetFacingToObject(pool);
        }
        if (Creature* jones = SpawnAtSpell(SPELL_JONES_AT_POOL))
        {
            if (pool)
                jones->SetFacingToObject(pool);
            jones->HandleEmoteCommand(EMOTE_ONESHOT_USE_STANDING);
        }
        Focus(NPC_POOL_TARGET);
        At(1s, [this](Player*)
        {
            me->GetMotionMaster()->MovePoint(0, -8993.f, 13.f, -10.f, false, 3.f);
        });
        // The light in the pool is part of the invisibility aura on 48606.
        // Reveal the existing beam only to the player watching the scene.
        At(4s, [](Player* player) { player->CastSpell(player, SPELL_SEE_POOL_BEAM, true); });
        At(11s, [](Player* player) { player->CastSpell(player, SPELL_FADE_TO_BLACK, true); });
        At(13s, [this](Player* player)
        {
            player->RemoveAurasDueToSpell(SPELL_SEE_POOL_BEAM);
            me->CastStop();
            DoCastSelf(SPELL_CAMERA_AT_OBELISK, true);
        });
        At(14s, [this](Player*)
        {
            Position const top = { -8998.3f, -10.6f, 297.6f };
            if (GameObject* beam = me->SummonGameObject(GO_OBELISK_BEAM, top, QuaternionData(), 12))
            {
                beam->SetPrivateObjectOwner(me->GetPrivateObjectOwner());
                beam->SetVisibilityDistanceOverride(VisibilityDistanceType::Gigantic);
            }
            me->SetFacingTo(me->GetAngle(top));
        });
        At(15s, [this](Player*)
        {
            me->GetMotionMaster()->MovePoint(0, -9060.f, -108.f, 276.f, false, 8.f);
        });
        At(23s, [](Player* player) { player->CastSpell(player, SPELL_FADE_TO_BLACK, true); });
        EndAt(25s);
    }

    void ClearActors() override
    {
        me->RemoveAllGameObjects();
        if (Player* player = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()))
            player->RemoveAurasDueToSpell(SPELL_SEE_POOL_BEAM);
        SceneCameraAI::ClearActors();
    }

    static void MeetSullah(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_MOON_CAMERA);
        player->NearTeleportTo(SullahPosition);
    }
};

struct npc_uldum_sullah_at_obelisk : PassiveAI
{
    npc_uldum_sullah_at_obelisk(Creature* creature) : PassiveAI(creature) { }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_SULLAHS_GIFT)
            player->CastSpell(player, SPELL_JONES_DEPARTS, true);
    }
};

struct npc_uldum_jones_to_precipice : PassiveAI
{
    npc_uldum_jones_to_precipice(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetPrivateObjectOwner(summoner->GetGUID());
        me->SetFacingToObject(summoner);
        Talk(0, summoner);
        me->HandleEmoteCommand(EMOTE_ONESHOT_WAVE);
        me->m_Events.AddEventAtOffset([this]()
        {
            me->GetMotionMaster()->MovePoint(0, -9062.f, -174.f, 142.44f);
        }, 1500ms);
        me->DespawnOrUnsummon(7s);
    }
};
}

void AddSC_uldum_chamber_of_the_moon()
{
    using namespace Uldum::ChamberOfTheMoon;
    new player_uldum_chamber_of_the_moon();
    RegisterCreatureAI(npc_uldum_chamber_trooper);
    RegisterCreatureAI(npc_uldum_jones_arrival);
    RegisterCreatureAI(npc_uldum_jones_at_crossroads);
    RegisterCreatureAI(npc_uldum_bad_datas);
    RegisterCreatureAI(npc_uldum_jones_at_pool);
    RegisterCreatureAI(npc_uldum_guardian_of_the_moon);
    RegisterCreatureAI(npc_uldum_lunar_crystal);
    RegisterSpellScript(spell_uldum_lunar_strike);
    RegisterSpellScript(spell_uldum_activate_the_moon);
    RegisterCreatureAI(npc_uldum_moon_activation);
    RegisterCreatureAI(npc_uldum_sullah_at_obelisk);
    RegisterCreatureAI(npc_uldum_jones_to_precipice);
}
