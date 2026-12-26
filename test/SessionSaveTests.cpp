// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/services.hpp>
#include <element/session.hpp>

#include "services/sessionservice.hpp"
#include "testutil.hpp"

using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (SessionSaveTests)

// Quitting relies on this to know if the session was really saved.
BOOST_AUTO_TEST_CASE (ChangedUntilSaved)
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto& context = *et::context();
    auto& service = *context.services().find<SessionService>();
    auto session = context.session();

    const auto folder = juce::File::createTempFile ("session");
    BOOST_REQUIRE (folder.createDirectory());
    const auto file = folder.getChildFile ("test.els");
    BOOST_REQUIRE (session->createXml()->writeTo (file));
    service.resetChanges (true);
    service.openFile (file);
    BOOST_REQUIRE (service.getSessionFile() == file);

    session->data().setProperty (tags::notes, "changed", nullptr);
    session->dispatchPendingMessages();
    BOOST_REQUIRE (service.hasSessionChanged());

    folder.deleteRecursively();
    service.saveSession (false, false, false);
    BOOST_CHECK (service.hasSessionChanged());

    BOOST_REQUIRE (folder.createDirectory());
    service.saveSession (false, false, false);
    BOOST_CHECK (file.existsAsFile());
    BOOST_CHECK (! service.hasSessionChanged());

    folder.deleteRecursively();
    et::resetContext();
}

BOOST_AUTO_TEST_SUITE_END()
