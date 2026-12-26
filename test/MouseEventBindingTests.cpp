// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/gui_basics.hpp>

#include "scripting/luatest.hpp"

BOOST_AUTO_TEST_SUITE (MouseEventBindingTests)

BOOST_AUTO_TEST_CASE (Positions)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script ("require ('el.MouseEvent')");

    juce::Component component;
    component.setBounds (100, 200, 50, 50);
    const auto now = juce::Time::getCurrentTime();
    const juce::MouseEvent event (juce::Desktop::getInstance().getMainMouseSource(),
                                  { 12.5f, 20.0f },
                                  juce::ModifierKeys(),
                                  0.0f,
                                  0.0f,
                                  0.0f,
                                  0.0f,
                                  0.0f,
                                  &component,
                                  &component,
                                  now,
                                  { 5.0f, 6.0f },
                                  now,
                                  1,
                                  true);
    lua["ev"] = event;

    lua.script (R"(
        expect (ev:mouseDownX() == 5)
        expect (ev.position.x == 12.5)
        expect (ev.position.y == 20)
    )");
    lua.script ("local p = ev:mouseDownPosition() expect (p.x == 5 and p.y == 6)");
    lua.script ("local p = ev:offsetFromDragStart() expect (p.y == 14)");
    lua.script ("local p = ev:screenPosition() expect (p.x == ev:screenX() and p.y == ev:screenY())");
    lua.script ("local p = ev:downScreenPosition() expect (p.x == ev:downScreenX() and p.y == ev:downScreenY())");
}

BOOST_AUTO_TEST_SUITE_END()
