// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/session.hpp>
#include <element/ui.hpp>

#include "messages.hpp"
#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (DuplicatedGraphTests)

BOOST_AUTO_TEST_CASE (RemovesTheNodeOfTheRightGraph)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();
    if (session->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Duplicate"), true);
    const auto root = session->getActiveGraph();

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_GRAPH;
    desc.name = "Nested";
    const auto original = engine.addPlugin (desc, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (original.isGraph());
    desc.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    const auto inside = engine.addPlugin (original, desc);
    services.find<GuiService>()->closeAllPluginWindows (false);
    BOOST_REQUIRE (inside.isValid());

    const int numNodes = root.getNumNodes();
    services.handleMessage (DuplicateNodeMessage (original));
    BOOST_REQUIRE_EQUAL (root.getNumNodes(), numNodes + 1);
    const auto copy = root.getNode (numNodes);
    BOOST_REQUIRE (copy.isGraph());
    BOOST_REQUIRE_EQUAL (copy.getNumNodes(), original.getNumNodes());
    BOOST_CHECK (copy.getUuid() != original.getUuid());
    for (int i = 0; i < copy.getNumNodes(); ++i)
        BOOST_CHECK (copy.getNode (i).getUuid() != original.getNode (i).getUuid());

    // The nodes keep their ids, which are used by the connections of their graph.
    BOOST_CHECK_EQUAL (copy.getNode (copy.getNumNodes() - 1).getNodeId(), inside.getNodeId());

    OwnedArray<UndoableAction> actions;
    RemoveNodeMessage (inside).createActions (services, actions);
    BOOST_REQUIRE_EQUAL (actions.size(), 1);
    const int numInside = original.getNumNodes();
    BOOST_REQUIRE (actions[0]->perform());
    BOOST_CHECK_EQUAL (original.getNumNodes(), numInside - 1);
    BOOST_CHECK_EQUAL (copy.getNumNodes(), numInside);

    engine.removeNode (copy);
    engine.removeNode (original);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
