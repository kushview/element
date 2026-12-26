// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/gui_basics.hpp>

#include "el/object.hpp"
#include "scripting/luatest.hpp"

BOOST_AUTO_TEST_SUITE (WidgetWheelTests)

BOOST_AUTO_TEST_CASE (WheelDetails)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script (R"(
        local object = require ('el.object')
        local Widget = require ('el.Widget')
        local Wheel  = object (Widget)

        function Wheel:init() Widget.init (self) end

        function Wheel:mouseWheelMove (ev, details)
            called  = true
            deltaX  = details.deltaX
            deltaY  = details.deltaY
            reversed, smooth, inertial = details.isReversed, details.isSmooth, details.isInertial
        end

        wheel = object.new (Wheel)
    )");

    auto* component = element::lua::object_userdata<juce::Component> (lua["wheel"]);
    BOOST_REQUIRE (component != nullptr);

    const auto now = juce::Time::getCurrentTime();
    const juce::MouseEvent event (juce::Desktop::getInstance().getMainMouseSource(),
                                  { 1.0f, 2.0f },
                                  juce::ModifierKeys(),
                                  0.0f,
                                  0.0f,
                                  0.0f,
                                  0.0f,
                                  0.0f,
                                  component,
                                  component,
                                  now,
                                  { 1.0f, 2.0f },
                                  now,
                                  1,
                                  false);
    component->mouseWheelMove (event, { 0.25f, -0.5f, true, false, true });

    BOOST_REQUIRE (lua["called"].get_or (false));
    BOOST_CHECK_EQUAL (lua["deltaX"].get_or (0.0), 0.25);
    BOOST_CHECK_EQUAL (lua["deltaY"].get_or (0.0), -0.5);
    BOOST_CHECK (lua["reversed"].get_or (false));
    BOOST_CHECK (! lua["smooth"].get_or (true));
    BOOST_CHECK (lua["inertial"].get_or (false));
}

BOOST_AUTO_TEST_SUITE_END()
