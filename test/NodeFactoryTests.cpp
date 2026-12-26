// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>
#include "nodes/nodetypes.hpp"
#include <element/nodefactory.hpp>
#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/processor.hpp>
#include <element/services.hpp>
#include <element/session.hpp>
#include <element/ui.hpp>
#include "messages.hpp"
#include "nodes/audiorouter.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace element;
using namespace juce;

BOOST_AUTO_TEST_SUITE (NodeFactoryTests)

BOOST_AUTO_TEST_CASE (Internals)
{
    // Check SingleNode registrants.

    NodeFactory nodes;
    const StringArray expectedIDs (
        EL_NODE_ID_AUDIO_ROUTER,
        // EL_NODE_ID_GRAPH, // see InternalNodes
        EL_NODE_ID_MIDI_CHANNEL_SPLITTER,
        EL_NODE_ID_MIDI_MONITOR,
        EL_NODE_ID_MIDI_PROGRAM_MAP,
        EL_NODE_ID_MIDI_ROUTER,
        // EL_NODE_ID_MIDI_SEQUENCER, // Not available
        EL_NODE_ID_OSC_RECEIVER,
        EL_NODE_ID_OSC_SENDER,
        EL_NODE_ID_SCRIPT,
        EL_NODE_ID_MCU);

    OwnedArray<PluginDescription> types;
    for (const auto& ID : expectedIDs) {
        BOOST_REQUIRE (nodes.knownIDs().contains (ID));
        BOOST_REQUIRE (nullptr != std::unique_ptr<Processor> (nodes.instantiate (ID)));
        nodes.getPluginDescriptions (types, ID);
    }

    BOOST_WARN (nodes.knownIDs().size() == expectedIDs.size());
    BOOST_WARN (types.size() == expectedIDs.size());
    for (const auto* tp : types) {
        BOOST_REQUIRE (tp->name.isNotEmpty());
        BOOST_REQUIRE (expectedIDs.contains (tp->fileOrIdentifier));
        BOOST_REQUIRE (tp->pluginFormatName == EL_NODE_FORMAT_NAME);
    }

    nodes.hideType (EL_NODE_ID_MCU);
    BOOST_REQUIRE (nodes.isTypeHidden (EL_NODE_ID_MCU));
    nodes.removeHiddenType (EL_NODE_ID_MCU);
    BOOST_REQUIRE (! nodes.isTypeHidden (EL_NODE_ID_MCU));
}

BOOST_AUTO_TEST_CASE (UndoConnectionsAfterPortsChange)
{
    auto& context = *element::test::context();
    auto& services = context.services();
    auto& engine = *services.find<EngineService>();
    auto session = context.session();

    engine.addGraph (Node::createDefaultGraph ("Undo"), true);
    const auto graph = session->getGraph (session->getNumGraphs() - 1);
    const auto addNode = [&] (const char* identifier) {
        PluginDescription desc;
        desc.pluginFormatName = EL_NODE_FORMAT_NAME;
        desc.fileOrIdentifier = identifier;
        const auto node = engine.addPlugin (graph, desc);
        services.find<GuiService>()->closeAllPluginWindows (false);
        return node;
    };
    const auto router = addNode (EL_NODE_ID_AUDIO_ROUTER);
    const auto other = addNode (EL_NODE_ID_AUDIO_ROUTER);
    BOOST_REQUIRE (router.isValid() && other.isValid());
    const auto otherId = other.getNodeId();

    const auto output = [&] { return router.getObject()->getPortForChannel (PortType::Audio, 1, false); };
    const auto input = [&] { return graph.getNodeById (otherId).getObject()->getPortForChannel (PortType::Audio, 1, true); };
    const auto connected = [&] {
        return graph.getNumConnections() == 1
               && Node::connectionExists (graph.getArcsValueTree(), router.getNodeId(), output(), otherId, input());
    };
    // Changing the number of inputs moves the ports of the outputs
    const auto setInputs = [&] (int size) {
        dynamic_cast<AudioRouterNode&> (*router.getObject()).setSize (size, 4, false);
        BOOST_REQUIRE_EQUAL (router.getObject()->getNumPorts (PortType::Audio, true), size);
    };

    UndoManager undo;
    const auto perform = [&] (const AppMessage& message) {
        OwnedArray<UndoableAction> actions;
        message.createActions (services, actions);
        undo.beginNewTransaction();
        while (! actions.isEmpty())
            undo.perform (actions.removeAndReturn (0));
    };

    setInputs (4);
    perform (AddConnectionMessage (router.getNodeId(), output(), otherId, input(), graph));
    BOOST_REQUIRE (connected());
    undo.undo();
    BOOST_REQUIRE_EQUAL (graph.getNumConnections(), 0);
    setInputs (3);
    undo.redo();
    BOOST_CHECK (connected());
    undo.undo();
    BOOST_CHECK_EQUAL (graph.getNumConnections(), 0);
    undo.redo();
    BOOST_REQUIRE (connected());

    perform (RemoveConnectionMessage (router.getNodeId(), output(), otherId, input(), graph));
    BOOST_REQUIRE_EQUAL (graph.getNumConnections(), 0);
    setInputs (2);
    undo.undo();
    BOOST_CHECK (connected());

    perform (RemoveNodeMessage (graph.getNodeById (otherId)));
    BOOST_REQUIRE_EQUAL (graph.getNumConnections(), 0);
    setInputs (4);
    undo.undo();
    services.find<GuiService>()->closeAllPluginWindows (false);
    BOOST_REQUIRE (graph.getNodeById (otherId).isValid());
    BOOST_CHECK (connected());

    engine.removeGraph (session->getNumGraphs() - 1);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
