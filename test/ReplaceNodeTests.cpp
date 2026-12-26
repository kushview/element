// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/session.hpp>

#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (ReplaceNodeTests)

BOOST_AUTO_TEST_CASE (KeepsPositions)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();

    engine.addGraph (Node::createDefaultGraph ("Replace"), true);
    const auto graph = session->getActiveGraph();

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;

    const auto replace = [&] (Node& node) {
        const int numNodes = graph.getNumNodes();
        const auto uuid = node.getUuid();
        engine.replace (node, desc);
        BOOST_REQUIRE_EQUAL (graph.getNumNodes(), numNodes);
        node = graph.getNode (numNodes - 1);
        BOOST_REQUIRE (node.isValid() && node.getUuid() != uuid);
    };

    auto node = engine.addPlugin (graph, desc);
    BOOST_REQUIRE (node.isValid());
    node.setPosition (210.0, 120.0);
    node.setRelativePosition (0.25, 0.75);
    BOOST_REQUIRE (! node.hasProperty (tags::windowX));

    // the window was never opened, so it has no position yet
    replace (node);
    BOOST_CHECK (! node.hasProperty (tags::windowX));
    BOOST_CHECK (! node.hasProperty (tags::windowY));

    double x = 0.0, y = 0.0;
    node.getPosition (x, y);
    BOOST_CHECK_EQUAL (x, 210.0);
    BOOST_CHECK_EQUAL (y, 120.0);
    node.getRelativePosition (x, y);
    BOOST_CHECK_EQUAL (x, 0.25);
    BOOST_CHECK_EQUAL (y, 0.75);

    node.setProperty (tags::windowX, 300);
    node.setProperty (tags::windowY, 200);
    replace (node);
    BOOST_CHECK_EQUAL ((int) node.getProperty (tags::windowX), 300);
    BOOST_CHECK_EQUAL ((int) node.getProperty (tags::windowY), 200);

    engine.removeGraph (session->getNumGraphs() - 1);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
