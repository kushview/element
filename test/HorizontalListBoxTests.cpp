// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "ui/horizontallistbox.hpp"

BOOST_AUTO_TEST_SUITE (HorizontalListBoxTests)

namespace {

struct Fixture : public juce::ListBoxModel {
    Fixture()
    {
        box.setRowHeight (20);
        box.setSize (400, 100);
        box.setVisible (true);
        box.updateContent();
    }

    int getNumRows() override { return 100; }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override {}

    juce::Range<int> columnOnScreen (int index) const
    {
        return box.getRowPosition (index, true).getHorizontalRange();
    }

    juce::ScopedJuceInitialiser_GUI gui;
    element::HorizontalListBox box { "box", this };
};

} // namespace

BOOST_FIXTURE_TEST_CASE (ScrollsOnlyAsNeeded, Fixture)
{
    // Already on screen
    box.selectRow (5);
    BOOST_CHECK_EQUAL (columnOnScreen (0).getStart(), 0);

    // To the right, up to the edge
    box.selectRow (22);
    BOOST_CHECK_EQUAL (columnOnScreen (22).getEnd(), box.getVisibleContentWidth());

    box.scrollToEnsureRowIsOnscreen (60);
    BOOST_CHECK_EQUAL (columnOnScreen (60).getEnd(), box.getVisibleContentWidth());

    // To the left
    box.selectRow (3);
    BOOST_CHECK_EQUAL (columnOnScreen (3).getStart(), 0);
}

BOOST_FIXTURE_TEST_CASE (KeyboardSelectionStaysOnScreen, Fixture)
{
    box.selectRow (0);
    for (int i = 0; i < 30; ++i)
        box.keyPressed (juce::KeyPress (juce::KeyPress::downKey));

    BOOST_CHECK_EQUAL (box.getSelectedRow(), 30);
    BOOST_CHECK (columnOnScreen (30).getStart() >= 0);
    BOOST_CHECK (columnOnScreen (30).getEnd() <= box.getVisibleContentWidth());
}

BOOST_FIXTURE_TEST_CASE (ColumnAtPosition, Fixture)
{
    BOOST_CHECK_EQUAL (box.getRowContainingPosition (110, 10), 5);
    BOOST_CHECK_EQUAL (box.getRowContainingPosition (110, 70), 5);
    BOOST_CHECK_EQUAL (box.getRowContainingPosition (110, 200), -1);
    BOOST_CHECK_EQUAL (box.getInsertionIndexForPosition (112, 10), 6);
    BOOST_CHECK_EQUAL (box.getNumRowsOnScreen(), box.getVisibleContentWidth() / 20);
}

BOOST_AUTO_TEST_SUITE_END()
