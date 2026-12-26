// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/services.hpp>
#include <element/ui.hpp>
#include <element/ui/commands.hpp>

#include "testutil.hpp"

using namespace juce;
using namespace element;

#include "ui/mainmenu.hpp"

namespace et = element::test;

BOOST_AUTO_TEST_SUITE (PluginMenuTests)

BOOST_AUTO_TEST_CASE (EveryItemRunsACommand)
{
    auto& gui = *et::context()->services().find<GuiService>();
    PopupMenu menu;
    MainMenu::buildPluginMainMenu (gui.commands(), menu);

    int numItems = 0;
    for (PopupMenu::MenuItemIterator items (menu); items.next();) {
        const auto& item = items.getItem();
        if (item.isSeparator || item.isSectionHeader)
            continue;
        ++numItems;
        BOOST_TEST_CONTEXT ("item: " << item.text)
        BOOST_CHECK (item.commandManager != nullptr);
    }
    BOOST_CHECK (numItems > 0);
}

BOOST_AUTO_TEST_SUITE_END()
