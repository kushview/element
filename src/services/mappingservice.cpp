// Copyright 2023 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <element/juce/audio_devices.hpp>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/session.hpp>
#include <element/signals.hpp>
#include <element/ui.hpp>

#include "engine/mappingengine.hpp"
#include "services/deviceservice.hpp"
#include "services/mappingservice.hpp"
#include "services/sessionservice.hpp"

using namespace juce;

namespace element {

enum LearnState
{
    CaptureStopped = 0,
    CaptureParameter,
    CaptureControl
};

class AudioProcessorParameterCapture : public AsyncUpdater
{
public:
    AudioProcessorParameterCapture()
    {
        capture.set (false);
    }

    ~AudioProcessorParameterCapture() noexcept
    {
        clear();
    }

    void handleAsyncUpdate() override
    {
        AudioProcessor* capturedProcessor = nullptr;
        ProcessorPtr capturedObject = nullptr;
        Node capturedNode = Node();
        int capturedParameter = Processor::NoParameter;

        {
            ScopedLock sl (lock);
            capturedNode = node;
            capturedObject = object;
            capturedProcessor = processor;
            capturedParameter = parameter;
            ignoreUnused (capturedProcessor);

            node = Node();
            object = nullptr;
            processor = nullptr;
            parameter = Processor::NoParameter;
        }

        if (capturedObject != nullptr && capturedObject.get() == capturedNode.getObject())
        {
            if (Processor::isSpecialParameter (capturedParameter) || isPositiveAndBelow (capturedParameter, capturedObject->getParameters().size()))
            {
                callback (capturedNode, capturedParameter);
            }
        }

        clear();
    }

    void clear()
    {
        capture.set (false);
        for (auto* mappable : mappables)
            mappable->clear();
        mappables.clearQuick (true);
    }

    void addNodes (SessionPtr session)
    {
        clear();

        capture.set (false);

        for (int i = 0; i < session->getNumGraphs(); ++i)
        {
            const auto graph (session->getGraph (i));
            addNodesRecursive (graph);
        }

        capture.set (true);
    }

    CriticalSection lock;
    Signal<void (const Node&, int)> callback;
    Atomic<bool> capture = false;
    Node node;
    ProcessorPtr object = nullptr;
    AudioProcessor* processor = nullptr;
    int parameter = -1;

private:
    class Mappable : public Parameter::Listener
    {
    public:
        Mappable (AudioProcessorParameterCapture& c, const Node& n)
            : capture (c), node (n), object (n.getObject())
        {
            connect();
        }

        ~Mappable() noexcept
        {
            clear();
        }

        void clear()
        {
            for (auto* const param : object->getParameters())
                param->removeListener (this);
            for (auto& c : connections)
                c.disconnect();
        }

        void connect()
        {
            if (connections.size() > 0)
                clear();

            connections.add (object->enablementChanged.connect (
                [this] (Processor* p) { onEnablementChanged (p); }));
            connections.add (object->bypassChanged.connect (
                [this] (Processor* p) { onBypassChanged (p); }));
            connections.add (object->muteChanged.connect (
                [this] (Processor* p) { onMuteChanged (p); }));
            connections.add (object->gainChanged.connect (
                [this] (Processor* p) { onGainChanged (p); }));
            connections.add (object->inputGainChanged.connect (
                [this] (Processor* p) { onInputGainChanged (p); }));

            for (auto* const param : object->getParameters())
                param->addListener (this);
        }

        void controlValueChanged (int index, float) override
        {
            if (capture.capture.get() == false)
                return;
            ScopedLock sl (capture.lock);
            capture.capture.set (false);
            capture.node = node;
            capture.object = object;
            capture.processor = object->getAudioProcessor();
            capture.parameter = index;
            capture.triggerAsyncUpdate();
        }

        void controlTouched (int, bool) override {}

        void onEnablementChanged (Processor*)
        {
            if (capture.capture.get() == false)
                return;
            capture.capture.set (false);
            ScopedLock sl (capture.lock);
            capture.node = node;
            capture.object = object;
            capture.processor = object->getAudioProcessor();
            capture.parameter = Processor::EnabledParameter;
            capture.triggerAsyncUpdate();
        }

        void onBypassChanged (Processor*)
        {
            if (capture.capture.get() == false)
                return;
            capture.capture.set (false);
            ScopedLock sl (capture.lock);
            capture.node = node;
            capture.object = object;
            capture.processor = object->getAudioProcessor();
            capture.parameter = Processor::BypassParameter;
            capture.triggerAsyncUpdate();
        }

        void onMuteChanged (Processor*)
        {
            if (capture.capture.get() == false)
                return;
            capture.capture.set (false);
            ScopedLock sl (capture.lock);
            capture.node = node;
            capture.object = object;
            capture.processor = object->getAudioProcessor();
            capture.parameter = Processor::MuteParameter;
            capture.triggerAsyncUpdate();
        }

        void onGainChanged (Processor*)
        {
            if (capture.capture.get() == false)
                return;
            capture.capture.set (false);
            ScopedLock sl (capture.lock);
            capture.node = node;
            capture.object = object;
            capture.processor = object->getAudioProcessor();
            capture.parameter = Processor::OutputGainParameter;
            capture.triggerAsyncUpdate();
        }

        void onInputGainChanged (Processor*)
        {
            if (capture.capture.get() == false)
                return;
            capture.capture.set (false);
            ScopedLock sl (capture.lock);
            capture.node = node;
            capture.object = object;
            capture.processor = object->getAudioProcessor();
            capture.parameter = Processor::InputGainParameter;
            capture.triggerAsyncUpdate();
        }

    private:
        AudioProcessorParameterCapture& capture;
        Node node;
        ProcessorPtr object;
        Array<SignalConnection> connections;
    };

    OwnedArray<Mappable> mappables;

    void addNodesRecursive (const Node& node)
    {
        for (int j = 0; j < node.getNumNodes(); ++j)
        {
            const auto child (node.getNode (j));
            if (Processor* const object = child.getObject())
                mappables.add (new Mappable (*this, child));
            if (child.data().getNumChildren() > 0)
                addNodesRecursive (child);
        }
    }
};

class MappingService::Impl
{
public:
    Impl() {}
    ~Impl()
    {
        capture.clear();
    }

    bool isCaptureComplete() const
    {
        ProcessorPtr object = node.getObject();
        return object != nullptr && (Processor::isSpecialParameter (parameter) || isPositiveAndBelow (parameter, object->getParameters().size())) && (message.isController() || message.isNoteOnOrOff());
    }

    AudioProcessorParameterCapture capture;
    LearnState learnState = CaptureStopped;

    Node node = Node();
    int parameter = -1;
    MidiMessage message;
    String device;

    // Target for the armed capture: "parameter" (node + param), "tempo" or
    // "transport" (with pendingTransportAction).
    String pendingTargetType = "parameter";
    TransportAction pendingTransportAction = TransportAction::Play;
};

MappingService::MappingService()
{
    impl.reset (new Impl());
}

MappingService::~MappingService()
{
    capturedConnection.disconnect();
    capturedParamConnection.disconnect();
    impl = nullptr;
}

void MappingService::activate()
{
    Service::activate();
    auto& capture (impl->capture);
    auto& mapping (context().mapping());
    capturedConnection = mapping.mappingCapturedSignal().connect ([this] { onControlCaptured(); });
    capturedParamConnection = capture.callback.connect (
        [this] (const Node& node, int parameter) { onParameterCaptured (node, parameter); });
    tempoTapConnection = mapping.tempoTapAppliedSignal().connect ([this] { onTempoTapApplied(); });
    transportActionConnection = mapping.transportActionSignal().connect ([this] (TransportAction action) {
        if (auto engine = context().audio())
            engine->performTransportAction (action);
    });

    // Refresh persisted device names (and repaint the table) when a MIDI device
    // is hot-plugged or removed, and when a session finishes loading.
    if (auto* devices = sibling<DeviceService>())
        devicesChangedConnection = devices->sigMidiDevicesChanged.connect ([this] {
            syncDeviceNames();
            if (auto* gui = sibling<GuiService>())
                gui->stabilizeViews();
        });

    // Bindings hold on to processors, which are replaced when undo restores a node.
    if (auto* engine = sibling<EngineService>())
    {
        const auto rebuild = [this] (const Node&) { context().mapping().rebuildBindings (context().session()); };
        nodeRemovedConnection = engine->sigNodeRemoved.connect (rebuild);
        nodeRestoredConnection = engine->sigNodeRestored.connect (rebuild);
    }

    if (auto* sessions = sibling<SessionService>())
        sessionLoadedConnection = sessions->sigSessionLoaded.connect ([this] { syncDeviceNames(); });

    mapping.rebuildBindings (context().session());
    mapping.startListening (context().midi());
    syncDeviceNames();
}

void MappingService::deactivate()
{
    Service::deactivate();
    context().mapping().stopListening (context().midi());
    capturedConnection.disconnect();
    capturedParamConnection.disconnect();
    devicesChangedConnection.disconnect();
    sessionLoadedConnection.disconnect();
    nodeRemovedConnection.disconnect();
    nodeRestoredConnection.disconnect();
    tempoTapConnection.disconnect();
    transportActionConnection.disconnect();
}

bool MappingService::isLearning() const
{
    return impl && impl->learnState != CaptureStopped;
}

void MappingService::learn (const bool shouldLearn)
{
    auto& capture (impl->capture);
    auto& mapping (context().mapping());

    impl->learnState = CaptureStopped;
    impl->pendingTargetType = "parameter";
    capture.clear();
    mapping.captureMapping (false);

    if (shouldLearn)
    {
        DBG ("[element] MappingService: start learning");
        impl->learnState = CaptureParameter;
        capture.addNodes (context().session());
    }
}

void MappingService::tapTempo()
{
    if (auto bpm = context().mapping().tapTempo (Time::getMillisecondCounterHiRes()))
        if (auto session = context().session())
            session->setProperty (tags::tempo, *bpm);
}

void MappingService::armSessionCapture (const String& targetType)
{
    impl->capture.clear();
    impl->pendingTargetType = targetType;
    impl->learnState = CaptureControl;
    context().mapping().captureMapping (true);
}

MidiMapping MappingService::findMapping (const MappingPredicate& predicate)
{
    if (auto session = context().session())
        for (int i = 0; i < session->getNumMidiMappings(); ++i)
            if (auto m = session->getMidiMapping (i); predicate (m))
                return m;
    return MidiMapping();
}

void MappingService::removeMappings (const MappingPredicate& predicate)
{
    auto session = context().session();
    if (session == nullptr)
        return;

    bool removed = false;
    for (int i = session->getNumMidiMappings(); --i >= 0;)
    {
        auto m = session->getMidiMapping (i);
        if (predicate (m))
        {
            session->removeMidiMapping (m);
            removed = true;
        }
    }

    if (removed)
    {
        context().mapping().rebuildBindings (session);
        if (auto* gui = sibling<GuiService>())
            gui->stabilizeViews();
    }
}

String MappingService::describeTrigger (const MidiMapping& m)
{
    if (! m.isValid())
        return {};
    return (m.isNoteEvent() ? String ("Note ") : String ("CC ")) + String (m.getEventId());
}

void MappingService::addLearnedMapping (const MidiMapping& newMapping)
{
    auto session = context().session();
    session->addMidiMapping (newMapping);
    context().mapping().rebuildBindings (session); // live immediately
    if (auto* gui = sibling<GuiService>())
        gui->stabilizeViews();
}

static bool isTempo (const MidiMapping& m) { return m.isTempoTarget(); }

static MappingService::MappingPredicate isTransport (TransportAction action)
{
    return [action] (const MidiMapping& m) {
        return m.isTransportTarget() && m.getAction() == toString (action);
    };
}

void MappingService::learnTempo() { armSessionCapture ("tempo"); }
bool MappingService::hasTempoMapping() { return findMapping (isTempo).isValid(); }
String MappingService::getTempoMappingDescription() { return describeTrigger (findMapping (isTempo)); }
void MappingService::clearTempoMapping() { removeMappings (isTempo); }

void MappingService::learnTransport (TransportAction action)
{
    impl->pendingTransportAction = action;
    armSessionCapture ("transport");
}

bool MappingService::hasTransportMapping (TransportAction action)
{
    return findMapping (isTransport (action)).isValid();
}

String MappingService::getTransportMappingDescription (TransportAction action)
{
    return describeTrigger (findMapping (isTransport (action)));
}

void MappingService::clearTransportMapping (TransportAction action)
{
    removeMappings (isTransport (action));
}

void MappingService::onParameterCaptured (const Node& node, int parameter)
{
    if (impl->learnState == CaptureParameter)
    {
        DBG ("[element] MappingService: got parameter: " << parameter);
        auto& mapping (context().mapping());
        impl->learnState = CaptureControl;
        impl->node = node;
        impl->parameter = parameter;
        mapping.captureMapping (true);
    }
    else
    {
        DBG ("[element] received captured param: invalid state: " << (int) impl->learnState);
    }
}

void MappingService::onControlCaptured()
{
    auto session = context().session();

    if (impl->learnState == CaptureControl)
    {
        auto& mapping (context().mapping());
        impl->learnState = CaptureStopped;
        impl->message = mapping.getCapturedMessage();
        impl->device = mapping.getCapturedDevice();

        DBG ("[element] MappingService: captured MIDI on device: " << impl->device);

        const bool haveMidi = impl->message.isController() || impl->message.isNoteOnOrOff();

        if (impl->pendingTargetType == "tempo" && haveMidi)
        {
            addLearnedMapping (MidiMapping::fromCaptureTempo (impl->device, impl->message));
        }
        else if (impl->pendingTargetType == "transport" && haveMidi)
        {
            addLearnedMapping (MidiMapping::fromCaptureTransport (
                impl->device, impl->message, toString (impl->pendingTransportAction)));
        }
        else if (impl->pendingTargetType == "parameter" && impl->isCaptureComplete())
        {
            addLearnedMapping (MidiMapping::fromCapture (
                impl->device, impl->message, "parameter", impl->node.getUuid(), impl->parameter));
        }

        impl->pendingTargetType = "parameter";
    }
    else
    {
        DBG ("[element] received captured control: invalid state: " << (int) impl->learnState);
    }
}

void MappingService::refresh()
{
    syncDeviceNames();
    context().mapping().rebuildBindings (context().session());
}

void MappingService::syncDeviceNames()
{
    auto session = context().session();
    if (session == nullptr)
        return;

    const auto devices = juce::MidiInput::getAvailableDevices();
    for (int i = 0; i < session->getNumMidiMappings(); ++i)
    {
        auto mapping = session->getMidiMapping (i);
        const auto identifier = mapping.getDevice();
        if (identifier.isEmpty())
            continue;

        for (const auto& info : devices)
        {
            if (info.identifier != identifier)
                continue;
            if (mapping.getDeviceName() != info.name)
                mapping.setDeviceName (info.name);
            break;
        }
    }
}

void MappingService::remove (const MidiMapping& mapping)
{
    auto session = context().session();
    session->removeMidiMapping (mapping);
    context().mapping().rebuildBindings (session);
    if (auto* gui = sibling<GuiService>())
        gui->stabilizeViews();
}

} // namespace element
