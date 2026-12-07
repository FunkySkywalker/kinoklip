// SPDX-License-Identifier: GPL-3.0-or-later
// ProxySelection — original / proxy / optimized media choice per media pool item.
#include "render/ProxySelection.h"

#include "core/MediaItem.h"
#include "media/MediaSource.h"

#include <QFileInfo>
#include <QSet>

namespace kk {

namespace {

constexpr int kMaxNestingDepth = 16;

bool usesIn(const TimelineData& tl, const NestedTimelines& nested, const ProxyMap& proxies,
    int depth, QSet<quint64>& seen)
{
    for (const TrackData& t : tl.videoTracks) {
        for (const ClipData& c : t.clips) {
            if (c.kind == ClipKind::Media && proxies.contains(c.mediaId))
                return true;
            if (c.kind == ClipKind::Nested && depth < kMaxNestingDepth
                && !seen.contains(c.nestedUid)) {
                seen.insert(c.nestedUid);
                if (const TimelineData* n = nested.find(c.nestedUid);
                    n && usesIn(*n, nested, proxies, depth + 1, seen))
                    return true;
            }
        }
    }
    return false;
}

} // namespace

std::shared_ptr<const ProxyMap> makeProxyMap(
    const MediaPoolState& pool, const MediaLinks& links, ProxyHandling handling, bool useOptimized)
{
    auto map = std::make_shared<ProxyMap>();
    for (const MediaItem& item : pool.items) {
        if (item.isTimeline() || !item.info.hasVideo || item.info.isStillImage)
            continue;
        // The original's upright display size: what a proxy must look like. It is also what the
        // link check compares against, so a proxy made for another aspect (Kinoklip-generated
        // files of rotated media, made before the display size was saved) is not played.
        const QSize display(item.info.displayWidth, item.info.displayHeight);
        const bool proxyReady = handling != ProxyHandling::Disabled
            && links.state(item.id, LinkKind::Proxy, item.path, display) == LinkState::Ready;
        const bool optimizedReady = useOptimized
            && links.state(item.id, LinkKind::Optimized, item.path, display) == LinkState::Ready;
        bool useProxy = false;
        if (handling == ProxyHandling::PreferProxies)
            useProxy = proxyReady;
        else if (handling == ProxyHandling::PreferOriginals)
            useProxy = proxyReady && !optimizedReady && !media::mediaExists(item.path);
        const LinkKind kind = useProxy ? LinkKind::Proxy : LinkKind::Optimized;
        if (!useProxy && !optimizedReady)
            continue;
        ProxyRef ref;
        ref.path = links.link(item.id, kind).path;
        // Geometry of every proxied frame: always the original's display size, never the proxy
        // file's (the proxy is display-equivalent, so they agree; the original's is the one
        // crop values and the fit are in). displayWidth is 0 only for items that were never
        // probed, e.g. imported by an older build: fall back to the coded size there.
        ref.displaySize = QSizeF(item.info.displayWidth, item.info.displayHeight);
        if (ref.displaySize.isEmpty())
            ref.displaySize = QSizeF(item.info.width, item.info.height);
        if (ref.displaySize.isEmpty())
            continue; // unknown geometry: keep the original
        map->insert(item.id, ref);
    }
    return map;
}

std::shared_ptr<const MediaPathMap> makeAudioPathMap(
    const MediaPoolState& pool, const MediaLinks& links, ProxyHandling handling)
{
    auto map = std::make_shared<MediaPathMap>();
    map->reserve(pool.items.size());
    for (const MediaItem& item : pool.items) {
        QString path = item.path;
        // Sound only: state() is called without a display size on purpose, so the aspect check
        // (spec 229.2) is skipped. A wrong-aspect proxy still carries the right audio, and this
        // branch only runs when the original file is gone.
        if (handling != ProxyHandling::Disabled && !item.isTimeline() && item.info.hasAudio
            && !path.isEmpty() && !media::mediaExists(path)
            && links.state(item.id, LinkKind::Proxy, item.path) == LinkState::Ready)
            path = links.link(item.id, LinkKind::Proxy).path;
        map->insert(item.id, path);
    }
    return map;
}

bool usesSubstitutes(const TimelineData& timeline, const ProxyMap& proxies)
{
    if (proxies.isEmpty())
        return false;
    QSet<quint64> seen;
    return usesIn(timeline, timeline.nested, proxies, 0, seen);
}

} // namespace kk
