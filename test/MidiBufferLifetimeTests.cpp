// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "scripting/luatest.hpp"

BOOST_AUTO_TEST_SUITE (MidiBufferLifetimeTests)

BOOST_AUTO_TEST_CASE (ReleasesItsMessage)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script (R"(
        MidiBuffer = require ('el.MidiBuffer')
        MidiMessage = require ('el.MidiMessage')

        function churn()
            for _ = 1, 200 do
                local buffer = MidiBuffer.new()
                buffer:insert (MidiMessage.new (0x643c90), 1)
                for msg, frame in buffer:messages() do
                    expect (msg:isNoteOn() and frame == 1)
                end
            end
            collectgarbage()
            collectgarbage()
        end
        churn()
    )");

    const auto registrySize = [&] { return lua_rawlen (fix.luaState(), LUA_REGISTRYINDEX); };
    const auto before = registrySize();
    for (int i = 0; i < 10; ++i)
        lua.script ("churn()");

    // The size depends on when garbage is collected, but it must not grow with each buffer.
    BOOST_CHECK_LT (registrySize(), before + 400);
}

BOOST_AUTO_TEST_SUITE_END()
