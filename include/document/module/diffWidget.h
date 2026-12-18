#ifndef UNICOMM_DIFFWIDGET_H
#define UNICOMM_DIFFWIDGET_H

#include "documentWidget.h"
#include "document/module/diffScroll.h"

class DiffWidget final : public DocumentWidget {
    Q_OBJECT

public:
    DiffWidget(const QJsonObject &config, const QString &leftTitle, const QByteArray &leftContent, const QString &rightTitle, const QByteArray &rightContent,
               QWidget *parent = nullptr);

private:
    DiffScroll::Anchors m_anchors{};
    bool m_scrolling{};
};

#endif // UNICOMM_DIFFWIDGET_H
