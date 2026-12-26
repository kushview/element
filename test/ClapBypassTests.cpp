// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>

#include "engine/clapprovider.hpp"
#include "engine/graphnode.hpp"

using namespace element;
using namespace juce;

#include "fixture/PreparedGraph.h"
#include "fixture/TestNode.h"

namespace {

class SourceNode : public TestNode {
public:
    SourceNode() : TestNode (0, 2, 0, 0) {}
    void render (RenderContext& rc) override
    {
        for (int c = 0; c < 2; ++c)
            FloatVectorOperations::fill (rc.audio.getWritePointer (c), 0.5f, rc.audio.getNumSamples());
    }
};

class SinkNode : public TestNode {
public:
    SinkNode() : TestNode (2, 0, 0, 0) {}
    void render (RenderContext& rc) override { peak = rc.audio.getMagnitude (0, rc.audio.getNumSamples()); }
    float peak = -1.f;
};

} // namespace

BOOST_AUTO_TEST_SUITE (ClapTests)

BOOST_AUTO_TEST_CASE (BypassedInstrumentIsSilent)
{
    PreparedGraph fix;
    auto& graph = fix.graph;

    CLAPProvider provider;
    ProcessorPtr clap = provider.create (String ("net.kushview.test.clap:") + EL_TEST_CLAP);
    BOOST_REQUIRE (clap != nullptr);

    auto* source = new SourceNode();
    auto* sourceSink = new SinkNode();
    auto* clapSink = new SinkNode();
    graph.addNode (source);
    graph.addNode (sourceSink);
    graph.addNode (new SinkNode()); // the buffers of the source are free after this one
    graph.addNode (clap.get());
    graph.addNode (clapSink);
    for (int c = 0; c < 2; ++c) {
        BOOST_REQUIRE (graph.connectChannels (PortType::Audio, source->nodeId, c, sourceSink->nodeId, c));
        BOOST_REQUIRE (graph.connectChannels (PortType::Audio, clap->nodeId, c, clapSink->nodeId, c));
    }
    clap->suspendProcessing (true);
    graph.rebuild();

    AudioSampleBuffer audio (2, 512);
    MidiBuffer midi;
    RenderContext rc (audio, audio, midi, 512);
    for (int i = 0; i < 2; ++i)
        graph.render (rc);

    BOOST_CHECK_EQUAL (sourceSink->peak, 0.5f);
    BOOST_CHECK_EQUAL (clapSink->peak, 0.f);
}

BOOST_AUTO_TEST_SUITE_END()
