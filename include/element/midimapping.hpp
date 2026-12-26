// Copyright 2026 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <element/juce/audio_basics.hpp>

#include <element/model.hpp>
#include <element/tags.hpp>

#define EL_MIDIMAPPING_VERSION 2

namespace element {

/** How a continuous controller counts as a press, see MidiMapping::isTriggerEdge(). */
enum class TriggerMode {
    Above, ///< Value crosses up to or through the threshold.
    Zero,  ///< Value arrives at 0.
    Max    ///< Value arrives at 127.
};

/** A flat MIDI mapping: a single MIDI event (note or CC) on an input device
    bound directly to a target (a node parameter, tempo, transport, ...).

    Replaces the legacy Controller -> Control -> ControllerMap hierarchy.
*/
class MidiMapping : public Model {
public:
    explicit MidiMapping (const juce::ValueTree& data = juce::ValueTree())
        : Model (data)
    {
        if (data.isValid())
            setMissingProperties();
    }

    MidiMapping (const juce::String& mappingName)
        : Model (types::MidiMapping, EL_MIDIMAPPING_VERSION)
    {
        setProperty (tags::name, mappingName);
        setMissingProperties();
    }

    bool isValid() const { return objectData.isValid() && objectData.hasType (types::MidiMapping); }

    juce::String getUuidString() const { return objectData.getProperty (tags::uuid).toString(); }
    juce::String getName() const { return objectData.getProperty (tags::name).toString(); }

    //=========================================================================
    /** The JUCE MIDI input device identifier. Empty matches any device. */
    juce::String getDevice() const { return objectData.getProperty (tags::device).toString(); }
    /** Last-known human-readable name of the MIDI input device. Empty for the
        wildcard device or a mapping whose device has never been seen connected. */
    juce::String getDeviceName() const { return objectData.getProperty (tags::deviceName).toString(); }
    void setDeviceName (const juce::String& name) { setProperty (tags::deviceName, name); }
    juce::String getEventType() const { return objectData.getProperty (tags::eventType).toString(); }
    int getEventId() const { return (int) objectData.getProperty (tags::eventId, 0); }
    /** MIDI channel, 1-16, or 0 for omni. */
    int getMidiChannel() const { return (int) objectData.getProperty (tags::midiChannel, 0); }
    /** For note events: latch on each note-on vs momentary. */
    bool isToggle() const { return (bool) objectData.getProperty (tags::toggle, false); }

    /** For controller events on a trigger-style target (tap tempo): what counts as
        a trigger. One of "above" (the value crosses up to or through
        getTriggerValue()), "zero" (the value reaches 0) or "max" (the value
        reaches 127). Meaningless for note events. */
    juce::String getTriggerMode() const { return objectData.getProperty (tags::triggerMode, "above").toString(); }
    /** Threshold used by the "above" trigger mode, 0-127. */
    int getTriggerValue() const { return (int) objectData.getProperty (tags::triggerValue, 67); }

    bool isNoteEvent() const { return getEventType() == "note"; }
    bool isControllerEvent() const { return getEventType() == "controller"; }

    /** Decides whether a controller value transition fires a trigger.

        A continuous controller has no note-on, so a trigger is an edge: the value
        has to arrive at the mode's condition from somewhere that did not satisfy
        it. Holding a knob past the threshold therefore fires once, not on every
        message, and a footswitch sending 127 then 0 fires once per press.

        @param mode          The trigger mode.
        @param triggerValue  Threshold for Above mode; ignored by the other modes.
        @param lastValue     Previously seen controller value, or < 0 if none yet.
        @param value         The incoming controller value.
        @return true if this transition should fire the trigger.
    */
    static bool isTriggerEdge (TriggerMode mode, int triggerValue, int lastValue, int value)
    {
        switch (mode) {
            case TriggerMode::Zero:
                return value == 0 && lastValue != 0;
            case TriggerMode::Max:
                return value == 127 && lastValue != 127;
            case TriggerMode::Above:
                break;
        }
        return value >= triggerValue && (lastValue < 0 || lastValue < triggerValue);
    }

    /** Parses a stored trigger mode ("above", "zero" or "max"); anything else
        is treated as "above". */
    static TriggerMode triggerModeFromString (const juce::String& mode)
    {
        if (mode == "zero")
            return TriggerMode::Zero;
        if (mode == "max")
            return TriggerMode::Max;
        return TriggerMode::Above;
    }

    /** String form of isTriggerEdge(), see triggerModeFromString(). */
    static bool isTriggerEdge (const juce::String& mode, int triggerValue, int lastValue, int value)
    {
        return isTriggerEdge (triggerModeFromString (mode), triggerValue, lastValue, value);
    }

    //=========================================================================
    juce::String getTargetType() const { return objectData.getProperty (tags::targetType).toString(); }
    bool isTempoTarget() const { return getTargetType() == "tempo"; }
    bool isTransportTarget() const { return getTargetType() == "transport"; }
    bool isParameterTarget() const { return getTargetType() == "parameter"; }
    /** True for any target that is not a node parameter (tempo, transport). */
    bool isSessionTarget() const { return ! isParameterTarget(); }
    /** The transport action id for a transport target, see transportActionFromString(). */
    juce::String getAction() const { return objectData.getProperty (tags::action).toString(); }
    juce::Uuid getNodeUuid() const { return juce::Uuid (objectData.getProperty (tags::node).toString()); }
    int getParameterIndex() const { return (int) objectData.getProperty (tags::parameter, -1); }

    //=========================================================================
    /** Returns true if the given MIDI message matches this mapping's event
        type, id and channel (channel 0 = omni). Device is not checked here. */
    bool matches (const juce::MidiMessage& msg) const
    {
        const int ch = getMidiChannel();
        if (ch != 0 && msg.getChannel() != ch)
            return false;
        if (isControllerEvent())
            return msg.isController() && msg.getControllerNumber() == getEventId();
        if (isNoteEvent())
            return msg.isNoteOnOrOff() && msg.getNoteNumber() == getEventId();
        return false;
    }

    /** Returns a representative MIDI message for this mapping. */
    juce::MidiMessage getMidiMessage() const
    {
        if (isNoteEvent())
            return juce::MidiMessage::noteOn (1, getEventId(), (juce::uint8) 64);
        if (isControllerEvent())
            return juce::MidiMessage::controllerEvent (1, getEventId(), 64);
        return {};
    }

    //=========================================================================
    /** Build a fully-formed mapping from a captured MIDI message and target.
        Used by the Learn flow and by tests. */
    static MidiMapping fromCapture (const juce::String& device,
                                    const juce::MidiMessage& msg,
                                    const juce::String& targetType,
                                    const juce::Uuid& node,
                                    int parameter)
    {
        MidiMapping m { juce::String() };
        m.setProperty (tags::device, device);
        m.setEventFromMessage (msg);
        m.setProperty (tags::targetType, targetType);
        m.setProperty (tags::node, node.toString());
        m.setProperty (tags::parameter, parameter);
        return m;
    }

    /** Build a session-level tempo (tap tempo) mapping from a captured message.
        Has no node/parameter target. */
    static MidiMapping fromCaptureTempo (const juce::String& device,
                                         const juce::MidiMessage& msg)
    {
        MidiMapping m { juce::String() };
        m.setProperty (tags::device, device);
        m.setEventFromMessage (msg);
        m.setProperty (tags::targetType, "tempo");
        return m;
    }

    /** Build a session-level transport mapping from a captured message.
        Has no node/parameter target.
        @param action A transport action id, see toString (TransportAction). */
    static MidiMapping fromCaptureTransport (const juce::String& device,
                                             const juce::MidiMessage& msg,
                                             const juce::String& action)
    {
        MidiMapping m { juce::String() };
        m.setProperty (tags::device, device);
        m.setEventFromMessage (msg);
        m.setProperty (tags::targetType, "transport");
        m.setProperty (tags::action, action);
        return m;
    }

private:
    /** Populate eventType/eventId/midiChannel from a note or controller message. */
    void setEventFromMessage (const juce::MidiMessage& msg)
    {
        if (msg.isController()) {
            setProperty (tags::eventType, "controller");
            setProperty (tags::eventId, msg.getControllerNumber());
            setProperty (tags::midiChannel, msg.getChannel());
        } else if (msg.isNoteOnOrOff()) {
            setProperty (tags::eventType, "note");
            setProperty (tags::eventId, msg.getNoteNumber());
            setProperty (tags::midiChannel, msg.getChannel());
        }
    }

    void setMissingProperties()
    {
        stabilizePropertyString (tags::uuid, juce::Uuid().toString());
        stabilizePropertyString (tags::name, juce::String());
        stabilizePropertyString (tags::device, juce::String());
        stabilizePropertyString (tags::deviceName, juce::String());
        stabilizePropertyString (tags::eventType, "controller");
        stabilizePropertyPOD (tags::eventId, 0);
        stabilizePropertyPOD (tags::midiChannel, 0);
        stabilizePropertyPOD (tags::toggle, false);
        stabilizePropertyString (tags::triggerMode, "above");
        stabilizePropertyPOD (tags::triggerValue, 67);
        stabilizePropertyString (tags::targetType, "parameter");
        stabilizePropertyString (tags::action, juce::String());
        stabilizePropertyString (tags::node, juce::String());
        stabilizePropertyPOD (tags::parameter, -1);
    }
};

} // namespace element
