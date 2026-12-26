// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/audio_formats.hpp>
#include <element/juce/audio_processors.hpp>

#include "nodes/audiofileplayer.hpp"

using namespace juce;
using namespace element;

BOOST_AUTO_TEST_SUITE (AudioFilePlayerFormatsTests)

BOOST_AUTO_TEST_CASE (OpensFilesAfterAudioRestarts)
{
    const TemporaryFile temp (".wav");
    const auto file = temp.getFile();
    {
        std::unique_ptr<OutputStream> stream (file.createOutputStream());
        auto writer = WavAudioFormat().createWriterFor (stream,
                                                        AudioFormatWriterOptions {}
                                                            .withSampleRate (44100.0)
                                                            .withNumChannels (2)
                                                            .withBitsPerSample (16));
        BOOST_REQUIRE (writer != nullptr);
        AudioBuffer<float> audio (2, 64);
        audio.clear();
        BOOST_REQUIRE (writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples()));
    }

    AudioFilePlayerNode player;
    const auto wildcard = player.getWildcard();
    player.prepareToPlay (44100.0, 64);
    player.releaseResources();
    player.prepareToPlay (48000.0, 64);

    BOOST_CHECK (player.getWildcard() == wildcard);
    BOOST_CHECK (player.canLoad (file));
    player.openFile (file);
    BOOST_CHECK (player.getAudioFile() == file);
    player.releaseResources();
}

BOOST_AUTO_TEST_SUITE_END()
