// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/audio_processors.hpp>

#include "nodes/combfilter.hpp"

using namespace juce;
using namespace element;

namespace {

/** Returns the delay of a channel in samples, found by sending an impulse. */
int findDelay (CombFilterProcessor& comb, int channel)
{
    AudioBuffer<float> audio (2, 8192);
    MidiBuffer midi;
    audio.clear();
    for (int c = 0; c < audio.getNumChannels(); ++c)
        audio.setSample (c, 0, 1.0f);
    comb.processBlock (audio, midi);

    for (int i = 0; i < audio.getNumSamples(); ++i)
        if (audio.getSample (channel, i) != 0.0f)
            return i;
    return -1;
}

void checkDelay (float lengthMs, bool changeWhileRunning)
{
    for (int channel = 0; channel < 2; ++channel) {
        CombFilterProcessor comb (true);
        auto& length = *dynamic_cast<AudioParameterFloat*> (comb.getParameters()[0]);
        if (! changeWhileRunning)
            length = lengthMs;
        comb.prepareToPlay (48000.0, 8192);
        if (changeWhileRunning)
            length = lengthMs;
        BOOST_CHECK_EQUAL (findDelay (comb, channel), roundToInt (lengthMs * 48.0f) + channel * 28);
    }
}

} // namespace

BOOST_AUTO_TEST_SUITE (CombFilterTests)

BOOST_AUTO_TEST_CASE (SpreadsChannelsWhenPrepared)
{
    checkDelay (50.0f, false);
}

BOOST_AUTO_TEST_CASE (KeepsSpreadWhenLengthChanges)
{
    checkDelay (50.0f, true);
}

BOOST_AUTO_TEST_SUITE_END()
