// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/session.hpp>
#include <element/ui.hpp>

#include "engine/graphnode.hpp"
#include "messages.hpp"
#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (UndoRemoveInputTests)

BOOST_AUTO_TEST_CASE (GraphKeepsItsChannels)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();
    if (session->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Undo"), true);

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_GRAPH;
    desc.name = "Nested";
    const auto graph = engine.addPlugin (desc, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (graph.isGraph());
    desc.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    const auto inside = engine.addPlugin (graph, desc);
    services.find<GuiService>()->closeAllPluginWindows (false);
    BOOST_REQUIRE (inside.isValid());

    auto* const processor = dynamic_cast<GraphNode*> (graph.getObject());
    BOOST_REQUIRE (processor != nullptr);

    const auto removeAndUndo = [&] (bool isInput) {
        OwnedArray<UndoableAction> actions;
        RemoveNodeMessage (graph.getIONode (PortType::Audio, isInput)).createActions (services, actions);
        BOOST_REQUIRE_EQUAL (actions.size(), 1);
        BOOST_REQUIRE (actions[0]->perform());
        BOOST_REQUIRE (! graph.getIONode (PortType::Audio, isInput).isValid());
        BOOST_REQUIRE_EQUAL (processor->getNumPorts (PortType::Audio, isInput), 0);
        BOOST_REQUIRE (actions[0]->undo());
        BOOST_REQUIRE (graph.getIONode (PortType::Audio, isInput).isValid());
    };

    for (const bool isInput : { true, false }) {
        for (const int numChannels : { 2, 4, 1 }) {
            processor->setNumPorts (PortType::Audio, numChannels, isInput, false);
            removeAndUndo (isInput);
            BOOST_CHECK_EQUAL (processor->getNumPorts (PortType::Audio, isInput), numChannels);
            const auto io = graph.getIONode (PortType::Audio, isInput);
            BOOST_CHECK_EQUAL (io.getObject()->getNumPorts (PortType::Audio, ! isInput), numChannels);
        }
    }

    // The connections of all the channels are restored too.
    processor->setNumPorts (PortType::Audio, 4, true, false);
    const auto input = graph.getIONode (PortType::Audio, true);
    engine.addConnection (input.getNodeId(),
                          input.getObject()->getPortForChannel (PortType::Audio, 3, false),
                          inside.getNodeId(),
                          inside.getObject()->getPortForChannel (PortType::Audio, 0, true),
                          graph);
    BOOST_REQUIRE_EQUAL (graph.getNumConnections(), 1);
    removeAndUndo (true);
    BOOST_CHECK_EQUAL (graph.getNumConnections(), 1);

    engine.removeNode (graph);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
