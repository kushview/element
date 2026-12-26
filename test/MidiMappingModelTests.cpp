// SPDX-FileCopyrightText: Copyright (C) Kushview, LLC.
// SPDX-License-Identifier: GPL-3.0-or-later

#include <boost/test/unit_test.hpp>

#include <element/midimapping.hpp>

using namespace element;
using namespace juce;

BOOST_AUTO_TEST_SUITE (MidiMappingModelTests)

BOOST_AUTO_TEST_CASE (DefaultsStabilize)
{
    MidiMapping m ("Test");
    BOOST_REQUIRE (m.isValid());
    BOOST_REQUIRE (Uuid (m.getUuidString()).toString() == m.getUuidString());
    BOOST_REQUIRE (m.getName() == "Test");
    BOOST_REQUIRE (m.getDevice().isEmpty());
    BOOST_REQUIRE (m.getDeviceName().isEmpty());
    BOOST_REQUIRE (m.getEventType() == "controller");
    BOOST_REQUIRE_EQUAL (m.getEventId(), 0);
    BOOST_REQUIRE_EQUAL (m.getMidiChannel(), 0);
    BOOST_REQUIRE (! m.isToggle());
    BOOST_REQUIRE (m.getTriggerMode() == "above");
    BOOST_REQUIRE_EQUAL (m.getTriggerValue(), 67);
    BOOST_REQUIRE (m.getTargetType() == "parameter");
    BOOST_REQUIRE_EQUAL (m.getParameterIndex(), -1);
    BOOST_REQUIRE (m.getAction().isEmpty());
    BOOST_REQUIRE (! m.isSessionTarget());
}

BOOST_AUTO_TEST_CASE (FromCaptureTransport)
{
    auto note = MidiMapping::fromCaptureTransport ("dev-1", MidiMessage::noteOn (2, 60, (uint8) 90), "play");
    BOOST_REQUIRE (note.isTransportTarget());
    BOOST_REQUIRE (note.isSessionTarget());
    BOOST_REQUIRE (! note.isTempoTarget());
    BOOST_REQUIRE (! note.isParameterTarget());
    BOOST_REQUIRE (note.isNoteEvent());
    BOOST_REQUIRE_EQUAL (note.getEventId(), 60);
    BOOST_REQUIRE (note.getAction() == "play");
    BOOST_REQUIRE (note.getNodeUuid().isNull());

    // A CC capture survives a serialize / reload round-trip with its action.
    auto cc = MidiMapping::fromCaptureTransport ("dev-1", MidiMessage::controllerEvent (1, 21, 127), "seekZero");
    MidiMapping loaded (ValueTree::fromXml (cc.data().toXmlString()));
    BOOST_REQUIRE (loaded.isValid());
    BOOST_REQUIRE (loaded.isTransportTarget());
    BOOST_REQUIRE (loaded.isControllerEvent());
    BOOST_REQUIRE_EQUAL (loaded.getEventId(), 21);
    BOOST_REQUIRE (loaded.getAction() == "seekZero");
}

BOOST_AUTO_TEST_CASE (TriggerEdgeAbove)
{
    // Rising crossing only, so a knob held past the threshold fires once.
    BOOST_REQUIRE (MidiMapping::isTriggerEdge ("above", 67, -1, 80)); // no history: counts
    BOOST_REQUIRE (! MidiMapping::isTriggerEdge ("above", 67, -1, 20));
    BOOST_REQUIRE (MidiMapping::isTriggerEdge ("above", 67, 20, 67));    // at the threshold counts
    BOOST_REQUIRE (! MidiMapping::isTriggerEdge ("above", 67, 80, 100)); // already above
    BOOST_REQUIRE (! MidiMapping::isTriggerEdge ("above", 67, 100, 20)); // falling
    BOOST_REQUIRE (MidiMapping::isTriggerEdge ("above", 67, 20, 90));

    // An unknown mode string behaves as "above".
    BOOST_REQUIRE (MidiMapping::isTriggerEdge ("bogus", 67, 20, 90));
    BOOST_REQUIRE (! MidiMapping::isTriggerEdge ("bogus", 67, 80, 100));
}

BOOST_AUTO_TEST_CASE (TriggerModeParsing)
{
    BOOST_REQUIRE (MidiMapping::triggerModeFromString ("above") == TriggerMode::Above);
    BOOST_REQUIRE (MidiMapping::triggerModeFromString ("zero") == TriggerMode::Zero);
    BOOST_REQUIRE (MidiMapping::triggerModeFromString ("max") == TriggerMode::Max);
    BOOST_REQUIRE (MidiMapping::triggerModeFromString ("bogus") == TriggerMode::Above);
    BOOST_REQUIRE (MidiMapping::triggerModeFromString ({}) == TriggerMode::Above);

    // The enum and string forms agree.
    BOOST_REQUIRE (MidiMapping::isTriggerEdge (TriggerMode::Zero, 67, 64, 0));
    BOOST_REQUIRE (MidiMapping::isTriggerEdge (TriggerMode::Max, 67, 64, 127));
    BOOST_REQUIRE (MidiMapping::isTriggerEdge (TriggerMode::Above, 67, 20, 90));
    BOOST_REQUIRE (! MidiMapping::isTriggerEdge (TriggerMode::Above, 67, 80, 100));
}

BOOST_AUTO_TEST_CASE (TriggerEdgeEndpoints)
{
    BOOST_REQUIRE (MidiMapping::isTriggerEdge ("zero", 67, 64, 0));
    BOOST_REQUIRE (MidiMapping::isTriggerEdge ("zero", 67, -1, 0));
    BOOST_REQUIRE (! MidiMapping::isTriggerEdge ("zero", 67, 0, 0)); // parked at 0
    BOOST_REQUIRE (! MidiMapping::isTriggerEdge ("zero", 67, 0, 127));

    BOOST_REQUIRE (MidiMapping::isTriggerEdge ("max", 67, 64, 127));
    BOOST_REQUIRE (MidiMapping::isTriggerEdge ("max", 67, -1, 127));
    BOOST_REQUIRE (! MidiMapping::isTriggerEdge ("max", 67, 127, 127)); // parked at 127
    BOOST_REQUIRE (! MidiMapping::isTriggerEdge ("max", 67, 127, 64));
}

BOOST_AUTO_TEST_CASE (FromCaptureController)
{
    Uuid node;
    auto m = MidiMapping::fromCapture ("dev-1", MidiMessage::controllerEvent (3, 7, 100), "parameter", node, 4);
    BOOST_REQUIRE (m.isControllerEvent());
    BOOST_REQUIRE (! m.isNoteEvent());
    BOOST_REQUIRE_EQUAL (m.getEventId(), 7);
    BOOST_REQUIRE (m.getDevice() == "dev-1");
    BOOST_REQUIRE (m.getNodeUuid() == node);
    BOOST_REQUIRE_EQUAL (m.getParameterIndex(), 4);
}

BOOST_AUTO_TEST_CASE (FromCaptureNote)
{
    Uuid node;
    auto m = MidiMapping::fromCapture ("dev-1", MidiMessage::noteOn (2, 60, (uint8) 90), "parameter", node, 0);
    BOOST_REQUIRE (m.isNoteEvent());
    BOOST_REQUIRE (! m.isControllerEvent());
    BOOST_REQUIRE_EQUAL (m.getEventId(), 60);
}

BOOST_AUTO_TEST_CASE (FromCaptureStoresChannel)
{
    const auto cc = MidiMessage::controllerEvent (3, 7, 100);
    const auto note = MidiMessage::noteOn (16, 60, (uint8) 90);

    BOOST_REQUIRE_EQUAL (MidiMapping::fromCapture ("d", cc, "parameter", Uuid(), 0).getMidiChannel(), 3);
    BOOST_REQUIRE_EQUAL (MidiMapping::fromCapture ("d", note, "parameter", Uuid(), 0).getMidiChannel(), 16);
    BOOST_REQUIRE_EQUAL (MidiMapping::fromCaptureTempo ("d", cc).getMidiChannel(), 3);
    BOOST_REQUIRE_EQUAL (MidiMapping::fromCaptureTempo ("d", note).getMidiChannel(), 16);
    BOOST_REQUIRE_EQUAL (MidiMapping::fromCaptureTransport ("d", cc, "play").getMidiChannel(), 3);
    BOOST_REQUIRE_EQUAL (MidiMapping::fromCaptureTransport ("d", note, "play").getMidiChannel(), 16);
}

BOOST_AUTO_TEST_CASE (MatchesController)
{
    Uuid node;
    auto m = MidiMapping::fromCapture ("d", MidiMessage::controllerEvent (1, 7, 0), "parameter", node, 0);
    BOOST_REQUIRE (m.matches (MidiMessage::controllerEvent (1, 7, 64)));
    // only the captured channel matches
    BOOST_REQUIRE (! m.matches (MidiMessage::controllerEvent (9, 7, 64)));
    // wrong CC number rejected
    BOOST_REQUIRE (! m.matches (MidiMessage::controllerEvent (1, 8, 64)));
    // note message rejected for a controller mapping
    BOOST_REQUIRE (! m.matches (MidiMessage::noteOn (1, 7, (uint8) 64)));
}

BOOST_AUTO_TEST_CASE (MatchesOmni)
{
    auto m = MidiMapping::fromCapture ("d", MidiMessage::controllerEvent (1, 7, 0), "parameter", Uuid(), 0);
    m.setProperty (tags::midiChannel, 0);
    BOOST_REQUIRE (m.matches (MidiMessage::controllerEvent (1, 7, 64)));
    BOOST_REQUIRE (m.matches (MidiMessage::controllerEvent (9, 7, 64)));
}

BOOST_AUTO_TEST_CASE (MatchesSpecificChannel)
{
    auto m = MidiMapping::fromCapture ("d", MidiMessage::controllerEvent (1, 7, 0), "parameter", Uuid(), 0);
    m.setProperty (tags::midiChannel, 5);
    BOOST_REQUIRE (m.matches (MidiMessage::controllerEvent (5, 7, 64)));
    BOOST_REQUIRE (! m.matches (MidiMessage::controllerEvent (6, 7, 64)));
}

BOOST_AUTO_TEST_CASE (MatchesNote)
{
    auto m = MidiMapping::fromCapture ("d", MidiMessage::noteOn (1, 60, (uint8) 64), "parameter", Uuid(), 0);
    BOOST_REQUIRE (m.matches (MidiMessage::noteOn (1, 60, (uint8) 100)));
    BOOST_REQUIRE (m.matches (MidiMessage::noteOff (1, 60)));
    BOOST_REQUIRE (! m.matches (MidiMessage::noteOn (1, 61, (uint8) 100)));
    BOOST_REQUIRE (! m.matches (MidiMessage::controllerEvent (1, 60, 64)));
}

BOOST_AUTO_TEST_CASE (DeviceNamePersists)
{
    MidiMapping m ("Test");
    // Default is empty and setMissingProperties must not clobber a set value.
    BOOST_REQUIRE (m.getDeviceName().isEmpty());
    m.setDeviceName ("nanoKONTROL2");
    BOOST_REQUIRE (m.getDeviceName() == "nanoKONTROL2");

    // Survives a serialize / reload round-trip.
    MidiMapping loaded (ValueTree::fromXml (m.data().toXmlString()));
    BOOST_REQUIRE (loaded.isValid());
    BOOST_REQUIRE (loaded.getDeviceName() == "nanoKONTROL2");
}

BOOST_AUTO_TEST_CASE (ValueTreeRoundTrip)
{
    Uuid node;
    auto m = MidiMapping::fromCapture ("dev-x", MidiMessage::controllerEvent (1, 20, 0), "parameter", node, 2);
    m.setProperty (tags::name, "Filter");

    auto xml = m.data().toXmlString();
    auto reparsed = ValueTree::fromXml (xml);
    BOOST_REQUIRE (reparsed.isValid());

    MidiMapping loaded (reparsed);
    BOOST_REQUIRE (loaded.isValid());
    BOOST_REQUIRE (loaded.getName() == "Filter");
    BOOST_REQUIRE (loaded.getDevice() == "dev-x");
    BOOST_REQUIRE_EQUAL (loaded.getEventId(), 20);
    BOOST_REQUIRE (loaded.getNodeUuid() == node);
    BOOST_REQUIRE_EQUAL (loaded.getParameterIndex(), 2);
}

BOOST_AUTO_TEST_SUITE_END()
