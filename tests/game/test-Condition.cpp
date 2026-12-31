/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "catch2/catch.hpp"
#include "ConditionMgr.h"

TEST_CASE("Map conditions require a map even for events without an invoker", "[game][conditions]")
{
    ConditionSourceInfo source(static_cast<WorldObject*>(nullptr));
    Condition condition;
    for (ConditionTypes type : { CONDITION_INSTANCE_INFO, CONDITION_MAPID })
    {
        condition.ConditionType = type;
        condition.NegativeCondition = false;
        CHECK_FALSE(condition.Meets(source));
        condition.NegativeCondition = true;
        CHECK_FALSE(condition.Meets(source));
    }
}
