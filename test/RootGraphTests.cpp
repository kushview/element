// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>

#include <boost/test/unit_test.hpp>

#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/nodefactory.hpp>
#include <element/plugins.hpp>
#include <element/processor.hpp>
#include <element/services.hpp>
#include <element/session.hpp>

#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

#include <element/context.hpp>

#include "engine/rootgraph.hpp"
#include "utils.hpp"

using namespace element;

struct DummyAudioDeviceSetup : DeviceManager::AudioDeviceSetup {
    explicit DummyAudioDeviceSetup (int numIns = 4, int numOuts = 4)
    {
        inputDeviceName = outputDeviceName = "Dummy";
        inputChannels.setRange (0, numIns, true);
        outputChannels.setRange (0, numOuts, true);
        sampleRate = 44100.0;
        bufferSize = 1024;
    }
};

using namespace juce;

namespace {

/** A plugin that can have up to four stereo inputs. */
class ExtraBusProcessor : public BaseProcessor {
public:
    ExtraBusProcessor()
        : BaseProcessor (BusesProperties()
                             .withInput ("In", AudioChannelSet::stereo())
                             .withOutput ("Out", AudioChannelSet::stereo())) {}

    bool canAddBus (bool isInput) const override { return isInput && getBusCount (true) < 4; }
    bool canRemoveBus (bool isInput) const override { return isInput && getBusCount (true) > 1; }
    bool isBusesLayoutSupported (const BusesLayout& layout) const override
    {
        const auto isStereo = [] (const AudioChannelSet& bus) { return bus == AudioChannelSet::stereo(); };
        return std::ranges::all_of (layout.inputBuses, isStereo) && std::ranges::all_of (layout.outputBuses, isStereo);
    }
    void processBlock (AudioBuffer<float>&, MidiBuffer&) override {}

    const String getName() const override { return "Extra Bus"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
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

class ExtraBusProvider : public NodeProvider {
public:
    String format() const override { return EL_NODE_FORMAT_NAME; }
    Processor* create (const String& ID) override
    {
        return ID == "test.extraBus" ? NodeFactory::wrap (new ExtraBusProcessor()) : nullptr;
    }
    StringArray findTypes (const FileSearchPath&, bool, bool) override { return {}; }
};

} // namespace

BOOST_AUTO_TEST_SUITE (RootGraphTests)

BOOST_AUTO_TEST_CASE (Layout)
{
    Context context (RunMode::Standalone);
    {
        RootGraph root (context);
        DummyAudioDeviceSetup setup;
        root.setPlayConfigFor (setup);
        BOOST_REQUIRE (root.getSampleRate() == setup.sampleRate);
        BOOST_REQUIRE (root.getBlockSize() == setup.bufferSize);
        root.clear();
    }
}

BOOST_AUTO_TEST_CASE (LoadsAddedBuses)
{
    auto& context = *element::test::context();
    auto& engine = *context.services().find<EngineService>();
    auto session = context.session();
    context.plugins().getNodeFactory().add (new ExtraBusProvider());
    engine.addGraph (Node::createDefaultGraph ("Buses"), true);
    const int savedIndex = session->getNumGraphs() - 1;
    auto graph = session->getGraph (savedIndex);
    // Only prepared nodes save their state
    ProcessorPtr (graph.getObject())->prepareToRender (44100.0, 512);

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = "test.extraBus";
    auto node = engine.addPlugin (graph, desc);
    BOOST_REQUIRE (node.isValid());
    ProcessorPtr object = node.getObject();
    BOOST_REQUIRE (object->getAudioProcessor()->addBus (true));
    node.resetPorts();
    BOOST_REQUIRE_EQUAL (object->getNumPorts (PortType::Audio, true), 4);

    Node input;
    for (int i = 0; i < graph.getNumNodes(); ++i)
        if (graph.getNode (i).isAudioInputNode())
            input = graph.getNode (i);
    BOOST_REQUIRE (input.isValid());
    const auto sourcePort = input.getObject()->getPortForChannel (PortType::Audio, 0, false);
    const auto destPort = object->getPortForChannel (PortType::Audio, 2, true);
    engine.addConnection (input.getNodeId(), sourcePort, node.getNodeId(), destPort, graph);
    BOOST_REQUIRE (graph.connectionExists (graph.getArcsValueTree(), input.getNodeId(), sourcePort, node.getNodeId(), destPort));

    graph.savePluginState();
    auto data = graph.data().createCopy();
    Node::sanitizeRuntimeProperties (data, true);
    engine.addGraph (Node (data, false), true);

    const auto loaded = session->getGraph (session->getNumGraphs() - 1);
    const auto restored = loaded.getNodeById (node.getNodeId());
    BOOST_REQUIRE (restored.isValid());
    ProcessorPtr restoredObject = restored.getObject();
    BOOST_CHECK_EQUAL (restoredObject->getAudioProcessor()->getBusCount (true), 2);
    BOOST_CHECK_EQUAL (restoredObject->getNumPorts (PortType::Audio, true), 4);
    BOOST_CHECK (loaded.connectionExists (loaded.getArcsValueTree(), input.getNodeId(), sourcePort, node.getNodeId(), destPort, true));

    engine.removeGraph (session->getNumGraphs() - 1);
    engine.removeGraph (savedIndex);
    context.services().find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
