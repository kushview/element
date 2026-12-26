// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "scripting/luatest.hpp"

BOOST_AUTO_TEST_SUITE (SliderBindingTests)

BOOST_AUTO_TEST_CASE (Styles)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script (R"(
        local object = require ('el.object')
        local Slider = require ('el.Slider')
        local slider = object.new (Slider)

        for style = Slider.LinearHorizontal, Slider.ThreeValueVertical do
            slider.style = style
            expect (slider.style == style)
        end

        slider.style = Slider.ThreeValueVertical + 1
        expect (slider.style == Slider.LinearHorizontal)
    )");
}

BOOST_AUTO_TEST_SUITE_END()
