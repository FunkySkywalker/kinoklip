// SPDX-License-Identifier: GPL-3.0-or-later
// EmbeddedAudioPanel - the "Embedded Audio" panel of the Media page: the audio channels of the
// clip in the source viewer, as 16 meter strips with a dB scale (Meters) or its waveform.
#pragma once

#include "ui/common/PanelFrame.h"

class QStackedWidget;
class QTabBar;

namespace kk {

class ChannelMeters;

/// Right column, top: tabs "Meters" and "Waveform" under the panel title, then 16 vertical
/// channel strips (numbers above, dB scale at the left, a "Monitor" strip at the right).
/// The strips of the clip's own channels are drawn lit; the others are dimmed. Levels follow
/// the audio engine only while it plays this clip, so a stopped viewer shows empty strips.
/// Thread-safety: GUI thread only.
class EmbeddedAudioPanel : public PanelFrame
{
    Q_OBJECT
public:
    explicit EmbeddedAudioPanel(QWidget* parent = nullptr);

    /// Number of audio channels the shown clip has (0 = no clip or no audio).
    void setChannelCount(int channels);
    [[nodiscard]] int channelCount() const { return m_channels; }

    /// Number of channel strips drawn.
    static constexpr int kStrips = 16;

private:
    QTabBar* m_tabs = nullptr;
    QStackedWidget* m_pages = nullptr;
    ChannelMeters* m_meters = nullptr;
    int m_channels = 0;
};

} // namespace kk
