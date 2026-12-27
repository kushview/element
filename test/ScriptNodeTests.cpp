// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <atomic>
#include <future>
#include <thread>

#include <boost/test/unit_test.hpp>

#include <element/midipipe.hpp>

#include "luascripts.hpp"
#include "nodes/scriptnode.hpp"

using namespace element;
using namespace juce;

namespace {

/** Compiles fine and passes layout, but raises in process (the report that
    used to terminate the app: an undefined global on the audio thread). */
const char* brokenScript = R"(
-- @script broken
-- @type DSP
local function layout() return { audio = { 2, 2 }, midi = { 0, 0 } } end
local function process (a, m, p, c, t) a2:fade (1.0, 1.0) end
return { type = 'DSP', layout = layout, process = process }
)";

String ampScript()
{
    return String::fromUTF8 (scripts::amp_lua, scripts::amp_luaSize);
}

MemoryBlock makeState (const String& dspCode)
{
    ValueTree state ("ScriptNode");
    state.setProperty ("dspCode", dspCode, nullptr)
        .setProperty ("editorCode", String(), nullptr);
    MemoryBlock out;
    MemoryOutputStream mo (out, false);
    {
        GZIPCompressorOutputStream gz (mo);
        state.writeToStream (gz);
    }
    return out;
}

} // namespace

BOOST_AUTO_TEST_SUITE (ScriptNodeTests)

BOOST_AUTO_TEST_CASE (DefaultScriptLoadsClean)
{
    ScriptNode::Ptr node = new ScriptNode();
    BOOST_REQUIRE (node->getScriptError().isEmpty());
}

BOOST_AUTO_TEST_CASE (SaveAndRestoreWhileRendering)
{
    ScriptNode::Ptr node = new ScriptNode();
    const auto result = node->loadScript (R"(
-- @script counter
-- @type DSP
local count = 0
local function layout() return { audio = { 2, 2 }, midi = { 0, 0 } } end
local function process (a, m, p, c, t)
    for i = 1, 20 do
        local item = { value = tostring (i) }
        count = count + #item.value
    end
end
local function save() io.write (tostring (count)) end
local function restore() count = tonumber (io.read ("*a")) or 0 end
return { type = 'DSP', layout = layout, process = process, save = save, restore = restore }
)");
    BOOST_REQUIRE_MESSAGE (result.wasOk(), result.getErrorMessage().toStdString());

    std::atomic<bool> stop { false };
    std::atomic<int> blocks { 0 };
    std::thread audioThread ([&] {
        AudioBuffer<float> audio (2, 64);
        MidiBuffer midi;
        while (! stop) {
            RenderContext rc (audio, audio, midi, 64);
            node->render (rc);
            ++blocks;
        }
    });

    for (int i = 0; i < 300; ++i) {
        MemoryBlock state;
        node->getState (state);
        BOOST_CHECK (! state.isEmpty());
        if (i % 10 == 0)
            node->setState (state.getData(), (int) state.getSize());
    }

    stop = true;
    audioThread.join();
    BOOST_CHECK (node->getScriptError().isEmpty());
    BOOST_CHECK_GT (blocks.load(), 0);
}

BOOST_AUTO_TEST_CASE (PrintDoesNotWaitForMessageThread)
{
    ScriptNode::Ptr node = new ScriptNode();
    const auto result = node->loadScript (R"(
-- @script printer
-- @type DSP
local function layout() return { audio = { 2, 2 }, midi = { 0, 0 } } end
local function process (a, m, p, c, t) print ("rendered") end
return { type = 'DSP', layout = layout, process = process }
)");
    BOOST_REQUIRE_MESSAGE (result.wasOk(), result.getErrorMessage().toStdString());

    auto rendered = std::async (std::launch::async, [&] {
        AudioBuffer<float> audio (2, 64);
        MidiBuffer midi;
        RenderContext rc (audio, audio, midi, 64);
        node->render (rc);
    });
    BOOST_CHECK (rendered.wait_for (std::chrono::seconds (2)) == std::future_status::ready);

    // Lets it finish if it was waiting
    while (rendered.wait_for (std::chrono::seconds (0)) != std::future_status::ready)
        MessageManager::getInstance()->runDispatchLoopUntil (10);
}

BOOST_AUTO_TEST_CASE (LoadScriptRecordsAndClearsError)
{
    ScriptNode::Ptr node = new ScriptNode();

    auto result = node->loadScript (brokenScript);
    BOOST_REQUIRE (result.failed());
    BOOST_REQUIRE_EQUAL (node->getScriptError().toStdString(), result.getErrorMessage().toStdString());
    BOOST_REQUIRE (node->getScriptError().contains ("a2"));

    result = node->loadScript (ampScript());
    BOOST_REQUIRE_MESSAGE (result.wasOk(), result.getErrorMessage().toStdString());
    BOOST_REQUIRE (node->getScriptError().isEmpty());
}

BOOST_AUTO_TEST_CASE (SetStateWithBrokenScriptRecordsError)
{
    ScriptNode::Ptr node = new ScriptNode();
    const auto state = makeState (brokenScript);
    node->setState (state.getData(), (int) state.getSize());

    BOOST_REQUIRE (node->getScriptError().contains ("a2"));
    // The offending code is kept so the editor can show and fix it.
    BOOST_REQUIRE (node->getCodeDocument().getAllContent().contains ("a2:fade"));
}

BOOST_AUTO_TEST_SUITE_END()
