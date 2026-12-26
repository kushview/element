// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>
#include "engine/ionode.hpp"
#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/session.hpp>
#include "engine/graphnode.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace element;
using namespace juce;

BOOST_AUTO_TEST_SUITE (IONodeTests)

BOOST_AUTO_TEST_CASE (Basics)
{
}

BOOST_AUTO_TEST_CASE (SubGraphChannelsUpdateModels)
{
    auto& context = *element::test::context();
    auto& engine = *context.services().find<EngineService>();
    auto session = context.session();

    const auto findNode = [] (const Node& graph, const String& identifier) {
        for (int i = 0; i < graph.getNumNodes(); ++i)
            if (graph.getNode (i).getIdentifier().toString() == identifier)
                return graph.getNode (i);
        return Node();
    };
    const auto connect = [&] (const Node& graph, const Node& source, const Node& dest) {
        for (int channel : { 0, 1 })
            engine.addConnection (source.getNodeId(), source.getObject()->getPortForChannel (PortType::Audio, channel, false), dest.getNodeId(), dest.getObject()->getPortForChannel (PortType::Audio, channel, true), graph);
    };
    const auto checkModel = [] (const Node& graph) {
        auto* const object = dynamic_cast<GraphNode*> (graph.getObject());
        BOOST_REQUIRE (object != nullptr);
        BOOST_CHECK_EQUAL (graph.getNumConnections(), object->getNumConnections());
        for (int i = 0; i < object->getNumConnections(); ++i) {
            const auto* const c = object->getConnection (i);
            BOOST_CHECK (object->isConnectionLegal (c));
            BOOST_CHECK (Node::connectionExists (graph.getArcsValueTree(), c->sourceNode, c->sourcePort, c->destNode, c->destPort));
        }
    };

    engine.addGraph (Node::createDefaultGraph ("Outer"), true);
    auto outer = session->getGraph (session->getNumGraphs() - 1);
    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_GRAPH;
    auto inner = engine.addPlugin (outer, desc);
    BOOST_REQUIRE (inner.isValid());
    connect (outer, findNode (outer, "audio.input"), inner);
    connect (outer, inner, findNode (outer, "audio.output"));
    connect (inner, findNode (inner, "audio.input"), findNode (inner, "audio.output"));
    BOOST_REQUIRE_EQUAL (outer.getNumConnections(), 4);
    BOOST_REQUIRE_EQUAL (inner.getNumConnections(), 2);
    auto data = outer.data().createCopy();
    Node::sanitizeRuntimeProperties (data, true);

    for (const bool loaded : { false, true }) {
        BOOST_TEST_CONTEXT ("loaded " << loaded)
        {
            if (loaded) {
                engine.removeGraph (session->getNumGraphs() - 1);
                engine.addGraph (Node (data, false), true);
                outer = session->getGraph (session->getNumGraphs() - 1);
                inner = findNode (outer, EL_NODE_ID_GRAPH);
                BOOST_REQUIRE_EQUAL (outer.getNumConnections(), 4);
                BOOST_REQUIRE_EQUAL (inner.getNumConnections(), 2);
            }

            dynamic_cast<GraphNode&> (*inner.getObject()).setNumPorts (PortType::Audio, 1, true, true);
            MessageManager::getInstance()->runDispatchLoopUntil (50);

            PortArray ports;
            inner.getAudioInputs (ports);
            BOOST_CHECK_EQUAL (ports.size(), 1);
            checkModel (outer);
            checkModel (inner);
            BOOST_CHECK_EQUAL (inner.getNumConnections(), 1);

            dynamic_cast<GraphNode&> (*inner.getObject()).setNumPorts (PortType::Audio, 0, true, true);
            MessageManager::getInstance()->runDispatchLoopUntil (50);
            checkModel (outer);
            checkModel (inner);
            BOOST_CHECK (! findNode (inner, "audio.input").isValid());
            BOOST_CHECK (findNode (outer, "audio.input").isValid());
        }
    }

    engine.removeGraph (session->getNumGraphs() - 1);
    context.services().find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
