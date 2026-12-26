// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/services.hpp>

#include "nodes/scriptnode.hpp"
#include "services/sessionservice.hpp"
#include "testutil.hpp"
#include "ui/scripteditorview.hpp"

using namespace element;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (ScriptEditorReloadTests)

namespace {

struct Fixture {
    Fixture()
    {
        object = new ScriptNode();
        juce::ValueTree data (types::Node);
        data.setProperty (tags::object, object.get(), nullptr);
        node = Node (data, false);
        view = std::make_unique<ScriptNodeScriptEditorView> (*et::context(), node, false);
    }

    ~Fixture()
    {
        view.reset();
        node.data().removeProperty (tags::object, nullptr);
    }

    juce::String nodeCode() { return object->getCodeDocument (false).getAllContent(); }
    juce::String viewCode() { return view->getCodeDocument().getAllContent(); }
    void append (const juce::String& text) { view->getCodeDocument().insertText (viewCode().length(), text); }

    /** Restores the node from a state with other code, as loading a preset does. */
    juce::String loadPreset()
    {
        ScriptNode::Ptr other = new ScriptNode();
        auto& document = other->getCodeDocument (false);
        document.insertText (document.getNumCharacters(), "\n-- preset\n");
        juce::MemoryBlock state;
        other->getState (state);
        object->setState (state.getData(), (int) state.getSize());
        object->dispatchPendingMessages();
        return document.getAllContent();
    }

    void willSaveSession() { et::context()->services().find<SessionService>()->sigWillSave(); }

    juce::ScopedJuceInitialiser_GUI gui;
    ScriptNode::Ptr object;
    Node node;
    std::unique_ptr<ScriptNodeScriptEditorView> view;
};

} // namespace

BOOST_FIXTURE_TEST_CASE (PresetReplacesCode, Fixture)
{
    BOOST_REQUIRE (viewCode() == nodeCode());
    const auto preset = loadPreset();
    BOOST_REQUIRE (nodeCode() == preset);
    BOOST_CHECK (viewCode() == preset);

    willSaveSession();
    BOOST_CHECK (nodeCode() == preset);
}

BOOST_FIXTURE_TEST_CASE (EditsAreKept, Fixture)
{
    append ("\n-- edited\n");
    const auto edited = viewCode();

    // The node also sends changes that have nothing to do with its code.
    object->sendChangeMessage();
    object->dispatchPendingMessages();
    BOOST_CHECK (viewCode() == edited);

    willSaveSession();
    object->dispatchPendingMessages();
    BOOST_CHECK (nodeCode() == edited);
    BOOST_CHECK (viewCode() == edited);
}

BOOST_AUTO_TEST_SUITE_END()
