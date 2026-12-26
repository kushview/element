// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/audioengine.hpp>
#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/processor.hpp>
#include <element/services.hpp>
#include <element/session.hpp>
#include <element/ui.hpp>
#include <element/ui/content.hpp>

#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (GraphWindowTests)

BOOST_AUTO_TEST_CASE (WindowsCloseWithTheirGraph)
{
    if (Desktop::getInstance().getDisplays().getPrimaryDisplay() == nullptr)
        return; // windows can't be created without a display

    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();
    auto& gui = *services.find<GuiService>();
    if (session->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Windows"), true);

    PluginDescription plugin;
    plugin.pluginFormatName = EL_NODE_FORMAT_NAME;
    plugin.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    auto nested = plugin;
    nested.fileOrIdentifier = EL_NODE_ID_GRAPH;
    nested.name = "Nested";

    // A graph inside another graph.
    const auto graph = engine.addPlugin (nested, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (graph.isGraph());
    auto node = engine.addPlugin (graph, plugin);
    BOOST_REQUIRE (node.isValid());
    gui.presentPluginWindow (node);
    BOOST_REQUIRE_EQUAL (gui.getNumPluginWindows(), 1);
    engine.removeNode (graph);
    BOOST_CHECK_EQUAL (gui.getNumPluginWindows(), 0);
    gui.closeAllPluginWindows (false);

    // A root graph. Windows of other graphs stay open.
    auto other = engine.addPlugin (plugin, true, 0.5f, 0.5f, true);
    gui.presentPluginWindow (other);
    const auto otherGraph = session->getActiveGraph();
    engine.addGraph (Node::createDefaultGraph ("Removed"), true);
    node = engine.addPlugin (plugin, true, 0.5f, 0.5f, true);
    gui.presentPluginWindow (node);
    BOOST_REQUIRE_EQUAL (gui.getNumPluginWindows(), 2);
    engine.removeGraph (session->getActiveGraphIndex());
    BOOST_CHECK (gui.getPluginWindow (node) == nullptr);
    BOOST_CHECK (gui.getPluginWindow (other) != nullptr);

    gui.closeAllPluginWindows (false);
    engine.removeNode (other);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
