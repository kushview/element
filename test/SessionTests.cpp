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

#include "engine/rootgraph.hpp"
#include "nodes/audioprocessor.hpp"
#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace element;
using namespace juce;

namespace {

juce::StringArray graphNames (const Session& session)
{
    juce::StringArray names;
    for (int i = 0; i < session.getNumGraphs(); ++i)
        names.add (session.getGraph (i).getName());
    return names;
}

/** A plugin with a different number of ports in each version. */
class UpdatedProcessor : public BaseProcessor {
public:
    /** What the installed version of the plugin has. */
    static inline int numParameters = 1;
    static inline int numOutputs = 2;

    UpdatedProcessor()
        : BaseProcessor (BusesProperties()
                             .withInput ("In", AudioChannelSet::stereo())
                             .withOutput ("Out", AudioChannelSet::canonicalChannelSet (numOutputs)))
    {
        for (int i = 0; i < numParameters; ++i)
            addLegacyParameter (new AudioParameterFloat ("p" + String (i), "P" + String (i), 0.f, 1.f, 0.f));
    }

    bool isBusesLayoutSupported (const BusesLayout& layout) const override
    {
        return layout.getMainInputChannels() == 2 && layout.getMainOutputChannels() == numOutputs;
    }
    void processBlock (AudioBuffer<float>&, MidiBuffer&) override {}

    const String getName() const override { return "Updated"; }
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

class UpdatedProvider : public NodeProvider {
public:
    String format() const override { return EL_NODE_FORMAT_NAME; }
    Processor* create (const String& ID) override
    {
        return ID == "test.updated" ? NodeFactory::wrap (new UpdatedProcessor()) : nullptr;
    }
    StringArray findTypes (const FileSearchPath&, bool, bool) override { return {}; }
};

} // namespace

BOOST_AUTO_TEST_SUITE (SessionTests)

BOOST_AUTO_TEST_CASE (MoveGraph)
{
    Context context (RunMode::Standalone);
    auto session = context.session();
    BOOST_REQUIRE (session != nullptr);

    for (const auto* name : { "A", "B", "C" })
        session->addGraph (Node::createDefaultGraph (name), juce::String (name) == "B");

    BOOST_REQUIRE_EQUAL (session->getNumGraphs(), 3);
    BOOST_REQUIRE_EQUAL (session->getActiveGraphIndex(), 1);

    // move the active graph up
    BOOST_REQUIRE (session->moveGraph (1, 0));
    BOOST_REQUIRE (graphNames (*session) == juce::StringArray ({ "B", "A", "C" }));
    BOOST_REQUIRE_EQUAL (session->getActiveGraphIndex(), 0);
    BOOST_REQUIRE_EQUAL (session->getActiveGraph().getName().toStdString(), "B");

    // move the active graph to the end
    BOOST_REQUIRE (session->moveGraph (0, 2));
    BOOST_REQUIRE (graphNames (*session) == juce::StringArray ({ "A", "C", "B" }));
    BOOST_REQUIRE_EQUAL (session->getActiveGraphIndex(), 2);

    // moving another graph keeps the active graph active
    BOOST_REQUIRE (session->moveGraph (0, 1));
    BOOST_REQUIRE (graphNames (*session) == juce::StringArray ({ "C", "A", "B" }));
    BOOST_REQUIRE_EQUAL (session->getActiveGraphIndex(), 2);
    BOOST_REQUIRE_EQUAL (session->getActiveGraph().getName().toStdString(), "B");

    // no-ops
    BOOST_REQUIRE (! session->moveGraph (1, 1));
    BOOST_REQUIRE (! session->moveGraph (0, 3));
    BOOST_REQUIRE (! session->moveGraph (-1, 0));
    BOOST_REQUIRE (graphNames (*session) == juce::StringArray ({ "C", "A", "B" }));
    BOOST_REQUIRE_EQUAL (session->getActiveGraphIndex(), 2);
}

BOOST_AUTO_TEST_CASE (MoveEngineGraph)
{
    Context context (RunMode::Standalone);
    auto engine = context.audio();
    BOOST_REQUIRE (engine != nullptr);

    RootGraph a (context), b (context), c (context);
    for (auto* graph : { &a, &b, &c })
        BOOST_REQUIRE (engine->addGraph (graph));

    BOOST_REQUIRE_EQUAL (a.getEngineIndex(), 0);
    BOOST_REQUIRE_EQUAL (b.getEngineIndex(), 1);
    BOOST_REQUIRE_EQUAL (c.getEngineIndex(), 2);

    engine->setActiveGraphIndex (1);
    BOOST_REQUIRE (engine->moveGraph (1, 2));
    BOOST_REQUIRE_EQUAL (a.getEngineIndex(), 0);
    BOOST_REQUIRE_EQUAL (c.getEngineIndex(), 1);
    BOOST_REQUIRE_EQUAL (b.getEngineIndex(), 2);
    BOOST_REQUIRE (engine->getGraph (2) == &b);
    BOOST_REQUIRE_EQUAL (engine->getActiveGraphIndex(), 2);

    BOOST_REQUIRE (engine->moveGraph (2, 0));
    BOOST_REQUIRE_EQUAL (b.getEngineIndex(), 0);
    BOOST_REQUIRE_EQUAL (a.getEngineIndex(), 1);
    BOOST_REQUIRE_EQUAL (c.getEngineIndex(), 2);
    BOOST_REQUIRE (engine->getGraph (0) == &b);
    BOOST_REQUIRE_EQUAL (engine->getActiveGraphIndex(), 0);

    // no-ops
    BOOST_REQUIRE (! engine->moveGraph (0, 3));
    BOOST_REQUIRE (! engine->moveGraph (1, 1));
    BOOST_REQUIRE (! engine->moveGraph (-1, 0));
    BOOST_REQUIRE_EQUAL (b.getEngineIndex(), 0);
    BOOST_REQUIRE_EQUAL (engine->getActiveGraphIndex(), 0);

    // the engine holds raw pointers: detach before the graphs go out of scope
    for (auto* graph : { &a, &b, &c })
        engine->removeGraph (graph);
}

BOOST_AUTO_TEST_CASE (UpdatedPluginKeepsConnections)
{
    auto& context = *element::test::context();
    auto& engine = *context.services().find<EngineService>();
    auto session = context.session();
    context.plugins().getNodeFactory().add (new UpdatedProvider());

    const auto findNode = [] (const Node& graph, const String& identifier) {
        for (int i = 0; i < graph.getNumNodes(); ++i)
            if (graph.getNode (i).getIdentifier().toString() == identifier)
                return graph.getNode (i);
        return Node();
    };
    const auto port = [] (const Node& node, PortType type, int channel, bool isInput) {
        return node.getObject()->getPortForChannel (type, channel, isInput);
    };

    UpdatedProcessor::numParameters = 1;
    UpdatedProcessor::numOutputs = 2;
    engine.addGraph (Node::createDefaultGraph ("Updated"), true);
    ValueTree data;
    {
        const auto graph = session->getGraph (session->getNumGraphs() - 1);
        PluginDescription desc;
        desc.pluginFormatName = EL_NODE_FORMAT_NAME;
        desc.fileOrIdentifier = "test.updated";
        const auto node = engine.addPlugin (graph, desc);
        BOOST_REQUIRE (node.isValid());
        const auto output = findNode (graph, "audio.output");
        const auto midi = findNode (graph, "midi.input");
        for (int channel : { 0, 1 })
            engine.addConnection (node.getNodeId(), port (node, PortType::Audio, channel, false), output.getNodeId(), port (output, PortType::Audio, channel, true), graph);
        engine.addConnection (midi.getNodeId(), port (midi, PortType::Midi, 0, false), node.getNodeId(), port (node, PortType::Midi, 0, true), graph);
        BOOST_REQUIRE_EQUAL (graph.getNumConnections(), 3);
        data = graph.data().createCopy();
        Node::sanitizeRuntimeProperties (data, true);
    }
    engine.removeGraph (session->getNumGraphs() - 1);

    struct Version {
        int parameters, outputs, connections;
    };
    for (const auto& version : { Version { 1, 2, 3 }, Version { 3, 2, 3 }, Version { 0, 2, 3 }, Version { 1, 4, 3 }, Version { 1, 1, 2 } }) {
        BOOST_TEST_CONTEXT (version.parameters << " parameters, " << version.outputs << " outputs")
        {
            UpdatedProcessor::numParameters = version.parameters;
            UpdatedProcessor::numOutputs = version.outputs;
            engine.addGraph (Node (data.createCopy(), false), true);
            const auto graph = session->getGraph (session->getNumGraphs() - 1);
            const auto node = findNode (graph, "test.updated");
            const auto output = findNode (graph, "audio.output");
            const auto midi = findNode (graph, "midi.input");
            BOOST_REQUIRE_EQUAL (node.getObject()->getNumPorts (PortType::Audio, false), version.outputs);

            const auto connected = [&] (const Node& source, const Node& dest, PortType type, int channel) {
                return Node::connectionExists (graph.getArcsValueTree(), source.getNodeId(), port (source, type, channel, false), dest.getNodeId(), port (dest, type, channel, true), true);
            };
            for (int channel = 0; channel < jmin (2, version.outputs); ++channel)
                BOOST_CHECK (connected (node, output, PortType::Audio, channel));
            BOOST_CHECK (connected (midi, node, PortType::Midi, 0));
            BOOST_CHECK_EQUAL (graph.getNumConnections(), version.connections);

            engine.removeGraph (session->getNumGraphs() - 1);
        }
    }
    context.services().find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
