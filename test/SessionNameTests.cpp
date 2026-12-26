// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/session.hpp>

#include "testutil.hpp"
#include "ui/sessiondocument.hpp"

using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (SessionNameTests)

static juce::String nameInFile (const juce::File& file)
{
    const auto xml = juce::XmlDocument::parse (file);
    BOOST_REQUIRE (xml != nullptr);
    return juce::ValueTree::fromXml (*xml)[tags::name].toString();
}

BOOST_AUTO_TEST_CASE (SaveAsWritesTheNewName)
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto session = et::context()->session();
    session->setName ("Old");
    SessionDocument document (session);

    const auto folder = juce::File::createTempFile ("session");
    BOOST_REQUIRE (folder.createDirectory());
    const auto file = folder.getChildFile ("New.els");

    // A normal save keeps the name.
    BOOST_REQUIRE (document.saveAs (file, false, false, false) == juce::FileBasedDocument::savedOk);
    BOOST_CHECK_EQUAL (nameInFile (file), juce::String ("Old"));

    document.setNamesSessionAfterFile (true);
    BOOST_REQUIRE (document.saveAs (file, false, false, false) == juce::FileBasedDocument::savedOk);
    BOOST_CHECK_EQUAL (nameInFile (file), juce::String ("New"));
    BOOST_CHECK_EQUAL (session->getName(), juce::String ("New"));

    // The name is not changed if the file cannot be written.
    const auto missing = folder.getChildFile ("missing/Other.els");
    BOOST_CHECK (document.saveAs (missing, false, false, false) == juce::FileBasedDocument::failedToWriteToFile);
    BOOST_CHECK_EQUAL (session->getName(), juce::String ("New"));

    folder.deleteRecursively();
    et::resetContext();
}

BOOST_AUTO_TEST_SUITE_END()
