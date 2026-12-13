#ifndef YADAW_SRC_AUDIO_MIXER_MINIMIX
#define YADAW_SRC_AUDIO_MIXER_MINIMIX

#include "audio/engine/AudioDeviceGraphBase.hpp"
#include "audio/engine/PDC.hpp"
#include "audio/mixer/Common.hpp"
#include "audio/mixer/Inserts.hpp"
#include "util/OptionalUtil.hpp"

#include <vector>

namespace YADAW::Audio::Mixer
{
/* `MiniMix` is, as its name indicates, a set of parallel chain of inserts
 * combined to one summing.
 * Structure of a `MiniMix`:
 * +-------------------+   +--------+   +------+   +-------+     +---------+
 * | Polarity Inverter |-->| Insert |-->| Mute |-->| Fader |--+->| Summing |
 * +-------------------+   +--------+   +------+   +-------+  |  +---------+
 *                                                            |
 * +-------------------+   +--------+   +------+   +-------+  |
 * | Polarity Inverter |-->| Insert |-->| Mute |-->| Fader |--+
 * +-------------------+   +--------+   +------+   +-------+
 * `MiniMix` is NOT derived from `IAudioDevice` since we need to interact with
 * the nodes inside. The design goal for now is to add aux input/output-related
 * functions (kind of like what `Mixer` does) so that we don't need to interact
 * with nodes directly.
 */
class MiniMix
{
public:
    MiniMix(
        YADAW::Audio::Engine::AudioDeviceGraphBase& graph,
        YADAW::Audio::Engine::Extension::UpstreamLatency& upstreamLatency,
        YADAW::Audio::Engine::PDC::Extension& pdcExt,
        YADAW::Audio::Base::ChannelGroupType channelGroupType,
        std::uint32_t channelCountInGroup = 0
    );
    template<YADAW::Audio::Engine::IsExtension... Extensions>
    requires requires(YADAW::Audio::Engine::AudioDeviceGraph<Extensions...>& graph)
    {
        graph.template getExtension<YADAW::Audio::Engine::Extension::UpstreamLatency>();
        graph.template getExtension<YADAW::Audio::Engine::PDC::Extension>();
    }
    MiniMix(
        YADAW::Audio::Engine::AudioDeviceGraph<Extensions...>& graph,
        YADAW::Audio::Base::ChannelGroupType channelGroupType,
        std::uint32_t channelCountInGroup = 0
    ):
    MiniMix(
        graph,
        graph.template getExtension<YADAW::Audio::Engine::Extension::UpstreamLatency>(),
        graph.template getExtension<YADAW::Audio::Engine::PDC::Extension>(),
        channelGroupType, channelCountInGroup
    )
    {}
public:
    std::pair<YADAW::Audio::Base::ChannelGroupType, std::uint32_t> type() const;
    std::uint32_t chainCount() const;
    OptionalRef<const PolarityInverterAndNode> polarityInverterAt(std::uint32_t index) const;
    OptionalRef<      PolarityInverterAndNode> polarityInverterAt(std::uint32_t index);
    OptionalRef<const YADAW::Audio::Mixer::Inserts> insertsAt(std::uint32_t index) const;
    OptionalRef<      YADAW::Audio::Mixer::Inserts> insertsAt(std::uint32_t index);
    OptionalRef<const MuteAndNode> muteAt(std::uint32_t index) const;
    OptionalRef<      MuteAndNode> muteAt(std::uint32_t index);
    OptionalRef<const FaderAndNode> faderAt(std::uint32_t index) const;
    OptionalRef<      FaderAndNode> faderAt(std::uint32_t index);
public:
    bool insertChain(std::uint32_t insertIndex);
    void appendChain();
    bool removeChain(std::uint32_t first, std::uint32_t last);
    void clearChain();
private:
    YADAW::Audio::Engine::AudioDeviceGraphBase* graph_;
    YADAW::Audio::Engine::Extension::UpstreamLatency* upstreamLatency_;
    YADAW::Audio::Engine::PDC::Extension* pdcExt_;
    std::vector<PolarityInverterAndNode> polarityInverters_;
    std::vector<std::unique_ptr<Inserts>> inserts_;
    std::vector<MuteAndNode> mutes_;
    std::vector<FaderAndNode> faders_;
    std::unique_ptr<YADAW::Audio::Util::Summing> summing_;
    std::variant<ade::NodeHandle, YADAW::Audio::Engine::PDC> summingNodeOrPDC_;
};
}

#endif // YADAW_SRC_AUDIO_MIXER_MINIMIX
