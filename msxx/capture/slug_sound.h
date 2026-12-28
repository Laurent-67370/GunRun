// The Sound filter of all six games: 3, 4 and 5's own (port/sound_filter.h), used here so that turning it makes no click.
// That code starts from silence when the choice changes, a step in the middle of a sound. Here the new choice first hears
// the last moments of the sound, and takes over from the old one within a hundredth of a second.
// Off, the samples are not touched. Only what is played goes through it: not the game, its saves or a recording.
#pragma once
#include "sound_filter.h"
#include <vector>
namespace slug {
class SoundFilter {
public:
    // samples: `channels` in turn, `count` of them in all
    void Apply(int16_t *samples, size_t count, int choice, uint32_t rate, int channels) {
        choice = std::clamp(choice, 0, port::SoundFilter::kChoices - 1);
        const size_t ch = static_cast<size_t>(std::clamp(channels, 1, 2));
        count -= count % ch;
        if (!count || !rate) {
            return;
        }
        if (rate != m_rate || ch != m_channels) {
            *this = {};
            m_rate = rate;
            m_channels = ch;
        }
        if (choice != m_choice) {
            m_old = m_now;
            m_oldChoice = m_choice;
            m_now = {};
            m_choice = choice;
            std::vector<int16_t> heard = m_past;
            m_now.Apply(heard.data(), heard.size(), choice, rate, static_cast<int>(ch));
            m_fade = m_fadeAll = rate / 100;
        }
        // (the end of the sound as it came, for the next change)
        const size_t keep = std::min(count, kPast * ch);
        m_past.insert(m_past.end(), samples + count - keep, samples + count);
        m_past.erase(m_past.begin(), m_past.end() - static_cast<std::ptrdiff_t>(std::min(m_past.size(), kPast * ch)));
        if (!m_choice && !m_fade) {
            return;
        }
        std::vector<int16_t> &old = m_work;
        old.clear();
        if (m_fade) {
            old.assign(samples, samples + std::min(count, m_fade * ch));
            m_old.Apply(old.data(), old.size(), m_oldChoice, rate, static_cast<int>(ch));
        }
        m_now.Apply(samples, count, m_choice, rate, static_cast<int>(ch));
        for (size_t i = 0; i < old.size(); i++) {
            const double was = static_cast<double>(m_fade - i / ch) / static_cast<double>(m_fadeAll);
            samples[i] = static_cast<int16_t>(std::lround(old[i] * was + samples[i] * (1 - was)));
        }
        m_fade -= old.size() / ch;
    }

private:
    static constexpr size_t kPast = 256; // (far longer than either filter remembers)
    port::SoundFilter m_now, m_old;
    int m_choice = 0, m_oldChoice = 0;
    uint32_t m_rate = 0;
    size_t m_channels = 0, m_fade = 0, m_fadeAll = 1;
    std::vector<int16_t> m_past, m_work;
};
} // namespace slug
