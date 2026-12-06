// SPDX-License-Identifier: GPL-3.0-or-later
// RgbToYuv — internal: fast RGB32 (QImage ARGB32 premultiplied, alpha ignored) → 8-bit 4:2:0
// BT.709 limited range, planar (I420) or semi-planar (NV12). The hot path of every delivery
// export (H.264/H.265/AV1/VP9, software and hardware encoders).
#pragma once

#include <cstdint>

namespace kk::exporter {

/// Destination planes of a 4:2:0 frame. For NV12, `u` is the interleaved UV plane and `v` is
/// unused.
struct Yuv420Planes
{
    uint8_t* y = nullptr;
    int yStride = 0;
    uint8_t* u = nullptr;
    int uStride = 0;
    uint8_t* v = nullptr;
    int vStride = 0;
    bool nv12 = false;
};

/// Converts rows [rowBegin, rowEnd) of @p src (both even, except rowEnd == height) into
/// @p dst. Width and height must be even. Fixed-point (16-bit) BT.709 coefficients with
/// rounding; chroma is the average of each 2x2 block (centred siting, like swscale's
/// bilinear chroma). Thread-safe for disjoint row ranges, so callers split the frame into
/// bands and convert them in parallel. Measured on the (heavily loaded) dev box: one core
/// ~7 ms per 1080p frame, 2.3-3.7 ms with VideoEncoder's bands; swscale's bgra → yuv420p
/// path took 22-26 ms per frame under the same load (6-10 ms in isolation).
void rgb32ToYuv420(const uint8_t* src, int srcStride, int width, int rowBegin, int rowEnd,
    const Yuv420Planes& dst);

/// Destination planes of a planar 4:2:2 frame (Y, U, V). Samples are bytes for 8-bit and
/// little-endian 16-bit words (10 significant bits) for 10-bit.
struct Yuv422Planes
{
    uint8_t* y = nullptr;
    int yStride = 0;
    uint8_t* u = nullptr;
    int uStride = 0;
    uint8_t* v = nullptr;
    int vStride = 0;
    int bits = 8; ///< 8 or 10
};

/// RGB32 -> planar 4:2:2 BT.709 limited range for rows [rowBegin, rowEnd), any rows; width must
/// be even. Chroma is the average of each horizontal pixel pair. Same fixed-point maths as
/// rgb32ToYuv420 (scaled by 4 for 10-bit), so it is within one code value of swscale's
/// ACCURATE_RND conversion, at a fraction of the time (swscale runs C code for this input).
/// Thread-safe for disjoint row ranges.
void rgb32ToYuv422(const uint8_t* src, int srcStride, int width, int rowBegin, int rowEnd,
    const Yuv422Planes& dst);

} // namespace kk::exporter
