// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "nodes/audiorouter.hpp"

using namespace juce;
using namespace element;

namespace {

/** Checks that choosing a program keeps the size, and routes the channels that
    both the program and the router have. */
void checkProgramAtSize (int size)
{
    ProcessorPtr node = new AudioRouterNode (4, 4);
    auto& router = dynamic_cast<AudioRouterNode&> (*node);
    router.setSize (size, size, false);

    // Inverse Stereo
    router.setCurrentProgram (1);
    const auto matrix = router.getMatrixState();
    BOOST_REQUIRE_EQUAL (matrix.getNumRows(), size);
    BOOST_REQUIRE_EQUAL (matrix.getNumColumns(), size);

    AudioBuffer<float> audio (size, 256), cv;
    MidiBuffer midi;
    for (int block = 0; block < 2; ++block) {
        for (int c = 0; c < size; ++c)
            FloatVectorOperations::fill (audio.getWritePointer (c), (float) (c + 1), audio.getNumSamples());
        RenderContext rc (audio, cv, midi, audio.getNumSamples());
        router.render (rc);
    }

    const float expected[] = { 2.0f, 1.0f, 4.0f, 3.0f };
    for (int c = 0; c < size; ++c)
        BOOST_CHECK_EQUAL (audio.getSample (c, 255), c < 4 ? expected[c] : 0.0f);
}

} // namespace

BOOST_AUTO_TEST_SUITE (AudioRouterTests)

BOOST_AUTO_TEST_CASE (ProgramKeepsSameSize)
{
    checkProgramAtSize (4);
}

BOOST_AUTO_TEST_CASE (ProgramKeepsLargerSize)
{
    checkProgramAtSize (8);
}

BOOST_AUTO_TEST_CASE (ProgramKeepsSmallerSize)
{
    checkProgramAtSize (2);
}

BOOST_AUTO_TEST_SUITE_END()
