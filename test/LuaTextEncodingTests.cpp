// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/context.hpp>
#include <element/node.hpp>
#include <element/session.hpp>

#include "el/sol_helpers.hpp"
#include "scripting/luatest.hpp"

using namespace element;

BOOST_AUTO_TEST_SUITE (LuaTextEncodingTests)

BOOST_AUTO_TEST_CASE (Names)
{
    LuaFixture fix;
    sol::state_view lua (fix.luaState());
    lua.script ("require ('el.Node') require ('el.Session')");

    auto session = element::test::context()->session();
    const auto previousName = session->getName();
    const auto graph = Node::createDefaultGraph ("Graph");
    lua["node"] = graph;
    lua["session"] = session;

    for (const std::string name : { "Plain", "Canci\xc3\xb3n" }) {
        lua["name"] = name;
        lua.script ("node.name = name session.name = name");
        BOOST_CHECK_EQUAL (graph.getName().toStdString(), name);
        BOOST_CHECK_EQUAL (session->getName().toStdString(), name);
    }

    session->setName (previousName);
}

BOOST_AUTO_TEST_SUITE_END()
