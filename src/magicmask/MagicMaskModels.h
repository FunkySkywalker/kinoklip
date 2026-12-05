// SPDX-License-Identifier: GPL-3.0-or-later
// MagicMaskModels — the two MobileSAM files Magic Mask runs (spec 226): never bundled, downloaded
// only when the user asks, through the same model manager as Background Removal.
#pragma once

#include "matting/ModelCatalog.h"

namespace kk::magicmask {

/// MobileSAM image encoder (float32 ONNX, 28 MB).
[[nodiscard]] const matting::ModelInfo& encoderModel();
/// MobileSAM mask decoder, single-mask variant (float32 ONNX, 16 MB).
[[nodiscard]] const matting::ModelInfo& decoderModel();
/// True if both files are installed.
[[nodiscard]] bool modelsInstalled();

} // namespace kk::magicmask
