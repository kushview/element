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

BOOST_AUTO_TEST_SUITE (NestedGraphBlockTests)

BOOST_FIXTURE_TEST_CASE (OnlyShowsNodesOfItsOwnGraph, EditorFixture)
{
    const auto nested = addNode (root, EL_NODE_ID_GRAPH);
    BOOST_REQUIRE (nested.isGraph());
    editor.setNode (root);
    BOOST_REQUIRE_EQUAL (blocks().size(), root.getNumNodes());

    const auto direct = addNode (root, EL_NODE_ID_COMPRESSOR);
    BOOST_CHECK (blockFor (direct) != nullptr);
    BOOST_CHECK_EQUAL (blocks().size(), root.getNumNodes());

    const auto inner = addNode (nested, EL_NODE_ID_COMPRESSOR);
    BOOST_CHECK (blockFor (inner) == nullptr);
    BOOST_CHECK_EQUAL (blocks().size(), root.getNumNodes());
}

BOOST_AUTO_TEST_SUITE_END()
