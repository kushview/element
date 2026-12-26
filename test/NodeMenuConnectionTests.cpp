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
#include "ui/contextmenus.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (NodeMenuConnectionTests)

BOOST_AUTO_TEST_CASE (ConnectsInTheGraphOfTheNode)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();
    auto& gui = *services.find<GuiService>();
    if (session->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Menu"), true);
    const auto root = session->getActiveGraph();

    PluginDescription plugin;
    plugin.pluginFormatName = EL_NODE_FORMAT_NAME;
    plugin.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    plugin.name = "Compressor";
    auto nested = plugin;
    nested.fileOrIdentifier = EL_NODE_ID_GRAPH;
    nested.name = "Nested";
    const auto graph = engine.addPlugin (nested, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (graph.isGraph());

    Component sender;
    BOOST_REQUIRE (gui.content() != nullptr);
    gui.content()->addChildComponent (sender);

    for (const auto& target : { root, graph }) {
        const auto source = engine.addPlugin (target, plugin);
        const auto dest = engine.addPlugin (target, plugin);
        BOOST_REQUIRE (source.isValid() && dest.isValid());
        gui.closeAllPluginWindows (false);
        const int rootConnections = root.getNumConnections();

        PortArray ports;
        source.getPorts (ports, PortType::Audio, false);
        BOOST_REQUIRE (! ports.isEmpty());
        NodePopupMenu menu (&sender, source, ports.getFirst());

        std::function<void()> connect;
        for (PopupMenu::MenuItemIterator items (menu); items.next();)
            if (items.getItem().text == "Destinations")
                for (PopupMenu::MenuItemIterator nodes (*items.getItem().subMenu); nodes.next();)
                    if (nodes.getItem().text == dest.getName())
                        for (PopupMenu::MenuItemIterator inputs (*nodes.getItem().subMenu); inputs.next();)
                            if (! connect)
                                connect = inputs.getItem().action;
        BOOST_REQUIRE (connect);
        connect();
        MessageManager::getInstance()->runDispatchLoopUntil (100);

        BOOST_TEST_CONTEXT ("graph: " << target.getName())
        {
            BOOST_CHECK_EQUAL (target.getNumConnections(), target == root ? rootConnections + 1 : 1);
            if (target != root)
                BOOST_CHECK_EQUAL (root.getNumConnections(), rootConnections);
        }
    }

    gui.content()->removeChildComponent (&sender);
    while (root.getNumNodes() > 4)
        engine.removeNode (root.getNode (root.getNumNodes() - 1));
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
