// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/gui_basics.hpp>

#include "el/object.hpp"
#include "scripting/luatest.hpp"

BOOST_AUTO_TEST_SUITE (WidgetInitTests)

static void resizeWidget (const char* init)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script (std::string (R"(
        local object = require ('el.object')
        local Widget = require ('el.Widget')
        local Custom = object (Widget)
    )") + init + R"(
        function Custom:resized() resizedWidth = self.width end
        widget = object.new (Custom, 'argument')
    )");

    auto* component = element::lua::object_userdata<juce::Component> (lua["widget"]);
    BOOST_REQUIRE (component != nullptr);
    component->setSize (120, 40);
    BOOST_CHECK_EQUAL (lua["resizedWidth"].get_or (0), 120);
}

BOOST_AUTO_TEST_CASE (InitCallsBase)
{
    resizeWidget ("function Custom:init (arg) Widget.init (self) expect (arg == 'argument') end");
}

BOOST_AUTO_TEST_CASE (InitDoesNotCallBase)
{
    resizeWidget ("function Custom:init (arg) expect (arg == 'argument') end");
}

BOOST_AUTO_TEST_CASE (NoInit)
{
    resizeWidget ("");
}

BOOST_AUTO_TEST_SUITE_END()
