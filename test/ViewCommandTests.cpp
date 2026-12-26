// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/services.hpp>
#include <element/ui.hpp>
#include <element/ui/commands.hpp>
#include <element/ui/standard.hpp>

#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (ViewCommandTests)

BOOST_AUTO_TEST_CASE (SessionSettingsInfo)
{
    auto& gui = *et::context()->services().find<GuiService>();
    auto* const content = dynamic_cast<StandardContent*> (gui.content());
    BOOST_REQUIRE (content != nullptr);
    auto* const target = dynamic_cast<ApplicationCommandTarget*> (gui.content());
    BOOST_REQUIRE (target != nullptr);

    const auto info = [target] (int command) {
        ApplicationCommandInfo result (command);
        target->getCommandInfo (command, result);
        return result;
    };
    const auto isTicked = [&info] (int command) {
        return (info (command).flags & ApplicationCommandInfo::isTicked) != 0;
    };

    BOOST_CHECK_EQUAL (info (Commands::showSessionConfig).shortName, "Session Settings");
    BOOST_CHECK_EQUAL (info (Commands::showGraphConfig).shortName, "Graph Settings");

    const auto view = content->getMainViewName();
    BOOST_CHECK (! isTicked (Commands::showSessionConfig));
    target->perform ({ Commands::showSessionConfig });
    BOOST_CHECK (isTicked (Commands::showSessionConfig));
    BOOST_CHECK (! isTicked (Commands::showGraphConfig));
    content->setMainView (view);
}

BOOST_AUTO_TEST_SUITE_END()
