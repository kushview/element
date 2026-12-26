// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/node.hpp>

#include "scripting/luatest.hpp"

using namespace element;

BOOST_AUTO_TEST_SUITE (NodeTypeBindingTests)

BOOST_AUTO_TEST_CASE (NodeTypeIsString)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script ("require ('el.Node')");

    const auto graph = Node::createDefaultGraph ("Graph");
    lua["node"] = graph;
    lua["expected"] = graph.getNodeType().toString().toStdString();
    lua.script (R"(
        expect (node:isGraph())
        expect (type (node:nodeType()) == 'string')
        expect (node:nodeType() == expected)
    )");
}

BOOST_AUTO_TEST_SUITE_END()
