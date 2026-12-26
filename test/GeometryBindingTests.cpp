// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "scripting/luatest.hpp"

BOOST_AUTO_TEST_SUITE (GeometryBindingTests)

static void run (const char* code)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script (code);
}

BOOST_AUTO_TEST_CASE (RectangleCenter)
{
    run ("local c = require ('el.Rectangle').new (0, 0, 10, 5):center() expect (c.x == 5 and c.y == 2.5)");
}

BOOST_AUTO_TEST_CASE (BoundsCenter)
{
    run ("local c = require ('el.Bounds').new (0, 0, 10, 20):center() expect (c.x == 5 and c.y == 10)");
}

BOOST_AUTO_TEST_CASE (PointToInt)
{
    run ("local p = require ('el.Point').new (1.75, 2.25):toInt() expect (p.x == 1 and p.y == 2)");
}

BOOST_AUTO_TEST_SUITE_END()
