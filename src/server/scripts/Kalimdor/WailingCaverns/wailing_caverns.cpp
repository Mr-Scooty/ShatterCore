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
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "wailing_caverns.h"

/*######
## npc_disciple_of_naralex
######*/

namespace WailingCaverns
{
enum Enums
{
    SAY_MAKE_PREPARATIONS         = 1,
    SAY_TEMPLE_OF_PROMISE         = 2,
    SAY_MUST_CONTINUE             = 3,
    SAY_BANISH_THE_SPIRITS        = 4,
    SAY_CAVERNS_PURIFIED          = 5,
    SAY_BEYOND_THIS_CORRIDOR      = 6,
    SAY_EMERALD_DREAM             = 7,
    EMOTE_AWAKENING_RITUAL        = 8,
    EMOTE_TROUBLED_SLEEP          = 0,
    EMOTE_WRITHE_IN_AGONY         = 1,
    EMOTE_HORRENDOUS_VISION       = 2,
    SAY_MUTANUS_THE_DEVOURER      = 9,
    SAY_I_AM_AWAKE                = 3,
    SAY_NARALEX_AWAKES            = 10,
    SAY_THANK_YOU                 = 4,
    SAY_FAREWELL                  = 5,
    SAY_ATTACKED                  = 11,

    GOSSIP_OPTION_LET_EVENT_BEGIN = 202, // Muyoh's own menu - menu 201 belongs to the sleeping Naralex, who has no script
    NPC_TEXT_NARALEX_SLEEPS_AGAIN = 698,
    NPC_TEXT_FANGLORDS_ARE_DEAD   = 699,

    SPELL_MARK_OF_THE_WILD        = 1126,
    SPELL_SERPENTINE_CLEANSING    = 6270,
    SPELL_NARALEXS_AWAKENING      = 6271,
    SPELL_FLIGHT_FORM             = 33943
};

enum Events
{
    EVENT_PURIFIED = 1,
    EVENT_BEGIN_RITUAL,
    EVENT_MOCCASINS,
    EVENT_ECTOPLASMS,
    EVENT_MUTANUS,
    EVENT_WAKE_UP,
    EVENT_THANK_YOU,
    EVENT_FAREWELL,
    EVENT_TAKE_OFF,
    EVENT_LEAVE
};

Position const RavagerPositions[] =
{
    { -82.1763f, 227.874f, -93.3233f },
    { -72.9506f, 216.645f, -93.6756f }
};

Position const ViperPositions[] =
{
    { -61.5261f, 273.676f, -92.8442f },
    { -58.4658f, 280.799f, -92.8393f },
    { -50.002f,  278.578f, -92.8442f }
};

Position const MoccasinPositions[] =
{
    { 135.943f, 199.701f, -103.529f },
    { 151.08f,  221.13f,  -103.609f },
    { 128.007f, 227.428f, -97.421f }
};

Position const EctoplasmPositions[] =
{
    { 133.413f, 207.188f, -102.469f },
    { 142.857f, 218.645f, -102.905f },
    { 105.102f, 227.211f, -102.752f },
    { 153.372f, 235.149f, -102.826f },
    { 149.524f, 251.113f, -102.558f },
    { 136.208f, 266.466f, -102.977f },
    { 126.167f, 274.759f, -102.962f }
};

// After the awakening both fly up through the chamber toward the exit passages
Position const NaralexFlightPath[] =
{
    { 117.095512f, 247.107971f, -86.0f     },
    { 90.388809f,  276.135406f, -83.389801f }
};

Position const MuyohFlightPath[] =
{
    { 117.095512f, 247.107971f, -86.0f     },
    { 144.375443f, 281.045837f, -82.477135f }
};

class npc_disciple_of_naralex : public CreatureScript
{
public:
    npc_disciple_of_naralex() : CreatureScript("npc_disciple_of_naralex") { }

    struct npc_disciple_of_naralexAI : public EscortAI
    {
        explicit npc_disciple_of_naralexAI(Creature* creature) : EscortAI(creature), instance(creature->GetInstanceScript())
        {
            me->setActive(true);
            me->SetFarVisible(true);
        }

        void JustAppeared() override
        {
            _events.Reset();
            _ritual = false;
        }

        bool CanStart()
        {
            return !me->IsEngaged() && !HasEscortState(STATE_ESCORT_ESCORTING) && !_ritual &&
                instance->GetData(DATA_FANGLORDS_DEFEATED) && instance->GetBossState(DATA_MUTANUS_THE_DEVOURER) != DONE;
        }

        bool GossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
            ClearGossipMenuFor(player);
            CloseGossipMenuFor(player);

            // Two group members can have the same menu open.
            if (action != GOSSIP_ACTION_INFO_DEF + 1 || !CanStart())
                return true;

            Start(false, true, player->GetGUID());
            SetDespawnAtFar(false);
            SetDespawnAtEnd(false);
            me->SetFaction(FACTION_ESCORTEE_N_NEUTRAL_ACTIVE);
            Talk(SAY_MAKE_PREPARATIONS);
            return true;
        }

        bool GossipHello(Player* player) override
        {
            me->CastSpell(player, SPELL_MARK_OF_THE_WILD, true);
            if (CanStart())
            {
                AddGossipItemFor(player, GOSSIP_OPTION_LET_EVENT_BEGIN, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
                SendGossipMenuFor(player, NPC_TEXT_FANGLORDS_ARE_DEAD, me->GetGUID());
            }
            else
                SendGossipMenuFor(player, NPC_TEXT_NARALEX_SLEEPS_AGAIN, me->GetGUID());
            return true;
        }

        void WaypointReached(uint32 waypointId, uint32 /*pathId*/) override
        {
            switch (waypointId)
            {
                case 4:
                    Talk(SAY_TEMPLE_OF_PROMISE);
                    SummonWave(NPC_DEVIATE_RAVAGER, RavagerPositions, 5s);
                    break;
                case 5:
                    Talk(SAY_MUST_CONTINUE);
                    break;
                case 11:
                    Talk(SAY_BANISH_THE_SPIRITS);
                    DoCastSelf(SPELL_SERPENTINE_CLEANSING);
                    SummonWave(NPC_DEVIATE_VIPER, ViperPositions, 5s);
                    _events.ScheduleEvent(EVENT_PURIFIED, 30s);
                    break;
                case 19:
                    Talk(SAY_BEYOND_THIS_CORRIDOR);
                    break;
                case 24:
                    _ritual = true;
                    me->SetReactState(REACT_PASSIVE);
                    me->SetStandState(UNIT_STAND_STATE_KNEEL);
                    Talk(SAY_EMERALD_DREAM);
                    _events.ScheduleEvent(EVENT_BEGIN_RITUAL, 4s);
                    break;
            }
        }

        void JustEngagedWith(Unit* who) override
        {
            Talk(SAY_ATTACKED, who);
        }

        template <std::size_t N>
        void SummonWave(uint32 entry, Position const (&positions)[N], Milliseconds corpseDelay)
        {
            for (Position const& pos : positions)
                if (Creature* summon = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, corpseDelay))
                    summon->AI()->AttackStart(me);
        }

        void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
        {
            if (summon->GetEntry() == NPC_MUTANUS_THE_DEVOURER && me->IsAlive())
                _events.ScheduleEvent(EVENT_WAKE_UP, 1ms);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!_ritual)
                EscortAI::UpdateAI(diff);

            _events.Update(diff);
            while (uint32 eventId = _events.ExecuteEvent())
            {
                Creature* naralex = instance->GetCreature(DATA_NARALEX);
                switch (eventId)
                {
                    case EVENT_PURIFIED:
                        Talk(SAY_CAVERNS_PURIFIED);
                        break;
                    case EVENT_BEGIN_RITUAL:
                        DoCastSelf(SPELL_NARALEXS_AWAKENING, true);
                        Talk(EMOTE_AWAKENING_RITUAL);
                        _events.ScheduleEvent(EVENT_MOCCASINS, 15s);
                        break;
                    case EVENT_MOCCASINS:
                        if (naralex)
                            naralex->AI()->Talk(EMOTE_TROUBLED_SLEEP);
                        SummonWave(NPC_DEVIATE_MOCCASIN, MoccasinPositions, 15s);
                        _events.ScheduleEvent(EVENT_ECTOPLASMS, 15s);
                        break;
                    case EVENT_ECTOPLASMS:
                        if (naralex)
                            naralex->AI()->Talk(EMOTE_WRITHE_IN_AGONY);
                        SummonWave(NPC_NIGHTMARE_ECTOPLASM, EctoplasmPositions, 15s);
                        _events.ScheduleEvent(EVENT_MUTANUS, 30s);
                        break;
                    case EVENT_MUTANUS:
                        if (Creature* mutanus = me->SummonCreature(NPC_MUTANUS_THE_DEVOURER, 150.872f, 262.905f, -103.503f, 0, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 300000))
                        {
                            if (naralex)
                                naralex->AI()->Talk(EMOTE_HORRENDOUS_VISION);
                            Talk(SAY_MUTANUS_THE_DEVOURER, mutanus);
                        }
                        else
                            _events.Repeat(5s);
                        break;
                    case EVENT_WAKE_UP:
                        me->RemoveAurasDueToSpell(SPELL_NARALEXS_AWAKENING);
                        if (naralex)
                        {
                            naralex->SetStandState(UNIT_STAND_STATE_STAND);
                            naralex->AI()->Talk(SAY_I_AM_AWAKE);
                        }
                        Talk(SAY_NARALEX_AWAKES);
                        _events.ScheduleEvent(EVENT_THANK_YOU, 3s);
                        break;
                    case EVENT_THANK_YOU:
                        if (naralex)
                            naralex->AI()->Talk(SAY_THANK_YOU);
                        _events.ScheduleEvent(EVENT_FAREWELL, 6s);
                        break;
                    case EVENT_FAREWELL:
                        if (naralex)
                        {
                            naralex->AI()->Talk(SAY_FAREWELL);
                            naralex->AddAura(SPELL_FLIGHT_FORM, naralex);
                        }
                        me->SetStandState(UNIT_STAND_STATE_STAND);
                        me->AddAura(SPELL_FLIGHT_FORM, me);
                        _events.ScheduleEvent(EVENT_TAKE_OFF, 8s);
                        break;
                    case EVENT_TAKE_OFF:
                        if (naralex)
                        {
                            naralex->SetCanFly(true);
                            naralex->SetDisableGravity(true);
                        }
                        me->SetCanFly(true);
                        me->SetDisableGravity(true);
                        _events.ScheduleEvent(EVENT_LEAVE, 1500ms);
                        break;
                    case EVENT_LEAVE:
                        if (naralex)
                        {
                            naralex->GetMotionMaster()->MoveSmoothPath(0, NaralexFlightPath, 2, false, true);
                            naralex->DespawnOrUnsummon(8s, Seconds(7 * DAY));
                        }
                        me->GetMotionMaster()->MoveSmoothPath(26, MuyohFlightPath, 2, false, true);
                        me->DespawnOrUnsummon(8s, Seconds(7 * DAY));
                        break;
                }
            }
        }

    private:
        InstanceScript* const instance;
        EventMap _events;
        bool _ritual = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetWailingCavernsAI<npc_disciple_of_naralexAI>(creature);
    }
};
}

void AddSC_wailing_caverns()
{
    using namespace WailingCaverns;
    new npc_disciple_of_naralex();
}
