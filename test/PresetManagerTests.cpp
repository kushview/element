// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/datapath.hpp>
#include <element/node.hpp>

#include "nodes/baseprocessor.hpp"
#include "presetmanager.hpp"

using namespace juce;
using namespace element;

BOOST_AUTO_TEST_SUITE (PresetManagerTests)

namespace {

Node createNode()
{
    ValueTree data (types::Node);
    data.setProperty (tags::format, EL_NODE_FORMAT_NAME, nullptr);
    data.setProperty (tags::identifier, EL_NODE_ID_COMPRESSOR, nullptr);
    data.setProperty (tags::name, "Compressor", nullptr);
    return Node (data, true);
}

/** Returns how many presets with this name are found, and deletes its file. */
int countAndDelete (const Node& node, const String& name)
{
    const auto file = DataPath().getPresetFile (name);
    BOOST_REQUIRE (file.existsAsFile());
    PresetManager presets;
    presets.refresh();
    file.deleteFile();

    OwnedArray<PresetInfo> found;
    presets.getPresetsFor (node, found);
    int count = 0;
    for (const auto* preset : found)
        if (String (preset->name) == name && File (preset->file) == file)
            ++count;
    return count;
}

String uniqueName() { return "Test " + Uuid().toString(); }

} // namespace

BOOST_AUTO_TEST_CASE (FindsSavedPresets)
{
    const auto node = createNode();
    const auto name = uniqueName();
    BOOST_REQUIRE (node.savePresetTo (DataPath(), name));
    BOOST_CHECK_EQUAL (countAndDelete (node, name), 1);
}

BOOST_AUTO_TEST_CASE (FindsOtherFormats)
{
    const auto node = createNode();
    const auto write = [] (const ValueTree& data, const String& name) {
        const auto file = DataPath().getPresetFile (name);
        BOOST_REQUIRE (file.getParentDirectory().createDirectory());
        BOOST_REQUIRE (data.createXml()->writeTo (file));
    };

    // A node on its own
    auto name = uniqueName();
    auto data = node.data().createCopy();
    data.setProperty (tags::name, name, nullptr);
    write (data, name);
    BOOST_CHECK_EQUAL (countAndDelete (node, name), 1);

    // A preset of an older version
    name = uniqueName();
    ValueTree oldNode (tags::node);
    oldNode.copyPropertiesFrom (node.data(), nullptr);
    ValueTree preset (tags::preset);
    preset.addChild (oldNode, -1, nullptr);
    write (preset, name);
    BOOST_CHECK_EQUAL (countAndDelete (node, name), 1);

    // Not a preset
    name = uniqueName();
    write (ValueTree (tags::preset), name);
    BOOST_CHECK_EQUAL (countAndDelete (node, name), 0);
}

BOOST_AUTO_TEST_SUITE_END()
