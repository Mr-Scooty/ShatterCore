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
#include "CreatureAIImpl.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedFollowerAI.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

namespace Teldrassil
{
enum Quests
{
    QUEST_RELICS_OF_WAKENING = 483,
    QUEST_MIST               = 938
};

enum Creatures
{
    NPC_ARYNIA_CLOUDSBREAK    = 3519,
    NPC_WEBWOOD_SPIDER        = 1986,
    NPC_GITHYISS              = 1994,
    NPC_GNARLPINE_TOTEM       = 49598,
    NPC_TARINDRELLA           = 49480,
    NPC_GUIDING_MIST          = 34506
};

enum Spells
{
    SPELL_SUMMON_TARINDRELLA  = 92238,
    SPELL_SUMMON_GUIDING_MIST = 65560,
    SPELL_GUIDING_MIST_VISUAL = 65558
};

// The cave entrance, some tunnels and Githyiss's chamber can report Shadowglen
// instead of Shadowthread Cave. Keep the companion through those transitions.
bool InShadowthreadCave(Player const* player)
{
    return player->GetAreaId() == 257 || (player->GetAreaId() == 188 &&
        player->GetPositionX() >= 10735.f && player->GetPositionX() <= 11000.f &&
        player->GetPositionY() >= 830.f && player->GetPositionY() <= 1005.f &&
        player->GetPositionZ() >= 1300.f && player->GetPositionZ() <= 1355.f);
}

// 92237 - Keep the original personal summon, combat spells, dialogue and
// Nature Teleport. Only replace the unconditional ten-second repeat cast.
class spell_teldrassil_summon_tarindrella : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_TARINDRELLA });
    }

    void CalcPeriodic(AuraEffect const* /*effect*/, bool& /*periodic*/, int32& period)
    {
        period = 1000;
    }

    Creature* GetCompanion(Player* player) const
    {
        if (Creature* companion = ObjectAccessor::GetCreature(*player, player->m_SummonSlot[SUMMON_SLOT_QUEST]))
            if (companion->GetEntry() == NPC_TARINDRELLA && companion->IsAlive())
                return companion;

        return nullptr;
    }

    void Tick(AuraEffect const* /*effect*/)
    {
        PreventDefaultAction();
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        Creature* companion = GetCompanion(player);
        if (!player->IsAlive() || !InShadowthreadCave(player))
        {
            if (companion)
                companion->DespawnOrUnsummon();
            return;
        }

        if (!companion)
        {
            player->CastSpell(player, SPELL_SUMMON_TARINDRELLA, true);
            if (Creature* summoned = GetCompanion(player))
                summoned->FollowTarget(player);
            return;
        }

        if (!companion->IsWithinDistInMap(player, 40.f))
        {
            companion->NearTeleportTo(*player);
            companion->FollowTarget(player);
        }

        if (!_sawTotem && player->FindNearestCreature(NPC_GNARLPINE_TOTEM, 12.f))
        {
            companion->AI()->SetData(1, 1);
            _sawTotem = true;
        }

        Unit* attacker = player->getAttackerForHelper();
        if (!attacker || (attacker->GetEntry() != NPC_WEBWOOD_SPIDER && attacker->GetEntry() != NPC_GITHYISS))
            return;

        if (!companion->GetVictim() && companion->IsValidAttackTarget(attacker))
            companion->AI()->AttackStart(attacker);

        if (!_sawSpider && attacker->GetEntry() == NPC_WEBWOOD_SPIDER)
        {
            companion->AI()->SetData(1, 2);
            _sawSpider = true;
        }

        if (!_sawGithyiss && attacker->GetEntry() == NPC_GITHYISS)
        {
            companion->AI()->SetData(1, 3);
            _sawGithyiss = true;
        }
    }

    void Remove(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            if (Creature* companion = GetCompanion(player))
                companion->DespawnOrUnsummon(3s); // Allow the quest acceptance action to teleport the player.
    }

    void Register() override
    {
        DoEffectCalcPeriodic.Register(&spell_teldrassil_summon_tarindrella::CalcPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        OnEffectPeriodic.Register(&spell_teldrassil_summon_tarindrella::Tick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove.Register(&spell_teldrassil_summon_tarindrella::Remove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }

    bool _sawTotem = false;
    bool _sawSpider = false;
    bool _sawGithyiss = false;
};

// 3568 - Mist
struct npc_teldrassil_mist : FollowerAI
{
    explicit npc_teldrassil_mist(Creature* creature) : FollowerAI(creature) { }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_MIST)
            return;

        me->SetImmuneToAll(false);
        StartFollow(player, 80, QUEST_MIST);
    }

    void UpdateFollowerAI(uint32 diff) override
    {
        if (HasFollowState(STATE_FOLLOW_POSTEVENT))
        {
            if (_farewell <= diff)
            {
                Talk(0);
                SetFollowComplete();
                me->DespawnOrUnsummon(2s);
            }
            else
                _farewell -= diff;
            return;
        }

        if (!HasFollowState(STATE_FOLLOW_INPROGRESS) || HasFollowState(STATE_FOLLOW_COMPLETE))
            return;

        if (me->GetVictim())
        {
            FollowerAI::UpdateFollowerAI(diff);
            return;
        }

        if (Creature* arynia = me->FindNearestCreature(NPC_ARYNIA_CLOUDSBREAK, 5.f))
            if (Player* player = GetLeaderForFollower())
                if (player->GetQuestStatus(QUEST_MIST) == QUEST_STATUS_INCOMPLETE && player->IsWithinDistInMap(arynia, 15.f))
                {
                    SetFollowComplete(true);
                    arynia->AI()->Talk(0, player);
                    player->GroupEventHappens(QUEST_MIST, me);
                    _farewell = 4000;
                }
    }

    uint32 _farewell = 0;
};

// Gossip 10517. The four chests, Oben's spirit and the exit are on
// different levels. Use the navigation mesh to follow the tunnels.
Position const DenDestinations[] =
{
    { 9740.5f, 1526.5f, 1280.3f },
    { 9839.2f, 1545.6f, 1258.6f },
    { 9712.7f, 1537.5f, 1255.2f },
    { 9882.0f, 1490.1f, 1278.8f },
    { 9753.0f, 1590.0f, 1300.0f },
    { 9873.5f, 1551.5f, 1328.8f }
};

Movement::PointsArray BuildGuidingMistPath(Creature const* mist, Position const& destination)
{
    // A route between floors can exceed the per-query polygon limit. Follow
    // the corners of the tunnel and resume at the last reachable polygon.
    Position from = mist->GetPosition();
    Movement::PointsArray points = { { from.GetPositionX(), from.GetPositionY(), from.GetPositionZ() } };
    for (uint8 leg = 0; leg < 4; ++leg)
    {
        PathGenerator path(mist);
        path.SetUseStraightPath(true);
        if (!path.CalculatePath(from, destination) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT | PATHFIND_SHORT)))
            break;

        Movement::PointsArray const& segment = path.GetPath();
        if (segment.size() < 2)
            break;

        // The end of one segment is also the start of the next. Splines
        // require at least 0.1 yard between consecutive points.
        for (std::size_t i = 1; i < segment.size(); ++i)
            if ((segment[i] - points.back()).length() >= 0.1f)
                points.push_back(segment[i]);

        G3D::Vector3 const& end = segment.back();
        if (destination.GetExactDist(end.x, end.y, end.z) < 2.f)
            return points;

        if (from.GetExactDist(end.x, end.y, end.z) < 1.f)
            break;

        from.Relocate(end.x, end.y, end.z);
    }

    return {};
}

// 34249 - Sentinel Huntress
struct npc_teldrassil_sentinel_huntress : ScriptedAI
{
    explicit npc_teldrassil_sentinel_huntress(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();
        me->SetPrivateObjectOwner(_owner);
        me->SetReactState(REACT_PASSIVE);
        me->FollowTarget(summoner);
        Talk(0, summoner);
    }

    bool GossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != 10517 || option >= std::size(DenDestinations) || player->GetGUID() != _owner)
            return false;

        CloseGossipMenuFor(player);
        Talk(option == 5 ? 1 : option + 3, player);
        ClearMist();
        player->CastSpell(player, SPELL_SUMMON_GUIDING_MIST, true);
        if (Creature* mist = player->FindNearestCreature(NPC_GUIDING_MIST, 20.f))
        {
            _mist = mist->GetGUID();
            mist->SetReactState(REACT_PASSIVE);
            mist->SetImmuneToAll(true);
            mist->CastSpell(mist, SPELL_GUIDING_MIST_VISUAL, true);
            Movement::PointsArray path = BuildGuidingMistPath(mist, DenDestinations[option]);
            if (path.size() > 1)
            {
                Movement::MoveSplineInit init(mist);
                init.MovebyPath(path);
                init.SetVelocity(6.f);
                init.Launch();
            }
            else
                mist->DespawnOrUnsummon(3s);
        }
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 1000;
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->IsAlive() || player->FindQuestSlot(QUEST_RELICS_OF_WAKENING) == MAX_QUEST_LOG_SIZE ||
            player->GetPositionX() < 9650.f || player->GetPositionX() > 9950.f ||
            player->GetPositionY() < 1450.f || player->GetPositionY() > 1650.f)
        {
            ClearMist();
            me->DespawnOrUnsummon();
            return;
        }

        if (!me->IsWithinDistInMap(player, 35.f))
        {
            me->NearTeleportTo(*player);
            me->FollowTarget(player);
        }
    }

    void ClearMist()
    {
        if (Creature* mist = ObjectAccessor::GetCreature(*me, _mist))
            mist->DespawnOrUnsummon();
        _mist.Clear();
    }

    ObjectGuid _owner;
    ObjectGuid _mist;
    uint32 _check = 1000;
};
}

void AddSC_teldrassil()
{
    using namespace Teldrassil;

    RegisterSpellScript(spell_teldrassil_summon_tarindrella);
    RegisterCreatureAI(npc_teldrassil_mist);
    RegisterCreatureAI(npc_teldrassil_sentinel_huntress);
}
