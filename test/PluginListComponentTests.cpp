// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/plugins.hpp>

#include "engine/clapprovider.hpp"

using namespace juce;
#include "ui/pluginmanagercomponent.hpp"

using namespace element;

namespace {

PluginDescription describe (const String& format, const String& identifier)
{
    PluginDescription desc;
    desc.name = identifier;
    desc.pluginFormatName = format;
    desc.fileOrIdentifier = identifier;
    return desc;
}

} // namespace

BOOST_AUTO_TEST_SUITE (PluginListComponentTests)

BOOST_AUTO_TEST_CASE (RemoveMissingKeepsInstalledClap)
{
    const TemporaryFile installed (".clap");
    BOOST_REQUIRE (installed.getFile().create());
    const auto missing = installed.getFile().getSiblingFile ("does-not-exist.clap");

    PluginManager manager;
    manager.getNodeFactory().add (new CLAPProvider());
    manager.addDefaultFormats();

    const auto installedClap = describe ("CLAP", "org.test.installed:" + installed.getFile().getFullPathName());
    const auto missingClap = describe ("CLAP", "org.test.missing:" + missing.getFullPathName());
    const auto missingVST3 = describe ("VST3", missing.withFileExtension ("vst3").getFullPathName());

    auto& known = manager.getKnownPlugins();
    known.addType (installedClap);
    known.addType (missingClap);
    known.addType (missingVST3);

    element::PluginListComponent component (manager);
    component.removeMissingPlugins();

    BOOST_CHECK (known.getTypeForIdentifierString (installedClap.createIdentifierString()) != nullptr);
    BOOST_CHECK (known.getTypeForIdentifierString (missingClap.createIdentifierString()) == nullptr);
    BOOST_CHECK (known.getTypeForIdentifierString (missingVST3.createIdentifierString()) == nullptr);
}

BOOST_AUTO_TEST_SUITE_END()
