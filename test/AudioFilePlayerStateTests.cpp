// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/audio_processors.hpp>

#include "nodes/audiofileplayer.hpp"
#include "nodes/mediaplayer.hpp"

using namespace juce;
using namespace element;

namespace {

template <class Player>
void checkVolumeIsRestored()
{
    const auto volume = [] (Player& player) -> AudioParameterFloat& {
        return *dynamic_cast<AudioParameterFloat*> (player.getParameters()[Player::Volume]);
    };

    Player saved;
    volume (saved) = -20.0f;
    MemoryBlock state;
    saved.getStateInformation (state);

    Player restored;
    restored.setStateInformation (state.getData(), (int) state.getSize());
    BOOST_CHECK_CLOSE (volume (restored).get(), -20.0f, 0.01f);
    BOOST_CHECK_CLOSE (restored.getPlayer().getGain(), Decibels::decibelsToGain (-20.0f), 0.01f);
}

} // namespace

BOOST_AUTO_TEST_SUITE (AudioFilePlayerStateTests)

BOOST_AUTO_TEST_CASE (AudioFilePlayerRestoresVolume)
{
    checkVolumeIsRestored<AudioFilePlayerNode>();
}

BOOST_AUTO_TEST_CASE (MediaPlayerRestoresVolume)
{
    checkVolumeIsRestored<MediaPlayerProcessor>();
}

BOOST_AUTO_TEST_SUITE_END()
