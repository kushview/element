// Copyright 2023 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <map>

#include <element/context.hpp>
#include <element/plugins.hpp>

#include "engine/graphmanager.hpp"
#include "element/tags.hpp"
#include "nodes/audioprocessor.hpp"
#include "nodes/audiorouter.hpp"
#include "nodes/midichannelsplitter.hpp"
#include "nodes/midiprogrammap.hpp"
#include "nodes/placeholder.hpp"
#include "engine/rootgraph.hpp"

#include "tracer.hpp"
#include "utils.hpp"

namespace element {

//==============================================================================
static void showFailedInstantiationAlert (const PluginDescription& desc, const bool async = false)
{
    String header = "Plugin Instantiation Failed";
    String message = desc.name;
    message << " could not be instantiated";

    if (async)
        AlertWindow::showMessageBoxAsync (AlertWindow::WarningIcon, header, message);
    else
        AlertWindow::showMessageBox (AlertWindow::WarningIcon, header, message);
}

//==============================================================================
static void removeCoordinatesProperties (ValueTree data)
{
    data.removeProperty (tags::relativeX, nullptr);
    data.removeProperty (tags::relativeY, nullptr);
}

static void removeWindowProperties (ValueTree data)
{
    data.removeProperty (tags::windowX, nullptr);
    data.removeProperty (tags::windowY, nullptr);
    data.removeProperty (tags::windowVisible, nullptr);
}

//==============================================================================
/** This enforces correct IO nodes based on the graph processor's settings
    in virtual methods like 'acceptsMidi' and 'getTotalNumInputChannels'
    It uses the controller for all node operations so the model will
    stay in sync.
  */
struct IONodeEnforcer
{
    IONodeEnforcer (GraphManager& m)
        : manager (m)
    {
        addMissingIONodes();
    }

private:
    GraphManager& manager;
    void addMissingIONodes()
    {
        auto& graph (manager.getGraph());
        Node model (manager.getGraphModel());

        const bool wantsAudioIn = graph.getNumPorts (PortType::Audio, true) > 0;
        const bool wantsAudioOut = graph.getNumPorts (PortType::Audio, false) > 0;
        const bool wantsMidiIn = graph.getNumPorts (PortType::Midi, true) > 0;
        const bool wantsMidiOut = graph.getNumPorts (PortType::Midi, false) > 0;

        Array<uint32> nodesToRemove;

        ProcessorPtr ioNodes[IONode::numDeviceTypes];
        for (int i = 0; i < manager.getNumNodes(); ++i)
        {
            ProcessorPtr node = manager.getNode (i);
            if (auto* ioProc = dynamic_cast<IONode*> (node.get()))
            {
                const auto type = ioProc->getType();
                // Keep the first IO node found for each type; any additional
                // ones are duplicates (see the re-entrancy bug fixed in
                // IONode::setParentGraph) and get removed below. This also
                // repairs sessions already corrupted by that bug on load.
                if (ioNodes[type] == nullptr)
                    ioNodes[type] = node;
                else
                    nodesToRemove.add (node->nodeId);
            }
        }

        for (int t = 0; t < IONode::numDeviceTypes; ++t)
        {
            if (nullptr != ioNodes[t])
            {
                if (t == IONode::audioInputNode && ! wantsAudioIn)
                    nodesToRemove.add (ioNodes[t]->nodeId);
                if (t == IONode::audioOutputNode && ! wantsAudioOut)
                    nodesToRemove.add (ioNodes[t]->nodeId);
                ;
                if (t == IONode::midiInputNode && ! wantsMidiIn)
                    nodesToRemove.add (ioNodes[t]->nodeId);
                ;
                if (t == IONode::midiOutputNode && ! wantsMidiOut)
                    nodesToRemove.add (ioNodes[t]->nodeId);
                ;
                continue;
            }

            if (t == IONode::audioInputNode && ! wantsAudioIn)
                continue;
            if (t == IONode::audioOutputNode && ! wantsAudioOut)
                continue;
            if (t == IONode::midiInputNode && ! wantsMidiIn)
                continue;
            if (t == IONode::midiOutputNode && ! wantsMidiOut)
                continue;

            PluginDescription desc;
            desc.pluginFormatName = "Internal";
            double rx = 0.5f, ry = 0.5f;
            switch (t)
            {
                case IONode::audioInputNode:
                    desc.fileOrIdentifier = "audio.input";
                    rx = .25;
                    ry = .25;
                    break;
                case IONode::audioOutputNode:
                    desc.fileOrIdentifier = "audio.output";
                    rx = .25;
                    ry = .75;
                    break;
                case IONode::midiInputNode:
                    desc.fileOrIdentifier = "midi.input";
                    rx = .75;
                    ry = .25;
                    break;
                case IONode::midiOutputNode:
                    desc.fileOrIdentifier = "midi.output";
                    rx = .75;
                    ry = .75;
                    break;
            }

            auto nodeId = manager.addNode (&desc, rx, ry);
            ioNodes[t] = manager.getNodeForId (nodeId);
            jassert (ioNodes[t] != nullptr);
        }

        manager.removeNodes (nodesToRemove);

        model.resetPorts();
    }
};

//==============================================================================
class NodeModelUpdater : public ReferenceCountedObject
{
public:
    NodeModelUpdater (GraphManager& m, const ValueTree& d, Processor* o)
        : manager (m), data (d), object (o)
    {
        jassert (object != nullptr);
        if (object)
            portsChangedConnection = object->portsChanged.connect ([this] { onPortsChanged(); });
    }

    ~NodeModelUpdater()
    {
        portsChangedConnection.disconnect();
    }

private:
    GraphManager& manager;
    ValueTree data;
    ProcessorPtr object;
    SignalConnection portsChangedConnection;

    void onPortsChanged()
    {
        const auto newPorts = object->createPortsData();
        int index = data.indexOf (data.getChildWithName (tags::ports));
        if (newPorts.isValid())
        {
            if (index >= 0)
                data.removeChild (index, nullptr);
            else
                index = -1;

            data.addChild (newPorts, index, nullptr);
            manager.removeIllegalConnections();
        }
        if (object->isGraph())
        {
            IONodeEnforcer enforce (manager);
        }
        manager.syncArcsModel();
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NodeModelUpdater)
};

//==============================================================================
class GraphManager::Binding
{
public:
    Binding() = delete;
    Binding (GraphManager& g, ProcessorPtr o, const Node& n)
        : owner (g),
          object (o),
          node (n)
    {
        data = node.data();
        setDataProperties();

        if (node.getNodeType() == types::Graph && object && object->isGraph())
        {
            auto sub = dynamic_cast<GraphNode*> (object.get());
            jassert (sub);

            for (auto portType : { PortType::Audio, PortType::Midi })
            {
                PortArray savedIns, savedOuts;
                node.getPorts (savedIns, savedOuts, portType);
                if (savedIns.size() != sub->getNumPorts (portType, true))
                {
                    sub->setNumPorts (portType, savedIns.size(), true, false);
                }
                if (savedOuts.size() != sub->getNumPorts (portType, false))
                {
                    sub->setNumPorts (portType, savedOuts.size(), false, false);
                }
            }

            manager = std::make_unique<GraphManager> (*sub, owner.pluginManager);
            manager->setNodeModel (node);
        }
        else
        {
            if (node.getNodeType() != types::Graph)
            {
                DBG ("[element] data type is not a graph");
            }
            if (object && ! object->isGraph())
            {
                DBG ("[element] object is not a graph type");
            }
        }
    }

    ~Binding()
    {
        if (manager != nullptr)
        {
            manager.reset();
        }

        node = Node();
        Node::sanitizeRuntimeProperties (data);
        data = ValueTree();
        object = nullptr;
    }

    GraphManager* getSubGraphManager() const { return manager.get(); }

    void setDataProperties()
    {
        if (! data.isValid() || object == nullptr)
            return;
        data.setProperty (tags::id, static_cast<int64> (object->nodeId), nullptr)
            .setProperty (tags::object, object.get(), nullptr);
        if (data.getProperty (tags::name).toString().trim().isEmpty())
            data.setProperty (tags::name, object->getName(), nullptr);
    }

private:
    friend class GraphManager;
    GraphManager& owner;
    ProcessorPtr object;
    Node node;
    ValueTree data;
    std::unique_ptr<GraphManager> manager;
    [[maybe_unused]] UndoManager* undo = nullptr;
};

//==============================================================================
GraphManager::GraphManager (GraphNode& pg, PluginManager& pm)
    : pluginManager (pm), processor (pg), lastUID (0)
{
}

GraphManager::~GraphManager()
{
    // Make sure to dereference Processor's so we don't leak memory
    // If you get warnings by juce's leak detector about graph related
    // objects, then there's probably "object" properties lingering that
    // are referenced in the model;
    Node::sanitizeRuntimeProperties (graph, true);
    graph = arcs = nodes = ValueTree();
}

uint32 GraphManager::getNextUID() noexcept
{
    return ++lastUID;
}

int GraphManager::getNumNodes() const noexcept { return processor.getNumNodes(); }
const ProcessorPtr GraphManager::getNode (const int index) const noexcept { return processor.getNode (index); }

const ProcessorPtr GraphManager::getNodeForId (const uint32 uid) const noexcept
{
    return processor.getNodeForId (uid);
}

const Node GraphManager::getNodeModelForId (const uint32 nodeId) const noexcept
{
    return Node (nodes.getChildWithProperty (tags::id, static_cast<int64> (nodeId)), false);
}

GraphManager* GraphManager::findGraphManagerForGraph (const Node& graph) const noexcept
{
    if (isManaging (graph))
        return const_cast<GraphManager*> (this);

    for (auto* binding : bindings)
    {
        if (auto* m1 = binding->getSubGraphManager())
            if (auto* m2 = m1->findGraphManagerForGraph (graph))
                return m2;
    }

    return nullptr;
}

bool GraphManager::contains (const uint32 nodeId) const
{
    return processor.getNodeForId (nodeId) != nullptr;
}

Processor* GraphManager::createFilter (const PluginDescription* desc, double x, double y, uint32 nodeId)
{
    EL_LOAD_TRACE (String ("createFilter: ") + desc->name);
    String errorMessage;
    auto node = std::unique_ptr<Processor> (
        pluginManager.createGraphNode (*desc, errorMessage));

    if (errorMessage.isNotEmpty())
    {
        std::cerr << "[element] error creating audio plugin: " << errorMessage.toStdString() << std::endl;
        jassert (node == nullptr);
    }

    if (node == nullptr && errorMessage.isEmpty())
    {
        jassertfalse;
        errorMessage = "Could not find node";
    }

    // Defer the prepare: the caller configures buses and restores plugin
    // state first, then prepares once the configuration is final.
    return node != nullptr ? processor.addNode (node.release(), nodeId, true) : nullptr;
}

Processor* GraphManager::createPlaceholder (const Node& node)
{
    auto* ph = new PlaceholderProcessor();
    ph->setupFor (node, processor.getSampleRate(), processor.getBlockSize());
    return processor.addNode (new AudioProcessorNode (node.getNodeId(), ph), node.getNodeId());
}

//==============================================================================
uint32 GraphManager::addNode (const Node& newNode)
{
    if (! newNode.isValid())
    {
        AlertWindow::showMessageBox (AlertWindow::WarningIcon,
                                     TRANS ("Couldn't create Node"),
                                     "Cannot instantiate node without a description");
        return EL_INVALID_NODE;
    }

    uint32 nodeId = EL_INVALID_NODE;
    const PluginDescription desc (pluginManager.findDescriptionFor (newNode));
    if (auto* node = createFilter (&desc, 0, 0, newNode.hasProperty (tags::id) ? newNode.getNodeId() : 0))
    {
        nodeId = node->nodeId;
        ValueTree data = newNode.data().createCopy();
        removeCoordinatesProperties (data);
        removeWindowProperties (data);

        data.setProperty (tags::id, static_cast<int64> (nodeId), nullptr)
            .setProperty (tags::object, node, nullptr)
            .setProperty (tags::type, node->getTypeString(), nullptr)
            .setProperty (tags::pluginIdentifierString, desc.createIdentifierString(), nullptr);

        setupNode (data, node);

        nodes.addChild (data, -1, nullptr);
        changed();
    }
    else
    {
        nodeId = EL_INVALID_NODE;
        AlertWindow::showMessageBox (AlertWindow::WarningIcon, "Couldn't create filter", "The plugin could not be instantiated");
    }

    return nodeId;
}

uint32 GraphManager::addNode (const PluginDescription* desc, double rx, double ry, uint32 nodeId)
{
    if (! desc)
    {
        AlertWindow::showMessageBox (AlertWindow::WarningIcon,
                                     TRANS ("Couldn't create filter"),
                                     TRANS ("Cannot instantiate plugin without a description"));
        return EL_INVALID_NODE;
    }

    if (auto* object = createFilter (desc, rx, ry, nodeId))
    {
        nodeId = object->nodeId;
        ValueTree data = ! object->isGraph() ? ValueTree (types::Node)
                                             : Node::createDefaultGraph (desc->name).data();

        data.setProperty (tags::id, static_cast<int64> (nodeId), nullptr)
            .setProperty (tags::format, desc->pluginFormatName, nullptr)
            .setProperty (tags::identifier, desc->fileOrIdentifier, nullptr)
            .setProperty (tags::type, object->getTypeString(), nullptr)
            .setProperty (tags::name, desc->name, nullptr)
            .setProperty (tags::object, object, nullptr)
            .setProperty (tags::updater, new NodeModelUpdater (*this, data, object), nullptr)
            .setProperty (tags::relativeX, rx, nullptr)
            .setProperty (tags::relativeY, ry, nullptr)
            .setProperty (tags::pluginIdentifierString,
                          desc->createIdentifierString(),
                          nullptr);

        Node node (data, true);
        jassert (node.getFormat().toString().isNotEmpty());
        jassert (node.getIdentifier().toString().isNotEmpty());
        node.resetPorts();

        if (node.isIONode())
        {
            node.getBlockValueTree().setProperty (tags::displayMode, "compact", nullptr);
        }

        PortArray pins, pouts;
        std::vector<PortType> toHide = {
            PortType::Control, PortType::CV, PortType::Video, PortType::Event
        };

        for (const auto& pt : toHide)
        {
            node.getPorts (pins, pouts, pt);
        }

        for (auto& c : pins)
            c.setHiddenOnBlock (true);
        for (auto& c : pouts)
            c.setHiddenOnBlock (true);

        if (object->isSubGraph())
        {
            bindings.add (new Binding (*this, object, node));
        }

        if (auto* const proc = object->getAudioProcessor())
        {
            // try to use stereo by default on newly added plugins
            AudioProcessor::BusesLayout stereoInOut;
            stereoInOut.inputBuses.add (AudioChannelSet::stereo());
            stereoInOut.outputBuses.add (AudioChannelSet::stereo());
            AudioProcessor::BusesLayout stereoOut;
            stereoOut.outputBuses.add (AudioChannelSet::stereo());
            AudioProcessor::BusesLayout* tryStereo = nullptr;
            const auto oldLayout = proc->getBusesLayout();

            if (proc->getTotalNumInputChannels() == 1 && proc->getTotalNumOutputChannels() == 1 && proc->checkBusesLayoutSupported (stereoInOut))
            {
                tryStereo = &stereoInOut;
            }
            else if (proc->getTotalNumInputChannels() == 0 && proc->getTotalNumOutputChannels() == 1 && proc->checkBusesLayoutSupported (stereoOut))
            {
                tryStereo = &stereoOut;
            }

            if (tryStereo != nullptr && proc->checkBusesLayoutSupported (*tryStereo))
            {
                if (object->isPrepared)
                {
                    proc->suspendProcessing (true);
                    proc->releaseResources();

                    if (! proc->setBusesLayout (*tryStereo))
                        proc->setBusesLayout (oldLayout);

                    proc->prepareToPlay (processor.getSampleRate(), processor.getBlockSize());
                    proc->suspendProcessing (false);
                }
                else if (! proc->setBusesLayout (*tryStereo))
                {
                    proc->setBusesLayout (oldLayout);
                }
            }
        }

        // Deferred by createFilter: prepare once the bus layout is final.
        if (processor.prepared() && ! object->isPrepared)
            object->prepare (processor.getSampleRate(), processor.getBlockSize(), &processor);

        nodes.addChild (data, -1, nullptr);
        changed();
    }
    else
    {
        nodeId = EL_INVALID_NODE;
        showFailedInstantiationAlert (*desc, true);
    }

    return nodeId;
}

void GraphManager::removeNode (const uint32 uid)
{
    Array<uint32> uids;
    uids.add (uid);
    removeNodes (uids);
}

void GraphManager::removeNodes (const juce::Array<uint32>& uids)
{
    if (! processor.removeNodes (uids))
        return;

    for (const auto& uid : uids)
    {
        for (int i = 0; i < nodes.getNumChildren(); ++i)
        {
            const Node node (nodes.getChild (i), false);
            if (node.getNodeId() == uid)
            {
                // the model was probably referencing the node ptr
                ProcessorPtr obj = node.getObject();
                if (obj)
                {
                    obj->willBeRemoved();
                    obj->releaseResources();
                }

                for (int j = bindings.size(); --j >= 0;)
                {
                    auto binding = bindings.getUnchecked (j);
                    if (binding->object == obj)
                        bindings.remove (j, true);
                }

                auto data = node.data();
                nodes.removeChild (data, nullptr);
                // clear all referecnce counted objects
                Node::sanitizeProperties (data, true);
                // finally delete the node + plugin instance.
                obj = nullptr;
            }
        }
    }

    jassert (nodes.getNumChildren() == getNumNodes());
    processorArcsChanged();
}

//==============================================================================
void GraphManager::disconnectNode (const uint32 nodeId, const bool inputs, const bool outputs, const bool audio, const bool midi)
{
    jassert (inputs || outputs);
    bool doneAnything = false;

    for (int i = getNumConnections(); --i >= 0;)
    {
        const auto* const c = processor.getConnection (i);
        if ((outputs && c->sourceNode == nodeId) || (inputs && c->destNode == nodeId))
        {
            ProcessorPtr src = processor.getNodeForId (c->sourceNode);
            ProcessorPtr dst = processor.getNodeForId (c->destNode);

            if ((audio && src->getPortType (c->sourcePort) == PortType::Audio && dst->getPortType (c->destPort) == PortType::Audio) || (midi && src->getPortType (c->sourcePort) == PortType::Midi && dst->getPortType (c->destPort) == PortType::Midi))
            {
                removeConnection (i);
                doneAnything = true;
            }
        }
    }

    if (doneAnything)
        processorArcsChanged();
}

void GraphManager::removeIllegalConnections()
{
    if (processor.removeIllegalConnections())
        processorArcsChanged();
}

int GraphManager::getNumConnections() const noexcept
{
    jassert (arcs.getNumChildren() == processor.getNumConnections());
    return processor.getNumConnections();
}

const GraphNode::Connection* GraphManager::getConnection (const int index) const noexcept
{
    return processor.getConnection (index);
}

const GraphNode::Connection* GraphManager::getConnectionBetween (uint32 sourceFilterUID, int sourceFilterChannel, uint32 destFilterUID, int destFilterChannel) const noexcept
{
    return processor.getConnectionBetween (sourceFilterUID, sourceFilterChannel, destFilterUID, destFilterChannel);
}

bool GraphManager::canConnect (uint32 sourceFilterUID, int sourceFilterChannel, uint32 destFilterUID, int destFilterChannel) const noexcept
{
    return processor.canConnect (sourceFilterUID, sourceFilterChannel, destFilterUID, destFilterChannel);
}

bool GraphManager::addConnection (uint32 sourceFilterUID, int sourcePort, uint32 destFilterUID, int destPort)
{
    const bool result = processor.addConnection (sourceFilterUID, (uint32) sourcePort, destFilterUID, (uint32) destPort);
    if (result)
        processorArcsChanged();

    return result;
}

void GraphManager::removeConnection (const int index)
{
    processor.removeConnection (index);
    processorArcsChanged();
}

void GraphManager::removeConnection (uint32 sourceNode, uint32 sourcePort, uint32 destNode, uint32 destPort)
{
    if (processor.removeConnection (sourceNode, sourcePort, destNode, destPort))
        processorArcsChanged();
}

/** Finds where a port saved in a session is now.

    Ports are saved by index, which can change if a new version of a plugin has
    more or fewer channels or parameters.

    @param savedPorts   The ports the node had when it was saved
    @param object       The loaded node
    @param port         The saved port index

    @return the index of the port with the same type and channel, or
            EL_INVALID_PORT if it's gone and the index is another port now
*/
static uint32 findSavedPort (const ValueTree& savedPorts, const Processor& object, uint32 port)
{
    const auto data = savedPorts.getChildWithProperty (tags::index, (int) port);
    if (! data.hasProperty (tags::channel))
        return port;

    const Port saved (data);
    const auto newPort = object.getPortForChannel (saved.getType(), data[tags::channel], saved.isInput());
    if (newPort == EL_INVALID_PORT && port >= object.getNumPorts())
        return port;
    return newPort;
}

void GraphManager::setNodeModel (const Node& node)
{
    EL_LOAD_TRACE (String ("setNodeModel: ") + node.getName());
    loaded = false;

    processor.clear();
    graph = node.data();
    arcs = node.getArcsValueTree();
    nodes = node.getNodesValueTree();

    if (graph.hasProperty (tags::updater))
    {
        graph.setProperty (tags::updater, (NodeModelUpdater*) nullptr, nullptr);
        graph.removeProperty (tags::updater, nullptr);
    }

    graph.setProperty (tags::updater, new NodeModelUpdater (*this, graph, &processor), nullptr);

    Array<ValueTree> failed;
    std::map<uint32, ValueTree> savedPorts;
    for (int i = 0; i < nodes.getNumChildren(); ++i)
    {
        Node node (nodes.getChild (i), false);
        const PluginDescription desc (pluginManager.findDescriptionFor (node));
        if (ProcessorPtr obj = createFilter (&desc, 0, 0, node.getNodeId()))
        {
            savedPorts[node.getNodeId()] = node.getPortsValueTree().createCopy();
            setupNode (node.data(), obj);
            obj->setEnabled (node.isEnabled());
            node.setProperty (tags::enabled, obj->isEnabled());
        }
        else if (ProcessorPtr ph = createPlaceholder (node))
        {
            DBG ("[element] couldn't create node: " << node.getName() << ". Creating offline placeholder");
            node.data().setProperty (tags::object, ph.get(), nullptr);
            node.data().setProperty (tags::missing, true, nullptr);
        }
        else
        {
            DBG ("[element] couldn't create node: " << node.getName());
            failed.add (node.data());
        }
    }

    for (const auto& n : failed)
    {
        nodes.removeChild (n, nullptr);
        Node::sanitizeRuntimeProperties (n);
    }
    failed.clearQuick();

    // If you hit this, then failed nodes didn't get handled properly
    jassert (nodes.getNumChildren() == processor.getNumNodes());

    // Refresh engine-side nodes. Coalesced: the render sequence would be
    // invalidated again by the arc loop below, so don't force a build here.
    processor.triggerAsyncUpdate();

    for (int i = 0; i < arcs.getNumChildren(); ++i)
    {
        ValueTree arc (arcs.getChild (i));
        const auto sourceNode = (uint32) (int) arc.getProperty (tags::sourceNode);
        const auto destNode = (uint32) (int) arc.getProperty (tags::destNode);

        // The index of a missing connection may be older than the saved ports.
        if (! arc.getProperty (tags::missing, false))
        {
            for (const auto& [nodeTag, portTag] : { std::pair (tags::sourceNode, tags::sourcePort), std::pair (tags::destNode, tags::destPort) })
            {
                const auto nodeId = (uint32) (int) arc.getProperty (nodeTag);
                const auto object = processor.getNodeForId (nodeId);
                const auto ports = savedPorts.find (nodeId);
                if (object != nullptr && ports != savedPorts.end())
                    arc.setProperty (portTag, (int) findSavedPort (ports->second, *object, (uint32) (int) arc.getProperty (portTag)), nullptr);
            }

            if ((int) arc.getProperty (tags::sourcePort) < 0 || (int) arc.getProperty (tags::destPort) < 0)
            {
                failed.add (arc);
                continue;
            }
        }

#if 0
        auto src = processor.getNodeForId (sourceNode);
        auto dst = processor.getNodeForId (destNode);
        if (src && dst) {
            DBG("connection " << src->getName() << " to " << dst->getName());
        }
#endif
        bool worked = processor.addConnection (sourceNode, (uint32) (int) arc.getProperty (tags::sourcePort), destNode, (uint32) (int) arc.getProperty (tags::destPort));

        if (worked)
        {
            arc.removeProperty (tags::missing, 0);
        }
        else
        {
            DBG ("[element] failed creating connection: ");
            const Node graphObject (graph, false);

            if (graphObject.getNodeById (sourceNode).isValid() && graphObject.getNodeById (destNode).isValid())
            {
                DBG ("[element] set missing connection");
                // if the nodes are valid then preserve it
                arc.setProperty (tags::missing, true, 0);
            }
            else
            {
                DBG ("[element] purge failed arc");
                failed.add (arc);
            }
        }
    }

    const bool discardFailedConnections = true;
    if (discardFailedConnections)
        for (const auto& n : failed)
            arcs.removeChild (n, nullptr);

    loaded = true;
    jassert (arcs.getNumChildren() == processor.getNumConnections());
    failed.clearQuick();

    {
        EL_LOAD_TRACE ("setNodeModel: enforce IO + sync arcs");
        IONodeEnforcer enforceIONodes (*this);
        processorArcsChanged();
    }
}

void GraphManager::savePluginStates()
{
    for (int i = 0; i < nodes.getNumChildren(); ++i)
    {
        Node node (nodes.getChild (i), false);
        node.savePluginState();
    }
}

void GraphManager::clear()
{
    loaded = false;

    if (graph.isValid())
    {
        Node::sanitizeRuntimeProperties (graph);
        graph.removeChild (arcs, nullptr);
        graph.removeChild (nodes, nullptr);
        nodes.removeAllChildren (nullptr);
        arcs.removeAllChildren (nullptr);
        graph.addChild (nodes, -1, nullptr);
        graph.addChild (arcs, -1, nullptr);
    }

    processor.clear();
    changed();
}

void GraphManager::processorArcsChanged()
{
    ValueTree newArcs = ValueTree (tags::arcs);
    for (int i = 0; i < processor.getNumConnections(); ++i)
        newArcs.addChild (Node::makeArc (*processor.getConnection (i)), -1, nullptr);

    for (int i = 0; i < arcs.getNumChildren(); ++i)
    {
        const ValueTree arc (arcs.getChild (i));
        if (true == (bool) arc[tags::missing])
        {
            ValueTree missingArc = arc.createCopy();
            if (processor.addConnection (
                    (uint32) (int) missingArc[tags::sourceNode],
                    (uint32) (int) missingArc[tags::sourcePort],
                    (uint32) (int) missingArc[tags::destNode],
                    (uint32) (int) missingArc[tags::destPort]))
            {
                missingArc.removeProperty (tags::missing, 0);
            }

            newArcs.addChild (missingArc, -1, 0);
        }
    }

    const auto index = graph.indexOf (arcs);
    graph.removeChild (arcs, nullptr);
    graph.addChild (newArcs, index, nullptr);
    arcs = graph.getChildWithName (tags::arcs);
    changed();
}

void GraphManager::setupNode (const ValueTree& data, ProcessorPtr obj)
{
    jassert (obj && data.hasType (types::Node));
    Node node (data, false);
    node.setProperty (tags::type, obj->getTypeString())
        .setProperty (tags::object, obj.get());

    PortArray ins, outs;
    node.getPorts (ins, outs, PortType::Audio);
    bool resetPorts = false;
    juce::ignoreUnused (resetPorts);

    if (obj->isSubGraph())
    {
        bindings.add (new Binding (*this, obj, node));
        resetPorts = true;
    }

    node.setProperty (tags::updater, new NodeModelUpdater (*this, data, obj.get()));

    if (auto* const proc = obj->getAudioProcessor())
    {
        EL_LOAD_TRACE (String ("setupNode: buses: ") + node.getName());
        bool busesConfigured = false;
        {
            // try to load buses layout.
            const auto buses = node.data().getChildWithName (tags::buses);
            if (buses.isValid() && buses.getNumChildren() >= 2)
            {
                AudioProcessor::BusesLayout layout;
                busesConfigured = false;
                for (const auto& data : buses.getChildWithName (tags::inputs))
                {
                    const auto str = data.getProperty (tags::arrangement).toString();
                    const auto acs = AudioChannelSet::fromAbbreviatedString (str);
                    layout.inputBuses.add (acs);
                }

                for (const auto& data : buses.getChildWithName (tags::outputs))
                {
                    const auto str = data.getProperty (tags::arrangement).toString();
                    const auto acs = AudioChannelSet::fromAbbreviatedString (str);
                    layout.outputBuses.add (acs);
                }

                if (proc->checkBusesLayoutSupported (layout))
                {
                    if (obj->isPrepared)
                    {
                        proc->suspendProcessing (true);
                        proc->releaseResources();
                        busesConfigured = proc->setBusesLayoutWithoutEnabling (layout);
                        proc->prepareToPlay (processor.getSampleRate(), processor.getBlockSize());
                        proc->suspendProcessing (false);
                    }
                    else
                    {
                        // Not prepared yet (deferred by createFilter): the
                        // layout can be applied directly.
                        busesConfigured = proc->setBusesLayoutWithoutEnabling (layout);
                    }
                }
            }
        }

        // try to match ports if needed
        if (! busesConfigured && (proc->getTotalNumInputChannels() != ins.size() || proc->getTotalNumOutputChannels() != outs.size()))
        {
            AudioProcessor::BusesLayout layout;

            layout.inputBuses.add (AudioChannelSet::namedChannelSet (ins.size()));
            layout.outputBuses.add (AudioChannelSet::namedChannelSet (outs.size()));

            if (proc->checkBusesLayoutSupported (layout))
            {
                if (obj->isPrepared)
                {
                    proc->suspendProcessing (true);
                    proc->releaseResources();
                    proc->setBusesLayoutWithoutEnabling (layout);
                    proc->prepareToPlay (processor.getSampleRate(), processor.getBlockSize());
                    proc->suspendProcessing (false);
                }
                else
                {
                    proc->setBusesLayoutWithoutEnabling (layout);
                }
            }

            resetPorts = true;
        }
    }

    {
        EL_LOAD_TRACE (String ("setupNode: restore state: ") + node.getName());
        // A subgraph's descendants were already restored one-by-one by the
        // child GraphManager the Binding created above — restoring them again
        // here would call setStateInformation twice per nesting level.
        if (obj->isSubGraph())
            node.restoreOwnPluginState();
        else
            node.restorePluginState();
    }
    {
        EL_LOAD_TRACE (String ("setupNode: reset ports: ") + node.getName());
        node.resetPorts();
    }

    // Deferred by createFilter: prepare only now that the bus layout and
    // plugin state are final, so the plugin is prepared exactly once.
    if (processor.prepared() && ! obj->isPrepared)
        obj->prepare (processor.getSampleRate(), processor.getBlockSize(), &processor);

    if (node.isA ("Element", EL_NODE_ID_MIDI_INPUT_DEVICE) || node.isA ("Element", EL_NODE_ID_MIDI_OUTPUT_DEVICE))
    {
        jassert (node.getNumPorts() == 1);
    }

    jassert (node.getNumPorts() == static_cast<int> (obj->getNumPorts()));
}

// MARK: Root Graph Controller
RootGraphManager::RootGraphManager (RootGraph& graph, PluginManager& plugins)
    : GraphManager (graph, plugins),
      root (graph)
{
}

RootGraphManager::~RootGraphManager() {}

void RootGraphManager::unloadGraph()
{
    getRootGraph().clear();
}

} // namespace element
