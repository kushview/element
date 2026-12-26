// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/session.hpp>

#include "messages.hpp"
#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (UndoMissingPluginTests)

BOOST_AUTO_TEST_CASE (UndoRemoveRestoresThePlaceholder)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();

    ValueTree data (types::Node);
    data.setProperty (tags::id, 20, nullptr);
    data.setProperty (tags::type, "plugin", nullptr);
    data.setProperty (tags::format, "VST3", nullptr);
    data.setProperty (tags::identifier, "/missing/Plugin.vst3", nullptr);
    data.setProperty (tags::name, "Missing", nullptr);
    data.setProperty (tags::state, "4.abcd", nullptr);
    data.setProperty (tags::mute, true, nullptr);
    const Node saved (data, true);
    const auto uuid = saved.getUuid();
    auto ports = saved.getPortsValueTree();
    for (int i = 0; i < 4; ++i)
        ports.addChild (Port ("Port " + String (i + 1), tags::audio, i < 2 ? tags::input : tags::output, i).data(), -1, nullptr);

    auto newGraph = Node::createDefaultGraph ("Missing");
    newGraph.getNodesValueTree().addChild (data, -1, nullptr);
    engine.addGraph (newGraph, true);
    const auto graph = session->getActiveGraph();
    const int numNodes = graph.getNumNodes();

    auto node = session->findNodeById (uuid);
    BOOST_REQUIRE (node.isValid() && node.isMissing());

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    const auto dest = engine.addPlugin (graph, desc);
    BOOST_REQUIRE (dest.isValid());
    engine.addConnection (node.getNodeId(),
                          node.getObject()->getPortForChannel (PortType::Audio, 0, false),
                          dest.getNodeId(),
                          dest.getObject()->getPortForChannel (PortType::Audio, 0, true),
                          graph);
    BOOST_REQUIRE_EQUAL (graph.getNumConnections(), 1);

    OwnedArray<UndoableAction> actions;
    RemoveNodeMessage (node).createActions (services, actions);
    BOOST_REQUIRE_EQUAL (actions.size(), 1);
    const auto numPorts = node.getNumPorts();
    node = Node();

    for (int i = 0; i < 2; ++i) {
        BOOST_REQUIRE (actions[0]->perform());
        BOOST_REQUIRE_EQUAL (graph.getNumNodes(), numNodes);
        BOOST_REQUIRE (actions[0]->undo());
        BOOST_REQUIRE_EQUAL (graph.getNumNodes(), numNodes + 1);

        const auto restored = session->findNodeById (uuid);
        BOOST_REQUIRE (restored.isValid());
        BOOST_CHECK (restored.isMissing());
        BOOST_CHECK (restored.getObject() != nullptr);
        BOOST_CHECK_EQUAL (restored.getNodeId(), 20u);
        BOOST_CHECK_EQUAL (restored.getNumPorts(), numPorts);
        BOOST_CHECK_EQUAL (restored.getFormat().toString(), String ("VST3"));
        BOOST_CHECK_EQUAL (restored.getIdentifier().toString(), String ("/missing/Plugin.vst3"));
        BOOST_CHECK_EQUAL (restored.getProperty (tags::state).toString(), String ("4.abcd"));
        BOOST_CHECK (restored.isMuted());
        BOOST_CHECK_EQUAL (graph.getNumConnections(), 1);
    }

    engine.removeGraph (session->getNumGraphs() - 1);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
