/*
 * This file is part of the ShatterCore and TrinityCore Projects. See AUTHORS file for Copyright information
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

/*
 * The Lost Isles, Acts 1-2: shipwreck shore through Oomlot Village.
 * Quests 14239/14474 (arrival) through 24924.
 */

#include "ScriptMgr.h"
#include "CombatAI.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "VehicleDefines.h"
#include <array>

using namespace std::chrono_literals;

enum LostIslesAct12Quests
{
    QUEST_DONT_GO_INTO_THE_LIGHT    = 14239,
    QUEST_MINER_TROUBLES            = 14021,
    QUEST_CAPTURING_THE_UNKNOWN     = 14031,
    QUEST_BACK_TO_AGGRA             = 14303,
    QUEST_INFRARED_INFRADEAD        = 14238,
    QUEST_TO_THE_CLIFFS             = 14240,
    QUEST_PRECIOUS_CARGO            = 14242,
    QUEST_WARCHIEFS_REVENGE         = 14243,
    QUEST_UP_UP_AND_AWAY            = 14244,
    QUEST_ITS_A_TOWN_IN_A_BOX       = 14245,
    QUEST_A_GOBLIN_IN_SHARKS_CLOTHING = 24817,
    QUEST_IRRESISTIBLE_POOL_PONY    = 24864,
    QUEST_SURRENDER_OR_ELSE         = 24868
};

enum LostIslesAct12Creatures
{
    NPC_DOC_ZAPNOZZLE               = 36608,
    NPC_GOBLIN_SURVIVOR             = 34748,
    NPC_BOMB_THROWING_MONKEY        = 34699,
    NPC_MONKEY_BUSINESS_CREDIT      = 35760,
    NPC_FRIGHTENED_MINER            = 35813,
    NPC_ORE_CART                    = 35814,
    NPC_MINER_TROUBLES_CREDIT       = 35816,
    NPC_CAVE_PAINTING_1             = 37872,
    NPC_CAVE_PAINTING_2             = 37895,
    NPC_CAVE_PAINTING_3             = 37896,
    NPC_PYGMY_ALTAR                 = 37897,
    NPC_PYGMY_WITCHDOCTOR           = 35838,
    NPC_WEED_WHACKER_BUNNY          = 35903,
    NPC_ORC_SCOUT                   = 36100,
    NPC_BASTIA                      = 36585,
    NPC_GYROCHOPPA                  = 36143,
    NPC_THRALL_CLIFF                = 36145,
    NPC_CYCLONE_OF_THE_ELEMENTS     = 36178,
    NPC_SLING_ROCKET                = 36505,
    NPC_SLING_ROCKET_GALLYWIX       = 36514,
    NPC_WILD_CLUCKER                = 38111,
    NPC_CLUSTER_CLUCK_CREDIT        = 38117,
    NPC_MECHASHARK                  = 38318,
    NPC_ACE_SURRENDER               = 38455,
    NPC_ESCORT_NAGA_HATCHLING       = 38457,
    NPC_FACELESS_OF_THE_DEEP        = 38448,
    NPC_FACELESS_VOID_ZONE          = 38450,
    NPC_NAGA_HATCHLING_1            = 38412,
    NPC_NAGA_HATCHLING_2            = 44580,
    NPC_POOL_PONY_CREDIT            = 38413
};

enum LostIslesAct12Spells
{
    // Don't Go Into the Light!
    SPELL_NEAR_DEATH                = 69010, // native stun + invisibility 7 + lying-down visual
    SPELL_SUMMON_DOC_ZAPNOZZLE      = 69018, // personal-spawn summon (SummonProperties 3052, flag 0x10)

    // Monkey Business
    SPELL_NITRO_POTASSIUM_BANANAS   = 67917,
    SPELL_EXPLODING_BANANAS         = 67919,

    // Miner Troubles
    SPELL_SUMMON_ORE_CART           = 68064,
    SPELL_ORE_CART_TRANSFORM        = 68065,
    SPELL_ORE_CART_CHAIN            = 68122,
    SPELL_MINER_CLEANUP             = 68060,

    // Capturing the Unknown
    SPELL_SNAPFLASH_AI_CAST         = 68279,
    SPELL_KTC_SNAPFLASH             = 68280,
    SPELL_SNAPFLASH_CHANNEL         = 68281,
    SPELL_SNAPFLASH_EFFECT          = 68296,
    SPELL_REMOVE_SEE_INVIS_1        = 68349,
    SPELL_REMOVE_SEE_INVIS_2        = 68936,
    SPELL_REMOVE_SEE_INVIS_3        = 68943,
    SPELL_REMOVE_SEE_INVIS_4        = 68937,
    SPELL_SEE_INVIS_1               = 70661,
    SPELL_SEE_INVIS_2               = 70678,
    SPELL_SEE_INVIS_3               = 70680,
    SPELL_SEE_INVIS_4               = 70681,
    SPELL_CAPTURING_UNKNOWN_ACCEPT  = 70683,

    // Weed Whacker
    SPELL_WEED_WHACKER_DUMMY        = 68211,
    SPELL_WEED_WHACKER_VEHICLE      = 68212,
    SPELL_SUMMON_WHACKER_BUNNY      = 68216,
    SPELL_WHACKER_BUNNY_RIDE        = 68217,
    SPELL_WHACKER_BUNNY_BEAM        = 68214,
    SPELL_WHACKER_BUNNY_DESPAWN     = 68215,

    // Infrared = Infradead
    SPELL_HEAT_VISION               = 68338, // dummy aura + force-cast 68336 (summon Orc Scout)
    SPELL_SEE_QUEST_INVIS_2         = 69141, // detect invisibility type 8 (assassin invis from 68322)

    // To the Cliffs / Precious Cargo / Warchief's Revenge
    SPELL_SUMMON_BASTIA             = 68973,
    SPELL_SUMMON_GYROCHOPPA         = 68386,
    SPELL_SUMMON_CYCLONE            = 68408,
    SPELL_CYCLONE_END               = 68439,
    SPELL_CYCLONE_ABANDON           = 68438,
    SPELL_TO_THE_WILD_OVERLOOK      = 68409,
    SPELL_SUMMON_FREED_THRALL       = 69079,

    // Up, Up & Away!
    SPELL_SUMMON_SLING_ROCKET       = 68804,
    SPELL_GALLYWIX_ROCKET_COSMETIC  = 68819,
    SPELL_ROCKET_LANDING            = 68813, // force-casts 66127 (kill credit 50046 + explosion)

    // Cluster Cluck
    SPELL_REMOTE_FIREWORKS          = 71170,
    SPELL_CLUCKER_FIREWORKS         = 74177,

    // A Goblin in Shark's Clothing
    SPELL_SUMMON_MECHASHARK         = 71648,

    // Surrender or Else!
    SPELL_SUMMON_ACE                = 72058,
    SPELL_SUMMON_NAGA_HATCHLINGS    = 72073,
    SPELL_GOBLIN_BANNER             = 72077,
    SPELL_FACELESS_FREEZE_ANIM      = 72126,
    SPELL_ABSORPTION_SHIELD         = 72055,
    SPELL_FACELESS_BEAM             = 72076,
    SPELL_TENTACLE_BASE             = 71910,
    SPELL_SHADOW_CRASH              = 75903,
    SPELL_SURRENDER_KILL_CREDIT     = 72035,

    // Irresistible Pool Pony
    SPELL_POOL_PONY                 = 71914,
    SPELL_SUMMON_HATCHLING_1        = 71919,
    SPELL_SUMMON_HATCHLING_2        = 71918,
    SPELL_SUMMON_HATCHLING_3        = 83115,
    SPELL_SUMMON_HATCHLING_4        = 83116
};

enum LostIslesAct12Misc
{
    ZONE_LOST_ISLES                 = 4720
};

// -----------------------------------------------------------------------------
// Don't Go Into the Light! (14239)
// -----------------------------------------------------------------------------

// 69018 - Don't Go Into The Light!: Summon Doc Zapnozzle.
// The spell is fired from spell_area twice on a fresh landing (the 69010
// aura-apply hook and the area-update loop both autocast it) and again on
// every login while the player is still Near Death - keep a single private
// Doc per player.
class spell_lost_isles_summon_doc_zapnozzle : public SpellScriptLoader
{
public:
    spell_lost_isles_summon_doc_zapnozzle() : SpellScriptLoader("spell_lost_isles_summon_doc_zapnozzle") { }

    class spell_lost_isles_summon_doc_zapnozzle_SpellScript : public SpellScript
    {
    public:
        void HandleSummon(SpellEffIndex effIndex)
        {
            Unit* caster = GetCaster();
            if (!caster)
                return;

            std::list<Creature*> docs;
            caster->GetCreatureListWithEntryInGrid(docs, NPC_DOC_ZAPNOZZLE, 250.0f);
            for (Creature* doc : docs)
                if (doc->GetPrivateObjectOwner() == caster->GetGUID())
                {
                    PreventHitDefaultEffect(effIndex);
                    return;
                }
        }

        void Register() override
        {
            OnEffectHit.Register(&spell_lost_isles_summon_doc_zapnozzle_SpellScript::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_summon_doc_zapnozzle_SpellScript();
    }
};

// 69013 - Don't Go Into The Light!: Quest Complete (quest 14239 reward spell).
// Retail ends the resuscitation here: the script effect strips Near Death,
// which unroots the player and stands them back up.
class spell_lost_isles_dont_go_into_the_light : public SpellScriptLoader
{
public:
    spell_lost_isles_dont_go_into_the_light() : SpellScriptLoader("spell_lost_isles_dont_go_into_the_light") { }

    class spell_lost_isles_dont_go_into_the_light_SpellScript : public SpellScript
    {
    public:
        void HandleScript(SpellEffIndex /*effIndex*/)
        {
            if (Unit* target = GetHitUnit())
                target->RemoveAurasDueToSpell(SPELL_NEAR_DEATH);
        }

        void Register() override
        {
            OnEffectHitTarget.Register(&spell_lost_isles_dont_go_into_the_light_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_dont_go_into_the_light_SpellScript();
    }
};

// -----------------------------------------------------------------------------
// Frightened Miner escort (14021)
// -----------------------------------------------------------------------------

// Escort route extracted from the sniff (P3, miner Low 351277). The Pygmy
// Witchdoctor and the Smart Mining Monkeys along the way are static spawns;
// the quest credit fires when the witchdoctor dies (SAI on 35838).
Position const MinerSpawnPos = { 492.4184f, 2976.3213f, 8.040207f, 5.5267f };

struct MinerWaypoint
{
    Position Pos;
    uint32 PauseMs;     // pause after reaching the point
    int8 TextGroup;     // creature_text group to say on arrival (-1 = none)
};

MinerWaypoint const MinerRoute[] =
{
    { { 506.80f, 2976.93f, 7.14f },  0,     -1 },
    { { 516.90f, 2973.13f, 8.61f },  0,     -1 },
    { { 528.69f, 2961.12f, 6.86f },  0,     -1 },
    { { 538.82f, 2951.87f, 5.02f },  0,     -1 },
    { { 548.12f, 2943.13f, 2.30f },  3000,   1 }, // mine entrance: cave paintings line
    { { 572.20f, 2911.65f, -7.62f }, 0,     -1 },
    { { 557.69f, 2935.65f, 1.09f },  0,     -1 },
    { { 565.62f, 2936.04f, 0.30f },  0,     -1 },
    { { 572.24f, 2944.43f, -0.29f }, 0,     -1 },
    { { 579.50f, 2956.21f, -1.52f }, 0,     -1 },
    { { 587.78f, 2964.38f, -2.26f }, 18000,  3 }, // mining stop 1: accountant story
    { { 589.45f, 2939.09f, -7.32f }, 0,     -1 },
    { { 581.43f, 2923.87f, -6.39f }, 0,     -1 },
    { { 575.18f, 2905.77f, -7.21f }, 15000,  5 }, // mining stop 2: hit the jackpot
    { { 574.46f, 2890.24f, -7.65f }, 0,     -1 },
    { { 592.10f, 2876.20f, -6.64f }, 0,     -1 },
    { { 603.36f, 2865.64f, -6.54f }, 0,     -1 },
    { { 607.68f, 2857.41f, -7.00f }, 12000,  6 }, // mining stop 3: let's move on
    { { 620.28f, 2886.39f, -4.44f }, 0,     -1 },
    { { 628.28f, 2911.83f, -1.83f }, 0,     -1 },
    { { 635.80f, 2919.50f, -0.95f }, 0,     -1 },
    { { 647.74f, 2927.78f, -0.02f }, 0,     -1 },
    { { 658.50f, 2936.43f, 0.29f },  0,     -1 },
    { { 666.17f, 2947.39f, 0.12f },  10000, -1 }, // final chamber: witchdoctor fight
    { { 654.54f, 2974.84f, 1.53f },  0,     -1 },
    { { 660.71f, 2962.35f, 0.96f },  0,     -1 }  // final stop: credit + farewell (sniff 09:07:11)
};

// After the credit the miner runs back out along the tunnel and despawns
// mid-run (sniff 09:07:17-09:07:26).
Position const MinerRunOffRoute[] =
{
    { 654.05f, 2934.90f, 0.10f },
    { 632.76f, 2920.28f, -1.30f },
    { 622.06f, 2898.40f, -3.63f },
    { 613.32f, 2877.02f, -6.60f },
    { 603.03f, 2870.68f, -6.60f }
};

enum MinerEvents
{
    EVENT_MINER_START_WALK          = 1,
    EVENT_MINER_NEXT_POINT          = 2,
    EVENT_MINER_SECOND_EMOTE        = 3,
    EVENT_MINER_RUN_OFF             = 4
};

uint32 const MINER_RUNOFF_POINT_BASE = 100;

class npc_frightened_miner : public CreatureScript
{
public:
    npc_frightened_miner() : CreatureScript("npc_frightened_miner") { }

    struct npc_frightened_minerAI : public ScriptedAI
    {
        npc_frightened_minerAI(Creature* creature) : ScriptedAI(creature), _pointIndex(0), _watchdog(5000) { }

        void IsSummonedBy(Unit* summoner) override
        {
            // Summoned either by the player (quest accept) or by Foreman
            // Dampwick's gossip re-summon; the escort belongs to the nearest
            // player on the quest either way.
            Player* owner = summoner ? summoner->ToPlayer() : nullptr;
            if (!owner)
            {
                std::list<Player*> players;
                me->GetPlayerListInGrid(players, 30.0f);
                for (Player* candidate : players)
                {
                    if (candidate->GetQuestStatus(QUEST_MINER_TROUBLES) == QUEST_STATUS_INCOMPLETE)
                    {
                        owner = candidate;
                        break;
                    }
                }
            }

            if (owner)
                _ownerGUID = owner->GetGUID();

            if (sSpellMgr->GetSpellInfo(SPELL_SUMMON_ORE_CART))
                me->CastSpell(me, SPELL_SUMMON_ORE_CART, true);

            Talk(0);
            _events.ScheduleEvent(EVENT_MINER_START_WALK, 10s);
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type != POINT_MOTION_TYPE)
                return;

            // Run-off legs after the credit.
            if (pointId >= MINER_RUNOFF_POINT_BASE)
            {
                uint32 runoffIndex = pointId - MINER_RUNOFF_POINT_BASE + 1;
                if (runoffIndex >= std::size(MinerRunOffRoute))
                {
                    me->DespawnOrUnsummon(200ms);
                    return;
                }
                me->GetMotionMaster()->MovePoint(MINER_RUNOFF_POINT_BASE + runoffIndex, MinerRunOffRoute[runoffIndex]);
                return;
            }

            if (pointId != _pointIndex)
                return;

            MinerWaypoint const& point = MinerRoute[_pointIndex];
            if (point.TextGroup >= 0)
                Talk(uint8(point.TextGroup));

            ++_pointIndex;
            if (_pointIndex >= std::size(MinerRoute))
            {
                // Final stop reached (retail: credit fires here, NOT on the
                // witchdoctor's death - the witchdoctor may still be fighting).
                me->HandleEmoteCommand(EMOTE_ONESHOT_TALK_NO_SHEATHE);
                if (Player* owner = ObjectAccessor::GetPlayer(*me, _ownerGUID))
                    owner->KilledMonsterCredit(NPC_MINER_TROUBLES_CREDIT);
                Talk(4);
                _events.ScheduleEvent(EVENT_MINER_SECOND_EMOTE, 1500ms);
                _events.ScheduleEvent(EVENT_MINER_RUN_OFF, 6s);
                return;
            }

            _events.ScheduleEvent(EVENT_MINER_NEXT_POINT, Milliseconds(500 + point.PauseMs));
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_MINER_START_WALK:
                    case EVENT_MINER_NEXT_POINT:
                        if (_pointIndex < std::size(MinerRoute))
                            me->GetMotionMaster()->MovePoint(_pointIndex, MinerRoute[_pointIndex].Pos);
                        break;
                    case EVENT_MINER_SECOND_EMOTE:
                        me->HandleEmoteCommand(EMOTE_ONESHOT_TALK_NO_SHEATHE);
                        break;
                    case EVENT_MINER_RUN_OFF:
                        _runningOff = true;
                        me->CombatStop(true);
                        me->SetWalk(false);
                        me->GetMotionMaster()->MovePoint(MINER_RUNOFF_POINT_BASE, MinerRunOffRoute[0]);
                        // Failsafe if a run-off leg never completes.
                        me->DespawnOrUnsummon(25s);
                        break;
                    default:
                        break;
                }
            }

            // Combat interrupts point movement; nudge the walk back on track.
            if (_watchdog <= diff)
            {
                _watchdog = 5000;
                if (!_runningOff && !me->IsInCombat() && !me->isMoving() && _pointIndex < std::size(MinerRoute) && _events.Empty())
                    me->GetMotionMaster()->MovePoint(_pointIndex, MinerRoute[_pointIndex].Pos);
            }
            else
                _watchdog -= diff;

            if (UpdateVictim())
                DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        ObjectGuid _ownerGUID;
        uint32 _pointIndex;
        uint32 _watchdog;
        bool _runningOff = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_frightened_minerAI(creature);
    }
};

// 35814 - Miner Troubles Ore Cart: transforms, tethers to the miner (68122)
// and trundles along behind him (retail: independent follower, no vehicle).
class npc_lost_isles_ore_cart : public CreatureScript
{
public:
    npc_lost_isles_ore_cart() : CreatureScript("npc_lost_isles_ore_cart") { }

    struct npc_lost_isles_ore_cartAI : public ScriptedAI
    {
        npc_lost_isles_ore_cartAI(Creature* creature) : ScriptedAI(creature), _checkTimer(2000) { }

        void IsSummonedBy(Unit* summoner) override
        {
            if (!summoner)
                return;

            _minerGUID = summoner->GetGUID();
            me->SetReactState(REACT_PASSIVE);
            me->CastSpell(me, SPELL_ORE_CART_TRANSFORM, true);
            me->CastSpell(summoner, SPELL_ORE_CART_CHAIN, true);
            me->GetMotionMaster()->MoveFollow(summoner, 2.0f, float(M_PI));
        }

        void UpdateAI(uint32 diff) override
        {
            if (_checkTimer <= diff)
            {
                _checkTimer = 2000;
                Unit* miner = ObjectAccessor::GetUnit(*me, _minerGUID);
                if (!miner || !miner->IsAlive())
                    me->DespawnOrUnsummon(1200ms); // retail: cart destroyed ~1.2s after the miner
            }
            else
                _checkTimer -= diff;
        }

    private:
        ObjectGuid _minerGUID;
        uint32 _checkTimer;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_lost_isles_ore_cartAI(creature);
    }
};

// -----------------------------------------------------------------------------
// Infrared = Infradead (14238)
// -----------------------------------------------------------------------------

// 68338 - Infrared = Infradead: Orc Scout. The SI:7 Assassins carry 68322
// (stealth + invisibility type 8); the client's heat shimmer comes from their
// 68327 dummy, but the server-side reveal needs a type-8 detect aura on the
// player - link the native See Quest Invis 2 (69141) to the retail accept aura.
class spell_lost_isles_heat_vision : public SpellScriptLoader
{
public:
    spell_lost_isles_heat_vision() : SpellScriptLoader("spell_lost_isles_heat_vision") { }

    class spell_lost_isles_heat_vision_AuraScript : public AuraScript
    {
    public:
        void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            GetTarget()->CastSpell(GetTarget(), SPELL_SEE_QUEST_INVIS_2, true);
        }

        void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            GetTarget()->RemoveAurasDueToSpell(SPELL_SEE_QUEST_INVIS_2);
        }

        void Register() override
        {
            AfterEffectApply.Register(&spell_lost_isles_heat_vision_AuraScript::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
            AfterEffectRemove.Register(&spell_lost_isles_heat_vision_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const override
    {
        return new spell_lost_isles_heat_vision_AuraScript();
    }
};

// -----------------------------------------------------------------------------
// Weed Whacker (14236) - the player becomes the vehicle (SET_VEHICLE_ID 493).
// -----------------------------------------------------------------------------

// 68211 - Weed Whacker: chain into the mount + weapon auras.
class spell_lost_isles_weed_whacker : public SpellScriptLoader
{
public:
    spell_lost_isles_weed_whacker() : SpellScriptLoader("spell_lost_isles_weed_whacker") { }

    class spell_lost_isles_weed_whacker_SpellScript : public SpellScript
    {
    public:
        void HandleDummy(SpellEffIndex /*effIndex*/)
        {
            Unit* caster = GetCaster();
            if (!caster)
                return;

            // Vehicle aura first: the bunny boards the player, so the player
            // must already own the vehicle kit when the bunny initializes.
            if (sSpellMgr->GetSpellInfo(SPELL_WEED_WHACKER_VEHICLE))
                caster->CastSpell(caster, SPELL_WEED_WHACKER_VEHICLE, true);
            if (sSpellMgr->GetSpellInfo(SPELL_SUMMON_WHACKER_BUNNY))
                caster->CastSpell(caster, SPELL_SUMMON_WHACKER_BUNNY, true);
        }

        void Register() override
        {
            OnEffectHitTarget.Register(&spell_lost_isles_weed_whacker_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_weed_whacker_SpellScript();
    }
};

// 68212 - Weed Whacker vehicle aura: tear down the bunny when it drops.
class spell_lost_isles_weed_whacker_aura : public SpellScriptLoader
{
public:
    spell_lost_isles_weed_whacker_aura() : SpellScriptLoader("spell_lost_isles_weed_whacker_aura") { }

    class spell_lost_isles_weed_whacker_aura_AuraScript : public AuraScript
    {
    public:
        void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            Unit* target = GetTarget();
            if (!target)
                return;

            if (sSpellMgr->GetSpellInfo(SPELL_WHACKER_BUNNY_DESPAWN))
                target->CastSpell(target, SPELL_WHACKER_BUNNY_DESPAWN, true);

            std::list<Creature*> bunnies;
            target->GetCreatureListWithEntryInGrid(bunnies, NPC_WEED_WHACKER_BUNNY, 30.0f);
            for (Creature* bunny : bunnies)
                if (bunny->GetOwnerGUID() == target->GetGUID() || (bunny->ToTempSummon() && bunny->ToTempSummon()->GetSummonerGUID() == target->GetGUID()))
                    bunny->DespawnOrUnsummon();
        }

        void Register() override
        {
            AfterEffectRemove.Register(&spell_lost_isles_weed_whacker_aura_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_SET_VEHICLE_ID, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const override
    {
        return new spell_lost_isles_weed_whacker_aura_AuraScript();
    }
};

// 35903 - Weed Whacker Channel Bunny: rides the player and beams the whacker.
class npc_weed_whacker_bunny : public CreatureScript
{
public:
    npc_weed_whacker_bunny() : CreatureScript("npc_weed_whacker_bunny") { }

    struct npc_weed_whacker_bunnyAI : public ScriptedAI
    {
        npc_weed_whacker_bunnyAI(Creature* creature) : ScriptedAI(creature), _checkTimer(2000) { }

        void IsSummonedBy(Unit* summoner) override
        {
            if (!summoner)
                return;

            _ownerGUID = summoner->GetGUID();
            me->SetReactState(REACT_PASSIVE);

            // 68217's implicit master-target cannot resolve for a plain summon;
            // board the player-vehicle (68212's SET_VEHICLE_ID) directly.
            if (summoner->GetVehicleKit())
                me->EnterVehicle(summoner, 0);
            if (sSpellMgr->GetSpellInfo(SPELL_WHACKER_BUNNY_BEAM))
                me->CastSpell(summoner, SPELL_WHACKER_BUNNY_BEAM, true);
        }

        void UpdateAI(uint32 diff) override
        {
            if (_checkTimer <= diff)
            {
                _checkTimer = 2000;
                Unit* owner = ObjectAccessor::GetUnit(*me, _ownerGUID);
                if (!owner || !owner->HasAura(SPELL_WEED_WHACKER_VEHICLE))
                    me->DespawnOrUnsummon();
            }
            else
                _checkTimer -= diff;
        }

    private:
        ObjectGuid _ownerGUID;
        uint32 _checkTimer;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_weed_whacker_bunnyAI(creature);
    }
};

// -----------------------------------------------------------------------------
// Monkey Business (14019)
// -----------------------------------------------------------------------------

// 67917 - Nitro-Potassium Bananas: feed a Bomb-Throwing Monkey.
class spell_lost_isles_exploding_bananas : public SpellScriptLoader
{
public:
    spell_lost_isles_exploding_bananas() : SpellScriptLoader("spell_lost_isles_exploding_bananas") { }

    class spell_lost_isles_exploding_bananas_SpellScript : public SpellScript
    {
    public:
        SpellCastResult CheckTarget()
        {
            Unit* target = GetExplTargetUnit();
            if (!target || target->GetEntry() != NPC_BOMB_THROWING_MONKEY || !target->IsAlive()
                || target->HasAura(SPELL_EXPLODING_BANANAS))
                return SPELL_FAILED_BAD_TARGETS;
            return SPELL_CAST_OK;
        }

        void HandleScript(SpellEffIndex /*effIndex*/)
        {
            Creature* monkey = GetHitCreature();
            Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
            if (!monkey || !player)
                return;

            player->KilledMonsterCredit(NPC_MONKEY_BUSINESS_CREDIT);

            if (monkey->HasAura(SPELL_EXPLODING_BANANAS))
                return;

            monkey->SetFacingToObject(player);
            monkey->CastSpell(monkey, SPELL_EXPLODING_BANANAS, false);
            // Retail (P3 sniff): the monkey munches the banana and blows up ~4.5s later,
            // dying for real and leaving a corpse.
            monkey->m_Events.AddEventAtOffset([monkey]()
            {
                monkey->KillSelf();
            }, 4500ms);
        }

        void Register() override
        {
            OnCheckCast.Register(&spell_lost_isles_exploding_bananas_SpellScript::CheckTarget);
            OnEffectHitTarget.Register(&spell_lost_isles_exploding_bananas_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_exploding_bananas_SpellScript();
    }
};

// -----------------------------------------------------------------------------
// Capturing the Unknown (14031)
// -----------------------------------------------------------------------------

struct SnapflashTargetInfo
{
    uint32 CreatureId;
    uint32 DetectionSpell;
    uint32 RemovalSpell;
};

static constexpr std::array<SnapflashTargetInfo, 4> SnapflashTargets =
{{
    { NPC_CAVE_PAINTING_1, SPELL_SEE_INVIS_1, SPELL_REMOVE_SEE_INVIS_1 },
    { NPC_CAVE_PAINTING_2, SPELL_SEE_INVIS_2, SPELL_REMOVE_SEE_INVIS_2 },
    { NPC_CAVE_PAINTING_3, SPELL_SEE_INVIS_3, SPELL_REMOVE_SEE_INVIS_3 },
    { NPC_PYGMY_ALTAR,     SPELL_SEE_INVIS_4, SPELL_REMOVE_SEE_INVIS_4 }
}};

static SnapflashTargetInfo const* GetSnapflashTargetInfo(uint32 creatureId)
{
    for (SnapflashTargetInfo const& targetInfo : SnapflashTargets)
        if (targetInfo.CreatureId == creatureId)
            return &targetInfo;

    return nullptr;
}

static void ApplySnapflashDetection(Player* player)
{
    if (player->GetQuestStatus(QUEST_CAPTURING_THE_UNKNOWN) != QUEST_STATUS_INCOMPLETE)
        return;

    for (SnapflashTargetInfo const& targetInfo : SnapflashTargets)
        if (!player->GetReqKillOrCastCurrentCount(QUEST_CAPTURING_THE_UNKNOWN, targetInfo.CreatureId) &&
            !player->HasAura(targetInfo.DetectionSpell))
            player->CastSpell(player, targetInfo.DetectionSpell, true);
}

static void RemoveSnapflashDetection(Player* player)
{
    for (SnapflashTargetInfo const& targetInfo : SnapflashTargets)
        player->RemoveAurasDueToSpell(targetInfo.DetectionSpell);
}

// 70683 - quest accept: reveal each of the four differently-invisible markers.
class spell_lost_isles_capturing_unknown_accept : public SpellScriptLoader
{
public:
    spell_lost_isles_capturing_unknown_accept() : SpellScriptLoader("spell_lost_isles_capturing_unknown_accept") { }

    class spell_lost_isles_capturing_unknown_accept_SpellScript : public SpellScript
    {
    public:
        void HandleAfterCast()
        {
            if (Player* player = GetCaster()->ToPlayer())
                ApplySnapflashDetection(player);
        }

        void Register() override
        {
            AfterCast.Register(&spell_lost_isles_capturing_unknown_accept_SpellScript::HandleAfterCast);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_capturing_unknown_accept_SpellScript();
    }
};

// 68280 - KTC Snapflash: have the hit marker initiate the retail cast chain.
class spell_lost_isles_ktc_snapflash : public SpellScriptLoader
{
public:
    spell_lost_isles_ktc_snapflash() : SpellScriptLoader("spell_lost_isles_ktc_snapflash") { }

    class spell_lost_isles_ktc_snapflash_SpellScript : public SpellScript
    {
    public:
        void HandleDummy(SpellEffIndex /*effIndex*/)
        {
            Unit* caster = GetCaster();
            Creature* target = GetHitCreature();
            if (!caster || !target)
                return;

            target->CastSpell(caster, SPELL_SNAPFLASH_AI_CAST, false);
        }

        void Register() override
        {
            OnEffectHitTarget.Register(&spell_lost_isles_ktc_snapflash_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_ktc_snapflash_SpellScript();
    }
};

// 68279 - marker AI cast: make the player channel Snapflash back at the marker.
class spell_lost_isles_snapflash_ai_cast : public SpellScriptLoader
{
public:
    spell_lost_isles_snapflash_ai_cast() : SpellScriptLoader("spell_lost_isles_snapflash_ai_cast") { }

    class spell_lost_isles_snapflash_ai_cast_SpellScript : public SpellScript
    {
    public:
        void HandleScript(SpellEffIndex /*effIndex*/)
        {
            Creature* marker = GetCaster()->ToCreature();
            Player* player = GetHitUnit() ? GetHitUnit()->ToPlayer() : nullptr;
            if (marker && player)
                player->CastSpell(marker, SPELL_SNAPFLASH_CHANNEL, false);
        }

        void Register() override
        {
            OnEffectHitTarget.Register(&spell_lost_isles_snapflash_ai_cast_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_snapflash_ai_cast_SpellScript();
    }
};

// 68296 - periodic channel effect: credit the marker and start its reveal cleanup.
class spell_lost_isles_snapflash_effect : public SpellScriptLoader
{
public:
    spell_lost_isles_snapflash_effect() : SpellScriptLoader("spell_lost_isles_snapflash_effect") { }

    class spell_lost_isles_snapflash_effect_SpellScript : public SpellScript
    {
    public:
        void HandleDummy(SpellEffIndex /*effIndex*/)
        {
            Player* player = GetCaster()->ToPlayer();
            Creature* target = GetHitCreature();
            if (!player || !target)
                return;

            SnapflashTargetInfo const* targetInfo = GetSnapflashTargetInfo(target->GetEntry());
            if (!targetInfo || player->GetQuestStatus(QUEST_CAPTURING_THE_UNKNOWN) != QUEST_STATUS_INCOMPLETE ||
                player->GetReqKillOrCastCurrentCount(QUEST_CAPTURING_THE_UNKNOWN, targetInfo->CreatureId))
                return;

            player->KilledMonsterCredit(targetInfo->CreatureId);
            target->CastSpell(player, targetInfo->RemovalSpell, false);
        }

        void Register() override
        {
            OnEffectHitTarget.Register(&spell_lost_isles_snapflash_effect_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_snapflash_effect_SpellScript();
    }
};

// 68349/68936/68943/68937 - after the short retail cleanup aura expires,
// stop detecting the corresponding marker so it disappears for that player.
class spell_lost_isles_snapflash_remove_detection : public SpellScriptLoader
{
public:
    spell_lost_isles_snapflash_remove_detection() : SpellScriptLoader("spell_lost_isles_snapflash_remove_detection") { }

    class spell_lost_isles_snapflash_remove_detection_AuraScript : public AuraScript
    {
    public:
        void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            for (SnapflashTargetInfo const& targetInfo : SnapflashTargets)
                if (targetInfo.RemovalSpell == GetId())
                {
                    GetTarget()->RemoveAurasDueToSpell(targetInfo.DetectionSpell);
                    break;
                }
        }

        void Register() override
        {
            AfterEffectRemove.Register(&spell_lost_isles_snapflash_remove_detection_AuraScript::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const override
    {
        return new spell_lost_isles_snapflash_remove_detection_AuraScript();
    }
};

// -----------------------------------------------------------------------------
// Vehicles: Bastia (14240 / 25100), Gyrochoppa (14242), Cyclone (14243),
// Sling Rocket (14244)
// -----------------------------------------------------------------------------

class npc_lost_isles_bastia : public CreatureScript
{
public:
    npc_lost_isles_bastia() : CreatureScript("npc_lost_isles_bastia") { }

    struct npc_lost_isles_bastiaAI : public VehicleAI
    {
        npc_lost_isles_bastiaAI(Creature* creature) : VehicleAI(creature) { }

        void PassengerBoarded(Unit* passenger, int8 seatId, bool apply) override
        {
            if (seatId != 0 || !passenger->IsPlayer())
                return;

            if (!apply && me->IsSummon())
                me->DespawnOrUnsummon(2000);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_lost_isles_bastiaAI(creature);
    }
};

// Flight spline from the sniff (P3, mover Low 352417): the ride ends at the
// overlook by Thrall's boat where the player is ejected.
Position const GyrochoppaPath[] =
{
    { 846.74f, 3335.54f, 10.14f },
    { 755.89f, 3374.22f, 14.39f },
    { 780.33f, 3449.16f, 14.39f },
    { 1071.62f, 3589.42f, 26.22f },
    { 1098.78f, 3729.42f, 93.03f },
    { 971.51f, 3802.34f, 14.36f }
};

enum GyrochoppaEvents
{
    EVENT_GYROCHOPPA_TAKEOFF        = 1
};

class npc_lost_isles_gyrochoppa : public CreatureScript
{
public:
    npc_lost_isles_gyrochoppa() : CreatureScript("npc_lost_isles_gyrochoppa") { }

    struct npc_lost_isles_gyrochoppaAI : public VehicleAI
    {
        npc_lost_isles_gyrochoppaAI(Creature* creature) : VehicleAI(creature) { }

        void PassengerBoarded(Unit* passenger, int8 seatId, bool apply) override
        {
            if (seatId != 0 || !passenger->IsPlayer())
                return;

            if (apply)
            {
                _passengerGUID = passenger->GetGUID();
                _events.ScheduleEvent(EVENT_GYROCHOPPA_TAKEOFF, 2s);
            }
            else
            {
                _events.Reset();
                if (me->IsSummon())
                    me->DespawnOrUnsummon(2000);
            }
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type != EFFECT_MOTION_TYPE && type != POINT_MOTION_TYPE)
                return;

            if (pointId != std::size(GyrochoppaPath) - 1)
                return;

            // Retail: no credit here - "Find the Precious Cargo!" whisper, the
            // player is dropped into the water and the credit comes from
            // gossiping the caged Thrall below deck.
            if (Player* player = ObjectAccessor::GetPlayer(*me, _passengerGUID))
            {
                Talk(0, player);
                player->ExitVehicle();
            }
            me->DespawnOrUnsummon(1000);
        }

        void UpdateAI(uint32 diff) override
        {
            VehicleAI::UpdateAI(diff);
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                if (eventId == EVENT_GYROCHOPPA_TAKEOFF)
                {
                    me->SetCanFly(true);
                    me->SetDisableGravity(true);
                    me->SetSpeedRate(MOVE_FLIGHT, 6.43f); // sniff: 45 yd/s
                    me->GetMotionMaster()->MoveSmoothPath(uint32(std::size(GyrochoppaPath) - 1), GyrochoppaPath, std::size(GyrochoppaPath), false, true);
                }
            }
        }

    private:
        EventMap _events;
        ObjectGuid _passengerGUID;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_lost_isles_gyrochoppaAI(creature);
    }
};

// Warchief's Revenge (14243): the ride is fully server-driven (P3 sniff) - lift
// off the Vengeance Wake, loop a 22-point circuit over both ships while the
// player fires Lightning Strike (68445), then auto-fly to the Wild Overlook
// once the 50th sailor falls.
Position const CycloneLiftOffPath[] =
{
    { 984.95f, 3826.14f, 10.03f },
    { 995.30f, 3830.47f, 11.08f },
    { 1005.22f, 3832.42f, 14.53f }
};

Position const CycloneCircuitPath[] =
{
    { 1042.18f, 3857.24f, 23.60f }, { 1071.38f, 3852.88f, 21.19f },
    { 1097.26f, 3826.48f, 18.91f }, { 1097.90f, 3780.77f, 20.30f },
    { 1062.80f, 3755.34f, 22.85f }, { 1033.11f, 3773.80f, 23.60f },
    { 1021.79f, 3827.31f, 20.99f }, { 1004.84f, 3861.21f, 19.96f },
    { 962.51f, 3859.35f, 20.30f },  { 937.91f, 3841.93f, 19.27f },
    { 903.89f, 3827.22f, 19.57f },  { 867.18f, 3849.85f, 21.32f },
    { 866.32f, 3895.80f, 21.52f },  { 893.65f, 3935.71f, 20.88f },
    { 936.51f, 3944.06f, 21.13f },  { 968.71f, 3914.84f, 20.38f },
    { 952.70f, 3861.26f, 24.55f },  { 936.18f, 3820.98f, 21.94f },
    { 943.95f, 3785.92f, 22.27f },  { 975.88f, 3771.54f, 20.71f },
    { 1004.32f, 3782.39f, 21.71f }, { 1022.35f, 3831.35f, 24.63f }
};

Position const CycloneDeparturePath[] =
{
    { 956.42f, 3740.38f, 70.96f },  { 950.88f, 3662.27f, 14.80f },
    { 915.74f, 3451.17f, 2.30f },   { 907.14f, 3327.42f, 23.49f },
    { 960.32f, 3212.72f, 111.31f }, { 995.90f, 3143.98f, 145.03f },
    { 1007.96f, 3070.12f, 147.64f },{ 901.75f, 2926.98f, 147.64f },
    { 872.49f, 2765.59f, 119.89f }  // Wild Overlook
};

enum CyclonePoints
{
    POINT_CYCLONE_LIFTOFF           = 1,
    POINT_CYCLONE_CIRCUIT           = 2,
    POINT_CYCLONE_OVERLOOK          = 3
};

class npc_lost_isles_cyclone : public CreatureScript
{
public:
    npc_lost_isles_cyclone() : CreatureScript("npc_lost_isles_cyclone") { }

    struct npc_lost_isles_cycloneAI : public VehicleAI
    {
        npc_lost_isles_cycloneAI(Creature* creature) : VehicleAI(creature), _checkTimer(1000), _departing(false) { }

        void IsSummonedBy(Unit* /*summoner*/) override
        {
            me->SetReactState(REACT_PASSIVE);
            me->SetCanFly(true);
            me->SetDisableGravity(true);
        }

        void PassengerBoarded(Unit* passenger, int8 seatId, bool apply) override
        {
            if (seatId != 0 || !passenger->IsPlayer())
                return;

            if (apply)
            {
                _passengerGUID = passenger->GetGUID();
                me->SetSpeedRate(MOVE_FLIGHT, 1.63f); // sniff: 11.4 yd/s circuit
                me->GetMotionMaster()->MoveSmoothPath(POINT_CYCLONE_LIFTOFF, CycloneLiftOffPath, std::size(CycloneLiftOffPath), false, true);
            }
            else if (!_departing && me->IsSummon())
                me->DespawnOrUnsummon(2000);
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type != EFFECT_MOTION_TYPE && type != POINT_MOTION_TYPE)
                return;

            switch (pointId)
            {
                case POINT_CYCLONE_LIFTOFF:
                    me->GetMotionMaster()->MoveSmoothPath(POINT_CYCLONE_CIRCUIT, CycloneCircuitPath, std::size(CycloneCircuitPath), false, true);
                    break;
                case POINT_CYCLONE_CIRCUIT:
                    // Loop the circuit until the player finishes the objective.
                    if (!_departing)
                        me->GetMotionMaster()->MoveSmoothPath(POINT_CYCLONE_CIRCUIT, CycloneCircuitPath, std::size(CycloneCircuitPath), false, true);
                    break;
                case POINT_CYCLONE_OVERLOOK:
                    if (Player* player = ObjectAccessor::GetPlayer(*me, _passengerGUID))
                        player->ExitVehicle();
                    me->DespawnOrUnsummon(1000);
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            VehicleAI::UpdateAI(diff);

            if (_checkTimer <= diff)
            {
                _checkTimer = 1000;
                if (!_departing)
                {
                    Player* player = ObjectAccessor::GetPlayer(*me, _passengerGUID);
                    if (player && player->GetVehicle() && player->GetVehicle()->GetBase() == me
                        && player->GetQuestStatus(QUEST_WARCHIEFS_REVENGE) == QUEST_STATUS_COMPLETE)
                    {
                        _departing = true;
                        player->CastSpell(me, SPELL_CYCLONE_END, true);
                        player->CastSpell(player, SPELL_TO_THE_WILD_OVERLOOK, true);
                        player->TextEmote("Heading to the Wild Overlook.", player, true);
                        me->SetSpeedRate(MOVE_FLIGHT, 4.65f); // sniff: 32.6 yd/s
                        me->GetMotionMaster()->MoveSmoothPath(POINT_CYCLONE_OVERLOOK, CycloneDeparturePath, std::size(CycloneDeparturePath), false, true);
                    }
                }
            }
            else
                _checkTimer -= diff;
        }

    private:
        ObjectGuid _passengerGUID;
        uint32 _checkTimer;
        bool _departing;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_lost_isles_cycloneAI(creature);
    }
};

// 36622 - Freed Thrall: sprints out of the hold when Meet Me Up Top is
// accepted (private per-player runner, sniff path).
Position const FreedThrallPath[] =
{
    { 995.57f, 3856.96f, 3.39f },
    { 993.15f, 3852.02f, 3.31f },
    { 990.72f, 3847.07f, 3.23f },
    { 983.96f, 3841.88f, 3.23f },
    { 972.67f, 3817.29f, 3.23f },
    { 974.84f, 3812.63f, 3.23f },
    { 980.87f, 3811.54f, 3.23f },
    { 983.33f, 3817.62f, 8.58f }
};

class npc_lost_isles_freed_thrall : public CreatureScript
{
public:
    npc_lost_isles_freed_thrall() : CreatureScript("npc_lost_isles_freed_thrall") { }

    struct npc_lost_isles_freed_thrallAI : public ScriptedAI
    {
        npc_lost_isles_freed_thrallAI(Creature* creature) : ScriptedAI(creature) { }

        void IsSummonedBy(Unit* summoner) override
        {
            me->SetReactState(REACT_PASSIVE);
            if (summoner && summoner->IsPlayer())
                Talk(0, summoner);
            me->SetWalk(false);
            me->GetMotionMaster()->MoveSmoothPath(1, FreedThrallPath, std::size(FreedThrallPath), false, false);
            me->DespawnOrUnsummon(6s);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_lost_isles_freed_thrallAI(creature);
    }
};

// Launch spline from the sniff (P3, mover Low 352655).
Position const SlingRocketPath[] =
{
    { 878.42f, 2740.18f, 130.86f },
    { 882.46f, 2726.06f, 146.09f },
    { 890.91f, 2697.69f, 164.53f },
    { 916.37f, 2591.61f, 207.50f },
    { 928.46f, 2538.97f, 196.31f },
    { 932.94f, 2506.70f, 167.42f },
    { 941.32f, 2463.62f, 111.22f },
    { 945.63f, 2440.61f, 69.72f },
    { 945.26f, 2396.82f, 4.59f }
};

enum SlingRocketEvents
{
    EVENT_ROCKET_LAUNCH             = 1
};

class npc_lost_isles_sling_rocket : public CreatureScript
{
public:
    npc_lost_isles_sling_rocket() : CreatureScript("npc_lost_isles_sling_rocket") { }

    struct npc_lost_isles_sling_rocketAI : public VehicleAI
    {
        npc_lost_isles_sling_rocketAI(Creature* creature) : VehicleAI(creature) { }

        void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
        {
            if (!passenger->IsPlayer())
                return;

            if (apply)
            {
                _passengerGUID = passenger->GetGUID();
                _events.ScheduleEvent(EVENT_ROCKET_LAUNCH, 1500ms);
            }
            else
            {
                _events.Reset();
                if (me->IsSummon())
                    me->DespawnOrUnsummon(2000);
            }
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type != EFFECT_MOTION_TYPE && type != POINT_MOTION_TYPE)
                return;

            if (pointId != std::size(SlingRocketPath) - 1)
                return;

            // 68813 force-casts 66127: kill credit 50046 + the crash explosion.
            if (Player* player = ObjectAccessor::GetPlayer(*me, _passengerGUID))
            {
                if (sSpellMgr->GetSpellInfo(SPELL_ROCKET_LANDING))
                    me->CastSpell(player, SPELL_ROCKET_LANDING, true);
                else
                    player->KilledMonsterCredit(50046);
                player->ExitVehicle();
            }
            me->DespawnOrUnsummon(2000);
        }

        void UpdateAI(uint32 diff) override
        {
            VehicleAI::UpdateAI(diff);
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                if (eventId == EVENT_ROCKET_LAUNCH)
                {
                    me->SetCanFly(true);
                    me->SetDisableGravity(true);
                    me->GetMotionMaster()->MoveSmoothPath(uint32(std::size(SlingRocketPath) - 1), SlingRocketPath, std::size(SlingRocketPath), false, true);
                }
            }
        }

    private:
        EventMap _events;
        ObjectGuid _passengerGUID;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_lost_isles_sling_rocketAI(creature);
    }
};

// 196439 - Rocket Sling: launches the player toward the town site (14244).
class go_rocket_sling : public GameObjectScript
{
public:
    go_rocket_sling() : GameObjectScript("go_rocket_sling") { }

    struct go_rocket_slingAI : public GameObjectAI
    {
        go_rocket_slingAI(GameObject* go) : GameObjectAI(go) { }

        bool GossipHello(Player* player) override
        {
            if (player->GetQuestStatus(QUEST_UP_UP_AND_AWAY) != QUEST_STATUS_INCOMPLETE)
                return true;

            if (player->GetVehicle())
                return true;

            if (sSpellMgr->GetSpellInfo(SPELL_SUMMON_SLING_ROCKET))
            {
                player->CastSpell(player, SPELL_SUMMON_SLING_ROCKET, true);
                if (sSpellMgr->GetSpellInfo(SPELL_GALLYWIX_ROCKET_COSMETIC))
                    player->CastSpell(player, SPELL_GALLYWIX_ROCKET_COSMETIC, true);
            }
            else if (Creature* rocket = player->SummonCreature(NPC_SLING_ROCKET, { 878.42f, 2740.18f, 130.78f, 4.7f }, TEMPSUMMON_MANUAL_DESPAWN))
                player->EnterVehicle(rocket, 0);

            return true;
        }
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return new go_rocket_slingAI(go);
    }
};

// -----------------------------------------------------------------------------
// Cluster Cluck (24671)
// -----------------------------------------------------------------------------

// 71170 - Remote Fireworks: catch a Wild Clucker.
class spell_lost_isles_remote_fireworks : public SpellScriptLoader
{
public:
    spell_lost_isles_remote_fireworks() : SpellScriptLoader("spell_lost_isles_remote_fireworks") { }

    class spell_lost_isles_remote_fireworks_SpellScript : public SpellScript
    {
    public:
        void HandleDummy(SpellEffIndex /*effIndex*/)
        {
            Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
            Creature* clucker = GetHitCreature();
            if (!player || !clucker || clucker->GetEntry() != NPC_WILD_CLUCKER)
                return;

            player->KilledMonsterCredit(NPC_CLUSTER_CLUCK_CREDIT);

            if (sSpellMgr->GetSpellInfo(SPELL_CLUCKER_FIREWORKS))
                clucker->CastSpell(clucker, SPELL_CLUCKER_FIREWORKS, true);
            // Retail (P3 sniff): the spooked clucker bolts and keeps running
            // until it leaves view; it does not vanish on the spot.
            clucker->GetMotionMaster()->MoveFleeing(player, 8000);
            clucker->DespawnOrUnsummon(8000, 60s);
        }

        void Register() override
        {
            OnEffectHitTarget.Register(&spell_lost_isles_remote_fireworks_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_remote_fireworks_SpellScript();
    }
};

// -----------------------------------------------------------------------------
// A Goblin in Shark's Clothing (24817)
// -----------------------------------------------------------------------------

Position const MechasharkSpawnPos = { 905.50f, 2432.40f, -9.53f, 4.5f };

// 71648 - Summon Mechashark X-Steam: the nearby-entry dest cannot resolve
// (nothing with the summoned entry exists); pin the destination to the water
// beside the controller dock.
class spell_lost_isles_summon_mechashark : public SpellScriptLoader
{
public:
    spell_lost_isles_summon_mechashark() : SpellScriptLoader("spell_lost_isles_summon_mechashark") { }

    class spell_lost_isles_summon_mechashark_SpellScript : public SpellScript
    {
    public:
        void SetDest(SpellDestination& dest)
        {
            dest.Relocate(MechasharkSpawnPos);
        }

        void Register() override
        {
            OnDestinationTargetSelect.Register(&spell_lost_isles_summon_mechashark_SpellScript::SetDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_summon_mechashark_SpellScript();
    }
};

// -----------------------------------------------------------------------------
// Irresistible Pool Pony (24864)
// -----------------------------------------------------------------------------

// 71919/71918/83115/83116 - rescue a Naga Hatchling (summons the follower
// natively; the clicked static hatchling is credited and removed here).
// -----------------------------------------------------------------------------
// Surrender or Else! (24868)
// -----------------------------------------------------------------------------

// Accepting the quest summons Ace and 12 leashed Naga Hatchlings (P3 sniff).
// Ace marches the hostage parade from the town gate to the spawning pool; when
// the player crosses areatrigger 5721 he demands the leader's surrender and the
// Faceless of the Deep emerges instead.
Position const AceEscortEnd = { 168.72f, 1941.92f, 5.01f };
Position const FacelessSpawnPos = { 132.346f, 1938.53f, -2.433f, 6.248f };
Position const FacelessEmergePos = { 132.346f, 1938.53f, 17.57f };
Position const FacelessShorePos = { 159.26f, 1937.90f, 4.92f };
Position const VoidZoneOffset = { 131.56f, 1938.32f, 8.62f };

// Escort waypoints (sniff spline endpoints, mover 354157; Ace runs at speed 7).
Position const AceEscortPath[] =
{
    { 662.885f, 2004.658f, 37.930f },
    { 643.658f, 1995.648f, 26.779f },
    { 610.854f, 1986.583f, 15.154f },
    { 590.583f, 1986.917f, 11.307f },
    { 564.686f, 1989.228f, 8.517f },
    { 525.144f, 2000.269f, 3.393f },
    { 502.488f, 2005.420f, 1.439f },
    { 479.962f, 1988.922f, 0.981f },
    { 457.693f, 1963.832f, -0.625f },
    { 440.606f, 1953.240f, -0.544f },
    { 417.453f, 1950.856f, 0.110f },
    { 382.292f, 1949.703f, -0.512f },
    { 349.755f, 1949.040f, -0.512f },
    { 315.863f, 1949.023f, -0.362f },
    { 281.234f, 1948.004f, 1.811f },
    { 232.854f, 1946.912f, -0.490f },
    { 200.722f, 1946.203f, 1.330f },
    { 168.722f, 1941.919f, 5.010f }
};

enum SurrenderOrElseData
{
    ACTION_ACE_DEMAND_SURRENDER     = 1,
    ACTION_ACE_FLEE                 = 2,
    POINT_ACE_ESCORT_END            = 1,
    POINT_FACELESS_EMERGE           = 1,
    POINT_FACELESS_SHORE            = 2
};

class npc_lost_isles_ace_surrender : public CreatureScript
{
public:
    npc_lost_isles_ace_surrender() : CreatureScript("npc_lost_isles_ace_surrender") { }

    struct npc_lost_isles_ace_surrenderAI : public ScriptedAI
    {
        npc_lost_isles_ace_surrenderAI(Creature* creature) : ScriptedAI(creature), _yellIndex(0), _eventStarted(false) { }

        void IsSummonedBy(Unit* summoner) override
        {
            if (summoner)
                _ownerGUID = summoner->GetGUID();

            me->SetReactState(REACT_PASSIVE);
            me->CastSpell(me, SPELL_GOBLIN_BANNER, true);

            _events.ScheduleEvent(1 /*TALK_LEASH*/, 1500ms);
            _events.ScheduleEvent(2 /*TALK_READY*/, 7200ms);
            _events.ScheduleEvent(3 /*START_WALK*/, 9s);
        }

        void DoAction(int32 action) override
        {
            if (action == ACTION_ACE_DEMAND_SURRENDER && !_eventStarted)
            {
                _eventStarted = true;
                _events.CancelEvent(4);
                if (Player* owner = ObjectAccessor::GetPlayer(*me, _ownerGUID))
                    Talk(4, owner);
                _events.ScheduleEvent(5 /*SUMMON_FACELESS*/, 1100ms);
            }
            else if (action == ACTION_ACE_FLEE)
            {
                Talk(5, ObjectAccessor::GetPlayer(*me, _ownerGUID));
                me->SetWalk(false);
                me->SetSpeedRate(MOVE_RUN, 1.5f); // sniff: flees at 10.5 yd/s
                me->GetMotionMaster()->MovePoint(100, { 262.08f, 1947.28f, -0.47f });
                me->DespawnOrUnsummon(8s);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case 1:
                    case 2:
                        Talk(uint8(eventId - 1), ObjectAccessor::GetPlayer(*me, _ownerGUID));
                        break;
                    case 3:
                        me->SetWalk(false); // sniff: Ace runs the whole parade (7.0 yd/s)
                        me->GetMotionMaster()->MoveSmoothPath(POINT_ACE_ESCORT_END, AceEscortPath, std::size(AceEscortPath), false, false);
                        _events.ScheduleEvent(4 /*WALK_YELL*/, 25s, 30s);
                        break;
                    case 4:
                        Talk(2 + (_yellIndex++ % 2));
                        _events.ScheduleEvent(4, 22s, 28s);
                        break;
                    case 5:
                        if (Player* owner = ObjectAccessor::GetPlayer(*me, _ownerGUID))
                            if (Creature* faceless = owner->SummonCreature(NPC_FACELESS_OF_THE_DEEP, FacelessSpawnPos, TEMPSUMMON_MANUAL_DESPAWN))
                                faceless->AI()->SetGUID(me->GetGUID(), 1);
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        EventMap _events;
        ObjectGuid _ownerGUID;
        uint8 _yellIndex;
        bool _eventStarted;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_lost_isles_ace_surrenderAI(creature);
    }
};

class npc_lost_isles_faceless_of_the_deep : public CreatureScript
{
public:
    npc_lost_isles_faceless_of_the_deep() : CreatureScript("npc_lost_isles_faceless_of_the_deep") { }

    struct npc_lost_isles_faceless_of_the_deepAI : public ScriptedAI
    {
        npc_lost_isles_faceless_of_the_deepAI(Creature* creature) : ScriptedAI(creature), _beamTimer(300), _spraying(true) { }

        void IsSummonedBy(Unit* summoner) override
        {
            if (summoner)
                _ownerGUID = summoner->GetGUID();

            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            me->SetDisableGravity(true);
            me->CastSpell(me, SPELL_FACELESS_FREEZE_ANIM, true);
            me->CastSpell(me, SPELL_ABSORPTION_SHIELD, true);

            _events.ScheduleEvent(1 /*EMERGE*/, 2400ms);
            _events.ScheduleEvent(2 /*ROAR*/, 10400ms);
            _events.ScheduleEvent(3 /*TAUNT_1*/, 15500ms);
            _events.ScheduleEvent(4 /*TAUNT_2*/, 22s);
            _events.ScheduleEvent(5 /*ACE_FLEES*/, 26400ms);
            _events.ScheduleEvent(6 /*DIVE*/, 30500ms);
        }

        void SetGUID(ObjectGuid const& guid, int32 id) override
        {
            if (id == 1)
                _aceGUID = guid;
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type != EFFECT_MOTION_TYPE && type != POINT_MOTION_TYPE)
                return;

            if (pointId == POINT_FACELESS_SHORE)
            {
                me->SetDisableGravity(false);
                Player* owner = ObjectAccessor::GetPlayer(*me, _ownerGUID);
                if (owner)
                {
                    me->SetFacingToObject(owner);
                    Talk(3, owner);
                }
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                me->SetReactState(REACT_AGGRESSIVE);
                if (owner)
                {
                    // The hostage hatchlings scatter as the fight begins.
                    std::list<Creature*> hatchlings;
                    me->GetCreatureListWithEntryInGrid(hatchlings, NPC_ESCORT_NAGA_HATCHLING, 150.0f);
                    for (Creature* hatchling : hatchlings)
                        if (hatchling->ToTempSummon() && hatchling->ToTempSummon()->GetSummonerGUID() == owner->GetGUID())
                            hatchling->DespawnOrUnsummon(1s);
                    AttackStart(owner);
                }
                _events.ScheduleEvent(8 /*SHADOW_CRASH*/, 10s, 14s);
            }
        }

        void JustDied(Unit* /*killer*/) override
        {
            me->CastSpell(me, SPELL_SURRENDER_KILL_CREDIT, true);
            me->DespawnOrUnsummon(7s);
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            // Water spray while hovering over the pool.
            if (_spraying)
            {
                if (_beamTimer <= diff)
                {
                    _beamTimer = 300;
                    me->CastSpell(me, SPELL_FACELESS_BEAM, true);
                }
                else
                    _beamTimer -= diff;
            }

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case 1: // emerge from the pool
                        if (Creature* voidZone = me->SummonCreature(NPC_FACELESS_VOID_ZONE, VoidZoneOffset, TEMPSUMMON_TIMED_DESPAWN, 11000))
                        {
                            voidZone->SetControlled(true, UNIT_STATE_ROOT);
                            voidZone->CastSpell(voidZone, SPELL_TENTACLE_BASE, true);
                        }
                        me->GetMotionMaster()->MoveSmoothPath(POINT_FACELESS_EMERGE, &FacelessEmergePos, 1, false, true);
                        break;
                    case 2:
                        me->RemoveAurasDueToSpell(SPELL_FACELESS_FREEZE_ANIM);
                        me->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
                        Talk(0, ObjectAccessor::GetPlayer(*me, _ownerGUID));
                        break;
                    case 3:
                        Talk(1, ObjectAccessor::GetPlayer(*me, _ownerGUID));
                        break;
                    case 4:
                        Talk(2, ObjectAccessor::GetPlayer(*me, _ownerGUID));
                        break;
                    case 5:
                        if (Creature* ace = ObjectAccessor::GetCreature(*me, _aceGUID))
                            ace->AI()->DoAction(ACTION_ACE_FLEE);
                        break;
                    case 6:
                        _spraying = false;
                        me->SetSpeedRate(MOVE_FLIGHT, 3.7f); // sniff: shore dive in ~1.2s
                        me->GetMotionMaster()->MoveSmoothPath(POINT_FACELESS_SHORE, &FacelessShorePos, 1, false, true);
                        break;
                    case 8:
                        DoCastVictim(SPELL_SHADOW_CRASH);
                        _events.ScheduleEvent(8, 10s, 14s);
                        break;
                    default:
                        break;
                }
            }

            if (UpdateVictim())
                DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        ObjectGuid _ownerGUID;
        ObjectGuid _aceGUID;
        uint32 _beamTimer;
        bool _spraying;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_lost_isles_faceless_of_the_deepAI(creature);
    }
};

class at_lost_isles_surrender_or_else : public AreaTriggerScript
{
public:
    at_lost_isles_surrender_or_else() : AreaTriggerScript("at_lost_isles_surrender_or_else") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        if (player->GetQuestStatus(QUEST_SURRENDER_OR_ELSE) != QUEST_STATUS_INCOMPLETE)
            return false;

        std::list<Creature*> aces;
        player->GetCreatureListWithEntryInGrid(aces, NPC_ACE_SURRENDER, 100.0f);
        for (Creature* ace : aces)
            if (ace->ToTempSummon() && ace->ToTempSummon()->GetSummonerGUID() == player->GetGUID())
            {
                ace->AI()->DoAction(ACTION_ACE_DEMAND_SURRENDER);
                return true;
            }

        return false;
    }
};

// 71914 - Irresistible Pool Pony: retail's serverside proximity trigger (71920)
// does not exist in the 4.3.4 client data, so the "irresistible" part is scripted:
// while the pony aura holds, nearby pool hatchlings are lured automatically
// (spellclick remains as a fallback).
static void SchedulePoolPonyLure(Player* player)
{
    player->m_Events.AddEventAtOffset([player]()
    {
        if (!player->HasAura(SPELL_POOL_PONY) || player->GetQuestStatus(QUEST_IRRESISTIBLE_POOL_PONY) != QUEST_STATUS_INCOMPLETE)
            return;

        std::list<Creature*> hatchlings;
        player->GetCreatureListWithEntryInGrid(hatchlings, NPC_NAGA_HATCHLING_1, 8.0f);
        std::list<Creature*> hatchlings2;
        player->GetCreatureListWithEntryInGrid(hatchlings2, NPC_NAGA_HATCHLING_2, 8.0f);
        hatchlings.splice(hatchlings.end(), hatchlings2);

        for (Creature* hatchling : hatchlings)
            if (hatchling->IsAlive() && !hatchling->IsSummon())
                player->CastSpell(hatchling, SPELL_SUMMON_HATCHLING_1, true);

        SchedulePoolPonyLure(player);
    }, 2500ms);
}

class spell_lost_isles_pool_pony_aura : public SpellScriptLoader
{
public:
    spell_lost_isles_pool_pony_aura() : SpellScriptLoader("spell_lost_isles_pool_pony_aura") { }

    class spell_lost_isles_pool_pony_aura_AuraScript : public AuraScript
    {
    public:
        void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            if (Player* player = GetTarget()->ToPlayer())
                SchedulePoolPonyLure(player);
        }

        void Register() override
        {
            AfterEffectApply.Register(&spell_lost_isles_pool_pony_aura_AuraScript::OnApply, EFFECT_0, SPELL_AURA_WATER_BREATHING, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const override
    {
        return new spell_lost_isles_pool_pony_aura_AuraScript();
    }
};

class spell_lost_isles_pool_pony_click : public SpellScriptLoader
{
public:
    spell_lost_isles_pool_pony_click() : SpellScriptLoader("spell_lost_isles_pool_pony_click") { }

    class spell_lost_isles_pool_pony_click_SpellScript : public SpellScript
    {
    public:
        void HandleAfterCast()
        {
            Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
            if (!player)
                return;

            player->KilledMonsterCredit(NPC_POOL_PONY_CREDIT);

            if (Unit* target = GetExplTargetUnit())
                if (Creature* hatchling = target->ToCreature())
                    if (hatchling->GetEntry() == NPC_NAGA_HATCHLING_1 || hatchling->GetEntry() == NPC_NAGA_HATCHLING_2)
                        hatchling->DespawnOrUnsummon(0, 30s);
        }

        void Register() override
        {
            AfterCast.Register(&spell_lost_isles_pool_pony_click_SpellScript::HandleAfterCast);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_lost_isles_pool_pony_click_SpellScript();
    }
};

// -----------------------------------------------------------------------------
// Shared player script: arrival auto-quest, accept-casts, phase nudges, cleanup.
// -----------------------------------------------------------------------------

class player_script_lost_isles : public PlayerScript
{
public:
    player_script_lost_isles() : PlayerScript("player_script_lost_isles") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // Detection auras normally persist, but repair remaining objectives for
        // characters whose quest predates this implementation or lost an aura.
        ApplySnapflashDetection(player);
    }

    void OnUpdateZone(Player* player, uint32 newZone, uint32 /*newArea*/) override
    {
        // Retail auto-accepts "Don't Go Into the Light!" on washing ashore.
        if (newZone != ZONE_LOST_ISLES || player->getRace() != RACE_GOBLIN)
            return;

        if (player->GetQuestStatus(QUEST_DONT_GO_INTO_THE_LIGHT) != QUEST_STATUS_NONE)
            return;

        Quest const* quest = sObjectMgr->GetQuestTemplate(QUEST_DONT_GO_INTO_THE_LIGHT);
        if (quest && player->CanTakeQuest(quest, false) && player->CanAddQuest(quest, false))
            player->AddQuestAndCheckCompletion(quest, nullptr);
    }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        QuestStatus status = player->GetQuestStatus(questId);

        switch (questId)
        {
            case QUEST_CAPTURING_THE_UNKNOWN:
                if (status == QUEST_STATUS_INCOMPLETE)
                    ApplySnapflashDetection(player);
                else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED || status == QUEST_STATUS_REWARDED)
                    RemoveSnapflashDetection(player);
                break;
            case QUEST_MINER_TROUBLES:
                if (status == QUEST_STATUS_INCOMPLETE)
                {
                    if (!FindOwnedCreature(player, NPC_FRIGHTENED_MINER))
                        // Retail summon prop 2261 carries the personal-spawn flag:
                        // every rescuer gets their own private escort.
                        player->SummonCreature(NPC_FRIGHTENED_MINER, MinerSpawnPos, TEMPSUMMON_MANUAL_DESPAWN, 0, 0, player->GetGUID());
                }
                else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED || status == QUEST_STATUS_REWARDED)
                {
                    CleanupOwnedCreatures(player, { NPC_FRIGHTENED_MINER, NPC_ORE_CART });
                    if (status == QUEST_STATUS_REWARDED && sSpellMgr->GetSpellInfo(SPELL_MINER_CLEANUP))
                        player->CastSpell(player, SPELL_MINER_CLEANUP, true);
                }
                break;
            case QUEST_BACK_TO_AGGRA:
                if (status == QUEST_STATUS_REWARDED)
                    PhasingHandler::OnConditionChange(player); // 170 -> 171
                break;
            case QUEST_INFRARED_INFRADEAD:
                if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED || status == QUEST_STATUS_REWARDED)
                {
                    player->RemoveAurasDueToSpell(SPELL_HEAT_VISION);
                    CleanupOwnedCreatures(player, { NPC_ORC_SCOUT });
                }
                break;
            case QUEST_TO_THE_CLIFFS:
                if (status == QUEST_STATUS_INCOMPLETE)
                    CastAcceptSpell(player, SPELL_SUMMON_BASTIA);
                else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED || status == QUEST_STATUS_REWARDED)
                {
                    CleanupOwnedCreatures(player, { NPC_BASTIA });
                    if (status == QUEST_STATUS_REWARDED)
                        PhasingHandler::OnConditionChange(player); // 171 -> 172
                }
                break;
            case QUEST_PRECIOUS_CARGO:
                if (status == QUEST_STATUS_INCOMPLETE)
                    CastAcceptSpell(player, SPELL_SUMMON_GYROCHOPPA);
                else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED || status == QUEST_STATUS_REWARDED)
                {
                    CleanupOwnedCreatures(player, { NPC_GYROCHOPPA });
                    if (status == QUEST_STATUS_REWARDED)
                        PhasingHandler::OnConditionChange(player); // 172 -> 179
                }
                break;
            case QUEST_WARCHIEFS_REVENGE:
                if (status == QUEST_STATUS_INCOMPLETE)
                    CastAcceptSpell(player, SPELL_SUMMON_CYCLONE);
                else if (status == QUEST_STATUS_COMPLETE)
                {
                    if (player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == NPC_CYCLONE_OF_THE_ELEMENTS)
                        player->ExitVehicle();
                    if (sSpellMgr->GetSpellInfo(SPELL_CYCLONE_END))
                        player->CastSpell(player, SPELL_CYCLONE_END, true);
                }
                else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED || status == QUEST_STATUS_REWARDED)
                {
                    if (status == QUEST_STATUS_NONE && sSpellMgr->GetSpellInfo(SPELL_CYCLONE_ABANDON))
                        player->CastSpell(player, SPELL_CYCLONE_ABANDON, true);
                    CleanupOwnedCreatures(player, { NPC_CYCLONE_OF_THE_ELEMENTS });
                }
                break;
            case QUEST_UP_UP_AND_AWAY:
                if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED || status == QUEST_STATUS_REWARDED)
                    CleanupOwnedCreatures(player, { NPC_SLING_ROCKET, NPC_SLING_ROCKET_GALLYWIX });
                break;
            case QUEST_ITS_A_TOWN_IN_A_BOX:
                // Dampwick appears when the town is deployed. Abandoning before
                // turn-in must bring back the plunger and the original giver.
                if (status == QUEST_STATUS_COMPLETE || status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED)
                    PhasingHandler::OnConditionChange(player);
                break;
            case QUEST_A_GOBLIN_IN_SHARKS_CLOTHING:
                if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED || status == QUEST_STATUS_REWARDED)
                    CleanupOwnedCreatures(player, { NPC_MECHASHARK });
                break;
            case QUEST_SURRENDER_OR_ELSE:
                if (status == QUEST_STATUS_INCOMPLETE)
                {
                    CastAcceptSpell(player, SPELL_SUMMON_ACE);
                    CastAcceptSpell(player, SPELL_SUMMON_NAGA_HATCHLINGS);
                }
                else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED || status == QUEST_STATUS_REWARDED)
                    CleanupOwnedCreatures(player, { NPC_ACE_SURRENDER, NPC_ESCORT_NAGA_HATCHLING, NPC_FACELESS_OF_THE_DEEP });
                break;
            default:
                break;
        }
    }

private:
    static void CastAcceptSpell(Player* player, uint32 spellId)
    {
        if (!sSpellMgr->GetSpellInfo(spellId))
            return;
        if (player->GetVehicle())
            return;
        player->CastSpell(player, spellId, true);
    }

    static Creature* FindOwnedCreature(Player* player, uint32 entry)
    {
        std::list<Creature*> creatures;
        player->GetCreatureListWithEntryInGrid(creatures, entry, 250.0f);
        for (Creature* creature : creatures)
        {
            if (creature->GetOwnerGUID() == player->GetGUID())
                return creature;
            if (TempSummon* summon = creature->ToTempSummon())
                if (summon->GetSummonerGUID() == player->GetGUID())
                    return creature;
        }
        return nullptr;
    }

    static void CleanupOwnedCreatures(Player* player, std::initializer_list<uint32> entries)
    {
        std::list<Creature*> creatures;
        for (uint32 entry : entries)
            player->GetCreatureListWithEntryInGrid(creatures, entry, 250.0f);

        for (Creature* creature : creatures)
        {
            bool ownedByPlayer = creature->GetOwnerGUID() == player->GetGUID();
            if (TempSummon* summon = creature->ToTempSummon())
                if (summon->GetSummonerGUID() == player->GetGUID())
                    ownedByPlayer = true;

            if (!ownedByPlayer)
                continue;

            if (player->GetVehicleBase() == creature)
                player->ExitVehicle();

            creature->DespawnOrUnsummon(500);
        }
    }
};

void AddSC_lost_isles_act12()
{
    new spell_lost_isles_summon_doc_zapnozzle();
    new spell_lost_isles_dont_go_into_the_light();
    new npc_frightened_miner();
    new npc_lost_isles_ore_cart();
    new spell_lost_isles_heat_vision();
    new spell_lost_isles_weed_whacker();
    new spell_lost_isles_weed_whacker_aura();
    new npc_weed_whacker_bunny();
    new spell_lost_isles_exploding_bananas();
    new spell_lost_isles_capturing_unknown_accept();
    new spell_lost_isles_ktc_snapflash();
    new spell_lost_isles_snapflash_ai_cast();
    new spell_lost_isles_snapflash_effect();
    new spell_lost_isles_snapflash_remove_detection();
    new npc_lost_isles_bastia();
    new npc_lost_isles_gyrochoppa();
    new npc_lost_isles_cyclone();
    new npc_lost_isles_freed_thrall();
    new npc_lost_isles_sling_rocket();
    new go_rocket_sling();
    new spell_lost_isles_remote_fireworks();
    new spell_lost_isles_summon_mechashark();
    new npc_lost_isles_ace_surrender();
    new npc_lost_isles_faceless_of_the_deep();
    new at_lost_isles_surrender_or_else();
    new spell_lost_isles_pool_pony_aura();
    new spell_lost_isles_pool_pony_click();
    new player_script_lost_isles();
}
