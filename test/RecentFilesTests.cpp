// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/datapath.hpp>
#include <element/services.hpp>
#include <element/ui.hpp>

using namespace element;
using namespace juce;

namespace {

/** Puts the recent files of the user back when the test ends. */
struct RecentsFixture {
    RecentsFixture()
        : file (DataPath::applicationDataDir().getChildFile ("recents.txt")),
          existed (file.existsAsFile()),
          original (file.loadFileAsString())
    {
        file.getParentDirectory().createDirectory();
        file.replaceWithText (older.getFullPathName());
    }

    ~RecentsFixture()
    {
        if (existed)
            file.replaceWithText (original, false, false);
        else
            file.deleteFile();
    }

    StringArray saved() const { return StringArray::fromLines (file.loadFileAsString().trim()); }

    const File older { File::getSpecialLocation (File::tempDirectory).getChildFile ("older.els") };
    const File first { older.getSiblingFile ("first.els") };
    const File second { older.getSiblingFile ("second.els") };
    const File file;

private:
    const bool existed;
    const String original;
};

/** One running copy of Element. */
struct Instance {
    Instance() { ui().activate(); }
    void close() { ui().deactivate(); }
    GuiService& ui() { return *context.services().find<GuiService>(); }

    Context context;
};

} // namespace

BOOST_FIXTURE_TEST_SUITE (RecentFilesTests, RecentsFixture)

BOOST_AUTO_TEST_CASE (OtherInstanceKeepsAddedFiles)
{
    Instance a, b;
    a.ui().recentFiles().addFile (first);
    a.close();
    b.close();

    BOOST_REQUIRE_EQUAL (saved().size(), 2);
    BOOST_CHECK (saved()[0] == first.getFullPathName());
    BOOST_CHECK (saved()[1] == older.getFullPathName());
}

BOOST_AUTO_TEST_CASE (FilesOfBothInstancesAreKept)
{
    Instance a, b;
    a.ui().recentFiles().addFile (first);
    b.ui().recentFiles().addFile (second);
    a.close();
    b.close();

    BOOST_REQUIRE_EQUAL (saved().size(), 3);
    BOOST_CHECK (saved()[0] == second.getFullPathName());
    BOOST_CHECK (saved()[1] == first.getFullPathName());
    BOOST_CHECK (saved()[2] == older.getFullPathName());
}

BOOST_AUTO_TEST_CASE (OtherInstanceKeepsListCleared)
{
    Instance a, b;
    a.ui().recentFiles().clear();
    a.close();
    b.close();

    BOOST_CHECK (file.loadFileAsString().trim().isEmpty());
}

BOOST_AUTO_TEST_SUITE_END()
