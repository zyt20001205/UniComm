#ifndef UNICOMM_IMAGEWIDGET_H
#define UNICOMM_IMAGEWIDGET_H

#include "documentWidget.h"

class QQuickWidget;

class ImageWidget final : public DocumentWidget {
    Q_OBJECT

public:
    explicit ImageWidget(const QUrl &documentUrl, QWidget *parent = nullptr);

    void frontendInit() override;

private:
    QQuickWidget *m_imageWidget{};
};

#endif //UNICOMM_IMAGEWIDGET_H
