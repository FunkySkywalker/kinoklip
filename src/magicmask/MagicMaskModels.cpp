// SPDX-License-Identifier: GPL-3.0-or-later
#include "magicmask/MagicMaskModels.h"

#include <QCoreApplication>

namespace kk::magicmask {

namespace {

matting::ModelInfo make(const char* id, const char* name, const char* file, qint64 size,
    const char* sha, const char* url, const QString& description)
{
    matting::ModelInfo m;
    m.id = QString::fromLatin1(id);
    m.name = QString::fromLatin1(name);
    m.description = description;
    m.fileName = QString::fromLatin1(file);
    m.sizeBytes = size;
    m.sha256 = QString::fromLatin1(sha);
    m.url = QUrl(QString::fromLatin1(url));
    // MobileSAM is Apache-2.0; the ONNX export of Acly (the files we use) is MIT.
    m.licence = QStringLiteral("Apache-2.0 (MobileSAM), MIT (ONNX export)");
    m.licenceUrl
        = QUrl(QStringLiteral("https://github.com/ChaoningZhang/MobileSAM/blob/master/LICENSE"));
    m.sourceUrl = QUrl(QStringLiteral("https://huggingface.co/Acly/MobileSAM"));
    return m;
}

} // namespace

const matting::ModelInfo& encoderModel()
{
    static const matting::ModelInfo model
        = make("mobilesam-encoder-fp32", "MobileSAM image encoder", "mobile_sam_image_encoder.onnx",
            28157093, "580f5fb648ea1062c0aabc26217aed56921985f03f0cbbd852bba81d760cc749",
            "https://huggingface.co/Acly/MobileSAM/resolve/main/mobile_sam_image_encoder.onnx",
            QCoreApplication::translate("kk::magicmask",
                "Optional AI for Magic Mask: looks at a picture so the subject you click on can be "
                "found. It runs on your computer; nothing is sent anywhere."));
    return model;
}

const matting::ModelInfo& decoderModel()
{
    static const matting::ModelInfo model = make("mobilesam-decoder-single-fp32",
        "MobileSAM mask decoder", "sam_mask_decoder_single.onnx", 16501323,
        "93915fc7c993ab9d59ab8c9ccd3bce37f7509c81ab4150a74abd4d2abbd8570d",
        "https://huggingface.co/Acly/MobileSAM/resolve/main/sam_mask_decoder_single.onnx",
        QCoreApplication::translate("kk::magicmask",
            "Optional AI for Magic Mask: turns your clicks into the outline of the subject."));
    return model;
}

bool modelsInstalled()
{
    return matting::isInstalled(encoderModel()) && matting::isInstalled(decoderModel());
}

} // namespace kk::magicmask
