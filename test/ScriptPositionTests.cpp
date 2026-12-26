// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "scripting/dspscript.hpp"
#include "scripting/luatest.hpp"
#include "scripting/scriptloader.hpp"

using namespace element;

namespace {

struct FixedPlayHead : public juce::AudioPlayHead {
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setTimeInSamples (66150);
        info.setTimeInSeconds (1.5);
        info.setBpm (120.5);
        info.setPpqPosition (3.25);
        return info;
    }
};

} // namespace

BOOST_AUTO_TEST_SUITE (ScriptPositionTests)

BOOST_AUTO_TEST_CASE (KeepsFractions)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    ScriptLoader loader (lua, R"(
        local D = { type = 'DSP' }
        function D.process (a, m, p, c, t)
            D.frame, D.seconds, D.bpm, D.beat = t:frame(), t:seconds(), t:bpm(), t:beat()
        end
        return D
    )");
    sol::table descriptor = loader.call();
    DSPScript dsp (descriptor);
    BOOST_REQUIRE (dsp.isValid());

    FixedPlayHead playhead;
    dsp.setPlayHead (&playhead);
    juce::AudioSampleBuffer audio (2, 64);
    MidiPipe midi;
    dsp.process (audio, midi);
    BOOST_REQUIRE (dsp.isValid());

    BOOST_CHECK_EQUAL (descriptor.get_or ("frame", 0.0), 66150.0);
    BOOST_CHECK_EQUAL (descriptor.get_or ("seconds", 0.0), 1.5);
    BOOST_CHECK_EQUAL (descriptor.get_or ("bpm", 0.0), 120.5);
    BOOST_CHECK_EQUAL (descriptor.get_or ("beat", 0.0), 3.25);
}

BOOST_AUTO_TEST_SUITE_END()
