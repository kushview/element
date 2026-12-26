// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <memory>

#include <boost/test/unit_test.hpp>

#include <element/processor.hpp>

#include "engine/clapprovider.hpp"

using namespace element;
using namespace juce;

BOOST_AUTO_TEST_SUITE (ClapTests)

// The gain of the test plugin goes from -60 to 12 dB.
BOOST_AUTO_TEST_CASE (ValuesAreNormalised)
{
    CLAPProvider provider;
    std::unique_ptr<Processor> node (provider.create (String ("net.kushview.test.clap:") + EL_TEST_CLAP));
    BOOST_REQUIRE (node != nullptr);
    BOOST_REQUIRE_EQUAL (node->getParameters().size(), 1);
    auto gain = node->getParameters()[0];

    BOOST_CHECK_CLOSE (gain->getDefaultValue(), 60.f / 72.f, 0.01f);
    BOOST_CHECK_CLOSE (gain->getValueForText ("-24"), 0.5f, 0.01f);
    BOOST_CHECK_CLOSE (gain->getValueForText (gain->getText (0.25f, 32)), 0.25f, 0.01f);
    BOOST_CHECK_EQUAL (gain->getValueForText ("40"), 1.f);
}

BOOST_AUTO_TEST_SUITE_END()
