// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/osc.hpp>

#include "utils.hpp"

using namespace juce;
using namespace element;

BOOST_AUTO_TEST_SUITE (OscMidiTests)

BOOST_AUTO_TEST_CASE (ConvertsChannelMessagesBothWays)
{
    const MidiMessage messages[] = {
        MidiMessage::noteOn (3, 60, (uint8) 100),
        MidiMessage::noteOff (3, 60, (uint8) 100),
        MidiMessage::programChange (3, 10),
        MidiMessage::pitchWheel (3, 9000),
        MidiMessage::aftertouchChange (3, 60, 70),
        MidiMessage::channelPressureChange (3, 80),
        MidiMessage::controllerEvent (3, 7, 90),
    };

    for (const auto& message : messages) {
        const auto result =
            Util::processOscToMidiMessage (Util::processMidiToOscMessage (message));
        BOOST_CHECK_EQUAL (result.getDescription().toStdString(),
                           message.getDescription().toStdString());
    }
}

BOOST_AUTO_TEST_SUITE_END()
