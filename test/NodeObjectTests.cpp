// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>
#include "fixture/PreparedGraph.h"
#include "fixture/TestNode.h"
#include "engine/ionode.hpp"
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/processor.hpp>
#include <element/services.hpp>
#include <element/session.hpp>
#include "messages.hpp"
#include "nodes/nodetypes.hpp"
#include "services/sessionservice.hpp"

using namespace element;
using namespace juce;

BOOST_AUTO_TEST_SUITE (NodeObjectTests)

BOOST_AUTO_TEST_CASE (DelayCompensation)
{
    const double sampleRate = 44100.0;
    const int procLatencySamples = 100;
    const double delayComp = 10.0;

    PreparedGraph fix;
    GraphNode& graph = fix.graph;

    ProcessorPtr node1 = graph.addNode (new TestNode());
    node1->setDelayCompensation (delayComp);
    BOOST_REQUIRE (node1->getDelayCompensation() == delayComp);
    BOOST_REQUIRE (node1->getDelayCompensationSamples() == roundToInt (sampleRate * delayComp * 0.001));

    ProcessorPtr node2 = graph.addNode (new IONode (IONode::audioOutputNode));
    node1->connectAudioTo (node2);
    graph.rebuild();
    BOOST_REQUIRE (graph.getNumConnections() == 2);
    BOOST_REQUIRE (graph.getLatencySamples() == node1->getLatencySamples());

    node1 = nullptr;
    node2 = nullptr;
}

BOOST_AUTO_TEST_CASE (Enablement)
{
    PreparedGraph fix;
    ProcessorPtr node = fix.graph.addNode (new TestNode());

    BOOST_REQUIRE (node->isEnabled());
    node->setEnabled (false);
    BOOST_REQUIRE (! node->isEnabled());
    node->setEnabled (true);
    BOOST_REQUIRE (node->isEnabled());

    node = nullptr;
}

BOOST_AUTO_TEST_CASE (PortChannelMapping)
{
    PreparedGraph fix;
    GraphNode& graph = fix.graph;
    graph.setRenderDetails (44100.0, 512);
    graph.prepareToRender (44100.0, 512);

    ProcessorPtr midiIn = graph.addNode (new element::IONode (
        IONode::midiInputNode));
    ProcessorPtr midiOut = graph.addNode (new element::IONode (
        IONode::midiOutputNode));
    ProcessorPtr filter = graph.addNode (new TestNode (0, 0, 1, 16));
    graph.rebuild();

    BOOST_REQUIRE (filter->getNumPorts() == 17);
    BOOST_REQUIRE (filter->getNumPorts (PortType::Midi, true) == 1);
    BOOST_REQUIRE (filter->getNumPorts (PortType::Midi, false) == 16);
    BOOST_REQUIRE (filter->getPortForChannel (PortType::Midi, 0, true) == 0);
    BOOST_REQUIRE (filter->getPortForChannel (PortType::Midi, 0, false) == 1);
    BOOST_REQUIRE (filter->getPortForChannel (PortType::Midi, 8, false) == 9);
    BOOST_REQUIRE (filter->getChannelPort (0) == 0);
    BOOST_REQUIRE (filter->getChannelPort (1) == 0);
    BOOST_REQUIRE (filter->getChannelPort (9) == 8);

    BOOST_REQUIRE (midiOut->getNumPorts() == 1);
    BOOST_REQUIRE (midiOut->getPortForChannel (PortType::Midi, 0, true) == 0);
    BOOST_REQUIRE (midiOut->getChannelPort (0) == 0);

    BOOST_REQUIRE (graph.connectChannels (PortType::Midi, midiIn->nodeId, 0, filter->nodeId, 0));
    for (int ch = 0; ch < 16; ++ch)
        BOOST_REQUIRE (graph.connectChannels (PortType::Midi, filter->nodeId, ch, midiOut->nodeId, 0));

    graph.rebuild();
}

BOOST_AUTO_TEST_CASE (UndoRemoveKeepsBusesLayout)
{
    auto& context = *element::test::context();
    auto& services = context.services();
    auto& engine = *services.find<EngineService>();
    auto session = context.session();
    if (session->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Undo"), true);

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    const auto node = engine.addPlugin (desc, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (node.isValid());
    const auto uuid = node.getUuid();

    ProcessorPtr object = node.getObject();
    auto layout = object->getAudioProcessor()->getBusesLayout();
    BOOST_REQUIRE_EQUAL (layout.inputBuses.size(), 2);
    for (auto* buses : { &layout.inputBuses, &layout.outputBuses })
        for (auto& bus : *buses)
            bus = AudioChannelSet::mono();
    engine.changeBusesLayout (node, layout);
    BOOST_REQUIRE (object->getAudioProcessor()->getBusesLayout() == layout);

    OwnedArray<UndoableAction> actions;
    RemoveNodeMessage (node).createActions (services, actions);
    BOOST_REQUIRE_EQUAL (actions.size(), 1);
    BOOST_REQUIRE (actions[0]->perform());
    BOOST_REQUIRE (! session->findNodeById (uuid).isValid());
    BOOST_REQUIRE (actions[0]->undo());

    const auto restored = session->findNodeById (uuid);
    BOOST_REQUIRE (restored.isValid());
    ProcessorPtr restoredObject = restored.getObject();
    BOOST_CHECK (restoredObject->getAudioProcessor()->getBusesLayout() == layout);

    engine.removeNode (restored);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_CASE (LoadedNodesHaveVersion)
{
    auto& context = *element::test::context();
    auto& engine = *context.services().find<EngineService>();
    auto session = context.session();

    // Sessions may have nodes that were saved without a version
    const auto graph = Node::createDefaultGraph ("Unversioned");
    for (int i = 0; i < graph.getNumNodes(); ++i)
        graph.getNode (i).data().removeProperty (tags::version, nullptr);
    engine.addGraph (graph, true);

    const auto loaded = session->getGraph (session->getNumGraphs() - 1);
    BOOST_REQUIRE_EQUAL (loaded.getName().toStdString(), "Unversioned");
    BOOST_REQUIRE_GT (loaded.getNumNodes(), 0);
    for (int i = 0; i < loaded.getNumNodes(); ++i)
        BOOST_CHECK_EQUAL (loaded.getNode (i).version(), EL_NODE_VERSION);

    engine.removeGraph (session->getNumGraphs() - 1);
    context.services().find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
