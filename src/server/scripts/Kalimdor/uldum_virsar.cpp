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
#include "Group.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestDef.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "uldum_scene.h"

namespace Uldum::Virsar
{
enum Oasis
{
    QUEST_MEET_ME_IN_VIRSAR = 28269,
    NPC_HARRISON_DEPARTURE  = 48167,
    SPELL_SEE_HARRISON      = 94050,
    QUEST_TWO_TENTS         = 28274,
    NPC_SULLAH_DRIVER       = 48402,
    NPC_DOMESTICATED_KODO   = 50939,
    NPC_SULLAH_SIDESHOW     = 48431,
    SPELL_SUMMON_CARAVAN    = 93641,
    SPELL_RIDE_CARAVAN      = 93649,
    SPELL_ARRIVAL           = 93684,
    POINT_SIDESHOW          = 1
};

struct npc_uldum_harrison_rescue : PassiveAI
{
    npc_uldum_harrison_rescue(Creature* creature) : PassiveAI(creature) { }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_MEET_ME_IN_VIRSAR)
            return;

        player->RemoveAurasDueToSpell(SPELL_SEE_HARRISON);
        if (Creature* harrison = me->SummonCreature(NPC_HARRISON_DEPARTURE, me->GetPosition(),
            TEMPSUMMON_TIMED_DESPAWN, 9s, 0, player->GetGUID()))
        {
            harrison->SetFacingToObject(player);
            harrison->AI()->Talk(0, player);
            harrison->HandleEmoteCommand(EMOTE_ONESHOT_WAVE);
            harrison->m_Events.AddEventAtOffset([harrison]()
            {
                harrison->GetMotionMaster()->MovePoint(0, -10475.f, 984.f, 42.63f);
            }, 2s);
        }
    }
};

struct npc_uldum_sullah_oasis : PassiveAI
{
    npc_uldum_sullah_oasis(Creature* creature) : PassiveAI(creature) { }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_TWO_TENTS && !player->GetVehicle())
            player->CastSpell(player, SPELL_SUMMON_CARAVAN, true);
    }

    // Players who disconnected on the road can try again at the Oasis.
    bool GossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QUEST_TWO_TENTS) != QUEST_STATUS_INCOMPLETE || player->GetVehicle())
            return false;

        player->CastSpell(player, SPELL_SUMMON_CARAVAN, true);
        return true;
    }
};

// Follow the ridge above the riverbed, leaving room for the kodo in front
// of the harness. The departure point comes from Summon Caravan.
Position const SideshowRoad[] =
{
    { -8425.80f, 831.90f, 150.50f },
    { -8438.34f, 816.00f, 148.59f },
    { -8449.37f, 800.00f, 148.20f },
    { -8459.96f, 784.00f, 147.77f },
    { -8473.13f, 764.00f, 148.00f },
    { -8488.03f, 748.00f, 147.91f },
    { -8503.63f, 732.00f, 148.00f },
    { -8517.70f, 716.00f, 148.18f },
    { -8528.37f, 704.00f, 147.62f },
    { -8536.07f, 696.00f, 148.31f },
    { -8552.00f, 680.01f, 148.37f },
    { -8568.00f, 664.57f, 149.20f },
    { -8576.00f, 658.04f, 149.65f },
    { -8584.00f, 652.97f, 149.32f },
    { -8600.00f, 646.50f, 148.80f },
    { -8616.00f, 644.20f, 147.82f },
    { -8632.00f, 643.76f, 148.31f },
    { -8648.00f, 641.16f, 148.46f },
    { -8668.00f, 636.54f, 147.79f },
    { -8684.00f, 636.01f, 148.45f },
    { -8700.00f, 636.00f, 148.57f },
    { -8716.00f, 635.99f, 147.99f },
    { -8736.00f, 634.69f, 148.31f },
    { -8752.00f, 628.00f, 148.76f },
    { -8768.00f, 621.13f, 148.88f },
    { -8784.00f, 618.33f, 150.40f },
    { -8796.00f, 616.69f, 151.28f },
    { -8804.00f, 616.17f, 151.64f },
    { -8820.00f, 616.00f, 151.27f },
    { -8828.00f, 616.00f, 150.47f },
    { -8836.00f, 615.99f, 150.36f },
    { -8852.00f, 615.63f, 150.32f },
    { -8868.00f, 613.70f, 150.35f },
    { -8884.00f, 612.15f, 150.45f },
    { -8900.00f, 611.24f, 149.96f },
    { -8914.00f, 612.00f, 150.53f },
    { -8926.00f, 613.00f, 151.75f },
    { -8936.00f, 611.00f, 151.80f },
    { -8945.00f, 605.50f, 151.34f },
    { -8951.30f, 602.30f, 151.03f }
};

struct npc_uldum_sullah_caravan : SceneCameraAI
{
    npc_uldum_sullah_caravan(Creature* creature) : SceneCameraAI(creature, QUEST_TWO_TENTS, SPELL_RIDE_CARAVAN, Arrive) { }

    void Board(Player* player) override
    {
        me->SetDisableGravity(false);
        me->SetFacingTo(me->GetAngle(SideshowRoad[0]));
        // The ride spell both selects seat 1 and puts the passenger in phase 376.
        player->CastSpell(me, SPELL_RIDE_CARAVAN, true);
    }

    void Start(Player* player) override
    {
        PhasingHandler::InheritPhaseShift(me, player);
        if (Creature* driver = Spawn(NPC_SULLAH_DRIVER, me->GetPosition()))
            driver->EnterVehicle(me, 0);
        if (Creature* kodo = Spawn(NPC_DOMESTICATED_KODO, me->GetPosition()))
            kodo->EnterVehicle(me, 3);

        At(1s, [this](Player*)
        {
            me->GetMotionMaster()->MoveSmoothPath(POINT_SIDESHOW, SideshowRoad, std::size(SideshowRoad), false, false, 8.f);
        });

        static constexpr Milliseconds lines[] = { 3s, 10s, 16s, 23s, 33s, 43s, 51s, 59s, 67s };
        for (uint8 i = 0; i < std::size(lines); ++i)
            At(lines[i], [this, i](Player* passenger) { Speak(NPC_SULLAH_DRIVER, i, passenger); });

        EndAt(90s);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == EFFECT_MOTION_TYPE && point == POINT_SIDESHOW)
        {
            At(100ms, [](Player* player) { player->CastSpell(player, SPELL_ARRIVAL, true); });
            EndAt(2s);
        }
    }

    static void Arrive(Player* player)
    {
        if (player->GetQuestStatus(QUEST_TWO_TENTS) != QUEST_STATUS_INCOMPLETE)
            return;

        player->KilledMonsterCredit(NPC_SULLAH_SIDESHOW);
        player->NearTeleportTo(-8933.f, 610.f, 151.39f, 5.50f);
    }
};

enum Trapping
{
    QUEST_UNLIMITED_POTENTIAL = 28351,
    QUEST_CAMEL_TOW           = 28352,
    NPC_WILD_CAMEL            = 51193,
    NPC_CAVORTING_PYGMY       = 51217,
    NPC_CAMEL_CREDIT          = 51199,
    NPC_PYGMY_CREDIT          = 51188,
    ZONE_ULDUM                = 5034,
    NPC_CAPTURED_CAMEL_TWO    = 51197,
    NPC_CAPTURED_CAMEL_THREE  = 51198,
    SPELL_SHACKLE_CAMEL       = 94428,
    SPELL_CAGE                = 94365,
    SPELL_ROPE_BEAM           = 84167,
    CAMEL_HEALTH_PCT          = 35,
    PYGMY_HEALTH_PCT          = 20
};

constexpr uint32 SummonCamels[] = { 94431, 94435, 94437 };

// Keep the pygmies' existing Whirlwind and Shockwave events. The warning
// belongs to the party that tagged the target, including attacks by pets.
struct npc_uldum_trapping_target : SmartAI
{
    npc_uldum_trapping_target(Creature* creature) : SmartAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        // A normal evade would strip the cage and send the captive home.
        if (!me->HasAura(SPELL_CAGE))
            SmartAI::UpdateAI(diff);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        SmartAI::DamageTaken(attacker, damage);
        bool camel = me->GetEntry() == NPC_WILD_CAMEL;
        uint32 threshold = camel ? CAMEL_HEALTH_PCT : PYGMY_HEALTH_PCT;
        if (damage >= me->GetHealth() || me->HealthBelowPct(threshold) || !me->HealthBelowPctDamaged(threshold, damage))
            return;

        Player* tapper = me->GetLootRecipient();
        if (!tapper && attacker)
            tapper = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!tapper)
            return;

        auto warn = [this, camel](Player* player)
        {
            if (player && player->IsAtGroupRewardDistance(me) && player->GetQuestStatus(camel ? QUEST_CAMEL_TOW : QUEST_UNLIMITED_POTENTIAL) == QUEST_STATUS_INCOMPLETE)
                Talk(0, player);
        };

        if (Group* group = tapper->GetGroup())
        {
            for (GroupReference* itr = group->GetFirstMember(); itr; itr = itr->next())
                warn(itr->GetSource());
        }
        else
            warn(tapper);
    }
};

// 93753 - Sullah's Pygmy Pen
// 94428 - Shackle Camel
class spell_uldum_sullah_capture : public SpellScript
{
    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_CAGE, SummonCamels[0], SummonCamels[1], SummonCamels[2] });
    }

    SpellCastResult CanCapture(Player* player, Creature* target)
    {
        bool camel = GetSpellInfo()->Id == SPELL_SHACKLE_CAMEL;
        if (!player || !target || !target->IsAlive() || target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE) ||
            target->GetEntry() != (camel ? NPC_WILD_CAMEL : NPC_CAVORTING_PYGMY) ||
            player->GetQuestStatus(camel ? QUEST_CAMEL_TOW : QUEST_UNLIMITED_POTENTIAL) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_BAD_TARGETS;

        if (target->hasLootRecipient() && !target->isTappedBy(player))
            return SPELL_FAILED_CANT_CAST_ON_TAPPED;

        if (!target->HealthBelowPct(camel ? CAMEL_HEALTH_PCT : PYGMY_HEALTH_PCT))
            return camel ? SPELL_FAILED_CUSTOM_ERROR : SPELL_FAILED_TARGET_AURASTATE;

        return SPELL_CAST_OK;
    }

    SpellCastResult CheckCast()
    {
        Unit* unit = GetExplTargetUnit();
        SpellCastResult result = CanCapture(GetCaster()->ToPlayer(), unit ? unit->ToCreature() : nullptr);
        if (result == SPELL_FAILED_CUSTOM_ERROR)
            SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_MUST_BE_BELOW_35_HEALTH);
        return result;
    }

    void Capture(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* target = GetHitCreature();
        if (CanCapture(player, target) != SPELL_CAST_OK)
            return;

        // Credit on capture, even if a ten-minute tether expires on the way
        // to camp. One summon spell per camel lets all three follow together.
        if (target->GetEntry() == NPC_WILD_CAMEL)
        {
            uint16 index = player->GetReqKillOrCastCurrentCount(QUEST_CAMEL_TOW, NPC_CAMEL_CREDIT);
            if (index >= std::size(SummonCamels))
                return;
            player->CastSpell(target, SummonCamels[index], true);
            player->KilledMonsterCredit(NPC_CAMEL_CREDIT);
        }
        else
        {
            // Passing the pygmy as source would replace the proxy credit
            // with the live creature's entry in KilledMonsterCredit.
            player->RewardPlayerAndGroupAtEvent(NPC_PYGMY_CREDIT, player);
        }

        target->SetReactState(REACT_PASSIVE);
        target->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        target->CombatStop(true);
        target->RemoveAllAuras();
        target->StopMoving();
        target->GetMotionMaster()->Clear();
        target->GetMotionMaster()->MoveIdle();
        if (target->GetEntry() == NPC_CAVORTING_PYGMY)
        {
            target->CastSpell(target, SPELL_CAGE, true);
            target->DespawnOrUnsummon(4s);
        }
        else
            target->DespawnOrUnsummon(1ms);
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_uldum_sullah_capture::CheckCast);
        OnEffectHitTarget.Register(&spell_uldum_sullah_capture::Capture, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

struct npc_uldum_captured_camel : PassiveAI
{
    npc_uldum_captured_camel(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();
        me->setActive(true);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_NOT_SELECTABLE);
        summoner->CastSpell(me, SPELL_ROPE_BEAM, true);
        float angle = float(M_PI);
        if (me->GetEntry() == NPC_CAPTURED_CAMEL_TWO)
            angle += 0.8f;
        else if (me->GetEntry() == NPC_CAPTURED_CAMEL_THREE)
            angle -= 0.8f;
        me->GetMotionMaster()->MoveFollow(summoner, 4.f, angle);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || player->GetZoneId() != ZONE_ULDUM || !player->IsActiveQuest(QUEST_CAMEL_TOW))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!me->IsWithinDist(player, 80.f))
            me->NearTeleportTo(player->GetPosition());

        if (player->IsFlying() != me->IsFlying())
        {
            me->SetCanFly(player->IsFlying());
            me->SetDisableGravity(player->IsFlying());
        }
    }

private:
    ObjectGuid _owner;
};
}

void AddSC_uldum_virsar()
{
    using namespace Uldum::Virsar;
    RegisterCreatureAI(npc_uldum_harrison_rescue);
    RegisterCreatureAI(npc_uldum_sullah_oasis);
    RegisterCreatureAI(npc_uldum_sullah_caravan);
    RegisterCreatureAI(npc_uldum_trapping_target);
    RegisterCreatureAI(npc_uldum_captured_camel);
    RegisterSpellScript(spell_uldum_sullah_capture);
}
