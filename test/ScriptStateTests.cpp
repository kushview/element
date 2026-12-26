// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "scripting/dspscript.hpp"
#include "scripting/luatest.hpp"
#include "scripting/scriptloader.hpp"

using namespace element;

BOOST_AUTO_TEST_SUITE (ScriptStateTests)

BOOST_AUTO_TEST_CASE (RestoresSavedData)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    ScriptLoader loader (lua, R"(
        local D = { type = 'DSP', value = 'first\0second' }
        function D.process() end
        function D.save() io.write (D.value) end
        function D.restore() D.value = io.read ('*a') end
        return D
    )");
    sol::table descriptor = loader.call();
    DSPScript dsp (descriptor);
    BOOST_REQUIRE (dsp.isValid());

    const std::string expected = descriptor["value"];
    BOOST_REQUIRE_EQUAL (expected.size(), 12u);

    juce::MemoryBlock state;
    dsp.save (state);
    descriptor["value"] = "changed";
    dsp.restore (state.getData(), state.getSize());

    const std::string restored = descriptor["value"];
    BOOST_CHECK (restored == expected);
}

BOOST_AUTO_TEST_SUITE_END()
