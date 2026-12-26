// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/audioengine.hpp>
#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/processor.hpp>
#include <element/services.hpp>
#include <element/session.hpp>

#include "messages.hpp"
#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (GraphAfterEmptySessionTests)

BOOST_AUTO_TEST_CASE (NewGraphIsActive)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto audio = context.audio();
    auto& engine = *services.find<EngineService>();
    while (session->getNumGraphs() > 0)
        engine.removeGraph (0);

    audio->prepareExternalPlayback (44100.0, 64, 2, 2);
    engine.addGraph();
    BOOST_REQUIRE_EQUAL (session->getNumGraphs(), 1);
    BOOST_REQUIRE (session->getActiveGraph().isValid());

    const auto process = [&audio] {
        AudioBuffer<float> buffer (2, 64);
        buffer.clear();
        MidiBuffer midi;
        audio->processExternalBuffers (buffer, midi);
    };
    process();
    BOOST_CHECK_EQUAL (audio->getActiveGraphIndex(), 0);

    // Adding more graphs must not change the active one.
    engine.addGraph();
    process();
    BOOST_CHECK_EQUAL (session->getActiveGraphIndex(), 0);
    BOOST_CHECK_EQUAL (audio->getActiveGraphIndex(), 0);

    audio->releaseExternalResources();
    engine.removeGraph (1);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
