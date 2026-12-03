#ifndef YADAW_SRC_AUDIO_MIXER_MINIMIXASINSTRUMENT
#define YADAW_SRC_AUDIO_MIXER_MINIMIXASINSTRUMENT

#include "audio/engine/NodeSet.hpp"
#include "audio/mixer/MiniMix.hpp"
#include "audio/mixer/Mixer.hpp"

namespace YADAW::Audio::Mixer
{
class MiniMixAsInstrument:
    public YADAW::Audio::Engine::NodeSet,
    public YADAW::Audio::Mixer::Mixer::Component
{
public:
    MiniMixAsInstrument(
    YADAW::Audio::Engine::AudioDeviceGraphBase& graph,
    YADAW::Audio::Engine::Extension::UpstreamLatency& upstreamLatency,
    YADAW::Audio::Engine::PDC::Extension& pdcExt,
        YADAW::Audio::Base::ChannelGroupType channelGroupType,
        std::uint32_t channelCountInGroup = 0
    );
    ~MiniMixAsInstrument();
public:
    const MiniMix& miniMix() const;
    MiniMix& miniMix();
private:
    std::variant<std::monostate, ade::NodeHandle, YADAW::Audio::Engine::PDC> instrument_;
    MiniMix miniMix_;
    static void* getComponentFunc(YADAW::Audio::Mixer::Mixer::Component& sender);
};
}

#endif // YADAW_SRC_AUDIO_MIXER_MINIMIXASINSTRUMENT
