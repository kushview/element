// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "ui/pluginmanagercomponent.hpp"

BOOST_AUTO_TEST_SUITE (PluginFileTests)

BOOST_AUTO_TEST_CASE (FileOfEachFormat)
{
    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("plugin.bundle");
    juce::PluginDescription desc;

    desc.pluginFormatName = "VST3";
    desc.fileOrIdentifier = file.getFullPathName();
    BOOST_CHECK (element::PluginListComponent::getPluginFile (desc) == file);

    desc.pluginFormatName = "CLAP";
    desc.fileOrIdentifier = "com.vendor.plugin:" + file.getFullPathName();
    BOOST_CHECK (element::PluginListComponent::getPluginFile (desc) == file);
}

BOOST_AUTO_TEST_CASE (NotAFile)
{
    juce::PluginDescription desc;
    desc.pluginFormatName = "AudioUnit";
    desc.fileOrIdentifier = "AudioUnit:Effects/aufx,dely,appl";
    BOOST_CHECK (! element::PluginListComponent::getPluginFile (desc).exists());
}

BOOST_AUTO_TEST_SUITE_END()
