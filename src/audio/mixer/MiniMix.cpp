#include "MiniMix.hpp"

namespace YADAW::Audio::Mixer
{
MiniMix::MiniMix(
    YADAW::Audio::Engine::AudioDeviceGraphBase& graph,
    YADAW::Audio::Engine::Extension::UpstreamLatency& upstreamLatency,
    YADAW::Audio::Engine::PDC::Extension& pdcExt,
    YADAW::Audio::Base::ChannelGroupType channelGroupType,
    std::uint32_t channelCountInGroup):
    graph_(&graph),
    upstreamLatency_(&upstreamLatency),
    pdcExt_(&pdcExt),
    summing_(std::make_unique<YADAW::Audio::Util::Summing>(
        0, channelGroupType, channelCountInGroup
    )),
    summingNodeOrPDC_(
        std::in_place_type<ade::NodeHandle>,
        graph.addNode(YADAW::Audio::Engine::AudioDeviceProcess(*summing_))
    )
{}

std::pair<YADAW::Audio::Base::ChannelGroupType, std::uint32_t> MiniMix::type() const
{
    auto& channelGroup = summing_->audioOutputGroupAt(0)->get();
    return {channelGroup.type(), channelGroup.channelCount()};
}

std::uint32_t MiniMix::chainCount() const
{
    return inserts_.size();
}

OptionalRef<const PolarityInverterAndNode> MiniMix::polarityInverterAt(std::uint32_t index) const
{
    if(index < polarityInverters_.size())
    {
        return polarityInverters_[index];
    }
    return std::nullopt;
}

OptionalRef<PolarityInverterAndNode> MiniMix::polarityInverterAt(std::uint32_t index)
{
    if(index < polarityInverters_.size())
    {
        return polarityInverters_[index];
    }
    return std::nullopt;
}

OptionalRef<const YADAW::Audio::Mixer::Inserts> MiniMix::insertsAt(std::uint32_t index) const
{
    if(index < inserts_.size())
    {
        return *inserts_[index];
    }
    return std::nullopt;
}

OptionalRef<YADAW::Audio::Mixer::Inserts> MiniMix::insertsAt(std::uint32_t index)
{
    if(index < inserts_.size())
    {
        return *inserts_[index];
    }
    return std::nullopt;
}

OptionalRef<const MuteAndNode> MiniMix::muteAt(std::uint32_t index) const
{
    if(index < mutes_.size())
    {
        return mutes_[index];
    }
    return std::nullopt;
}

OptionalRef<MuteAndNode> MiniMix::muteAt(std::uint32_t index)
{
    if(index < mutes_.size())
    {
        return mutes_[index];
    }
    return std::nullopt;
}

OptionalRef<const FaderAndNode> MiniMix::faderAt(std::uint32_t index) const
{
    if(index < faders_.size())
    {
        return faders_[index];
    }
    return std::nullopt;
}

OptionalRef<FaderAndNode> MiniMix::faderAt(std::uint32_t index)
{
    if(index < faders_.size())
    {
        return faders_[index];
    }
    return std::nullopt;
}

bool MiniMix::insertChain(std::uint32_t insertIndex)
{
    if(insertIndex <= inserts_.size())
    {
        auto oldChainCount = chainCount();
        auto [channelGroupType, channelCountInGroup] = type();
        auto& [polarityInverter, polarityInverterNode] = *polarityInverters_.emplace(
            polarityInverters_.begin() + insertIndex,
            createDeviceAndNode<PolarityInverter>(
                *graph_, channelGroupType, channelCountInGroup
            )
        );
        auto& [mute, muteNode] = *mutes_.emplace(
            mutes_.begin() + insertIndex,
            createDeviceAndNode<YADAW::Audio::Util::Mute>(
                *graph_, channelGroupType, channelCountInGroup
            )
        );
        auto& [fader, faderNode] = *faders_.emplace(
            faders_.begin() + insertIndex,
            createDeviceAndNode<YADAW::Audio::Mixer::VolumeFader>(
                *graph_, channelGroupType, channelCountInGroup
            )
        );
        auto summing = std::make_unique<YADAW::Audio::Util::Summing>(
            oldChainCount + 1, channelGroupType, channelCountInGroup
        );
        auto summingNodeOrPDC = summing->audioInputGroupCount() > 1?
            decltype(summingNodeOrPDC_)(
                std::in_place_type<YADAW::Audio::Engine::PDC>,
                YADAW::Audio::Engine::PDC(
                    *graph_,
                    *upstreamLatency_, *pdcExt_,
                    YADAW::Audio::Engine::AudioDeviceProcess(*summing)
                )
            ):
            decltype(summingNodeOrPDC_)(
                std::in_place_type<ade::NodeHandle>,
                graph_->addNode(
                    YADAW::Audio::Engine::AudioDeviceProcess(*summing)
                )
            );
        std::swap(summing, summing_);
        std::swap(summingNodeOrPDC, summingNodeOrPDC_);
        auto& oldSumming = summing;
        auto& oldSummingNodeOrPDC = summingNodeOrPDC;
        // TODO: Dispose things before updating connections
        return true;
    }
    return false;
}

void MiniMix::appendChain()
{
    insertChain(chainCount());
}

bool MiniMix::removeChain(std::uint32_t first, std::uint32_t last)
{
    // TODO
    return false;
}

void MiniMix::clearChain()
{
    removeChain(0, chainCount());
}
}
