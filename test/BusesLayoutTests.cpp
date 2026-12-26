// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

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
#include "ui/ioconfigurationwindow.hpp"

#include <element/context.hpp>

#include "engine/graphnode.hpp"
#include "nodes/audioprocessor.hpp"
#include "fixture/TestNode.h"

using namespace juce;
using namespace element;

namespace {

/** A minimal AudioProcessor with configurable buses and parameters, used to
    reproduce bus-layout changes on plugin nodes without a real plugin. */
class BusLayoutTestProcessor : public AudioProcessor {
public:
    BusLayoutTestProcessor()
    {
        setPlayConfigDetails (8, 2, 44100.0, 512);
    }

    const String getName() const override { return "BusLayoutTestProcessor"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (AudioBuffer<float>&, MidiBuffer&) override {}
    void processBlock (AudioBuffer<double>&, MidiBuffer&) override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override { return true; }
    bool hasEditor() const override { return false; }
    AudioProcessorEditor* createEditor() override { return nullptr; }
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool silenceInProducesSilenceOut() const override { return true; }
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const String getProgramName (int) override { return "default"; }
    void changeProgramName (int, const String&) override {}

    using AudioProcessor::setBusesLayoutWithoutEnabling;
};

} // namespace

namespace {

/** A plugin that can have from one to four stereo inputs. */
class BusCountProcessor : public BaseProcessor {
public:
    BusCountProcessor()
        : BaseProcessor (BusesProperties()
                             .withInput ("In", AudioChannelSet::stereo())
                             .withOutput ("Out", AudioChannelSet::stereo())) {}

    bool canAddBus (bool isInput) const override { return isInput && getBusCount (true) < 4; }
    bool canRemoveBus (bool isInput) const override { return isInput && getBusCount (true) > 1; }
    void processBlock (AudioBuffer<float>& buffer, MidiBuffer&) override
    {
        enoughChannels = enoughChannels && buffer.getNumChannels() >= getTotalNumInputChannels();
    }

    const String getName() const override { return "Bus Count"; }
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

    bool enoughChannels = true;
};

class BusCountProvider : public NodeProvider {
public:
    String format() const override { return EL_NODE_FORMAT_NAME; }
    Processor* create (const String& ID) override
    {
        return ID == "test.busCount" ? NodeFactory::wrap (new BusCountProcessor()) : nullptr;
    }
    StringArray findTypes (const FileSearchPath&, bool, bool) override { return {}; }
};

TextButton* findButton (Component& parent, const String& text)
{
    for (auto* child : parent.getChildren()) {
        if (auto* button = dynamic_cast<TextButton*> (child))
            if (button->getButtonText() == text)
                return button;
        if (auto* button = findButton (*child, text))
            return button;
    }
    return nullptr;
}

void click (Component& window, const String& text)
{
    auto* button = findButton (window, text);
    BOOST_REQUIRE (button != nullptr);
    button->triggerClick();
    MessageManager::getInstance()->runDispatchLoopUntil (100);
}

} // namespace

BOOST_AUTO_TEST_SUITE (BusesLayoutTests)

/** Reproduces the crash when an input port configuration change shrinks the
    plugin's channel count while connections to the old ports still exist.
    EngineService::changeBusesLayout rebuilds the rendering sequence before
    removing now-illegal connections, so stale arcs feed the GraphBuilder. */
BOOST_AUTO_TEST_CASE (ShrinkInputsBuildsSequenceSafely)
{
    element::Context context;
    GraphNode graph (context);
    graph.setNumPorts (PortType::Audio, 2, true, false);
    graph.setNumPorts (PortType::Audio, 2, false, false);
    graph.setNumPorts (PortType::Midi, 1, true, false);
    graph.setNumPorts (PortType::Midi, 1, false, false);

    auto* proc = new BusLayoutTestProcessor();
    proc->refreshParameterList();
    for (int i = 0; i < 8; ++i)
        proc->addParameter (new AudioParameterFloat ({ "p" + String (i) }, "Param " + String (i), 0.f, 1.f, 0.f));

    ProcessorPtr node = graph.addNode (new AudioProcessorNode (proc));
    BOOST_REQUIRE (node != nullptr);

    graph.prepareToRender (44100.0, 512);

    // Port order for AudioProcessorNode: [audio ins, audio outs, controls, midi]
    // 8 ins + 2 outs + 8 params = 18 ports: idx 0..7 in; 8,9 out; 10..17 control
    BOOST_REQUIRE (node->getNumPorts (PortType::Audio, true) == 8);
    BOOST_REQUIRE (node->getNumPorts (PortType::Audio, false) == 2);
    BOOST_REQUIRE (node->getNumPorts (PortType::Control, true) == 8);

    // Connect a source node's audio out to the plugin's LAST audio input
    // (port 7). Shrinking 8 ins -> 2 renumbers port 7 into the Control range,
    // so this arc becomes stale in the worst possible way.
    auto* srcNode = new TestNode (2, 1, 1, 1);
    srcNode->refreshPorts();
    ProcessorPtr src = graph.addNode (srcNode);

    const auto srcPort = src->getPortForChannel (PortType::Audio, 0, false);
    const auto dstPort = node->getPortForChannel (PortType::Audio, 7, true);
    BOOST_REQUIRE (graph.addConnection (src->nodeId, srcPort, node->nodeId, dstPort));

    // Shrink the plugin to 1-in/1-out, exactly as the I/O configuration window does.
    AudioProcessor::BusesLayout layout;
    layout.inputBuses.add (AudioChannelSet::mono());
    layout.outputBuses.add (AudioChannelSet::mono());
    proc->setBusesLayoutWithoutEnabling (layout);

    // Mirror EngineService::changeBusesLayout exactly: after port renumbering,
    // release + re-prepare the graph, which rebuilds the rendering sequence
    // synchronously BEFORE removeIllegalConnections() runs. A stale arc into
    // audio_in_8 now points at a Control port; GraphBuilder builds
    // BindParameterOp with a null source parameter and crashes in its ctor.
    node->refreshPorts();
    graph.releaseResources();
    graph.prepareToRender (44100.0, 512);

    BOOST_CHECK (true); // reaching here means no crash
}

BOOST_AUTO_TEST_CASE (AddAndRemoveBuses)
{
    auto& context = *element::test::context();
    auto& engine = *context.services().find<EngineService>();
    if (context.session()->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Buses"), true);
    context.plugins().getNodeFactory().add (new BusCountProvider());

    PluginDescription desc;
    desc.name = "Bus Count";
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = "test.busCount";
    const auto node = engine.addPlugin (desc, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (node.isValid());
    ProcessorPtr object = node.getObject();
    auto* proc = dynamic_cast<BusCountProcessor*> (object->getAudioProcessor());
    BOOST_REQUIRE (proc != nullptr);
    ProcessorPtr graph = node.getParentGraph().getObject();
    graph->prepareToRender (44100.0, 512);
    const bool wasSuspended = graph->isSuspended();

    const auto check = [&] (int numBuses) {
        BOOST_CHECK_EQUAL (proc->getBusCount (true), numBuses);
        BOOST_CHECK_EQUAL (object->getNumPorts (PortType::Audio, true), proc->getTotalNumInputChannels());
        PortArray ports;
        node.getAudioInputs (ports);
        BOOST_CHECK_EQUAL (ports.size(), proc->getTotalNumInputChannels());
        BOOST_CHECK_EQUAL (graph->isSuspended(), wasSuspended);

        AudioSampleBuffer audio (2, 512);
        MidiBuffer midi;
        RenderContext rc (audio, audio, midi, 512);
        graph->render (rc);
        BOOST_CHECK (proc->enoughChannels);
    };

    {
        IOConfigurationWindow window (context, node, *proc);
        click (window, "+");
        check (2);
        auto* apply = findButton (window, "Apply");
        BOOST_REQUIRE (apply != nullptr);
        BOOST_CHECK (apply->isEnabled());
        click (window, "+");
        check (3);
        click (window, "-");
        check (2);
    }

    engine.removeNode (node);
    context.services().find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()