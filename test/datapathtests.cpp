// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/data_structures.hpp>

#include <element/context.hpp>
#include <element/datapath.hpp>
#include <element/services.hpp>
#include <element/settings.hpp>
#include <element/ui.hpp>
#include "appinfo.hpp"
#include "startupguard.hpp"

using element::DataPath;
using element::Settings;
using namespace element;
using namespace juce;

namespace {

/** Puts the settings of the user back when the test ends. */
struct SettingsFixture
{
    SettingsFixture()
        : file (Settings().getUserSettings()->getFile()),
          existed (file.existsAsFile())
    {
        file.loadFileAsData (original);
        Settings settings;
        settings.setAskToSaveSession (true);
        settings.setCheckForUpdates (true);
        settings.saveIfNeeded();
    }

    ~SettingsFixture()
    {
        if (existed)
            file.replaceWithData (original.getData(), original.getSize());
        else
            file.deleteFile();
    }

private:
    const File file;
    const bool existed;
    MemoryBlock original;
};

} // namespace

BOOST_AUTO_TEST_SUITE (DataPathTests)

BOOST_AUTO_TEST_CASE (PathsMatch)
{
#if ! ELEMENT_APPIMAGE
    Settings s;
    auto params = s.getStorageParameters();
    params.folderName = params.folderName.replace ("\\", "/");
    const auto fullPath = DataPath::applicationDataDir().getFullPathName().replace ("\\", "/");

    BOOST_REQUIRE_MESSAGE (params.folderName.endsWith (EL_APP_DATA_SUBDIR),
                           params.folderName.toStdString());
    BOOST_REQUIRE_MESSAGE (fullPath.endsWith (EL_APP_DATA_SUBDIR), fullPath.toStdString());
    // Some CI systems, like the archlinux docker container running on github, might have double
    // slashes in the settings file path... e.g. when the $HOME is blank.
    BOOST_REQUIRE_EQUAL (
        DataPath::defaultSettingsFile().getFullPathName().replace("//", "/").toStdString(),
        s.getUserSettings()->getFile().getFullPathName().replace("//", "/").toStdString());
#else
    BOOST_REQUIRE (true);
#endif
}

BOOST_FIXTURE_TEST_CASE (ChangesOfBothCopiesAreKept, SettingsFixture)
{
    {
        Settings first, second;
        first.getUserSettings();
        second.getUserSettings();
        first.setAskToSaveSession (false);
        first.saveIfNeeded();
        second.setCheckForUpdates (false);
        second.saveIfNeeded();
    }

    BOOST_CHECK (! Settings().askToSaveSession());
    BOOST_CHECK (! Settings().checkForUpdates());
}

BOOST_FIXTURE_TEST_CASE (RemovedValueStaysRemoved, SettingsFixture)
{
    const String key ("sharedSettingsTest");
    Settings first;
    first.set (key.toStdString(), "value");
    first.saveIfNeeded();

    Settings second;
    BOOST_REQUIRE (second.getUserSettings()->containsKey (key));
    first.getUserSettings()->removeValue (key);
    first.saveIfNeeded();
    second.setCheckForUpdates (false);
    second.saveIfNeeded();

    BOOST_CHECK (! Settings().getUserSettings()->containsKey (key));
}

BOOST_FIXTURE_TEST_CASE (ClosingAnotherCopyKeepsChanges, SettingsFixture)
{
    Settings first;
    first.getUserSettings();
    {
        Context second;
        auto& ui = *second.services().find<GuiService>();
        ui.activate();
        second.settings().getUserSettings();
        first.setAskToSaveSession (false);
        first.saveIfNeeded();
        ui.deactivate();
    }

    BOOST_CHECK (! Settings().askToSaveSession());
}

BOOST_FIXTURE_TEST_CASE (StartupGuardKeepsChanges, SettingsFixture)
{
    Settings first, second;
    second.getUserSettings();
    first.setAskToSaveSession (false);
    first.saveIfNeeded();
    {
        StartupGuard guard (*second.getUserSettings());
    }

    BOOST_CHECK (! Settings().askToSaveSession());
}

BOOST_AUTO_TEST_SUITE_END()
