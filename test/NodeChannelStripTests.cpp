// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/ui.hpp>

#include "testutil.hpp"
#include "ui/nodechannelstrip.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

#include "fixture/PreparedGraph.h"
#include "fixture/TestNode.h"

namespace {

/** Paints the meter of a strip which monitors a node with only an input level. */
Image paintMeter (int numIns, int numOuts, int flowId, float inputLevel)
{
    PreparedGraph fix;
    ProcessorPtr processor = fix.graph.addNode (new TestNode (numIns, numOuts, 0, 0));
    BOOST_REQUIRE (processor != nullptr);
    for (int c = 0; c < numIns; ++c)
        processor->setInputRMS (c, inputLevel, 441000);

    ValueTree data (types::Node);
    data.setProperty (tags::type, "plugin", nullptr);
    data.setProperty (tags::object, processor.get(), nullptr);
    Node node (data, true);
    node.resetPorts();

    NodeChannelStripComponent strip (*et::context()->services().find<GuiService>(), false);
    strip.setSize (100, 400);
    strip.setNode (node);

    ComboBox* flowBox = nullptr;
    for (auto* child : strip.getChildren())
        if (auto* box = dynamic_cast<ComboBox*> (child))
            if (box->indexOfItemId (flowId) >= 0 && box->getItemText (box->indexOfItemId (flowId)) == (flowId == 1 ? "Input" : "Output"))
                flowBox = box;
    BOOST_REQUIRE (flowBox != nullptr);
    flowBox->setSelectedId (flowId, sendNotificationSync);

    BOOST_REQUIRE (inputLevel == 0.f || processor->getInputRMS (0) > 0.f);
    strip.timerCallback();
    auto& meter = strip.getChannelStrip().getSimpleMeter();
    BOOST_REQUIRE (! meter.getLocalBounds().isEmpty());
    return meter.createComponentSnapshot (meter.getLocalBounds());
}

bool sameImage (const Image& a, const Image& b)
{
    for (int y = 0; y < a.getHeight(); ++y)
        for (int x = 0; x < a.getWidth(); ++x)
            if (a.getPixelAt (x, y) != b.getPixelAt (x, y))
                return false;
    return a.getBounds() == b.getBounds();
}

} // namespace

BOOST_AUTO_TEST_SUITE (NodeChannelStripTests)

BOOST_AUTO_TEST_CASE (MeterFollowsSelectedFlow)
{
    constexpr int input = 1, output = 2;
    for (int numOuts : { 1, 2 }) {
        for (int numIns : { 1, 2 }) {
            BOOST_TEST_CONTEXT (numIns << " in, " << numOuts << " out")
            {
                BOOST_CHECK (! sameImage (paintMeter (numIns, numOuts, input, 0.5f), paintMeter (numIns, numOuts, input, 0.f)));
                BOOST_CHECK (sameImage (paintMeter (numIns, numOuts, output, 0.5f), paintMeter (numIns, numOuts, output, 0.f)));
            }
        }
    }

    // a single channel is shown on both sides of the meter
    BOOST_CHECK (sameImage (paintMeter (1, 2, input, 0.5f), paintMeter (2, 2, input, 0.5f)));
}

BOOST_AUTO_TEST_SUITE_END()
