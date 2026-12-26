// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>
#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/nodefactory.hpp>
#include <element/plugins.hpp>
#include <element/processor.hpp>
#include <element/services.hpp>
#include <element/session.hpp>

#include "nodes/audioprocessor.hpp"
#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace element;
using namespace juce;

namespace {

/** A plugin that supports any channel layout. */
class AnyLayoutProcessor : public BaseProcessor {
public:
    AnyLayoutProcessor()
        : BaseProcessor (BusesProperties()
                             .withInput ("In", AudioChannelSet::stereo())
                             .withOutput ("Out", AudioChannelSet::stereo())) {}

    bool isBusesLayoutSupported (const BusesLayout&) const override { return true; }
    void processBlock (AudioBuffer<float>&, MidiBuffer&) override {}

    const String getName() const override { return "Any Layout"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const String getProgramName (int) override { return {}; }
    void changeProgramName (int, const String&) override {}
    void getStateInformation (MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
    void fillInPluginDescription (PluginDescription& desc) const override { desc.name = getName(); }
};

class AnyLayoutNode : public AudioProcessorNode {
public:
    AnyLayoutNode() : AudioProcessorNode (0, new AnyLayoutProcessor()) {}
    using Processor::triggerPortReset;
};

class AnyLayoutProvider : public NodeProvider {
public:
    String format() const override { return EL_NODE_FORMAT_NAME; }
    Processor* create (const String& ID) override
    {
        return ID == "test.anyLayout" ? new AnyLayoutNode() : nullptr;
    }
    StringArray findTypes (const FileSearchPath&, bool, bool) override { return {}; }
};

} // namespace

BOOST_AUTO_TEST_SUITE (NodeTests)

BOOST_AUTO_TEST_CASE (Ctors)
{
    Node node;
    BOOST_REQUIRE (! node.isValid());
    node = element::Node (types::Node);
    BOOST_REQUIRE (node.getName().isNotEmpty());
    BOOST_REQUIRE (node.getNodeType() == types::Node);
    BOOST_REQUIRE (node.getUuidString().isNotEmpty());
    BOOST_REQUIRE (! node.getUuid().isNull());

    node = element::Node (node.data().createCopy(), false);
    BOOST_REQUIRE (node.getName().isNotEmpty());
    BOOST_REQUIRE (node.getNodeType() == types::Node);
    BOOST_REQUIRE (node.getUuidString().isNotEmpty());
    BOOST_REQUIRE (! node.getUuid().isNull());
}

BOOST_AUTO_TEST_CASE (DefaultGraph)
{
    auto node = Node::createDefaultGraph ("CustomName");
    BOOST_REQUIRE_EQUAL (node.getName().toStdString(), "CustomName");
    BOOST_REQUIRE_EQUAL (node.getNumNodes(), 4);
    for (int i = 0; i < node.getNumNodes(); ++i)
        BOOST_REQUIRE (! node.getNode (i).getUuid().isNull());
    node = Node::createDefaultGraph();
    BOOST_REQUIRE (node.getName().isEmpty());
}

BOOST_AUTO_TEST_CASE (HiddenInMixer)
{
    Node node (types::Node);
    BOOST_REQUIRE (! node.isHiddenInMixer());
    node.setHiddenInMixer (true);
    BOOST_REQUIRE (node.isHiddenInMixer());
    node.setHiddenInMixer (false);
    BOOST_REQUIRE (! node.isHiddenInMixer());
}

BOOST_AUTO_TEST_CASE (HiddenBlockPorts)
{
    Node node (types::Node);
    auto ports = node.getPortsValueTree();
    for (int i = 0; i < 16; ++i) {
        Port port;
        auto vtPort = port.data();
        vtPort.setProperty (tags::index, i, nullptr)
            .setProperty (tags::type, "audio", nullptr)
            .setProperty (tags::symbol, String ("symbol_in_") + String (i), nullptr)
            .setProperty (tags::flow, "input", nullptr);
        ports.appendChild (vtPort, nullptr);
    }

    for (int i = 16; i < 32; ++i) {
        Port port;
        auto vtPort = port.data();
        vtPort.setProperty (tags::index, i, nullptr)
            .setProperty (tags::type, "audio", nullptr)
            .setProperty (tags::symbol, String ("symbol_out_") + String (i - 16), nullptr)
            .setProperty (tags::flow, "output", nullptr);
        ports.appendChild (vtPort, nullptr);
    }

    for (int i = 8; i < 16; ++i) {
        auto port = node.getPort (i);
        port.setHiddenOnBlock (true);
    }

    auto port = node.getPort (0);
    BOOST_REQUIRE_MESSAGE (! port.isHiddenOnBlock(), "Unmodified should not be hidden on block");

    port = node.getPort (10);
    BOOST_REQUIRE_MESSAGE (port.isHiddenOnBlock(),
                           port.symbol().toStdString() + std::string (" Should be hidden on block"));
    port.setHiddenOnBlock (false);
    BOOST_REQUIRE_MESSAGE (! port.isHiddenOnBlock(), "Modified should not be hidden on block");
}

BOOST_AUTO_TEST_CASE (LayoutChangeKeepsConnections)
{
    auto& context = *element::test::context();
    auto& engine = *context.services().find<EngineService>();
    auto session = context.session();
    context.plugins().getNodeFactory().add (new AnyLayoutProvider());

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = "test.anyLayout";

    for (const bool async : { false, true }) {
        engine.addGraph (Node::createDefaultGraph ("Layout"), true);
        const int index = session->getNumGraphs() - 1;
        const auto graph = session->getGraph (index);
        const auto node = engine.addPlugin (graph, desc);
        BOOST_REQUIRE (node.isValid());
        Node output, midiInput;
        for (int i = 0; i < graph.getNumNodes(); ++i) {
            const auto child = graph.getNode (i);
            if (child.isAudioOutputNode())
                output = child;
            else if (child.isMidiInputNode())
                midiInput = child;
        }
        BOOST_REQUIRE (output.isValid() && midiInput.isValid());

        const auto port = [] (const Node& n, PortType type, int channel, bool isInput) {
            return n.getObject()->getPortForChannel (type, channel, isInput);
        };
        const auto connected = [&] (int source, int dest) {
            return Node::connectionExists (graph.getArcsValueTree(), node.getNodeId(), port (node, PortType::Audio, source, false), output.getNodeId(), port (output, PortType::Audio, dest, true));
        };

        for (int channel : { 0, 1 })
            engine.addConnection (node.getNodeId(), port (node, PortType::Audio, channel, false), output.getNodeId(), port (output, PortType::Audio, channel, true), graph);
        engine.addConnection (midiInput.getNodeId(), port (midiInput, PortType::Midi, 0, false), node.getNodeId(), port (node, PortType::Midi, 0, true), graph);
        BOOST_REQUIRE_EQUAL (graph.getNumConnections(), 3);

        // One input less moves all the ports after it
        auto* proc = ProcessorPtr (node.getObject())->getAudioProcessor();
        auto layout = proc->getBusesLayout();
        layout.inputBuses.set (0, AudioChannelSet::mono());
        if (async) {
            BOOST_REQUIRE (proc->setBusesLayout (layout));
            dynamic_cast<AnyLayoutNode&> (*node.getObject()).triggerPortReset();
            MessageManager::getInstance()->runDispatchLoopUntil (50);
        } else {
            engine.changeBusesLayout (node, layout);
        }
        BOOST_REQUIRE_EQUAL (node.getObject()->getNumPorts (PortType::Audio, true), 1);

        BOOST_CHECK (connected (0, 0));
        BOOST_CHECK (connected (1, 1));
        BOOST_CHECK (! connected (1, 0));
        BOOST_CHECK (Node::connectionExists (graph.getArcsValueTree(), midiInput.getNodeId(), port (midiInput, PortType::Midi, 0, false), node.getNodeId(), port (node, PortType::Midi, 0, true)));
        BOOST_CHECK_EQUAL (graph.getNumConnections(), 3);

        engine.removeGraph (index);
    }
    context.services().find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
