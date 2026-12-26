// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <vector>

#include <element/juce/gui_extra.hpp>
#include <element/node.hpp>
#include <element/tags.hpp>

using namespace juce;

#include "nodes/scriptnode.hpp"
#include "ui/block.hpp"
#include "ui/grapheditorcomponent.hpp"

using namespace element;

namespace {

/** Replaces a node's port model the way the graph manager does when the
    processor's ports change. */
void syncPorts (ValueTree data, ScriptNode& script)
{
    script.refreshPorts();
    data.removeChild (data.getChildWithName (tags::ports), nullptr);
    data.addChild (script.createPortsData(), -1, nullptr);
}

/** Indexes of the ports drawn on a block. */
std::vector<int> drawnPorts (const BlockComponent& block, bool inputs)
{
    std::vector<int> result;
    for (auto* child : block.getChildren())
        if (auto* pin = dynamic_cast<PortComponent*> (child))
            if (pin->isInput() == inputs)
                result.push_back ((int) pin->getPortIndex());
    return result;
}

/** Indexes of the ports the model says a block should draw. */
std::vector<int> visiblePorts (const Node& node, bool inputs)
{
    std::vector<int> result;
    for (int i = 0; i < node.getNumPorts(); ++i) {
        const auto port = node.getPort (i);
        if (port.isInput() == inputs && ! port.isHiddenOnBlock())
            result.push_back (i);
    }
    return result;
}

} // namespace

BOOST_AUTO_TEST_SUITE (BlockComponentTests)

// Switching from Amp to Test Tone changes which ports are visible, but not how
// many: three inputs and two outputs both before and after.
BOOST_AUTO_TEST_CASE (PortsFollowModelWhenCountIsUnchanged)
{
    ReferenceCountedObjectPtr<ScriptNode> script = new ScriptNode();

    ValueTree data (types::Node);
    data.setProperty (tags::id, 1, nullptr)
        .setProperty (tags::type, "plugin", nullptr)
        .setProperty (tags::object, script.get(), nullptr);
    ValueTree nodes (tags::nodes);
    nodes.addChild (data, -1, nullptr);

    const Node node (data, true);
    syncPorts (data, *script);

    // New nodes start with their control ports hidden.
    for (int i = 0; i < node.getNumPorts(); ++i)
        if (node.getPort (i).getType() == PortType::Control)
            node.getPort (i).setHiddenOnBlock (true);

    auto graph = Node::createDefaultGraph ("Graph");
    graph.data().removeChild (graph.data().getChildWithName (tags::nodes), nullptr);

    GraphEditorComponent editor;
    editor.setNode (graph);
    auto* block = new BlockComponent (graph, node, true);
    editor.addAndMakeVisible (block);
    graph.data().removeChild (graph.data().getChildWithName (tags::nodes), nullptr);
    graph.data().addChild (nodes, -1, nullptr);

    const auto inputsBefore = visiblePorts (node, true);
    const auto outputsBefore = visiblePorts (node, false);
    BOOST_TEST (drawnPorts (*block, true) == inputsBefore, boost::test_tools::per_element());
    BOOST_TEST (drawnPorts (*block, false) == outputsBefore, boost::test_tools::per_element());

    int testTone = -1;
    for (int i = 0; i < script->getNumPrograms(); ++i)
        if (script->getProgramName (i) == "Test Tone")
            testTone = i;
    BOOST_REQUIRE_GE (testTone, 0);
    script->setCurrentProgram (testTone);
    syncPorts (data, *script);

    const auto inputs = visiblePorts (node, true);
    const auto outputs = visiblePorts (node, false);
    BOOST_REQUIRE_EQUAL (inputs.size(), inputsBefore.size());
    BOOST_REQUIRE_EQUAL (outputs.size(), outputsBefore.size());
    BOOST_REQUIRE (outputs != outputsBefore);
    BOOST_TEST (drawnPorts (*block, true) == inputs, boost::test_tools::per_element());
    BOOST_TEST (drawnPorts (*block, false) == outputs, boost::test_tools::per_element());
}

BOOST_AUTO_TEST_SUITE_END()
