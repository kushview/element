// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include "ui/luatokenizer.hpp"

using element::LuaTokeniser;

BOOST_AUTO_TEST_SUITE (LuaKeywordTests)

static int firstTokenType (const char* code)
{
    juce::CodeDocument document;
    document.replaceAllContent (code);
    juce::CodeDocument::Iterator source (document);
    return LuaTokeniser().readNextToken (source);
}

BOOST_AUTO_TEST_CASE (Keywords)
{
    for (const auto* word : { "and", "break", "do", "else", "elseif", "end", "false", "for", "function", "goto", "if", "in", "local", "nil", "not", "or", "repeat", "return", "then", "true", "until", "while" })
        BOOST_CHECK_MESSAGE (firstTokenType (word) != LuaTokeniser::tokenType_identifier, word);
}

BOOST_AUTO_TEST_CASE (Identifiers)
{
    for (const auto* word : { "order", "got", "x", "value" })
        BOOST_CHECK_MESSAGE (firstTokenType (word) == LuaTokeniser::tokenType_identifier, word);
}

BOOST_AUTO_TEST_SUITE_END()
