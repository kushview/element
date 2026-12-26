// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/juce/gui_basics.hpp>

#include "nodes/audiofileplayer.hpp"

using namespace juce;
using namespace element;

namespace {

ComboBox* findComboBox (Component& parent)
{
    for (auto* child : parent.getChildren()) {
        if (auto* box = dynamic_cast<ComboBox*> (child))
            return box;
        if (auto* box = findComboBox (*child))
            return box;
    }

    return nullptr;
}

} // namespace

BOOST_AUTO_TEST_SUITE (AudioFilePlayerTests)

BOOST_AUTO_TEST_CASE (ListsEveryFileInWatchedFolder)
{
    constexpr int numFiles = 75;
    const TemporaryFile temp;
    const auto dir = temp.getFile();
    BOOST_REQUIRE (dir.createDirectory());

    for (int i = 0; i < numFiles; ++i)
        BOOST_REQUIRE (dir.getChildFile (String (i).paddedLeft ('0', 3) + ".wav").create());

    {
        AudioFilePlayerNode node;
        node.setWatchDir (dir);
        std::unique_ptr<AudioProcessorEditor> editor (node.createEditor());
        auto* box = findComboBox (*editor);
        BOOST_REQUIRE (box != nullptr);
        BOOST_REQUIRE_EQUAL (box->getNumItems(), numFiles);

        for (int i = 0; i < numFiles; ++i)
            BOOST_CHECK_EQUAL (box->getItemText (i).toStdString(),
                               (String (i).paddedLeft ('0', 3) + ".wav").toStdString());
    }

    dir.deleteRecursively();
}

BOOST_AUTO_TEST_SUITE_END()
