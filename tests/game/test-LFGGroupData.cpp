/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "catch2/catch.hpp"
#include "LFGGroupData.h"

TEST_CASE("Luck of the Draw counts players from other queues", "[game][lfg]")
{
    ObjectGuid const a(HighGuid::Player, 1u), b(HighGuid::Player, 2u), c(HighGuid::Player, 3u);
    ObjectGuid const d(HighGuid::Player, 4u), e(HighGuid::Player, 5u), replacement(HighGuid::Player, 6u);
    ObjectGuid const first(HighGuid::Group, 1u), second(HighGuid::Group, 2u), match(HighGuid::Group, 3u);
    lfg::LfgGroupData group;
    group.SetDungeon(304);
    for (ObjectGuid player : { a, b, c, d, e })
        group.AddPlayer(player);

    SECTION("The solo queue bonus caps at three stacks")
    {
        group.SetQueueOrigins({ { a, {} }, { b, {} }, { c, {} }, { d, {} }, { e, {} } }, {});
        CHECK(group.GetLuckOfTheDrawStacks(a) == 3);
        CHECK(group.GetLuckOfTheDrawStacks(e) == 3);
    }

    SECTION("A full premade gains a stack when the finder replaces a member")
    {
        group.SetQueueOrigins({ { a, first }, { b, first }, { c, first }, { d, first }, { e, first } }, {});
        CHECK(group.GetLuckOfTheDrawStacks(a) == 0);
        group.RemovePlayer(e);
        group.AddPlayer(replacement);
        group.SetQueueOrigins({ { a, match }, { b, match }, { c, match }, { d, match }, { replacement, {} } }, match);
        CHECK(group.GetLuckOfTheDrawStacks(a) == 1);
        CHECK(group.GetLuckOfTheDrawStacks(replacement) == 3);
        CHECK(group.GetLuckOfTheDrawStacks(e) == 0);
    }

    SECTION("A refill preserves the original split between a trio and a pair")
    {
        group.SetQueueOrigins({ { a, first }, { b, first }, { c, first }, { d, second }, { e, second } }, {});
        CHECK(group.GetLuckOfTheDrawStacks(a) == 2);
        CHECK(group.GetLuckOfTheDrawStacks(d) == 3);
        group.RemovePlayer(c);
        CHECK(group.GetLuckOfTheDrawStacks(d) == 2);
        group.AddPlayer(replacement);
        group.SetQueueOrigins({ { a, match }, { b, match }, { replacement, {} }, { d, match }, { e, match } }, match);
        CHECK(group.GetLuckOfTheDrawStacks(a) == 3);
        CHECK(group.GetLuckOfTheDrawStacks(d) == 3);
        group.SetDungeon(305);
        CHECK_FALSE(group.HasQueueOrigins());
    }

    SECTION("A refill and completion retain each member's heroic queue choice")
    {
        group.SetDungeon(323);
        group.SetState(lfg::LFG_STATE_DUNGEON);
        group.SetQueueOrigins({ { a, { first, 301 } }, { b, { first, 301 } }, { c, {} }, { d, second }, { e, second } }, {});
        group.RemovePlayer(e);
        CHECK_FALSE(group.GetQueueOrigin(e));
        group.AddPlayer(replacement);
        group.SetQueueOrigins({ { a, match }, { b, match }, { c, match }, { d, match }, { replacement, { {}, 301 } } }, match);

        group.SetState(lfg::LFG_STATE_FINISHED_DUNGEON);
        REQUIRE(group.GetQueueOrigin(a));
        REQUIRE(group.GetQueueOrigin(c));
        REQUIRE(group.GetQueueOrigin(replacement));
        CHECK(group.GetQueueOrigin(a)->party == first);
        CHECK(group.GetQueueOrigin(a)->randomId == 301);
        CHECK(group.GetQueueOrigin(c)->party == c);
        CHECK(group.GetQueueOrigin(c)->randomId == 0);
        CHECK(group.GetQueueOrigin(replacement)->party == replacement);
        CHECK(group.GetQueueOrigin(replacement)->randomId == 301);
        group.SetState(lfg::LFG_STATE_NONE);
        CHECK_FALSE(group.HasQueueOrigins());
    }
}
