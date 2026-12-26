// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/audio_processors.hpp>

#include "nodes/compressor.hpp"

using namespace element;

namespace {

/** Runs a constant input through a detector for a length of time. */
float levelAfter (LevelDetector& detector, float input, float ms, float sampleRate)
{
    float level = detector.getLevelEstimate();
    for (int i = juce::roundToInt (sampleRate * ms / 1000.0f); --i >= 0;)
        level = detector.process (input);
    return level;
}

/** Checks that levels move by 1 - 1/e in the attack and release times. */
void checkTimes (LevelDetector& detector, float attackMs, float releaseMs, float sampleRate)
{
    detector.setLevelEstimate (0.0f);
    BOOST_CHECK_CLOSE (levelAfter (detector, 1.0f, attackMs, sampleRate), 0.632f, 1.0f);
    detector.setLevelEstimate (1.0f);
    BOOST_CHECK_CLOSE (levelAfter (detector, 0.0f, releaseMs, sampleRate), 0.368f, 1.0f);
}

} // namespace

BOOST_AUTO_TEST_SUITE (CompressorTests)

BOOST_AUTO_TEST_CASE (TimesFollowSampleRate)
{
    LevelDetector detector;
    detector.reset (44100.0f);
    detector.setAttackMs (10.0f);
    detector.setReleaseMs (100.0f);
    checkTimes (detector, 10.0f, 100.0f, 44100.0f);

    detector.reset (96000.0f);
    checkTimes (detector, 10.0f, 100.0f, 96000.0f);
}

BOOST_AUTO_TEST_CASE (InitialTimesApply)
{
    LevelDetector detector;
    detector.reset (48000.0f);
    detector.setAttackMs (1.0f);
    detector.setReleaseMs (50.0f);
    checkTimes (detector, 1.0f, 50.0f, 48000.0f);
}

BOOST_AUTO_TEST_SUITE_END()
