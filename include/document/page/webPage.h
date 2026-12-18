#ifndef UNICOMM_WEBPAGE_H
#define UNICOMM_WEBPAGE_H

#include "documentPage.h"

class WebNavigationWidget;
class WebviewWidget;

class WebPage final : public DocumentPage {
    Q_OBJECT

public:
    explicit WebPage(const QJsonObject &documentConfig = QJsonObject(), const QUrl &documentUrl = QUrl());

    ~WebPage() override = default;

    void frontendInit() const;

    [[nodiscard]] WebviewWidget *handler() const { return m_webviewWidget; }

private:
    WebviewWidget *m_webviewWidget{};
    WebNavigationWidget *m_webNavigationWidget{};
};

#endif //UNICOMM_WEBPAGE_H
