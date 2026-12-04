// SPDX-License-Identifier: GPL-3.0-or-later
// AudioTransportRow — the 36 px row across the Audio page between the meters and the timeline:
// the big timecode at the left, the timeline's name, the transport buttons in the middle and
// the Automation modes at the right.
#pragma once

#include <QWidget>

class QLabel;

namespace kk {

struct AppContext;
class AutomationBar;
class MixerController;

/// The timecode follows the playhead of the active timeline; the buttons are the registry's
/// transport commands (so their keys, tooltips and state are the Edit page's).
/// Thread-safety: GUI thread only.
class AudioTransportRow : public QWidget
{
    Q_OBJECT
public:
    /// Row height (px).
    static constexpr int kHeight = 36;
    /// Width of the left column over the track headers (R21 Audio page: the line is at x = 230).
    static constexpr int kHeaderColumnWidth = 231;
    AudioTransportRow(AppContext& ctx, MixerController* mixer, QWidget* parent = nullptr);

    [[nodiscard]] AutomationBar* automationBar() const { return m_automation; }
    [[nodiscard]] QLabel* timecodeLabel() const { return m_timecode; }

private:
    void refreshTimecode();

    AppContext& m_ctx;
    QLabel* m_timecode = nullptr;
    QLabel* m_name = nullptr;
    AutomationBar* m_automation = nullptr;
};

/// The tool row above the audio timeline (Resolve 21: 50 px of icons right of two timecode
/// boxes): the in and out timecodes at the left, the edit tools, snapping, linked selection,
/// markers and zoom as icon buttons.
class AudioToolRow : public QWidget
{
    Q_OBJECT
public:
    /// Width of the timecode column: the timeline's track header column.
    AudioToolRow(AppContext& ctx, QWidget* parent = nullptr);

private:
    void refreshMarks();

    AppContext& m_ctx;
    QLabel* m_in = nullptr;
    QLabel* m_out = nullptr;
};

} // namespace kk
