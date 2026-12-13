#include "MiniMixAsInstrument.hpp"

#include "util/Base.hpp"

namespace YADAW::Audio::Mixer
{
plf::hive<YADAW::Audio::Mixer::PluginHostBypass> MiniMixAsInstrument::instrumentPool_;

MiniMixAsInstrument::MiniMixAsInstrument(
    YADAW::Audio::Engine::AudioDeviceGraphBase& graph,
    YADAW::Audio::Engine::Extension::UpstreamLatency& upstreamLatency,
    YADAW::Audio::Engine::PDC::Extension& pdcExt,
    YADAW::Audio::Base::ChannelGroupType channelGroupType,
    std::uint32_t channelCountInGroup):
    YADAW::Audio::Engine::NodeSet(graph),
    YADAW::Audio::Mixer::Mixer::Component(
        &MiniMixAsInstrument::getComponentFunc,
        YADAW::Util::underlyingValue(
            YADAW::Audio::Mixer::Mixer::Component::Type::MiniMixAsInstrument
        ),
        nullptr
    ),
    upstreamLatency_(&upstreamLatency),
    pdcExt_(&pdcExt),
    miniMix_(graph, upstreamLatency, pdcExt, channelGroupType, channelCountInGroup)
{}

MiniMixAsInstrument::~MiniMixAsInstrument()
{}

const MiniMix& MiniMixAsInstrument::miniMix() const
{
    return miniMix_;
}

MiniMix& MiniMixAsInstrument::miniMix()
{
    return miniMix_;
}

std::uint32_t MiniMixAsInstrument::instrumentCount() const
{
    return instruments_.size();
}

OptionalRef<const YADAW::Audio::Mixer::PluginHostBypass>
MiniMixAsInstrument::instrumentAt(std::uint32_t index) const
{
    if(index < instruments_.size())
    {
        return *instruments_[index];
    }
    return std::nullopt;
}

OptionalRef<YADAW::Audio::Mixer::PluginHostBypass>
MiniMixAsInstrument::instrumentAt(std::uint32_t index)
{
    if(index < instruments_.size())
    {
        return *instruments_[index];
    }
    return std::nullopt;
}

OptionalRef<YADAW::Audio::Mixer::PluginHostBypass>
MiniMixAsInstrument::insertInstrument(
    std::uint32_t index, YADAW::Audio::Engine::AudioDeviceProcess process)
{
    if(index <= instruments_.size())
    {
        auto it = instrumentPool_.insert(
            [this](YADAW::Audio::Engine::AudioDeviceProcess process)
            -> YADAW::Audio::Mixer::PluginHostBypass
            {
                if(process.device()->audioInputGroupCount() > 1)
                {
                    return YADAW::Audio::Mixer::PluginHostBypass(
                        *graph_,process,
                        [this](YADAW::Audio::Engine::AudioDeviceGraphBase& graph,
                            YADAW::Audio::Engine::AudioDeviceProcess process)
                        {
                            return YADAW::Audio::Engine::PDC::createIfNeeded(

                            );
                        }
                    );
                }
                return graph_->addNode(process);
            }(process)
        );
        instruments_.insert(instruments_.begin() + index, it);
        return *it;
    }
    return std::nullopt;
}

OptionalRef<YADAW::Audio::Mixer::PluginHostBypass> MiniMixAsInstrument::appendInstrument(
    YADAW::Audio::Engine::AudioDeviceProcess process)
{
    return insertInstrument(instruments_.size(), process);
}

MiniMixAsInstrument::RemoveReturnType MiniMixAsInstrument::removeInstrument(
    std::uint32_t index, std::uint32_t removeCount)
{
    if(removeCount > 0 && index < instruments_.size() && index + removeCount <= instruments_.size())
    {
        assert(miniMix_.chainCount() == miniMixInputs_.size());
        // Disconnect chains of `MiniMix` from the removing instruments
        if(index == 0 && removeCount == instruments_.size())
        {
            FOR_RANGE0(i, miniMixInputs_.size())
            {
                auto& [pi, piNode] = miniMix_.polarityInverterAt(i)->get();
                graph_->disconnect(piNode->inEdges().front());
                miniMixInputs_[i] = {};
            }
        }
        auto end = index + removeCount;
        FOR_RANGE0(i, miniMixInputs_.size())
        {
            auto& miniMixInput = miniMixInputs_[i];
            if(std::find_if(
                instruments_.begin() + index, instruments_.begin() + end,
                [node = miniMixInput.node](
                    plf::hive<YADAW::Audio::Mixer::PluginHostBypass>::iterator iv
                )
                {
                    return iv->bypassSwitcherNode() == node;
                }
            ) != instruments_.begin() + end)
            {
                auto& [pi, piNode] = miniMix_.polarityInverterAt(i)->get();
                graph_->disconnect(piNode->inEdges().front());
                miniMixInput = {};
            }
        }
        struct RemovingInstruments
        {
            YADAW::Audio::Engine::AudioDeviceGraphBase* graph;
            std::vector<plf::hive<YADAW::Audio::Mixer::PluginHostBypass>::iterator> its;
            std::vector<YADAW::Util::PMRUniquePtr<void>> disposeThose;
            RemovingInstruments(
                const MiniMixAsInstrument& sender,
                std::uint32_t index, std::uint32_t removeCount):
                graph(sender.graph_)
            {
                its.reserve(removeCount);
                disposeThose.reserve(removeCount);
                std::copy_n(
                    sender.instruments_.begin() + index, removeCount,
                    std::back_inserter(its)
                );
            }
            ~RemovingInstruments()
            {
                for(const auto& it: its)
                {
                    if(it->index() == 0)
                    {
                        graph->removeNode(std::get<0>(*it));
                    }
                    else
                    {
                        disposeThose.emplace_back(std::get<1>(*it).dismiss());
                    }
                    instrumentPool_.erase(it);
                }
            }
        };
        auto ret = std::make_unique<RemovingInstruments>(
            *this, index, removeCount
        );
        return YADAW::Util::createPMRUniquePtr(std::move(ret));
    }
    return YADAW::Util::createUniquePtr(nullptr);
}

MiniMixAsInstrument::RemoveReturnType MiniMixAsInstrument::clearInstrument()
{
    return removeInstrument(0, instruments_.size());
}

void* MiniMixAsInstrument::getComponentFunc(YADAW::Audio::Mixer::Mixer::Component& sender)
{
    return &static_cast<MiniMixAsInstrument&>(sender);
}
}
