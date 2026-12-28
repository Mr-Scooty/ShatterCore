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
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "SmartAI.h"
#include "uldum_scene.h"

namespace Uldum::ObeliskOfTheMoon
{
enum Moon
{
    QUEST_REDUCED_PRODUCTIVITY    = 28271,
    QUEST_MISSING_PIECES          = 28272,
    QUEST_SHROUD_OF_THE_MAKERS    = 28367,
    NPC_EXPLOSION_CAMERA          = 50406,
    NPC_EXPLOSION_IMAGE           = 50628,
    NPC_MYZERIAN                  = 50664,
    NPC_EXCAVATOR                 = 48204,
    NPC_OVERSEER                  = 50661,
    NPC_IMAGE                     = 50629,
    NPC_MYZERIAN_VISAGE           = 50663,
    NPC_TROOPER                   = 50673,
    SPELL_PERMANENT_FEIGN_DEATH   = 29266,
    SPELL_TRACK_TARGET            = 86520,
    SPELL_MIRROR_IMAGE            = 93996,
    SPELL_SECURITY_ALERT          = 94052,
    SPELL_FADE_TO_BLACK           = 94053,
    SPELL_SUMMON_IMAGE            = 94055,
    SPELL_TELEPORT_CAMERA         = 94056,
    SPELL_SUMMON_RUN_TARGET       = 94059,
    SPELL_SUMMON_OVERSEER         = 94060,
    SPELL_SUMMON_TROOPER          = 94071,
    SPELL_SUMMON_MYZERIAN         = 94080,
    SPELL_DRAGON_TRANSFORM        = 94094,
    SPELL_TELEPORT_TO_TROOPERS    = 94096,
    SPELL_WARD                    = 89942,
    SPELL_SHROUD                  = 90139,
    SPELL_OBELISK_EXPLOSION       = 94134,
    SPELL_SECOND_IMAGE            = 94141,
    SPELL_SECOND_RUN_TARGET       = 94143,
    SPELL_FLYING_MYZERIAN         = 94153,
    SPELL_EXPLOSION               = 94174,
    SPELL_ON_FIRE                 = 36301,
    DISPLAY_BLACK_DRAGON          = 12869
};

bool Finished(Player const* player, uint32 quest)
{
    QuestStatus status = player->GetQuestStatus(quest);
    return status == QUEST_STATUS_COMPLETE || status == QUEST_STATUS_REWARDED;
}

bool SecurityAlert(Player const* player)
{
    return Finished(player, QUEST_REDUCED_PRODUCTIVITY) && Finished(player, QUEST_MISSING_PIECES) &&
        (player->IsActiveQuest(QUEST_REDUCED_PRODUCTIVITY) || player->IsActiveQuest(QUEST_MISSING_PIECES));
}

class player_uldum_obelisk_of_the_moon : public PlayerScript
{
public:
    player_uldum_obelisk_of_the_moon() : PlayerScript("player_uldum_obelisk_of_the_moon") { }

    void OnPlayerQuestStatusChange(Player* player, uint32 questId) override
    {
        if (questId != QUEST_REDUCED_PRODUCTIVITY && questId != QUEST_MISSING_PIECES && questId != QUEST_SHROUD_OF_THE_MAKERS)
            return;
        // Terrain swaps apply to the entire map. Abandoning in Tanaris
        // must also restore the intact camp before the player returns.
        if (!player->IsInWorld())
            return;

        // One of the assignments may already have been handed in. Start
        // the alert on completion of the other, never on its reward.
        QuestStatus status = player->GetQuestStatus(questId);
        if (questId == QUEST_SHROUD_OF_THE_MAKERS && status != QUEST_STATUS_INCOMPLETE)
            player->RemoveAurasDueToSpell(SPELL_SHROUD);

        if (status == QUEST_STATUS_COMPLETE && player->GetZoneId() == 5034 && player->IsAlive() && !player->GetVehicle())
        {
            if (questId == QUEST_SHROUD_OF_THE_MAKERS && !player->HasAura(SPELL_OBELISK_EXPLOSION))
                player->CastSpell(player, SPELL_OBELISK_EXPLOSION, true);
            else if (SecurityAlert(player) && !player->HasAura(SPELL_SECURITY_ALERT))
                player->CastSpell(player, SPELL_SECURITY_ALERT, true);
        }

        PhasingHandler::OnConditionChange(player);
    }
};

// The camera and its cast travel independently of the living workers.
// This also lets two players finish the objectives in different orders.
struct npc_uldum_moon_camera : SceneCameraAI
{
    npc_uldum_moon_camera(Creature* creature) : SceneCameraAI(creature,
        creature->GetEntry() == NPC_EXPLOSION_CAMERA ? QUEST_SHROUD_OF_THE_MAKERS : QUEST_REDUCED_PRODUCTIVITY,
        creature->GetEntry() == NPC_EXPLOSION_CAMERA ? SPELL_OBELISK_EXPLOSION : SPELL_SECURITY_ALERT, ReturnToHarrison) { }

    bool CanStart(Player const* player) const override
    {
        if (me->GetEntry() == NPC_EXPLOSION_CAMERA)
            return player->GetQuestStatus(QUEST_SHROUD_OF_THE_MAKERS) == QUEST_STATUS_COMPLETE;
        return SecurityAlert(player);
    }

    void Board(Player* player) override
    {
        // Seat two tracks the moving actors. The other seats provide
        // close-ups and a fixed view of the troopers from the north.
        player->EnterVehicle(me, 1);
    }

    static void ReturnToHarrison(Player* player)
    {
        PhasingHandler::OnConditionChange(player);
        player->NearTeleportTo(-8340.f, 764.5f, 152.7f, 1.95f);
    }

    void Track(Creature* actor)
    {
        if (actor)
        {
            me->CastStop();
            me->SetFacingToObject(actor, false);
            me->CastSpell(actor, SPELL_TRACK_TARGET, true);
        }
    }

    void Start(Player* player) override
    {
        me->CastSpell(me, SPELL_TELEPORT_CAMERA, true);
        bool explosion = me->GetEntry() == NPC_EXPLOSION_CAMERA;
        if (Creature* copy = SpawnAtSpell(explosion ? SPELL_SECOND_IMAGE : SPELL_SUMMON_IMAGE))
        {
            player->CastSpell(copy, SPELL_MIRROR_IMAGE, true);
            copy->SetDisplayId(player->GetNativeDisplayId());
            if (Creature* target = SpawnAtSpell(explosion ? SPELL_SECOND_RUN_TARGET : SPELL_SUMMON_RUN_TARGET))
                copy->GetMotionMaster()->MovePoint(0, target->GetPosition(), true, 7.f);
        }

        At(300ms, [this, explosion](Player*) { Track(Actor(explosion ? NPC_EXPLOSION_IMAGE : NPC_IMAGE)); });
        if (explosion)
            ShowExplosion();
        else
            ShowAlert();
    }

    void ShowExplosion()
    {
        At(5s, [this](Player*)
        {
            me->CastStop();
            // Keep the tower out of the line of sight while tracking the
            // flight around its southern face.
            me->NearTeleportTo(-9032.f, -134.f, 196.f, 1.41f);
        });
        // Crossing a grid defers the vehicle relocation until the end
        // of the map update. Start the spline from its new position.
        At(5300ms, [this](Player*)
        {
            Position const view[] =
            {
                { -9078.f, -81.f, 193.f }, { -9106.f, -12.f, 191.f },
                { -9096.f, 55.f, 187.f }, { -9056.f, 102.f, 181.f }
            };
            me->GetMotionMaster()->MoveSmoothPath(0, view, std::size(view), false, true, 16.f);
            if (Creature* dragon = SpawnAtSpell(SPELL_FLYING_MYZERIAN))
            {
                dragon->SetCanFly(true);
                dragon->SetDisableGravity(true);
                Position const flight[] =
                {
                    { -9040.f, -42.f, 177.f }, { -9053.f, 9.f, 171.f }, { -9031.f, 56.f, 165.f },
                    { -9002.f, 73.f, 160.f }, { -8974.f, 74.f, 154.f }
                };
                dragon->GetMotionMaster()->MoveSmoothPath(0, flight, std::size(flight), false, true, 12.f);
            }
        });
        At(6s, [this](Player*) { Track(Actor(NPC_MYZERIAN)); });

        // Use the individual explosion locations recorded for the scene.
        static constexpr uint32 Explosions[] = { 94178, 94179, 94156, 94180, 94172, 94175, 94176, 94177, 94173 };
        Milliseconds delay = 14s;
        for (uint32 spell : Explosions)
        {
            At(delay, [this, spell](Player*)
            {
                if (Creature* blast = SpawnAtSpell(spell))
                    blast->CastSpell(blast, SPELL_EXPLOSION, true);
            });
            delay += 600ms;
        }
        At(19s, [this](Player*)
        {
            if (Creature* dragon = Actor(NPC_MYZERIAN))
            {
                dragon->CastSpell(dragon, SPELL_ON_FIRE, true);
                dragon->GetMotionMaster()->MovePoint(0, -8972.f, 79.f, 141.05f, false, 19.f);
            }
        });
        At(21500ms, [this](Player*)
        {
            if (Creature* dragon = Actor(NPC_MYZERIAN))
            {
                dragon->CastSpell(dragon, SPELL_EXPLOSION, true);
                dragon->CastSpell(dragon, SPELL_PERMANENT_FEIGN_DEATH, true);
            }
        });
        At(25s, [](Player* player) { player->CastSpell(player, SPELL_FADE_TO_BLACK, true); });
        EndAt(27s);
    }

    void ShowAlert()
    {
        At(5s, [this](Player*)
        {
            me->CastStop();
            Position const road[] =
            {
                { -8807.f, -42.f, 170.f }, { -8832.f, -10.f, 161.f }, { -8852.f, 6.f, 148.f }
            };
            me->GetMotionMaster()->MoveSmoothPath(0, road, std::size(road), false, true, 14.f);
            PrepareAlert();
        });

        At(11s, [this](Player* player)
        {
            player->ChangeSeat(2);
            if (Creature* overseer = Actor(NPC_OVERSEER))
            {
                Track(overseer);
                overseer->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);
            }
        });
        At(13s, [this](Player* player) { Speak(NPC_OVERSEER, 0, player); });
        At(16s, [this](Player* player)
        {
            player->ChangeSeat(3);
            SendTroopers();
        });
        At(22s, [this](Player* player)
        {
            player->ChangeSeat(1);
            me->CastStop();
            me->GetMotionMaster()->MovePoint(0, -8992.f, 84.f, 147.f, false, 15.f);
            SpawnAtSpell(SPELL_SUMMON_MYZERIAN);
        });
        At(27500ms, [this](Player* player)
        {
            player->ChangeSeat(0);
            if (Creature* dragon = Actor(NPC_MYZERIAN_VISAGE))
            {
                Track(dragon);
                dragon->CastSpell(dragon, SPELL_DRAGON_TRANSFORM, true);
            }
        });
        At(29500ms, [this](Player* player)
        {
            player->ChangeSeat(1);
            if (Creature* dragon = Actor(NPC_MYZERIAN_VISAGE))
            {
                dragon->SetDisplayId(DISPLAY_BLACK_DRAGON);
                dragon->SetCanFly(true);
                dragon->SetDisableGravity(true);
                Position const flight[] =
                {
                    { -9025.f, 71.f, 158.f }, { -9006.f, 98.f, 174.f }, { -8955.f, 104.f, 180.f }
                };
                dragon->GetMotionMaster()->MoveSmoothPath(0, flight, std::size(flight), false, true, 14.f);
            }
        });
        At(36s, [](Player* player) { player->CastSpell(player, SPELL_FADE_TO_BLACK, true); });
        EndAt(38s);
    }

    void PrepareAlert()
    {
        static Position const fallen[] =
        {
            { -8848.f, 18.f, 141.05f, 1.4f }, { -8840.f, 14.f, 141.05f, 0.3f },
            { -8851.f, 12.f, 141.05f, 5.1f }, { -8855.f, 21.f, 141.05f, 3.4f },
            { -8845.f, 9.f, 141.05f, 2.8f }, { -8838.f, 26.f, 141.05f, 0.9f }
        };
        for (Position const& pos : fallen)
            if (Creature* worker = Spawn(NPC_EXCAVATOR, pos))
                worker->CastSpell(worker, SPELL_PERMANENT_FEIGN_DEATH, true);

        if (Creature* overseer = SpawnAtSpell(SPELL_SUMMON_OVERSEER))
        {
            overseer->SetWalk(true);
            overseer->GetMotionMaster()->MovePoint(0, -8849.f, 16.f, 141.05f, true, 2.f);
        }
    }

    void SendTroopers()
    {
        me->CastStop();
        me->CastSpell(me, SPELL_TELEPORT_TO_TROOPERS, true);
        if (Creature* leader = SpawnAtSpell(SPELL_SUMMON_TROOPER))
        {
            Position origin = leader->GetPosition();
            Track(leader);
            for (int i = 0; i < 8; ++i)
            {
                Position pos = origin;
                pos.m_positionX += (i % 3) * 2.5f;
                pos.m_positionY += (i / 3) * 2.5f;
                if (Creature* soldier = i ? Spawn(NPC_TROOPER, pos) : leader)
                    soldier->GetMotionMaster()->MovePoint(0, -8893.f + (i % 3) * 5.f, 110.f + (i / 3) * 5.f, 141.05f, true, 7.f);
            }
        }
    }
};

// The DB applies spawn health after the damage requirement is calculated.
// Reset that requirement to half the injured dragon's actual health or
// even a solo kill of a fresh spawn cannot earn loot.
struct npc_uldum_injured_myzerian : SmartAI
{
    npc_uldum_injured_myzerian(Creature* creature) : SmartAI(creature) { }

    void JustAppeared() override
    {
        SmartAI::JustAppeared();
        me->ResetPlayerDamageReq();
    }
};

// Only the human and the uninjured dragon have the ward. The burning
// dragon after the explosion must always be killable.
struct npc_uldum_warded_myzerian : SmartAI
{
    npc_uldum_warded_myzerian(Creature* creature) : SmartAI(creature) { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        SmartAI::DamageTaken(attacker, damage);
        if (damage >= me->GetHealth() && me->HasAura(SPELL_WARD))
            damage = me->GetHealth() - 1;
    }
};

// Creature regeneration normally stops in combat. The ward supplies both
// a flat heal per five seconds and a 10,000 percent regeneration bonus.
class spell_uldum_ward_of_the_worldbreaker : public AuraScript
{
    void CalcPeriodic(AuraEffect const* /*effect*/, bool& periodic, int32& period)
    {
        periodic = true;
        period = 5 * IN_MILLISECONDS;
    }

    void Regenerate(AuraEffect const* effect)
    {
        if (Creature* warded = GetTarget()->ToCreature())
            if (warded->IsAlive() && warded->IsInCombat())
                warded->ModifyHealth(int32(effect->GetAmount() * warded->GetTotalAuraMultiplier(SPELL_AURA_MOD_HEALTH_REGEN_PERCENT)));
    }

    void Register() override
    {
        DoEffectCalcPeriodic.Register(&spell_uldum_ward_of_the_worldbreaker::CalcPeriodic, EFFECT_0, SPELL_AURA_MOD_HEALTH_REGEN_IN_COMBAT);
        OnEffectPeriodic.Register(&spell_uldum_ward_of_the_worldbreaker::Regenerate, EFFECT_0, SPELL_AURA_MOD_HEALTH_REGEN_IN_COMBAT);
    }
};

// 90078 - Rupture Line. Fix the line in the initial direction so the
// victim can dodge during the missile's two-second warning.
class spell_uldum_myzerian_rupture_line : public SpellScript
{
    static constexpr uint32 SPELL_RUPTURE_LINE_MISSILE = 89933;

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_RUPTURE_LINE_MISSILE, 89936 });
    }

    void Rupture(SpellEffIndex /*index*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        float angle = caster->GetRelativeAngle(target);
        float length = float(GetEffectValue());
        Position end = caster->GetFirstCollisionPosition(length, angle);
        length = std::min(length, caster->GetExactDist2d(&end));
        for (float dist = 3.f; dist <= length + 0.1f; dist += 3.f)
        {
            Position spike = caster->GetNearPosition(dist, angle);
            spike.m_positionZ = caster->GetMap()->GetHeight(caster->GetPhaseShift(), spike.GetPositionX(), spike.GetPositionY(), caster->GetPositionZ() + 5.f, true, 30.f);
            if (spike.GetPositionZ() > INVALID_HEIGHT)
                caster->CastSpell(spike, SPELL_RUPTURE_LINE_MISSILE, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget.Register(&spell_uldum_myzerian_rupture_line::Rupture, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_uldum_obelisk_of_the_moon()
{
    using namespace Uldum::ObeliskOfTheMoon;
    new player_uldum_obelisk_of_the_moon();
    RegisterCreatureAI(npc_uldum_moon_camera);
    RegisterCreatureAI(npc_uldum_warded_myzerian);
    RegisterSpellScript(spell_uldum_ward_of_the_worldbreaker);
    RegisterSpellScript(spell_uldum_myzerian_rupture_line);
    RegisterCreatureAI(npc_uldum_injured_myzerian);
}
