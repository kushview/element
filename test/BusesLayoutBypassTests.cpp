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

BOOST_AUTO_TEST_SUITE (BusesLayoutBypassTests)

BOOST_AUTO_TEST_CASE (GraphStaysBypassed)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();
    if (session->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Layout"), true);
    ProcessorPtr graph = session->getActiveGraph().getObject();
    BOOST_REQUIRE (graph != nullptr);

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    auto node = engine.addPlugin (desc, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (node.isValid());
    const auto layout = node.getObject()->getAudioProcessor()->getBusesLayout();

    for (const bool bypassed : { true, false }) {
        graph->suspendProcessing (bypassed);
        engine.changeBusesLayout (node, layout);
        BOOST_CHECK_EQUAL (graph->isSuspended(), bypassed);
    }

    engine.removeNode (node);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
