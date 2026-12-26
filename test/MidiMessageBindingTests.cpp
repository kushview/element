// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "scripting/luatest.hpp"

BOOST_AUTO_TEST_SUITE (MidiMessageBindingTests)

BOOST_AUTO_TEST_CASE (TransportMessages)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script (R"(
        local midi        = require ('el.midi')
        local MidiMessage = require ('el.MidiMessage')

        local function check (packed, start, stop, continue)
            local msg = MidiMessage.new (packed)
            expect (msg:isStart() == start)
            expect (msg:isStop() == stop)
            expect (msg:isContinue() == continue)
        end

        check (midi.start(), true, false, false)
        check (midi.stop(), false, true, false)
        check (midi.continue(), false, false, true)
    )");
}

BOOST_AUTO_TEST_SUITE_END()
