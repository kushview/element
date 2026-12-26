// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/node.hpp>

#include "luascripts.hpp"
#include "nodes/scriptnode.hpp"
#include "nodes/scriptnodeeditor.hpp"
#include "scripting.hpp"
#include "testutil.hpp"

using namespace element;
using namespace juce;
namespace et = element::test;

BOOST_AUTO_TEST_SUITE (ScriptNodeEditorTests)

// Each plugin instance has its own context, and so its own Lua state.
BOOST_AUTO_TEST_CASE (ParametersWorkInEveryContext)
{
    for (int i = 0; i < 2; ++i) {
        BOOST_TEST_CONTEXT ("context " << i + 1)
        {
            et::resetContext();
            auto& scripting = et::context()->scripting();
            sol::state_view lua (scripting.getLuaState());

            ScriptNode::Ptr script = new ScriptNode();
            BOOST_REQUIRE (script->loadScript (String::fromUTF8 (scripts::amp_lua, scripts::amp_luaSize)).wasOk());
            BOOST_REQUIRE (script->getParameters (true).size() > 0);
            script->getCodeDocument (true).replaceAllContent (
                "local ctx = ...\n"
                "_G.portMax = ctx.params[1]:max()\n"
                "return {}\n");

            ValueTree data (types::Node);
            data.setProperty (tags::type, "plugin", nullptr);
            data.setProperty (tags::object, script.get(), nullptr);

            {
                ScriptNodeEditor editor (scripting, Node (data, true));
            }

            BOOST_CHECK (lua["portMax"].get_type() == sol::type::number);
        }
    }

    et::resetContext();
}

BOOST_AUTO_TEST_SUITE_END()
