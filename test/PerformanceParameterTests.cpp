// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/services.hpp>
#include <element/session.hpp>

#include "pluginprocessor.hpp"

using namespace element;

BOOST_AUTO_TEST_SUITE (PerformanceParameterTests)

namespace {

struct Fixture {
    Fixture()
    {
        plugin.prepareToPlay (44100.0, 512);
        update();

        auto& services = *plugin.getServices();
        node = services.find<EngineService>()->addNode (EL_NODE_ID_COMPRESSOR);
        BOOST_REQUIRE (node.isValid());
        BOOST_REQUIRE (node.getObject() != nullptr);
        BOOST_REQUIRE (node.getObject()->getParameters().size() > 1);
    }

    /** Runs the update that the plugin leaves pending for the message thread. */
    void update() { ((juce::AsyncUpdater&) plugin).handleUpdateNowIfNeeded(); }

    PerformanceParameter& parameter (int index)
    {
        return *dynamic_cast<PerformanceParameter*> (plugin.getParameters()[index]);
    }

    void checkBound (int index, int nodeParameter)
    {
        BOOST_CHECK (parameter (index).haveNode());
        BOOST_CHECK (parameter (index).getNode().getUuid() == node.getUuid());
        BOOST_CHECK_EQUAL (parameter (index).getBoundParameter(), nodeParameter);

        const auto bound = parameter (index).getNode();
        BOOST_REQUIRE (bound.getObject() != nullptr);
        auto target = bound.getObject()->getParameters()[nodeParameter];
        for (const float value : { 0.25f, 0.75f }) {
            parameter (index).setValue (value);
            BOOST_CHECK_CLOSE (target->getValue(), value, 0.1f);
        }
    }

    juce::ScopedJuceInitialiser_GUI gui;
    PluginProcessor plugin;
    Node node;
};

} // namespace

BOOST_FIXTURE_TEST_CASE (KeptWhenSampleRateChanges, Fixture)
{
    parameter (2).bindToNode (node, 1);
    checkBound (2, 1);

    const ProcessorPtr oldObject = node.getObject();
    plugin.prepareToPlay (48000.0, 512);
    update();
    BOOST_REQUIRE (oldObject.get() != node.getObject());
    checkBound (2, 1);
}

BOOST_FIXTURE_TEST_CASE (UnlinkedStaysUnlinked, Fixture)
{
    parameter (2).bindToNode (node, 1);
    juce::MemoryBlock state;
    plugin.getStateInformation (state);

    parameter (2).clearNode();
    plugin.prepareToPlay (48000.0, 512);
    update();
    BOOST_CHECK (! parameter (2).haveNode());
}

BOOST_FIXTURE_TEST_CASE (RestoredWithState, Fixture)
{
    parameter (2).bindToNode (node, 1);
    juce::MemoryBlock state;
    plugin.getStateInformation (state);
    parameter (2).clearNode();

    // Hosts can prepare or save the plugin before the restored state is applied.
    plugin.setStateInformation (state.getData(), (int) state.getSize());
    plugin.prepareToPlay (48000.0, 512);
    juce::MemoryBlock saved;
    plugin.getStateInformation (saved);
    update();
    checkBound (2, 1);
}

BOOST_AUTO_TEST_SUITE_END()
