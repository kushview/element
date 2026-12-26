// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/juce/osc.hpp>
#include <element/services.hpp>
#include <element/settings.hpp>

#include "services/oscservice.hpp"
#include "testutil.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (OscServiceTests)

BOOST_AUTO_TEST_CASE (IgnoresMessagesWithoutArguments)
{
    auto& settings = et::context()->settings();
    auto* service = et::context()->services().find<OSCService>();
    BOOST_REQUIRE (service != nullptr);

    int port = 0;
    {
        DatagramSocket socket;
        BOOST_REQUIRE (socket.bindToPort (0));
        port = socket.getBoundPort();
    }

    const bool wasEnabled = settings.isOscHostEnabled();
    const int oldPort = settings.getOscHostPort();
    settings.setOscHostPort (port);
    settings.setOscHostEnabled (true);
    service->refreshWithSettings (false);

    OSCSender sender;
    BOOST_REQUIRE (sender.connect ("127.0.0.1", port));
    BOOST_CHECK (sender.send (OSCMessage ("/element/engine")));
    BOOST_CHECK (sender.send (OSCMessage ("/element/command")));
    MessageManager::getInstance()->runDispatchLoopUntil (250);

    settings.setOscHostPort (oldPort);
    settings.setOscHostEnabled (wasEnabled);
    service->refreshWithSettings (false);
}

BOOST_AUTO_TEST_SUITE_END()
