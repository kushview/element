// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "scripting/luatest.hpp"

BOOST_AUTO_TEST_SUITE (AudioBufferBindingTests)

static void run (const char* code)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script (std::string (R"(
        local AudioBuffer = require ('el.AudioBuffer')
        local buffer = AudioBuffer.new (2, 8)
        for c = 1, 2 do for f = 1, 8 do buffer:set (c, f, 1.0) end end
        local function check (first, last, value)
            for c = 1, 2 do
                for f = 1, 8 do
                    expect (buffer:get (c, f) == ((f >= first and f <= last) and value or 1.0))
                end
            end
        end
    )") + code);
}

BOOST_AUTO_TEST_CASE (ClearRangeOnAllChannels)
{
    run ("buffer:clear (3, 4) check (3, 6, 0.0)");
}

BOOST_AUTO_TEST_CASE (GainRangeOnAllChannels)
{
    run ("buffer:applyGain (3, 4, 0.5) check (3, 6, 0.5)");
}

BOOST_AUTO_TEST_CASE (RangeOnEachChannel)
{
    run ("for c = 1, 2 do buffer:applyGain (c, 3, 4, 0.5) end check (3, 6, 0.5)");
    run ("for c = 1, 2 do buffer:clear (c, 3, 4) end check (3, 6, 0.0)");
}

BOOST_AUTO_TEST_SUITE_END()
