// Copyright 2023 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <vector>

#include <element/context.hpp>
#include <element/engine.hpp>
#include <element/plugins.hpp>
#include <element/signals.hpp>

#include "messages.hpp"

using namespace juce;

namespace element {

class AddPluginAction : public juce::UndoableAction
{
public:
    AddPluginAction (Services& _app, const AddPluginMessage& msg)
        : app (_app), graph (msg.graph), description (msg.description), builder (msg.builder), verified (msg.verified) {}
    ~AddPluginAction() noexcept {}

    bool perform() override
    {
        addedNode = Node();
        if (auto* ec = app.find<EngineService>())
            if (graph.isGraph())
                addedNode = addPlugin (*ec);
        return addedNode.isValid();
    }

    bool undo() override
    {
        if (! addedNode.isValid())
            return false;
        if (! havePosition)
            addedNode.getRelativePosition (x, y);
        havePosition = true;
        if (auto* ec = app.find<EngineService>())
            ec->removeNode (addedNode);
        addedNode = Node();
        return true;
    }

private:
    Services& app;
    const Node graph;
    const PluginDescription description;
    const ConnectionBuilder builder;
    const bool verified = true;
    double x, y;
    bool havePosition = false;
    Node addedNode;

    Node addPlugin (EngineService& ec)
    {
        auto node = app.context().plugins().getDefaultNode (description);
        if (! node.isValid())
            return ec.addPlugin (graph, description, builder, verified);
        return ec.addNode (node, graph, builder);
    }
};

/** A connection that can be found again if the ports of its nodes change. */
class SavedArc
{
public:
    SavedArc (const Node& graph, const Arc& a)
        : arc (a), source (graph, a.sourceNode, a.sourcePort), dest (graph, a.destNode, a.destPort) {}

    /** Returns the connection between the same channels, with their current ports. */
    Arc find (const Node& graph) const
    {
        return { arc.sourceNode, source.find (graph, arc.sourceNode, arc.sourcePort), arc.destNode, dest.find (graph, arc.destNode, arc.destPort) };
    }

private:
    struct Channel
    {
        PortType type { PortType::Unknown };
        int channel = -1;
        bool input = false;

        Channel (const Node& graph, uint32 nodeId, uint32 port)
        {
            const ProcessorPtr object = graph.getNodeById (nodeId).getObject();
            if (object == nullptr || port >= object->getNumPorts())
                return;
            type = object->getPortType (port);
            channel = object->getChannelPort (port);
            input = object->isPortInput (port);
        }

        uint32 find (const Node& graph, uint32 nodeId, uint32 port) const
        {
            const ProcessorPtr object = graph.getNodeById (nodeId).getObject();
            return object != nullptr && channel >= 0 ? object->getPortForChannel (type, channel, input) : port;
        }
    };

    const Arc arc;
    const Channel source, dest;
};

class RemoveNodeAction : public juce::UndoableAction
{
public:
    explicit RemoveNodeAction (Services& a, const Node& node)
        : app (a), targetGraph (node.getParentGraph()), nodeUuid (node.getUuid())
    {
        node.getArcs (arcs);
        Node mutableNode (node);
        mutableNode.savePluginState();
        for (const auto* arc : arcs)
            savedArcs.push_back ({ targetGraph, *arc });
        node.getRelativePosition (x, y);
        nodeData = node.data().createCopy();
        Node::sanitizeRuntimeProperties (nodeData);
    }

    bool perform() override
    {
        auto& ec = *app.find<EngineService>();
        ec.removeNode (nodeUuid);
        return true;
    }

    bool undo() override
    {
        auto& ec = *app.find<EngineService>();
        bool handled = true;

        const Node newNode (nodeData, false);
        auto createdNode (ec.addNode (newNode, targetGraph, builder));
        createdNode.setRelativePosition (x, y); // TODO: GraphManager should handle this

        for (const auto& saved : savedArcs)
        {
            const auto arc = saved.find (targetGraph);
            ec.addConnection (arc.sourceNode, arc.sourcePort, arc.destNode, arc.destPort, targetGraph);
        }

        return handled;
    }

private:
    std::vector<SavedArc> savedArcs;
    Services& app;
    juce::ValueTree nodeData;
    const Node targetGraph;
    const juce::Uuid nodeUuid;
    ConnectionBuilder builder;
    juce::OwnedArray<Arc> arcs;
    double x = 0.5;
    double y = 0.5;
    bool isDataValid() const
    {
        return targetGraph.isGraph() && ! nodeUuid.isNull() && nodeData.isValid();
    }
};

class AddConnectionAction : public juce::UndoableAction
{
public:
    AddConnectionAction (Services& a, const Node& targetGraph, const uint32 sn, const uint32 sp, const uint32 dn, const uint32 dp)
        : app (a), graph (targetGraph), arc (sn, sp, dn, dp), savedArc (targetGraph, arc)
    {
    }

    bool perform() override
    {
        auto& ec = *app.find<EngineService>();
        arc = savedArc.find (graph);
        if (! graph.isValid())
            ec.addConnection (arc.sourceNode, arc.sourcePort, arc.destNode, arc.destPort);
        else
            ec.addConnection (arc.sourceNode, arc.sourcePort, arc.destNode, arc.destPort, graph);
        return true;
    }

    bool undo() override
    {
        auto& ec = *app.find<EngineService>();
        arc = savedArc.find (graph);
        if (! graph.isValid())
            ec.removeConnection (arc.sourceNode, arc.sourcePort, arc.destNode, arc.destPort);
        else
            ec.removeConnection (arc.sourceNode, arc.sourcePort, arc.destNode, arc.destPort, graph);
        return true;
    }

private:
    Services& app;
    const Node graph;
    Arc arc;
    const SavedArc savedArc;
};

class RemoveConnectionAction : public juce::UndoableAction
{
public:
    RemoveConnectionAction (Services& a, const Node& targetGraph, const uint32 sn, const uint32 sp, const uint32 dn, const uint32 dp)
        : app (a), graph (targetGraph), arc (sn, sp, dn, dp), savedArc (targetGraph, arc)
    {
    }

    bool perform() override
    {
        auto& ec = *app.find<EngineService>();
        arc = savedArc.find (graph);
        if (! graph.isValid())
            ec.removeConnection (arc.sourceNode, arc.sourcePort, arc.destNode, arc.destPort);
        else
            ec.removeConnection (arc.sourceNode, arc.sourcePort, arc.destNode, arc.destPort, graph);
        return true;
    }

    bool undo() override
    {
        auto& ec = *app.find<EngineService>();
        arc = savedArc.find (graph);
        if (! graph.isValid())
            ec.addConnection (arc.sourceNode, arc.sourcePort, arc.destNode, arc.destPort);
        else
            ec.addConnection (arc.sourceNode, arc.sourcePort, arc.destNode, arc.destPort, graph);
        return true;
    }

private:
    Services& app;
    const Node graph;
    Arc arc;
    const SavedArc savedArc;
};

//=============================================================================

void AddPluginMessage::createActions (Services& app, OwnedArray<UndoableAction>& actions) const
{
    actions.add (new AddPluginAction (app, *this));
}

void RemoveNodeMessage::createActions (Services& app, OwnedArray<UndoableAction>& actions) const
{
    if (node.isValid())
        actions.add (new RemoveNodeAction (app, node));
    for (const auto& n : nodes)
        actions.add (new RemoveNodeAction (app, n));
}

void AddConnectionMessage::createActions (Services& app, OwnedArray<UndoableAction>& actions) const
{
    jassert (usePorts()); // channel-ports not yet supported
    actions.add (new AddConnectionAction (app, target, sourceNode, sourcePort, destNode, destPort));
}

void RemoveConnectionMessage::createActions (Services& app, OwnedArray<UndoableAction>& actions) const
{
    jassert (usePorts()); // channel-ports not yet supported
    actions.add (new RemoveConnectionAction (app, target, sourceNode, sourcePort, destNode, destPort));
}

} // namespace element
