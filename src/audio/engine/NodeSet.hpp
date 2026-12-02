#ifndef YADAW_SRC_AUDIO_ENGINE_NODESET
#define YADAW_SRC_AUDIO_ENGINE_NODESET

#include "audio/engine/AudioDeviceGraphBase.hpp"
#include "util/PolymorphicDeleter.hpp"

#include <ade/node.hpp>
#include <ade/handle.hpp>

#include <variant>

namespace YADAW::Audio::Engine
{
// `NodeSet` manages multiple nodes as one logical entity and provide extra
// convenient functions to access and modify inner nodes for things that need us
// to subclass `IAudioDevice` and manually maintain a graph-like mechanism
// inside it otherwise.
// I initially created this class to introduce `YADAW::Audio::Mixer::MiniMix`,
// but this might solve more problems than I expect:
// - Plugins that use multichannel speaker arrangements might have different
//   channel definitions depending on the plugin API, and some plugins don't
//   support multichannel speaker arrangements at all and make every channel an
//   mono channel group. We can sandwich the plugin node with two adaptors (like
//   `ChannelGroupRemixer`) and manage those nodes into a `NodeSet`.
// - PDC is implemented by `MultiInputDeviceWithPDC` that maintains a simple
//   graph in itself, being a perfect facility to be renovated into a `NodeSet`.
//   The only problem is that we have to manually create and destroy the PDC
//   device, which is an error-prone way (unless we use a wrapper of the graph
//   like `AudioDeviceGraphWithPDC`, also error-prone in its own right).
// `NodeSet` can be nested, but not intersected.
class NodeSet
{
public:
    struct NodePosition { ade::NodeHandle node; std::uint32_t index; };
    using Passthrough = std::monostate;
    using InputPosition  = std::variant<Passthrough, std::vector<NodePosition>>;
    using OutputPosition = std::variant<Passthrough, NodePosition>;
public:
    NodeSet(YADAW::Audio::Engine::AudioDeviceGraphBase& graph): graph_(&graph) {}
    virtual ~NodeSet() {}
public:
    virtual std::uint32_t inputCount() const = 0;
    virtual std::uint32_t outputCount() const = 0;
    virtual std::optional<InputPosition>  inputAt(std::uint32_t index) const = 0;
    virtual std::optional<OutputPosition> outputAt(std::uint32_t index) const = 0;
    virtual YADAW::Util::PMRUniquePtr<void> dismiss()
    {
        return YADAW::Util::createUniquePtr(nullptr);
    }
    virtual bool dismissed() const = 0;
    virtual std::uint32_t innerNodeSetCount() const
    {
        return 0U;
    }
    virtual OptionalRef<NodeSet> innerNodeSetAt(std::uint32_t index)
    {
        return std::nullopt;
    }
    virtual OptionalRef<const NodeSet> innerNodeSetAt(std::uint32_t index) const
    {
        return std::nullopt;
    }
    template<std::output_iterator<YADAW::Util::PMRUniquePtr<void>> OutputIt>
    static OutputIt dismissRecursively(NodeSet& nodeSet, OutputIt out)
    {
        *out++ = nodeSet.dismiss();
        FOR_RANGE0(i, nodeSet.innerNodeSetCount())
        {
            out = dismissRecursively(nodeSet.innerNodeSetAt(i)->get(), out);
        }
        return out;
    }
    using InputChangedCallback        = void(NodeSet& sender);
    using OutputChangedCallback       = void(NodeSet& sender);
    using InnerNodeSetChangedCallback = void(NodeSet& sender);
    virtual bool setInputChangedCallback(std::function<InputChangedCallback>&& callback)
    {
        if(acceptCallback_ & AcceptCallback::InputChanged)
        {
            inputChangedCallback_ = std::move(callback);
            return true;
        }
        return false;
    }
    virtual bool setOutputChangedCallback(std::function<OutputChangedCallback>&& callback)
    {
        if(acceptCallback_ & AcceptCallback::OutputChanged)
        {
            outputChangedCallback_ = std::move(callback);
            return true;
        }
        return false;
    }
    virtual bool setInnerNodeSetChangedCallback(std::function<InnerNodeSetChangedCallback>&& callback)
    {
        if(acceptCallback_ & AcceptCallback::InnerNodeSetChanged)
        {
            innerNodeSetChangedCallback_ = std::move(callback);
            return true;
        }
        return false;
    }
protected:
    YADAW::Audio::Engine::AudioDeviceGraphBase* graph_;
    std::function<InputChangedCallback> inputChangedCallback_;
    std::function<OutputChangedCallback> outputChangedCallback_;
    std::function<InnerNodeSetChangedCallback> innerNodeSetChangedCallback_;
    enum AcceptCallback: std::uint8_t
    {
        InputChanged        = 0x01,
        OutputChanged       = 0x02,
        InnerNodeSetChanged = 0x04
    };
    std::uint8_t acceptCallback_;
};
}

#endif // YADAW_SRC_AUDIO_ENGINE_NODESET
