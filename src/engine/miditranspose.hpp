// Copyright 2023 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <element/juce.hpp>

namespace element {

class MidiTranspose
{
public:
    MidiTranspose()
    {
        output.ensureSize (sizeof (uint8) * 3 * 16);
    }

    ~MidiTranspose()
    {
        output.clear();
    }

    /** Set the note offset to transpose by. e.g -12 is down one octave */
    inline void setNoteOffset (const int noteOffset) { offset.set (noteOffset); }

    /** Returns the current note offset */
    inline int getNoteOffset() const { return offset.get(); }

    /** Process a single event.

        @return false if the event is a note transposed outside the MIDI range,
                in which case it is left unchanged and should be dropped.
    */
    inline static bool process (juce::MidiMessage& message, const int offset) noexcept
    {
        if (! message.isNoteOnOrOff())
            return true;

        const int note = offset + message.getNoteNumber();
        if (! juce::isPositiveAndBelow (note, 128))
            return false;

        message.setNoteNumber (note);
        return true;
    }

    /** Process a single event.

        @return false if the event should be dropped.
    */
    inline bool process (juce::MidiMessage& message) noexcept
    {
        return process (message, offset.get());
    }

    /** Process a MidiBuffer. Notes transposed outside the MIDI range are dropped. */
    inline void process (juce::MidiBuffer& midi, int numSamples)
    {
        if (0 == offset.get())
            return;

        juce::MidiMessage msg;
        for (auto m : midi)
        {
            if (m.samplePosition >= numSamples)
                break;
            msg = m.getMessage();
            if (process (msg))
                output.addEvent (msg, m.samplePosition);
        }

        midi.swapWith (output);
        output.clear();
    }

private:
    juce::Atomic<int> offset { 0 };
    juce::MidiBuffer output;
};

} // namespace element
