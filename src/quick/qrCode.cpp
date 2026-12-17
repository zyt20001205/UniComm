#include "quick/qrCode.h"

#include <QPainter>
#include <opencv2/objdetect.hpp>

#include "util/uniCast.h"

// public
QrCode::QrCode(QQuickItem *parent)
    : QQuickPaintedItem(parent) {
    setImplicitSize(240, 240);
    connect(this, &QrCode::foregroundChanged, this, [this] { update(); });
    connect(this, &QrCode::backgroundChanged, this, [this] { update(); });
}

void QrCode::textSet(const QString &text) {
    if (m_text == text) return;
    m_text = text;
    m_image = {};
    if (!text.isEmpty()) {
        try {
            cv::Mat code;
            cv::QRCodeEncoder::create()->encode(text.toStdString(), code);
            m_image = uni_cast<QImage>(code, QImage::Format_Grayscale8);
        } catch (const cv::Exception &error) {
            qWarning() << "QR code encoding failed:" << error.what();
        }
    }
    emit textChanged();
    update();
}

void QrCode::paint(QPainter *painter) {
    painter->fillRect(boundingRect(), m_background);
    if (m_image.isNull()) return;

    // OpenCV includes two quiet modules per side. Reserve two more on each side.
    const int scale = static_cast<int>(qMin(width(), height())) / (m_image.width() + 4);
    if (scale == 0) return;
    const int left = (static_cast<int>(width()) - m_image.width() * scale) / 2;
    const int top = (static_cast<int>(height()) - m_image.height() * scale) / 2;
    for (int y = 0; y < m_image.height(); ++y) {
        const auto *row = m_image.constScanLine(y);
        for (int x = 0; x < m_image.width(); ++x) {
            if (row[x] == 0) painter->fillRect(left + x * scale, top + y * scale, scale, scale, m_foreground);
        }
    }
}
