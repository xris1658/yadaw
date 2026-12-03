#include "MiniMixAsInstrument.hpp"

#include "util/Base.hpp"

namespace YADAW::Audio::Mixer
{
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

void* MiniMixAsInstrument::getComponentFunc(YADAW::Audio::Mixer::Mixer::Component& sender)
{
    return &static_cast<MiniMixAsInstrument&>(sender);
}
}
