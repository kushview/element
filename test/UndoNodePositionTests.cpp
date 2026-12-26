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

#include "messages.hpp"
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

BOOST_AUTO_TEST_SUITE (UndoNodePositionTests)

BOOST_FIXTURE_TEST_CASE (UndoRemoveRestoresPosition, EditorFixture)
{
    editor.setNode (root);
    auto node = addNode (root, EL_NODE_ID_COMPRESSOR);
    const auto uuid = node.getUuid();
    node.setPosition (210.0, 130.0);
    editor.updateComponents();
    BOOST_REQUIRE (blockFor (node) != nullptr);
    BOOST_REQUIRE (blockFor (node)->getPosition() == Point<int> (210, 130));

    OwnedArray<UndoableAction> actions;
    RemoveNodeMessage (node).createActions (services, actions);
    BOOST_REQUIRE_EQUAL (actions.size(), 1);
    BOOST_REQUIRE (actions[0]->perform());
    editor.stabilizeNodes();
    BOOST_REQUIRE (! session->findNodeById (uuid).isValid());
    BOOST_REQUIRE (actions[0]->undo());

    node = session->findNodeById (uuid);
    BOOST_REQUIRE (node.isValid());
    double x = 0.0, y = 0.0;
    node.getPosition (x, y);
    BOOST_CHECK_EQUAL (x, 210.0);
    BOOST_CHECK_EQUAL (y, 130.0);
    BOOST_REQUIRE (blockFor (node) != nullptr);
    BOOST_CHECK_EQUAL (blockFor (node)->getX(), 210);
    BOOST_CHECK_EQUAL (blockFor (node)->getY(), 130);
}

BOOST_AUTO_TEST_SUITE_END()
