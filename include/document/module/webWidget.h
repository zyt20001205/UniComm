#ifndef UNICOMM_WEBWIDGET_H
#define UNICOMM_WEBWIDGET_H

#include "documentWidget.h"

class WebNavigationWidget;
class WebviewWidget;

class WebWidget final : public DocumentWidget {
    Q_OBJECT

public:
    explicit WebWidget(const QUrl &documentUrl, QWidget *parent = nullptr);

    void frontendInit() override;

    [[nodiscard]] WebviewWidget *handler() const { return m_webviewWidget; }

private:
    WebviewWidget *m_webviewWidget{};
    WebNavigationWidget *m_webNavigationWidget{};
};

#endif //UNICOMM_WEBWIDGET_H
