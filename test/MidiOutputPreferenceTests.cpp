// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/services.hpp>
#include <element/ui.hpp>
#include <element/ui/preferences.hpp>

#include "engine/midiengine.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

namespace {

ComboBox* findComboBox (Component& parent)
{
    for (auto* child : parent.getChildren()) {
        if (auto* box = dynamic_cast<ComboBox*> (child))
            return box;
        if (auto* box = findComboBox (*child))
            return box;
    }
    return nullptr;
}

} // namespace

BOOST_AUTO_TEST_SUITE (MidiOutputPreferenceTests)

BOOST_AUTO_TEST_CASE (KeepsUnavailableOutput)
{
    auto& context = *et::context();
    auto& midi = context.midi();
    MidiDeviceInfo device;
    device.name = "Unplugged Synth";
    device.identifier = "unplugged-synth";
    midi.setDefaultMidiOutput (device);
    BOOST_REQUIRE_EQUAL (midi.getDefaultMidiOutputID(), device.identifier);
    BOOST_REQUIRE (midi.getDefaultMidiOutput() == nullptr);

    {
        Preferences preferences (*context.services().find<GuiService>());
        preferences.setPage (ELEMENT_MIDI_SETTINGS_NAME);
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        BOOST_CHECK_EQUAL (midi.getDefaultMidiOutputID(), device.identifier);

        // it can still be cleared on purpose
        auto* const outputs = findComboBox (preferences);
        BOOST_REQUIRE (outputs != nullptr);
        outputs->setSelectedId (1);
        MessageManager::getInstance()->runDispatchLoopUntil (100);
        BOOST_CHECK (midi.getDefaultMidiOutputID().isEmpty());
    }

    midi.setDefaultMidiOutput ({});
}

BOOST_AUTO_TEST_SUITE_END()
