// SPDX-License-Identifier: GPL-3.0-or-later
#include "magicmask/MagicMaskStore.h"

#include <QDir>
#include <QRandomGenerator>

#include <algorithm>
#include <atomic>
#include <map>
#include <mutex>

namespace kk::magicmask {

struct MagicMaskStore::Impl
{
    mutable std::mutex mutex;
    QString root;
    // id -> frame -> mask (kept for the session; masks are small 8-bit pictures)
    std::map<quint64, std::map<int64_t, MaskPtr>> memory;
    // id -> frames known to exist on disk
    std::map<quint64, std::map<int64_t, bool>> disk;
    std::atomic<quint64> generation {1};

    QString folder(quint64 id) const { return root + QLatin1Char('/') + QString::number(id); }
    QString file(quint64 id, int64_t frame) const
    {
        return folder(id) + QLatin1Char('/') + QString::number(frame) + QStringLiteral(".png");
    }
    // Lists the files of @p id once and remembers the frames (lock held by the caller).
    void scan(quint64 id)
    {
        if (root.isEmpty() || disk.count(id))
            return;
        auto& frames = disk[id];
        const QStringList names
            = QDir(folder(id)).entryList({QStringLiteral("*.png")}, QDir::Files);
        for (const QString& name : names) {
            bool ok = false;
            const qint64 f = name.left(name.size() - 4).toLongLong(&ok);
            if (ok)
                frames[f] = true;
        }
    }
};

MagicMaskStore::MagicMaskStore()
    : d(std::make_unique<Impl>())
{ }

MagicMaskStore& MagicMaskStore::instance()
{
    static MagicMaskStore store;
    return store;
}

quint64 MagicMaskStore::newId()
{
    quint64 id = 0;
    while (id == 0)
        id = QRandomGenerator::global()->generate64() >> 1; // positive in a signed 64-bit field
    return id;
}

void MagicMaskStore::setRoot(const QString& root)
{
    const std::lock_guard lock(d->mutex);
    d->root = root;
    d->disk.clear();
}

QString MagicMaskStore::root() const
{
    const std::lock_guard lock(d->mutex);
    return d->root;
}

void MagicMaskStore::put(quint64 id, int64_t frame, const QImage& mask)
{
    if (id == 0 || mask.isNull())
        return;
    auto shared = std::make_shared<const QImage>(mask.format() == QImage::Format_Grayscale8
            ? mask
            : mask.convertToFormat(QImage::Format_Grayscale8));
    {
        const std::lock_guard lock(d->mutex);
        d->scan(id); // the files of an earlier session count before this one is added
        d->memory[id][frame] = shared;
        if (!d->root.isEmpty()) {
            QDir().mkpath(d->folder(id));
            if (shared->save(d->file(id, frame), "PNG"))
                d->disk[id][frame] = true;
        }
    }
    ++d->generation;
}

MaskPtr MagicMaskStore::get(quint64 id, int64_t frame) const
{
    const std::lock_guard lock(d->mutex);
    d->scan(id);
    // Known frames of the id: memory and disk together.
    auto& mem = d->memory[id];
    std::map<int64_t, bool> all = d->disk[id];
    for (const auto& [f, m] : mem)
        all[f] = true;
    if (all.empty())
        return {};
    auto it = all.lower_bound(frame);
    int64_t pick;
    if (it == all.end())
        pick = all.rbegin()->first;
    else if (it->first == frame || it == all.begin())
        pick = it->first;
    else
        pick = std::prev(it)->first; // between two masks: the earlier one holds
    const auto found = mem.find(pick);
    if (found != mem.end())
        return found->second;
    QImage image(d->file(id, pick));
    if (image.isNull()) {
        d->disk[id].erase(pick);
        return {};
    }
    auto shared = std::make_shared<const QImage>(image.format() == QImage::Format_Grayscale8
            ? image
            : image.convertToFormat(QImage::Format_Grayscale8));
    mem[pick] = shared;
    return shared;
}

bool MagicMaskStore::range(quint64 id, int64_t* first, int64_t* last) const
{
    const std::lock_guard lock(d->mutex);
    d->scan(id);
    std::map<int64_t, bool> all = d->disk[id];
    for (const auto& [f, m] : d->memory[id])
        all[f] = true;
    if (all.empty())
        return false;
    if (first)
        *first = all.begin()->first;
    if (last)
        *last = all.rbegin()->first;
    return true;
}

bool MagicMaskStore::has(quint64 id, int64_t frame) const
{
    const std::lock_guard lock(d->mutex);
    d->scan(id);
    return d->memory[id].count(frame) || d->disk[id].count(frame);
}

void MagicMaskStore::remove(quint64 id)
{
    {
        const std::lock_guard lock(d->mutex);
        d->memory.erase(id);
        d->disk.erase(id);
        if (!d->root.isEmpty())
            QDir(d->folder(id)).removeRecursively();
    }
    ++d->generation;
}

void MagicMaskStore::dropMemory()
{
    const std::lock_guard lock(d->mutex);
    d->memory.clear();
}

quint64 MagicMaskStore::generation() const
{
    return d->generation.load();
}

} // namespace kk::magicmask
