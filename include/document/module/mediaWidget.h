#ifndef UNICOMM_MEDIAWIDGET_H
#define UNICOMM_MEDIAWIDGET_H

#include "documentWidget.h"

class QQuickWidget;

class MediaWidget final : public DocumentWidget {
    Q_OBJECT

public:
    explicit MediaWidget(const QUrl &documentUrl, QWidget *parent = nullptr);

    void frontendInit() override;

private:
    QQuickWidget *m_mediaWidget{};
};

#endif //UNICOMM_MEDIAWIDGET_H
