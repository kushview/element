// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/processor.hpp>

using namespace juce;
using namespace element;

#include "fixture/TestNode.h"

BOOST_AUTO_TEST_SUITE (EmptyMidiProgramTests)

BOOST_AUTO_TEST_CASE (OnlySavedProgramsAreLoaded)
{
    struct StateNode : TestNode {
        void getState (MemoryBlock& block) override { block.append ("state", 5); }
        void setState (const void*, int size) override { sizes.add (size); }
        Array<int> sizes;
    };

    ProcessorPtr ptr = new StateNode();
    auto& node = *static_cast<StateNode*> (ptr.get());
    node.setUseGlobalMidiPrograms (false);
    int numChanges = 0;
    node.midiProgramChanged.connect ([&numChanges] { ++numChanges; });

    const auto load = [&node] (int program) {
        node.setMidiProgram (program);
        node.reloadMidiProgram();
        MessageManager::getInstance()->runDispatchLoopUntil (50);
    };

    node.saveMidiProgram (1);
    load (1);
    BOOST_REQUIRE_EQUAL (node.sizes.size(), 1);
    BOOST_REQUIRE_EQUAL (node.sizes[0], 5);

    load (2);
    BOOST_CHECK_EQUAL (node.sizes.size(), 1);
    BOOST_CHECK_EQUAL (numChanges, 2);
}

BOOST_AUTO_TEST_SUITE_END()
