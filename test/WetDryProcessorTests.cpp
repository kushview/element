// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/audio_processors.hpp>

#include "nodes/wetdry.hpp"

using namespace juce;
using namespace element;

namespace {

/** Returns the left output for a full scale signal on the given input channel. */
float outputFor (WetDryProcessor& processor, int inputChannel)
{
    AudioBuffer<float> audio (4, 64);
    MidiBuffer midi;
    audio.clear();
    FloatVectorOperations::fill (audio.getWritePointer (inputChannel), 1.0f, audio.getNumSamples());
    processor.processBlock (audio, midi);
    return audio.getSample (0, 0);
}

} // namespace

BOOST_AUTO_TEST_SUITE (WetDryProcessorTests)

BOOST_AUTO_TEST_CASE (UsesDefaultLevels)
{
    WetDryProcessor processor;
    processor.prepareToPlay (44100.0, 64);

    // Defaults of 0.33 wet and 0.40 dry, with the node's scaling of 3 and 2.
    BOOST_CHECK_CLOSE (outputFor (processor, 0), 0.99f, 0.01f);
    BOOST_CHECK_CLOSE (outputFor (processor, 2), 0.80f, 0.01f);
}

BOOST_AUTO_TEST_CASE (UsesLevelsSetBeforePrepare)
{
    WetDryProcessor processor;
    *dynamic_cast<AudioParameterFloat*> (processor.getParameters()[0]) = 0.1f;
    *dynamic_cast<AudioParameterFloat*> (processor.getParameters()[1]) = 0.5f;
    processor.prepareToPlay (44100.0, 64);

    BOOST_CHECK_CLOSE (outputFor (processor, 0), 0.3f, 0.01f);
    BOOST_CHECK_CLOSE (outputFor (processor, 2), 1.0f, 0.01f);
}

BOOST_AUTO_TEST_SUITE_END()
