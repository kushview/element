// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/audioengine.hpp>
#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/node.hpp>
#include <element/services.hpp>
#include <element/session.hpp>

#include "engine/graphnode.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (MissingPluginTests)

BOOST_AUTO_TEST_CASE (SavingKeepsItsSettings)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto& engine = *services.find<EngineService>();

    ValueTree data (types::Node);
    data.setProperty (tags::id, 20, nullptr);
    data.setProperty (tags::type, "plugin", nullptr);
    data.setProperty (tags::format, "VST3", nullptr);
    data.setProperty (tags::identifier, "/missing/Plugin.vst3", nullptr);
    data.setProperty (tags::name, "Missing", nullptr);
    data.setProperty (tags::state, "4.abcd", nullptr);
    data.setProperty (tags::program, 5, nullptr);
    data.setProperty (tags::bypass, true, nullptr);
    data.setProperty (tags::mute, true, nullptr);
    data.setProperty (tags::muteInput, true, nullptr);
    data.setProperty (tags::midiProgram, 3, nullptr);
    data.setProperty (tags::midiProgramsEnabled, true, nullptr);
    data.setProperty (tags::globalMidiPrograms, false, nullptr);
    data.setProperty (tags::midiProgramsState, "programs", nullptr);
    data.setProperty (tags::oversamplingFactor, 4, nullptr);
    data.setProperty (tags::delayCompensation, 12.0, nullptr);

    auto graph = Node::createDefaultGraph ("Missing");
    const Node saved (data, true);
    const auto uuid = saved.getUuid();
    graph.getNodesValueTree().addChild (data, -1, nullptr);
    const auto numGraphs = session->getNumGraphs();
    engine.addGraph (graph, true);
    BOOST_REQUIRE_EQUAL (session->getNumGraphs(), numGraphs + 1);

    const auto node = session->findNodeById (uuid);
    BOOST_REQUIRE (node.isValid());
    BOOST_REQUIRE (node.isMissing());
    BOOST_REQUIRE (node.getObject() != nullptr);

    // The state of a node is only saved once it is prepared.
    context.audio()->prepareExternalPlayback (44100.0, 512, 2, 2);
    auto* const processor = dynamic_cast<GraphNode*> (session->getActiveGraph().getObject());
    BOOST_REQUIRE (processor != nullptr && processor->prepared());

    const auto before = node.data().createCopy();

    session->saveGraphState();

    for (const auto& property : { tags::state, tags::program, tags::bypass, tags::mute, tags::muteInput, tags::midiProgram, tags::midiProgramsEnabled, tags::globalMidiPrograms, tags::midiProgramsState, tags::oversamplingFactor, tags::delayCompensation }) {
        BOOST_TEST_CONTEXT (property.toString())
        BOOST_CHECK_EQUAL (node.getProperty (property).toString(), before[property].toString());
    }

    context.audio()->releaseExternalResources();
    engine.removeGraph (session->getNumGraphs() - 1);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
