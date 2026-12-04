// SPDX-License-Identifier: GPL-3.0-or-later
// DeliverBars implementation.
#include "ui/deliver/DeliverBars.h"

#include "core/Project.h"
#include "core/Timeline.h"
#include "media/MediaCache.h"
#include "render/RenderTypes.h"
#include "ui/common/AppContext.h"
#include "ui/common/Icons.h"
#include "ui/common/SchemeColors.h"
#include "ui/common/TimecodeFormat.h"
#include "ui/common/UiFonts.h"
#include "ui/deliver/DeliverWidgets.h"
#include "ui/timeline/TimelineLayout.h"
#include "ui/timeline/TimelineMedia.h"
#include "ui/timeline/TimelineWidget.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QSlider>
#include <QToolButton>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <set>

namespace kk {

namespace {

constexpr int kCellWidth = 130; ///< thumbnail width
constexpr int kCellPitch = 136;
constexpr int kStripLeft = 6;
constexpr int kBadgeTop = 6; ///< number badge, from the top of the strip
constexpr int kBadgeHeight = 18;
constexpr int kThumbTop = 27;
constexpr int kThumbHeight = 74;
constexpr int kNameTop = 107;

QLabel* infoLabel(const QString& text, bool dim, QWidget* parent)
{
    auto* label = new QLabel(text, parent);
    if (dim) {
        deliver::dimLabel(label);
    } else {
        QPalette pal = label->palette();
        pal.setColor(QPalette::WindowText, schemeColors().text.lighter(125));
        label->setPalette(pal);
    }
    return label;
}

} // namespace

// ---- DeliverViewerInfoRow ----

DeliverViewerInfoRow::DeliverViewerInfoRow(AppContext& ctx, QWidget* parent)
    : QWidget(parent)
    , m_ctx(ctx)
{
    setObjectName(QStringLiteral("DeliverInfoRow"));
    setFixedHeight(kHeight);
    setAutoFillBackground(true);
    {
        QPalette pal = palette();
        pal.setColor(QPalette::Window, schemeColors().chromePanelTitle);
        setPalette(pal);
    }
    auto* h = new QHBoxLayout(this);
    h->setContentsMargins(10, 0, 18, 0);
    h->setSpacing(0);
    h->addWidget(infoLabel(tr("IN"), true, this));
    h->addSpacing(12);
    m_in = infoLabel(QString(), false, this);
    h->addWidget(m_in);
    h->addSpacing(32);
    h->addWidget(infoLabel(tr("OUT"), true, this));
    h->addSpacing(12);
    m_out = infoLabel(QString(), false, this);
    h->addWidget(m_out);
    h->addStretch(1);
    h->addWidget(infoLabel(tr("DURATION"), true, this));
    h->addSpacing(12);
    m_duration = infoLabel(QString(), false, this);
    h->addWidget(m_duration);
    for (QLabel* l : {m_in, m_out, m_duration})
        uifonts::bindLabel(l, uifonts::Role::Body);
    if (ctx.project && ctx.project->timeline())
        connect(ctx.project->timeline(), &Timeline::changed, this, &DeliverViewerInfoRow::refresh);
    refresh();
}

void DeliverViewerInfoRow::refresh()
{
    if (!m_ctx.project || !m_ctx.project->timeline())
        return;
    const TimelineData& d = m_ctx.project->timeline()->data();
    const int64_t in = d.markIn >= 0 ? d.markIn : 0;
    const int64_t out = d.markOut > in ? d.markOut : d.duration();
    m_in->setText(timecode::formatRecord(in, d));
    m_out->setText(timecode::formatRecord(std::max<int64_t>(in, out - 1), d));
    m_duration->setText(timecode::format(std::max<int64_t>(0, out - in), d.fps));
}

// ---- DeliverClipStrip ----

DeliverClipStrip::DeliverClipStrip(AppContext& ctx, QWidget* parent)
    : QWidget(parent)
    , m_ctx(ctx)
{
    setObjectName(QStringLiteral("DeliverClipStrip"));
    setFixedHeight(kHeight);
    if (ctx.project && ctx.project->timeline()) {
        connect(ctx.project->timeline(), &Timeline::changed, this, [this] { rebuild(); });
        connect(ctx.project->timeline(), &Timeline::playheadChanged, this,
            qOverload<>(&QWidget::update));
    }
    connectMediaCache(this, [this] { update(); });
    rebuild();
}

void DeliverClipStrip::rebuild()
{
    m_entries.clear();
    if (!m_ctx.project || !m_ctx.project->timeline()) {
        update();
        return;
    }
    const TimelineData& d = m_ctx.project->timeline()->data();
    m_fps = d.fps;
    std::set<int64_t> cuts;
    for (const TrackData& track : d.videoTracks) {
        for (const ClipData& clip : track.clips) {
            if (clip.enabled && clip.duration > 0) {
                cuts.insert(clip.start);
                cuts.insert(clip.end());
            }
        }
    }
    const auto paths = makeMediaPathMap(m_ctx.project->mediaPool()->state());
    quint64 lastId = 0;
    for (auto it = cuts.begin(); it != cuts.end() && std::next(it) != cuts.end(); ++it) {
        const int64_t at = *it;
        const ClipData* top = nullptr;
        int topTrack = 0;
        for (int t = int(d.videoTracks.size()) - 1; t >= 0 && !top; --t) {
            for (const ClipData& clip : d.videoTracks[size_t(t)].clips) {
                if (clip.enabled && clip.contains(at)) {
                    top = &clip;
                    topTrack = t;
                    break;
                }
            }
        }
        if (!top) {
            lastId = 0;
            continue;
        }
        if (top->id == lastId && !m_entries.isEmpty()) {
            m_entries.last().end = *std::next(it);
            continue;
        }
        lastId = top->id;
        Entry e;
        e.track = topTrack;
        e.clipId = top->id;
        e.start = at;
        e.end = *std::next(it);
        e.name = top->name;
        e.sourceUs = top->sourceTimeUsAt(at, d.fps);
        e.sourceFrames = usToFrames(e.sourceUs, d.fps);
        if (top->kind == ClipKind::Media)
            e.path = paths ? paths->value(top->mediaId) : QString();
        m_entries.append(e);
    }
    clampScroll();
    update();
}

QRect DeliverClipStrip::cellRect(int index) const
{
    return QRect(kStripLeft + index * kCellPitch - m_scroll, 0, kCellWidth, height());
}

int DeliverClipStrip::currentEntry() const
{
    if (!m_ctx.project || !m_ctx.project->timeline())
        return -1;
    const int64_t head = m_ctx.project->timeline()->playhead();
    for (int i = 0; i < m_entries.size(); ++i) {
        if (head >= m_entries[i].start && head < m_entries[i].end)
            return i;
    }
    return -1;
}

void DeliverClipStrip::clampScroll()
{
    const int content = kStripLeft * 2 + int(m_entries.size()) * kCellPitch - 6;
    m_scroll = std::clamp(m_scroll, 0, std::max(0, content - width()));
}

void DeliverClipStrip::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    clampScroll();
}

void DeliverClipStrip::wheelEvent(QWheelEvent* event)
{
    const int delta = event->angleDelta().y() != 0 ? event->angleDelta().y() : event->angleDelta().x();
    m_scroll -= delta;
    clampScroll();
    update();
    event->accept();
}

void DeliverClipStrip::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || !m_ctx.project || !m_ctx.project->timeline())
        return;
    for (int i = 0; i < m_entries.size(); ++i) {
        if (cellRect(i).contains(event->position().toPoint())) {
            m_ctx.project->timeline()->setPlayhead(m_entries[i].start);
            return;
        }
    }
}

void DeliverClipStrip::paintEvent(QPaintEvent*)
{
    const SchemeColors& sc = schemeColors();
    QPainter p(this);
    p.fillRect(rect(), sc.window);
    p.fillRect(QRect(0, height() - 1, width(), 1), sc.chromeSeparator);
    p.setRenderHint(QPainter::TextAntialiasing);
    const int current = currentEntry();
    const qreal dpr = devicePixelRatioF();
    const QFontMetrics fm(font());
    for (int i = 0; i < m_entries.size(); ++i) {
        const QRect cell = cellRect(i);
        if (cell.right() < 0 || cell.left() > width())
            continue;
        const Entry& e = m_entries[i];
        const bool on = i == current;
        // Number badge, source timecode and track.
        const QRect badge(cell.left(), kBadgeTop, 26, kBadgeHeight);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(mixColors(sc.window, sc.text, 0.5), 1));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(badge).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
        p.setRenderHint(QPainter::Antialiasing, false);
        p.setPen(sc.text.lighter(135));
        p.drawText(badge, Qt::AlignCenter, QStringLiteral("%1").arg(i + 1, 2, 10, QLatin1Char('0')));
        p.setPen(sc.text.lighter(135));
        p.drawText(QRect(cell.left() + 33, kBadgeTop, 90, kBadgeHeight),
            Qt::AlignVCenter | Qt::AlignLeft, timecode::format(e.sourceFrames, m_fps));
        p.setPen(deliver::labelColor());
        p.drawText(QRect(cell.right() - 24, kBadgeTop, 26, kBadgeHeight),
            Qt::AlignVCenter | Qt::AlignRight, QStringLiteral("V%1").arg(e.track + 1));

        // Thumbnail.
        const QRect thumb(cell.left(), kThumbTop, kCellWidth, kThumbHeight);
        QPainterPath round;
        round.addRoundedRect(QRectF(thumb), 3, 3);
        p.save();
        p.setClipPath(round);
        p.fillRect(thumb, Qt::black);
        const QRect inner = thumb.adjusted(1, 1, -1, -1);
        QImage image;
        if (!e.path.isEmpty())
            image = media::MediaCache::instance().thumbnailOrNearest(
                e.path, e.sourceUs, int(std::ceil(inner.height() * dpr)));
        if (!image.isNull()) {
            const double scale = std::max(inner.width() * dpr / image.width(),
                inner.height() * dpr / image.height());
            const QSizeF part(inner.width() * dpr / scale, inner.height() * dpr / scale);
            const QRectF source(QPointF((image.width() - part.width()) / 2.0,
                                    (image.height() - part.height()) / 2.0),
                part);
            p.drawImage(QRectF(inner), image, source);
        } else {
            p.fillRect(inner, mixColors(sc.window, sc.videoClip, 0.45));
        }
        p.restore();
        p.setRenderHint(QPainter::Antialiasing);
        p.setBrush(Qt::NoBrush);
        if (on) {
            p.setPen(QPen(sc.negative, 2));
            p.drawRoundedRect(QRectF(thumb).adjusted(1, 1, -1, -1), 3, 3);
        }
        p.setRenderHint(QPainter::Antialiasing, false);

        // Name.
        p.setPen(on ? sc.text.lighter(135) : deliver::labelColor().lighter(105));
        p.drawText(QRect(cell.left(), kNameTop, kCellWidth, 18), Qt::AlignVCenter | Qt::AlignLeft,
            fm.elidedText(e.name, Qt::ElideRight, kCellWidth));
    }
}

// ---- DeliverTimelineBar ----

DeliverTimelineBar::DeliverTimelineBar(TimelineWidget* timeline, QComboBox* range, QWidget* parent)
    : QWidget(parent)
    , m_timeline(timeline)
{
    setObjectName(QStringLiteral("DeliverTimelineBar"));
    setFixedHeight(kHeight);
    auto* h = new QHBoxLayout(this);
    h->setContentsMargins(10, 0, 14, 1);
    h->setSpacing(8);

    auto* fit = new QToolButton;
    fit->setObjectName(QStringLiteral("DeliverZoomFit"));
    fit->setIcon(icon(QStringLiteral("zoom_fit")));
    fit->setIconSize(QSize(22, 22));
    fit->setAutoRaise(true);
    fit->setFocusPolicy(Qt::NoFocus);
    fit->setProperty("kkFrameless", true);
    fit->setToolTip(tr("Zoom the timeline to fit"));
    connect(fit, &QToolButton::clicked, timeline, &TimelineWidget::zoomToFit);
    h->addWidget(fit);
    h->addStretch(3);

    auto* label = new QLabel(tr("Render"));
    deliver::dimLabel(label);
    h->addWidget(label);
    range->setParent(this);
    range->setFixedSize(130, 20);
    range->show();
    h->addWidget(range);
    h->addSpacing(14);
    h->addSpacing(14);

    auto* out = new QToolButton;
    out->setIcon(icon(QStringLiteral("zoom_out")));
    out->setIconSize(QSize(16, 16));
    out->setAutoRaise(true);
    out->setFocusPolicy(Qt::NoFocus);
    out->setProperty("kkFrameless", true);
    out->setToolTip(tr("Zoom out"));
    connect(out, &QToolButton::clicked, timeline, &TimelineWidget::zoomOut);
    h->addWidget(out);
    m_zoom = new QSlider(Qt::Horizontal);
    m_zoom->setObjectName(QStringLiteral("DeliverZoomSlider"));
    m_zoom->setRange(0, 1000);
    m_zoom->setFixedWidth(86);
    m_zoom->setToolTip(tr("Timeline zoom"));
    m_zoom->setFocusPolicy(Qt::NoFocus);
    h->addWidget(m_zoom);
    auto* in = new QToolButton;
    in->setIcon(icon(QStringLiteral("zoom_in")));
    in->setIconSize(QSize(16, 16));
    in->setAutoRaise(true);
    in->setFocusPolicy(Qt::NoFocus);
    in->setProperty("kkFrameless", true);
    in->setToolTip(tr("Zoom in"));
    connect(in, &QToolButton::clicked, timeline, &TimelineWidget::zoomIn);
    h->addWidget(in);
    h->addStretch(4);

    using namespace timelinemetrics;
    connect(m_zoom, &QSlider::valueChanged, this, [this](int v) {
        if (m_syncing)
            return;
        const double t = v / 1000.0;
        const double ppf = kMinPixelsPerFrame * std::pow(kMaxPixelsPerFrame / kMinPixelsPerFrame, t);
        m_timeline->setPixelsPerFrame(ppf, m_timeline->viewport()->width() / 2.0);
    });
    connect(timeline, &TimelineWidget::viewChanged, this, [this] { syncSlider(); });
    syncSlider();
}

void DeliverTimelineBar::syncSlider()
{
    using namespace timelinemetrics;
    const double ppf = std::clamp(m_timeline->pixelsPerFrame(), kMinPixelsPerFrame, kMaxPixelsPerFrame);
    const double t = std::log(ppf / kMinPixelsPerFrame) / std::log(kMaxPixelsPerFrame / kMinPixelsPerFrame);
    m_syncing = true;
    m_zoom->setValue(int(std::lround(t * 1000)));
    m_syncing = false;
}

void DeliverTimelineBar::paintEvent(QPaintEvent*)
{
    const SchemeColors& sc = schemeColors();
    QPainter p(this);
    p.fillRect(rect(), sc.chromePanelTitle);
    p.fillRect(QRect(0, height() - 1, width(), 1), sc.chromeSeparator);
}

} // namespace kk
