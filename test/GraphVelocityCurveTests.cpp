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

#include "engine/velocitycurve.hpp"
#include "nodes/baseprocessor.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"
#include "ui/graphsettingsview.hpp"
#include "ui/viewhelpers.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (GraphVelocityCurveTests)

BOOST_AUTO_TEST_CASE (CurveIsAppliedWhenChangedAndLoaded)
{
    auto& context = *et::context();
    auto& services = context.services();
    auto session = context.session();
    auto audio = context.audio();
    auto& engine = *services.find<EngineService>();
    while (session->getNumGraphs() > 0)
        engine.removeGraph (0);

    const auto connectMidi = [&engine] (const Node& graph) {
        Node input, output;
        for (int i = 0; i < graph.getNumNodes(); ++i) {
            const auto node = graph.getNode (i);
            if (node.isMidiInputNode())
                input = node;
            else if (node.isMidiOutputNode())
                output = node;
        }
        engine.connect (PortType::Midi, input, 0, output, 0);
        MessageManager::getInstance()->runDispatchLoopUntil (50);
    };

    audio->prepareExternalPlayback (44100.0, 64, 2, 2);
    const auto velocities = [&audio] {
        Array<int> result;
        AudioBuffer<float> buffer (2, 64);
        MidiBuffer midi;
        audio->processExternalBuffers (buffer, midi);
        midi.clear();
        midi.addEvent (MidiMessage::noteOn (1, 60, (uint8) 64), 0);
        audio->processExternalBuffers (buffer, midi);
        for (const auto m : midi)
            if (m.getMessage().isNoteOn())
                result.add (m.getMessage().getVelocity());
        return result;
    };

    engine.addGraph (Node::createDefaultGraph ("Curve"), true);
    connectMidi (session->getActiveGraph());
    BOOST_REQUIRE_EQUAL (velocities().size(), 1);
    BOOST_REQUIRE_EQUAL (velocities()[0], 64);

    // Changed in the graph settings.
    {
        auto* const content = services.find<GuiService>()->content();
        BOOST_REQUIRE (content != nullptr);
        GraphSettingsView view;
        content->addAndMakeVisible (view);
        view.setBounds (0, 0, 400, 800);
        view.stabilizeContent();
        std::function<PropertyComponent*(Component&)> find = [&find] (Component& parent) -> PropertyComponent* {
            for (auto* child : parent.getChildren()) {
                if (auto* property = dynamic_cast<PropertyComponent*> (child))
                    if (property->getName() == "Velocity Curve")
                        return property;
                if (auto* found = find (*child))
                    return found;
            }
            return nullptr;
        };
        auto* const property = dynamic_cast<ChoicePropertyComponent*> (find (view));
        BOOST_REQUIRE (property != nullptr);
        property->setIndex ((int) VelocityCurve::Max);
        content->removeChildComponent (&view);
    }
    BOOST_CHECK_EQUAL (velocities()[0], 127);

    // Loaded in a parallel graph that isn't the active one.
    session->getActiveGraph().setProperty (tags::velocityCurveMode, (int) VelocityCurve::Linear);
    engine.setRootNode (session->getActiveGraph());
    auto parallel = Node::createDefaultGraph ("Parallel");
    parallel.setProperty (tags::renderMode, "parallel");
    parallel.setProperty (tags::velocityCurveMode, (int) VelocityCurve::Max);
    engine.addGraph (parallel, false);
    connectMidi (session->getGraph (1));
    session->getActiveGraph().setProperty (tags::renderMode, "parallel");
    session->data().getChildWithName (tags::graphs).setProperty (tags::active, 0, nullptr);
    engine.sessionReloaded();
    MessageManager::getInstance()->runDispatchLoopUntil (50);
    auto played = velocities();
    played.sort();
    BOOST_REQUIRE_EQUAL (played.size(), 2);
    BOOST_CHECK_EQUAL (played[0], 64);
    BOOST_CHECK_EQUAL (played[1], 127);

    audio->releaseExternalResources();
    engine.removeGraph (1);
    services.find<SessionService>()->resetChanges (true);
}

BOOST_AUTO_TEST_SUITE_END()
