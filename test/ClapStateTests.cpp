// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <memory>

#include <boost/test/unit_test.hpp>

#include <element/processor.hpp>

#include "engine/clapprovider.hpp"

using namespace element;
using namespace juce;

namespace {

std::unique_ptr<Processor> createPlugin()
{
    CLAPProvider provider;
    return std::unique_ptr<Processor> (provider.create (String ("net.kushview.test.clapstate:") + EL_TEST_CLAP_STATE));
}

/** Returns the value of the parameter after loading a state in a new instance. */
float loadedValue (const MemoryBlock& state)
{
    auto node = createPlugin();
    node->setState (state.getData(), (int) state.getSize());
    return node->getParameters()[0]->getValue();
}

} // namespace

BOOST_AUTO_TEST_SUITE (ClapStateTests)

BOOST_AUTO_TEST_CASE (SavesParametersChangedWhenInactiveOrBypassed)
{
    for (const bool bypassed : { false, true }) {
        auto node = createPlugin();
        BOOST_REQUIRE (node != nullptr);
        BOOST_REQUIRE_EQUAL (node->getParameters().size(), 1);
        if (bypassed) {
            node->prepareToRender (44100.0, 512);
            node->suspendProcessing (true);
        }

        node->getParameters()[0]->setValue (0.5f);
        MemoryBlock state;
        node->getState (state);
        BOOST_CHECK_CLOSE (loadedValue (state), 0.5f, 0.01f);

        if (bypassed)
            node->releaseResources();
    }
}

BOOST_AUTO_TEST_CASE (LoadedStateReplacesPendingChanges)
{
    auto node = createPlugin();
    BOOST_REQUIRE (node != nullptr);
    MemoryBlock initial, state;
    node->getState (initial);

    node->getParameters()[0]->setValue (0.5f);
    node->setState (initial.getData(), (int) initial.getSize());
    BOOST_CHECK_EQUAL (node->getParameters()[0]->getValue(), 0.f);

    node->getState (state);
    BOOST_CHECK_EQUAL (loadedValue (state), 0.f);
}

BOOST_AUTO_TEST_SUITE_END()
