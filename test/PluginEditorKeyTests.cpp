// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/services.hpp>
#include <element/ui.hpp>
#include <element/ui/commands.hpp>

#include "pluginprocessor.hpp"

using namespace element;

BOOST_AUTO_TEST_SUITE (PluginEditorKeyTests)

BOOST_AUTO_TEST_CASE (UsesAssignedKeys)
{
    juce::ScopedJuceInitialiser_GUI gui;
    PluginProcessor plugin;
    std::unique_ptr<juce::AudioProcessorEditor> editor (plugin.createEditorIfNeeded());
    BOOST_REQUIRE (editor != nullptr);

    auto* const keys = plugin.getServices()->find<UI>()->commands().getKeyMappings();
    const auto command = Commands::showAllPluginWindows;
    const auto defaults = keys->getKeyPressesAssignedToCommand (command);
    BOOST_REQUIRE (! defaults.isEmpty());
    const auto oldKey = defaults.getFirst();
    const juce::KeyPress newKey (juce::KeyPress::F9Key, juce::ModifierKeys::shiftModifier, 0);
    BOOST_REQUIRE_EQUAL (keys->findCommandForKeyPress (newKey), 0);
    BOOST_CHECK (editor->keyPressed (oldKey));
    BOOST_CHECK (! editor->keyPressed (newKey));

    keys->clearAllKeyPresses (command);
    keys->addKeyPress (command, newKey);
    BOOST_CHECK (! editor->keyPressed (oldKey));
    BOOST_CHECK (editor->keyPressed (newKey));
}

BOOST_AUTO_TEST_SUITE_END()
