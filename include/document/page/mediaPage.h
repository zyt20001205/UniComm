#ifndef UNICOMM_MEDIAPAGE_H
#define UNICOMM_MEDIAPAGE_H

#include "documentPage.h"

class QQuickWidget;

class MediaPage final : public DocumentPage {
    Q_OBJECT

public:
    explicit MediaPage(const QUrl &documentUrl);

    void frontendInit();

private:
    QQuickWidget *m_mediaWidget{};
};

#endif //UNICOMM_MEDIAPAGE_H
