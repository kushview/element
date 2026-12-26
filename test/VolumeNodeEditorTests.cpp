// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/gui_basics.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/tags.hpp>
#include <element/ui.hpp>

using namespace juce;

#include "nodes/volumeeditor.hpp"
#include "testutil.hpp"
#include "ui/block.hpp"
#include "ui/channelstrip.hpp"

using namespace element;

namespace {

/** Finds the first visible descendant of a type that also matches a condition. */
template <class Type, class Condition>
Type* findVisible (Component& parent, Condition&& condition)
{
    for (auto* child : parent.getChildren()) {
        if (! child->isVisible())
            continue;
        if (auto* match = dynamic_cast<Type*> (child))
            if (condition (*match))
                return match;
        if (auto* match = findVisible<Type> (*child, condition))
            return match;
    }

    return nullptr;
}

ValueTree makeNodeData()
{
    ValueTree data (types::Node);
    data.setProperty (tags::name, "My Volume", nullptr);
    return data;
}

GuiService& gui()
{
    auto* service = test::context()->services().find<GuiService>();
    BOOST_REQUIRE (service != nullptr);
    return *service;
}

Label* findNameLabel (Component& parent)
{
    return findVisible<Label> (parent, [] (Label& label) { return label.getText() == "My Volume"; });
}

/** Bounds of the channel strip inside the editor. */
Rectangle<int> stripBounds (VolumeNodeEditor& editor)
{
    auto* strip = findVisible<ChannelStripComponent> (editor, [] (auto&) { return true; });
    BOOST_REQUIRE (strip != nullptr);
    return editor.getLocalArea (strip, strip->getLocalBounds());
}

} // namespace

BOOST_AUTO_TEST_SUITE (VolumeNodeEditorTests)

// The plugin window is too narrow to show a title, so the name stays.
BOOST_AUTO_TEST_CASE (StripFillsSpaceBelowName)
{
    VolumeNodeEditor editor (Node (makeNodeData(), true), gui());
    auto* name = findNameLabel (editor);
    BOOST_REQUIRE (name != nullptr);

    for (const int height : { editor.getHeight(), 400 }) {
        editor.setSize (editor.getWidth(), height);
        const auto strip = stripBounds (editor);
        BOOST_CHECK_LE (strip.getY() - name->getBottom(), 2);
        BOOST_CHECK_EQUAL (strip.getBottom(), editor.getHeight());
    }
}

// The block around the editor already shows the node's name.
BOOST_AUTO_TEST_CASE (StripFillsEditorInBlock)
{
    const Node node (makeNodeData(), true);
    VolumeNodeEditor editor (node, gui());
    const auto stripHeight = stripBounds (editor).getHeight();

    BlockComponent block (Node::createDefaultGraph ("Graph"), node, true);
    block.addAndMakeVisible (editor);
    BOOST_CHECK (findNameLabel (editor) == nullptr);
    BOOST_CHECK_EQUAL (editor.getHeight(), stripHeight);

    for (const int height : { editor.getHeight(), 400 }) {
        editor.setSize (editor.getWidth(), height);
        BOOST_CHECK (stripBounds (editor) == editor.getLocalBounds());
    }
}

BOOST_AUTO_TEST_SUITE_END()
