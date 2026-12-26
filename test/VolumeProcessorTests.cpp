// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/audio_processors.hpp>

#include "nodes/volume.hpp"

using namespace juce;
using namespace element;

namespace {

constexpr double minDb = -30.0;
constexpr double maxDb = 12.0;

/** Renders full scale blocks and returns the level once the gain has settled. */
float settledLevel (VolumeProcessor& volume)
{
    AudioBuffer<float> audio (2, 64);
    MidiBuffer midi;
    for (int block = 0; block < 2; ++block) {
        for (int c = 0; c < audio.getNumChannels(); ++c)
            FloatVectorOperations::fill (audio.getWritePointer (c), 1.0f, audio.getNumSamples());
        volume.processBlock (audio, midi);
    }
    return audio.getMagnitude (0, audio.getNumSamples());
}

void setVolume (VolumeProcessor& volume, float db)
{
    *dynamic_cast<AudioParameterFloat*> (volume.getParameters()[0]) = db;
}

/** Returns the level before saving the state, and after restoring it. */
std::pair<float, float> levelsAcrossRestore (float db)
{
    VolumeProcessor saved (minDb, maxDb, true);
    saved.prepareToPlay (44100.0, 64);
    setVolume (saved, db);
    const auto before = settledLevel (saved);

    MemoryBlock state;
    saved.getStateInformation (state);
    VolumeProcessor restored (minDb, maxDb, true);
    restored.prepareToPlay (44100.0, 64);
    restored.setStateInformation (state.getData(), (int) state.getSize());
    return { before, settledLevel (restored) };
}

} // namespace

BOOST_AUTO_TEST_SUITE (VolumeProcessorTests)

BOOST_AUTO_TEST_CASE (MinimumStaysSilentAfterRestore)
{
    const auto [before, after] = levelsAcrossRestore ((float) minDb);
    BOOST_CHECK_EQUAL (before, 0.0f);
    BOOST_CHECK_EQUAL (after, 0.0f);
}

BOOST_AUTO_TEST_CASE (LevelIsKeptAfterRestore)
{
    const auto [before, after] = levelsAcrossRestore (-6.0f);
    BOOST_CHECK_CLOSE (before, Decibels::decibelsToGain (-6.0f), 0.01f);
    BOOST_CHECK_CLOSE (after, before, 0.01f);
}

BOOST_AUTO_TEST_SUITE_END()
