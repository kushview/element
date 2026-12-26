// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>

#include "testutil.hpp"
#include "ui/tempoandmeterbar.hpp"

using namespace juce;
using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (TempoBarTests)

BOOST_AUTO_TEST_CASE (FollowsExternalTempo)
{
    const auto dispatch = [] { MessageManager::getInstance()->runDispatchLoopUntil (50); };

    {
        TempoAndMeterBar bar;
        bar.setUseExtButton (true);
        BOOST_CHECK (! bar.isTimerRunning());
        bar.getExternalSyncValue().setValue (true);
        dispatch();
        BOOST_CHECK (bar.isTimerRunning());
        bar.getExternalSyncValue().setValue (false);
        dispatch();
        BOOST_CHECK (! bar.isTimerRunning());
    }

    {
        // the session already had external sync on when the button is shown
        TempoAndMeterBar bar;
        bar.setUseExtButton (false);
        bar.getExternalSyncValue().setValue (true);
        dispatch();
        bar.setUseExtButton (true);
        dispatch();
        BOOST_CHECK (bar.isTimerRunning());
    }
}

BOOST_AUTO_TEST_SUITE_END()
