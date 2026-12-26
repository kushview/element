// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/session.hpp>
#include <element/ui.hpp>

#include "messages.hpp"
#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (UndoInRestoredGraphTests)

BOOST_AUTO_TEST_CASE (UndoAfterRestoringTheGraph)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();
    if (session->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Undo"), true);
    const auto root = session->getActiveGraph();

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    auto nested = desc;
    nested.fileOrIdentifier = EL_NODE_ID_GRAPH;
    nested.name = "Nested";
    const auto graph = engine.addPlugin (nested, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (graph.isGraph());
    const auto graphUuid = graph.getUuid();
    const auto source = engine.addPlugin (graph, desc);
    const auto dest = engine.addPlugin (graph, desc);
    services.find<GuiService>()->closeAllPluginWindows (false);
    BOOST_REQUIRE (source.isValid() && dest.isValid());
    const auto destUuid = dest.getUuid();
    const int numNodes = graph.getNumNodes();
    const auto sourcePort = source.getObject()->getPortForChannel (PortType::Audio, 0, false);
    const auto destPort = dest.getObject()->getPortForChannel (PortType::Audio, 0, true);

    UndoManager undo;
    const auto perform = [&] (const AppMessage& message) {
        OwnedArray<UndoableAction> actions;
        message.createActions (services, actions);
        BOOST_REQUIRE_EQUAL (actions.size(), 1);
        undo.beginNewTransaction();
        BOOST_REQUIRE (undo.perform (actions.removeAndReturn (0)));
    };
    const auto current = [&] { return session->findNodeById (graphUuid); };

    perform (AddPluginMessage (graph, desc));
    BOOST_REQUIRE_EQUAL (graph.getNumNodes(), numNodes + 1);
    perform (AddConnectionMessage (source.getNodeId(), sourcePort, dest.getNodeId(), destPort, graph));
    perform (RemoveConnectionMessage (source.getNodeId(), sourcePort, dest.getNodeId(), destPort, graph));
    perform (AddConnectionMessage (source.getNodeId(), sourcePort, dest.getNodeId(), destPort, graph));
    perform (RemoveNodeMessage (dest));
    BOOST_REQUIRE_EQUAL (graph.getNumNodes(), numNodes);
    perform (RemoveNodeMessage (graph));
    BOOST_REQUIRE (! current().isValid());

    undo.undo();
    BOOST_REQUIRE (current().isGraph());
    BOOST_REQUIRE_EQUAL (current().getNumNodes(), numNodes);

    undo.undo();
    BOOST_CHECK_EQUAL (current().getNumNodes(), numNodes + 1);
    BOOST_CHECK (session->findNodeById (destUuid).isValid());
    BOOST_CHECK_EQUAL (current().getNumConnections(), 1);
    undo.undo();
    BOOST_CHECK_EQUAL (current().getNumConnections(), 0);
    undo.undo();
    BOOST_CHECK_EQUAL (current().getNumConnections(), 1);
    undo.undo();
    BOOST_CHECK_EQUAL (current().getNumConnections(), 0);
    undo.undo();
    BOOST_CHECK_EQUAL (current().getNumNodes(), numNodes);

    undo.redo();
    BOOST_CHECK_EQUAL (current().getNumNodes(), numNodes + 1);
    undo.redo();
    BOOST_CHECK_EQUAL (current().getNumConnections(), 1);

    engine.removeNode (current());
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
