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
#include "Player.h"
#include "ScriptedEscortAI.h"
#include "Spell.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace Ghostlands
{
/*######

## npc_ranger_lilatha
######*/

enum RangerLilatha
{
    SAY_START                           = 0,
    SAY_PROGRESS1                       = 1,
    SAY_PROGRESS2                       = 2,
    SAY_PROGRESS3                       = 3,
    SAY_END1                            = 4,
    SAY_END2                            = 5,
    SAY_CAPTAIN_ANSWER                  = 0,
    QUEST_ESCAPE_FROM_THE_CATACOMBS     = 9212,
    GO_CAGE                             = 181152,
    NPC_CAPTAIN_HELIOS                  = 16220,
    NPC_MUMMIFIED_HEADHUNTER            = 16342,
    NPC_SHADOWPINE_ORACLE               = 16343
};

class npc_ranger_lilatha : public CreatureScript
{
public:
    npc_ranger_lilatha() : CreatureScript("npc_ranger_lilatha") { }

    struct npc_ranger_lilathaAI : public EscortAI
    {
        npc_ranger_lilathaAI(Creature* creature) : EscortAI(creature) { }

        void WaypointReached(uint32 waypointId, uint32 /*pathId*/) override
        {
            Player* player = GetPlayerForEscort();
            if (!player)
                return;

            switch (waypointId)
            {
                case 0:
                    me->SetStandState(UNIT_STAND_STATE_STAND);
                    if (GameObject* cage = me->FindNearestGameObject(GO_CAGE, 10.0f))
                        cage->SetGoState(GO_STATE_ACTIVE);
                    Talk(SAY_START, player);
                    break;
                case 1:
                    if (GameObject* cage = me->FindNearestGameObject(GO_CAGE, 10.0f))
                        cage->SetGoState(GO_STATE_READY);
                    break;
                case 5:
                    Talk(SAY_PROGRESS1, player);
                    break;
                case 11:
                    Talk(SAY_PROGRESS2, player);
                    me->SetFacingTo(4.762841f);
                    break;
                case 18:
                    Talk(SAY_PROGRESS3, player);
                    if (Creature* headhunter = me->SummonCreature(NPC_MUMMIFIED_HEADHUNTER, 7627.084f, -7532.538f, 152.129f, 1.0827f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000))
                    {
                        headhunter->AI()->AttackStart(me);
                        AttackStart(headhunter);
                    }
                    if (Creature* oracle = me->SummonCreature(NPC_SHADOWPINE_ORACLE, 7620.432f, -7532.550f, 152.455f, 0.8275f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000))
                        oracle->AI()->AttackStart(player);
                    break;
                case 19:
                    SetRun(true);
                    break;
                case 25:
                    SetRun(false);
                    break;
                case 30:
                    player->GroupEventHappens(QUEST_ESCAPE_FROM_THE_CATACOMBS, me);
                    break;
                case 32:
                    me->SetFacingTo(2.978281f);
                    Talk(SAY_END1, player);
                    break;
                case 33:
                    me->SetFacingTo(5.858011f);
                    Talk(SAY_END2, player);
                    break;
                case 34:
                    // The escort path pauses for Lilatha's report at point 33.
                    if (Creature* captain = me->FindNearestCreature(NPC_CAPTAIN_HELIOS, 50.0f))
                        captain->AI()->Talk(SAY_CAPTAIN_ANSWER, player);
                    break;
            }
        }

        void Reset() override
        {
            if (GameObject* cage = me->FindNearestGameObject(GO_CAGE, 10.0f))
                cage->SetGoState(GO_STATE_READY);
        }

        void QuestAccept(Player* player, Quest const* quest) override
        {
            if (quest->GetQuestId() == QUEST_ESCAPE_FROM_THE_CATACOMBS)
            {
                me->SetFaction(FACTION_ESCORTEE_N_NEUTRAL_PASSIVE);
                Start(true, false, player->GetGUID(), quest);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ranger_lilathaAI(creature);
    }
};

// 7154 - Dark Offering. The normal cost includes 9 health per spell
// level, making it higher than a full-health Shadowpine Oracle. Charge
// the base sacrifice on a successful cast, as in AzerothCore.
class spell_ghostlands_dark_offering : public SpellScript
{
    bool Load() override
    {
        return GetCaster() && GetCaster()->GetEntry() == NPC_SHADOWPINE_ORACLE && GetSpell()->IsTriggered();
    }

    SpellCastResult CheckHealth()
    {
        return GetCaster()->GetHealth() > GetSpellInfo()->ManaCost ? SPELL_CAST_OK : SPELL_FAILED_CASTER_AURASTATE;
    }

    void PayHealth()
    {
        GetCaster()->ModifyHealth(-int32(GetSpellInfo()->ManaCost));
    }

    void Register() override
    {
        OnCheckCast.Register(&spell_ghostlands_dark_offering::CheckHealth);
        OnCast.Register(&spell_ghostlands_dark_offering::PayHealth);
    }
};
}

void AddSC_ghostlands()
{
    using namespace Ghostlands;
    new npc_ranger_lilatha();
    RegisterSpellScript(spell_ghostlands_dark_offering);
}
