#ifndef YADAW_SRC_AUDIO_MIXER_MINIMIXASINSTRUMENT
#define YADAW_SRC_AUDIO_MIXER_MINIMIXASINSTRUMENT

#include "audio/engine/NodeSet.hpp"
#include "audio/mixer/MiniMix.hpp"
#include "audio/mixer/Mixer.hpp"
#include "audio/mixer/PluginHostBypass.hpp"
#include "util/PolymorphicDeleter.hpp"

#include <plf_hive.h>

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
    std::uint32_t instrumentCount() const;
    OptionalRef<const YADAW::Audio::Mixer::PluginHostBypass> instrumentAt(std::uint32_t index) const;
    OptionalRef<      YADAW::Audio::Mixer::PluginHostBypass> instrumentAt(std::uint32_t index);
    OptionalRef<      YADAW::Audio::Mixer::PluginHostBypass> insertInstrument(
        std::uint32_t index,
        YADAW::Audio::Engine::AudioDeviceProcess process
    );
    OptionalRef<YADAW::Audio::Mixer::PluginHostBypass> appendInstrument(
        YADAW::Audio::Engine::AudioDeviceProcess process
    );
    using RemoveReturnType = YADAW::Util::PMRUniquePtr<void>;
    RemoveReturnType removeInstrument(
        std::uint32_t index, std::uint32_t removeCount
    );
    RemoveReturnType clearInstrument();
public:
    std::uint32_t inputCount() const override;
    std::uint32_t outputCount() const override;
    std::optional<InputPosition> inputAt(std::uint32_t index) const override;
    std::optional<OutputPosition> outputAt(std::uint32_t index) const override;
private:
    YADAW::Audio::Engine::Extension::UpstreamLatency* upstreamLatency_;
    YADAW::Audio::Engine::PDC::Extension* pdcExt_;
    using Pool = plf::hive<YADAW::Audio::Mixer::PluginHostBypass>;
    static Pool instrumentPool_;
    std::vector<Pool::iterator> instruments_;
    std::vector<NodeSet::NodePosition> miniMixInputs_;
    MiniMix miniMix_;
    static void* getComponentFunc(YADAW::Audio::Mixer::Mixer::Component& sender);
};
}

#endif // YADAW_SRC_AUDIO_MIXER_MINIMIXASINSTRUMENT
