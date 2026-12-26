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

BOOST_AUTO_TEST_SUITE (AddPluginRedoTests)

BOOST_AUTO_TEST_CASE (RedoRestoresNodeAndConnections)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();
    if (session->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Redo"), true);
    const auto graph = session->getActiveGraph();

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    auto source = engine.addPlugin (desc, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (source.isValid());

    UndoManager undo;
    const auto perform = [&] (const AppMessage& message) {
        OwnedArray<UndoableAction> actions;
        message.createActions (services, actions);
        BOOST_REQUIRE_EQUAL (actions.size(), 1);
        undo.beginNewTransaction();
        BOOST_REQUIRE (undo.perform (actions.removeAndReturn (0)));
    };
    const auto lastNode = [&graph] { return graph.getNode (graph.getNumNodes() - 1); };

    const int numNodes = graph.getNumNodes();
    perform (AddPluginMessage (graph, desc));
    BOOST_REQUIRE_EQUAL (graph.getNumNodes(), numNodes + 1);
    auto node = lastNode();
    const auto nodeId = node.getNodeId();
    const auto uuid = node.getUuid();
    node.setRelativePosition (0.2, 0.7);
    node.getObject()->getParameters()[0]->setValueNotifyingHost (1.0f);

    const auto sourcePort = source.getObject()->getPortForChannel (PortType::Audio, 0, false);
    const auto destPort = node.getObject()->getPortForChannel (PortType::Audio, 0, true);
    perform (AddConnectionMessage (source.getNodeId(), sourcePort, nodeId, destPort, graph));
    BOOST_REQUIRE_EQUAL (graph.getNumConnections(), 1);

    BOOST_REQUIRE (undo.undo());
    BOOST_REQUIRE (undo.undo());
    BOOST_REQUIRE_EQUAL (graph.getNumNodes(), numNodes);
    BOOST_REQUIRE (undo.redo());
    BOOST_REQUIRE (undo.redo());
    BOOST_REQUIRE_EQUAL (graph.getNumNodes(), numNodes + 1);

    node = lastNode();
    double x = 0.0, y = 0.0;
    node.getRelativePosition (x, y);
    BOOST_CHECK_CLOSE (x, 0.2, 0.001);
    BOOST_CHECK_CLOSE (y, 0.7, 0.001);
    BOOST_CHECK_EQUAL (node.getNodeId(), nodeId);
    BOOST_CHECK (node.getUuid() == uuid);
    BOOST_CHECK_CLOSE (node.getObject()->getParameters()[0]->getValue(), 1.0f, 0.1f);
    BOOST_CHECK_EQUAL (graph.getNumConnections(), 1);

    engine.removeNode (node);
    engine.removeNode (source);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
