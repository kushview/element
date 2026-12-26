// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "ui/luatokenizer.hpp"

using element::LuaTokeniser;

BOOST_AUTO_TEST_SUITE (LuaTokeniserTests)

/** Returns the type of the token that starts at the first occurrence of text. */
static int tokenTypeOf (const juce::String& code, const juce::String& text)
{
    juce::CodeDocument document;
    document.replaceAllContent (code);
    const auto target = document.getAllContent().indexOf (text);
    BOOST_REQUIRE (target >= 0);

    LuaTokeniser tokeniser;
    juce::CodeDocument::Iterator source (document);
    while (! source.isEOF()) {
        source.skipWhitespace();
        const auto start = source.getPosition();
        const auto type = tokeniser.readNextToken (source);
        if (target >= start && target < source.getPosition())
            return type;
    }

    return -1;
}

BOOST_AUTO_TEST_CASE (LineComment)
{
    BOOST_CHECK_EQUAL (tokenTypeOf ("-- one\nlocal x", "one"), (int) LuaTokeniser::tokenType_comment);
    BOOST_CHECK_EQUAL (tokenTypeOf ("-- one\nlocal x", "local"), (int) LuaTokeniser::tokenType_keyword);
}

BOOST_AUTO_TEST_CASE (LongComment)
{
    for (const auto* code : { "--[[ one ]] local x",
                              "--[[ one ]]local x",
                              "--[[ one\ntwo\n]]\nlocal x",
                              "--[[ one\ntwo\n--]]\nlocal x",
                              "--[[ one [1] - 2 ]]\nlocal x" }) {
        BOOST_TEST_CONTEXT (code)
        {
            BOOST_CHECK_EQUAL (tokenTypeOf (code, "one"), (int) LuaTokeniser::tokenType_comment);
            BOOST_CHECK_EQUAL (tokenTypeOf (code, "local"), (int) LuaTokeniser::tokenType_keyword);
        }
    }
}

BOOST_AUTO_TEST_CASE (UnfinishedLongComment)
{
    BOOST_CHECK_EQUAL (tokenTypeOf ("--[[ one\nlocal x", "local"), (int) LuaTokeniser::tokenType_comment);
}

BOOST_AUTO_TEST_SUITE_END()
