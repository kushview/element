// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/midimapping.hpp>
#include <element/node.hpp>
#include <element/processor.hpp>
#include <element/services.hpp>
#include <element/session.hpp>

#include "engine/mappingengine.hpp"
#include "messages.hpp"
#include "nodes/baseprocessor.hpp"
#include "services/mappingservice.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (MappingUndoTests)

BOOST_AUTO_TEST_CASE (MappingFollowsRemovedAndRestoredNode)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();
    if (session->getNumGraphs() == 0)
        engine.addGraph (Node::createDefaultGraph ("Mapping"), true);

    PluginDescription desc;
    desc.pluginFormatName = EL_NODE_FORMAT_NAME;
    desc.fileOrIdentifier = EL_NODE_ID_COMPRESSOR;
    auto node = engine.addPlugin (desc, true, 0.5f, 0.5f, true);
    BOOST_REQUIRE (node.isValid());
    const auto uuid = node.getUuid();

    const auto send = [&context] (int value) {
        context.mapping().process ("device", MidiMessage::controllerEvent (1, 20, value));
    };
    const auto mapping = MidiMapping::fromCapture (
        "device", MidiMessage::controllerEvent (1, 20, 0), "parameter", uuid, 0);
    session->addMidiMapping (mapping);
    services.find<MappingService>()->refresh();

    ProcessorPtr removed = node.getObject();
    send (127);
    BOOST_REQUIRE_CLOSE (removed->getParameters()[0]->getValue(), 1.0f, 0.1f);

    OwnedArray<UndoableAction> actions;
    RemoveNodeMessage (node).createActions (services, actions);
    BOOST_REQUIRE_EQUAL (actions.size(), 1);
    node = Node();
    BOOST_REQUIRE (actions.getFirst()->perform());
    BOOST_REQUIRE (! session->findNodeById (uuid).isValid());

    // Nothing else should keep the processor of a removed node alive.
    BOOST_CHECK_EQUAL (removed->getReferenceCount(), 1);
    send (0);
    BOOST_CHECK_CLOSE (removed->getParameters()[0]->getValue(), 1.0f, 0.1f);

    BOOST_REQUIRE (actions.getFirst()->undo());
    node = session->findNodeById (uuid);
    BOOST_REQUIRE (node.isValid());
    ProcessorPtr restored = node.getObject();
    BOOST_REQUIRE (restored != nullptr && restored != removed);
    send (0);
    BOOST_CHECK_SMALL (restored->getParameters()[0]->getValue(), 0.001f);

    session->removeMidiMapping (mapping);
    engine.removeNode (node);
    services.find<MappingService>()->refresh();
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
