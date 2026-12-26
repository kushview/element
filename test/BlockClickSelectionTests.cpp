// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/session.hpp>
#include <element/ui.hpp>
#include <element/ui/content.hpp>

#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"
#include "ui/block.hpp"
#include "ui/grapheditorcomponent.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

namespace {

/** A graph editor showing its own graphs inside the application content. */
struct EditorFixture {
    EditorFixture()
    {
        if (session->getNumGraphs() == 0)
            engine.addGraph (Node::createDefaultGraph ("Editor"), true);
        root = session->getActiveGraph();
        numNodes = root.getNumNodes();
        BOOST_REQUIRE (gui.content() != nullptr);
        gui.content()->addChildComponent (editor);
    }

    ~EditorFixture()
    {
        editor.setNode (Node());
        gui.content()->removeChildComponent (&editor);
        while (root.getNumNodes() > numNodes)
            engine.removeNode (root.getNode (root.getNumNodes() - 1));
        services.find<SessionService>()->resetChanges (true);
    }

    Node addNode (const Node& graph, const String& identifier)
    {
        PluginDescription desc;
        desc.pluginFormatName = EL_NODE_FORMAT_NAME;
        desc.fileOrIdentifier = identifier;
        desc.name = "Node";
        const auto node = engine.addPlugin (graph, desc);
        gui.closeAllPluginWindows (false);
        BOOST_REQUIRE (node.isValid());
        return node;
    }

    Array<BlockComponent*> blocks()
    {
        Array<BlockComponent*> result;
        for (auto* child : editor.getChildren())
            if (auto* block = dynamic_cast<BlockComponent*> (child))
                result.add (block);
        return result;
    }

    BlockComponent* blockFor (const Node& node)
    {
        for (auto* block : blocks())
            if (block->getNode() == node)
                return block;
        return nullptr;
    }

    Context& context { *et::context() };
    Services& services { context.services() };
    SessionPtr session { context.session() };
    EngineService& engine { *services.find<EngineService>() };
    GuiService& gui { *services.find<GuiService>() };
    GraphEditorComponent editor;
    Node root;
    int numNodes = 0;
};

} // namespace

BOOST_AUTO_TEST_SUITE (BlockClickSelectionTests)

BOOST_FIXTURE_TEST_CASE (ClickingASelectedBlock, EditorFixture)
{
    const auto nodeA = addNode (root, EL_NODE_ID_COMPRESSOR);
    const auto nodeB = addNode (root, EL_NODE_ID_COMPRESSOR);
    editor.setNode (root);
    auto* const blockA = blockFor (nodeA);
    auto* const blockB = blockFor (nodeB);
    BOOST_REQUIRE (blockA != nullptr && blockB != nullptr);

    const auto event = [] (BlockComponent* block, int mods, bool dragged) {
        const auto now = Time::getCurrentTime();
        const Point<float> down (20.f, 20.f);
        return MouseEvent (Desktop::getInstance().getMainMouseSource(), dragged ? down.translated (30.f, 0.f) : down, ModifierKeys (mods | ModifierKeys::leftButtonModifier), 0.f, 0.f, 0.f, 0.f, 0.f, block, block, now, down, now, 1, dragged);
    };
    const auto click = [&event] (BlockComponent* block, int mods) {
        block->mouseDown (event (block, mods, false));
        block->mouseUp (event (block, mods, false));
    };

    click (blockA, 0);
    BOOST_CHECK (blockA->isSelected() && ! blockB->isSelected());
    click (blockB, ModifierKeys::commandModifier);
    BOOST_CHECK (blockA->isSelected() && blockB->isSelected());

    // dragging a selected block keeps the whole selection
    editor.onBlockMoved = [] (BlockComponent&) {};
    blockA->mouseDown (event (blockA, 0, false));
    blockA->mouseDrag (event (blockA, 0, true));
    blockA->mouseUp (event (blockA, 0, true));
    BOOST_CHECK (blockA->isSelected() && blockB->isSelected());

    click (blockB, ModifierKeys::commandModifier);
    BOOST_CHECK (blockA->isSelected() && ! blockB->isSelected());

    click (blockB, ModifierKeys::commandModifier);
    click (blockA, 0);
    BOOST_CHECK (blockA->isSelected() && ! blockB->isSelected());
}

BOOST_AUTO_TEST_SUITE_END()
