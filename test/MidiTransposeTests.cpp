// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <vector>

#include <boost/test/unit_test.hpp>

#include "fixture/PreparedGraph.h"
#include "fixture/TestNode.h"
#include "fixture/MidiGeneratorNode.h"

#include "engine/graphnode.hpp"

using namespace juce;
using namespace element;

namespace {

/** Remembers the note numbers it was last rendered with. */
class NoteCaptureNode : public TestNode {
public:
    NoteCaptureNode() : TestNode (0, 0, 1, 0) {}

    void render (RenderContext& rc) override
    {
        notes.clear();
        for (auto m : *rc.midi.getWriteBuffer (0))
            if (m.getMessage().isNoteOnOrOff())
                notes.push_back (m.getMessage().getNoteNumber());
    }

    std::vector<int> notes;
};

/** Sends notes through a graph to a node transposed by the given offset. */
std::vector<int> transposed (const std::vector<int>& notes, int offset, Range<int> keyRange)
{
    PreparedGraph fix;
    auto* source = new MidiGeneratorNode();
    auto* target = new NoteCaptureNode();
    fix.graph.addNode (source);
    fix.graph.addNode (target);
    BOOST_REQUIRE (fix.graph.addConnection (source->nodeId,
                                            source->getPortForChannel (PortType::Midi, 0, false),
                                            target->nodeId,
                                            target->getPortForChannel (PortType::Midi, 0, true)));
    fix.graph.rebuild();

    target->setKeyRange (keyRange);
    target->setTransposeOffset (offset);
    for (int note : notes)
        source->addEvent (MidiMessage::noteOn (1, note, 0.8f));

    AudioSampleBuffer audio (2, 512);
    MidiBuffer midi;
    RenderContext rc (audio, audio, midi, 512);
    fix.graph.render (rc);
    return target->notes;
}

void checkTransposed (const std::vector<int>& notes, int offset, const std::vector<int>& expected)
{
    // An empty key range takes the path that skips the other MIDI filters.
    for (const auto keyRange : { Range<int> (0, 127), Range<int>() }) {
        const auto result = transposed (notes, offset, keyRange);
        BOOST_CHECK_EQUAL_COLLECTIONS (result.begin(), result.end(), expected.begin(), expected.end());
    }
}

} // namespace

BOOST_AUTO_TEST_SUITE (MidiTransposeTests)

BOOST_AUTO_TEST_CASE (TransposesByFourOctaves)
{
    checkTransposed ({ 36, 48 }, 48, { 84, 96 });
    checkTransposed ({ 84, 96 }, -48, { 36, 48 });
}

BOOST_AUTO_TEST_CASE (DropsNotesOutsideMidiRange)
{
    checkTransposed ({ 60, 103, 104, 127 }, 24, { 84, 127 });
    checkTransposed ({ 0, 23, 24, 60 }, -24, { 0, 36 });
}

BOOST_AUTO_TEST_SUITE_END()
