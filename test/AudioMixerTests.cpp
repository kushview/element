// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/audio_processors.hpp>

#include "nodes/audiomixer.hpp"

using namespace juce;
using namespace element;

namespace {

struct MixerFixture {
    MixerFixture()
    {
        mixer.enableAllBuses();
        mixer.prepareToPlay (44100.0, blockSize);
        render();
    }

    /** Renders enough blocks for a requested change to be applied and ramped,
      with a full scale signal on the first track, and returns the output. */
    float render()
    {
        AudioBuffer<float> audio (mixer.getTotalNumInputChannels(), blockSize);
        MidiBuffer midi;
        for (int i = 0; i < 3; ++i) {
            audio.clear();
            FloatVectorOperations::fill (audio.getWritePointer (0), 1.0f, blockSize);
            mixer.processBlock (audio, midi);
        }
        return audio.getSample (0, blockSize - 1);
    }

    static constexpr int blockSize = 64;
    AudioMixerProcessor mixer { 2 };
    AudioParameterBool& mute {
        *dynamic_cast<AudioParameterBool*> (mixer.getParameters()[0])
    };
    AudioParameterFloat& volume {
        *dynamic_cast<AudioParameterFloat*> (mixer.getParameters()[1])
    };
};

} // namespace

BOOST_FIXTURE_TEST_SUITE (AudioMixerTests, MixerFixture)

BOOST_AUTO_TEST_CASE (MasterVolumeParameterIsKept)
{
    volume = -12.0f;
    BOOST_CHECK_CLOSE (render(), Decibels::decibelsToGain (-12.0f), 0.1f);
    BOOST_CHECK_CLOSE (volume.get(), -12.0f, 0.1f);
    BOOST_CHECK_CLOSE (mixer.getMonitor()->getGain(),
                       Decibels::decibelsToGain (-12.0f),
                       0.1f);
}

BOOST_AUTO_TEST_CASE (MasterMuteParameterIsKept)
{
    mute = true;
    BOOST_CHECK_EQUAL (render(), 0.0f);
    BOOST_CHECK (mute.get());
    BOOST_CHECK (mixer.getMonitor()->isMuted());
}

BOOST_AUTO_TEST_CASE (EditorRequestsStillApply)
{
    auto monitor = mixer.getMonitor();
    for (int i = 0; i < 2; ++i) {
        // The same request must work again after the parameter has moved.
        monitor->requestVolume (-6.0f);
        monitor->requestMute (false);
        BOOST_CHECK_CLOSE (render(), Decibels::decibelsToGain (-6.0f), 0.1f);
        BOOST_CHECK_CLOSE (volume.get(), -6.0f, 0.1f);

        volume = -20.0f;
        mute = true;
        BOOST_CHECK_EQUAL (render(), 0.0f);
    }
}

BOOST_AUTO_TEST_CASE (MasterIsRestoredFromState)
{
    volume = -12.0f;
    mute = true;
    MemoryBlock state;
    mixer.getStateInformation (state);

    volume = 0.0f;
    mute = false;
    render();
    mixer.setStateInformation (state.getData(), (int) state.getSize());
    render();
    BOOST_CHECK_CLOSE (volume.get(), -12.0f, 0.1f);
    BOOST_CHECK (mute.get());
}

BOOST_AUTO_TEST_SUITE_END()
