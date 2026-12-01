#include "MiniMix.hpp"

namespace YADAW::Audio::Mixer
{
MiniMix::MiniMix(
    YADAW::Audio::Engine::AudioDeviceGraphBase& graph,
    YADAW::Audio::Base::ChannelGroupType channelGroupType,
    std::uint32_t channelCountInGroup):
    graph_(&graph),
    summing_(
        [](
            YADAW::Audio::Engine::AudioDeviceGraphBase& graph,
            YADAW::Audio::Base::ChannelGroupType channelGroupType,
            std::uint32_t channelCountInGroup
        ) -> SummingAndNode
        {
            auto summing = std::make_unique<YADAW::Audio::Util::Summing>(
                0, channelGroupType, channelCountInGroup
            );
            auto summingNode = graph.addNode(
                YADAW::Audio::Engine::AudioDeviceProcess(*summing)
            );
            return SummingAndNode(std::move(summing), summingNode);
        }(graph, channelGroupType, channelCountInGroup)
    )
{}

std::uint32_t MiniMix::chainCount() const
{
    return inserts_.size();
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
}
