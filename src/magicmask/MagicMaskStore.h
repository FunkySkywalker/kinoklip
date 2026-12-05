// SPDX-License-Identifier: GPL-3.0-or-later
// MagicMaskStore — the matte pictures of the Magic Masks (spec 226): per mask id, one
// Grayscale8 picture per grade frame, in memory and as PNG files in a cache folder, so they
// survive a restart and a project reopened on the same computer. A node's GradeMagicMask names
// the id; the grade renderer asks for the picture at a frame. The pictures are the program
// frame's size (about 960 px wide), the renderer scales them to its own grid.
// Thread-safety: every function is safe to call from any thread (renderer, UI, tracking).
#pragma once

#include <QImage>
#include <QMap>
#include <QString>

#include <cstdint>
#include <memory>

namespace kk::magicmask {

using MaskPtr = std::shared_ptr<const QImage>;

class MagicMaskStore
{
public:
    static MagicMaskStore& instance();

    /// A new id nobody uses (random, never 0).
    [[nodiscard]] static quint64 newId();

    /// Folder of the on-disk copies (`<root>/<id>/<frame>.png`); empty = memory only. Tests set
    /// their own; the app sets `<cache>/MagicMask`.
    void setRoot(const QString& root);
    [[nodiscard]] QString root() const;

    /// Stores the mask of @p frame (Format_Grayscale8) for @p id, in memory and on disk.
    void put(quint64 id, int64_t frame, const QImage& mask);
    /// The mask at @p frame, held at both ends of the range (a frame before the first mask shows
    /// the first, after the last the last); null if the id has no masks. Reads the disk copy when
    /// the memory has none.
    [[nodiscard]] MaskPtr get(quint64 id, int64_t frame) const;
    /// First and last frame that have a mask; false if none.
    [[nodiscard]] bool range(quint64 id, int64_t* first, int64_t* last) const;
    /// True if there is a mask exactly at @p frame.
    [[nodiscard]] bool has(quint64 id, int64_t frame) const;
    /// Forgets the masks of @p id in memory and deletes its files.
    void remove(quint64 id);
    /// Forgets everything in memory (files stay).
    void dropMemory();
    /// Bumped on every put / remove; the renderer watches it to redraw.
    [[nodiscard]] quint64 generation() const;

private:
    MagicMaskStore();
    struct Impl;
    std::unique_ptr<Impl> d;
};

} // namespace kk::magicmask
