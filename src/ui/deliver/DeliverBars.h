// SPDX-License-Identifier: GPL-3.0-or-later
// DeliverBars — the strips around the Deliver page's viewer and timeline in Resolve 21's
// arrangement: the in / out / duration row over the picture, the clip thumbnails under it and
// the bar with the render range above the timeline.
#pragma once

#include "core/Rational.h"

#include <QImage>
#include <QList>
#include <QString>
#include <QWidget>

class QComboBox;
class QLabel;
class QSlider;

namespace kk {

struct AppContext;
class Timeline;
class TimelineWidget;

/// The row over the picture: IN and OUT timecodes at the left, DURATION at the right.
/// Thread-safety: GUI thread only.
class DeliverViewerInfoRow : public QWidget
{
    Q_OBJECT
public:
    static constexpr int kHeight = 26;
    explicit DeliverViewerInfoRow(AppContext& ctx, QWidget* parent = nullptr);

private:
    void refresh();

    AppContext& m_ctx;
    QLabel* m_in = nullptr;
    QLabel* m_out = nullptr;
    QLabel* m_duration = nullptr;
};

/// One thumbnail per clip of the picture (the top video clip at each cut), with its number,
/// source timecode, track and name; the clip under the playhead has a red frame; a click moves
/// the playhead to the clip.
class DeliverClipStrip : public QWidget
{
    Q_OBJECT
public:
    static constexpr int kHeight = 135; ///< with the line under it
    explicit DeliverClipStrip(AppContext& ctx, QWidget* parent = nullptr);

    /// One entry of the strip.
    struct Entry
    {
        int track = 0; ///< 0-based video track
        quint64 clipId = 0;
        int64_t start = 0; ///< timeline frame where the shown part begins
        int64_t end = 0;
        int64_t sourceFrames = 0; ///< source time of `start` in timeline frames (the timecode)
        QString name;
        QString path; ///< media file, empty = no picture
        int64_t sourceUs = 0; ///< source time of `start` (thumbnail)
    };
    [[nodiscard]] const QList<Entry>& entries() const { return m_entries; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void rebuild();
    [[nodiscard]] int currentEntry() const;
    [[nodiscard]] QRect cellRect(int index) const;
    void clampScroll();

    AppContext& m_ctx;
    QList<Entry> m_entries;
    Rational m_fps;
    int m_scroll = 0;
};

/// The 40 px bar above the timeline: zoom to fit at the left, "Render" with the range box and
/// the zoom slider.
class DeliverTimelineBar : public QWidget
{
    Q_OBJECT
public:
    static constexpr int kHeight = 41; ///< with the line under it
    /// @p range is re-parented into the bar and shown.
    DeliverTimelineBar(TimelineWidget* timeline, QComboBox* range, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void syncSlider();

    TimelineWidget* m_timeline;
    QSlider* m_zoom = nullptr;
    bool m_syncing = false;
};

} // namespace kk
