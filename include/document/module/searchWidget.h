#ifndef UNICOMM_SEARCHWIDGET_H
#define UNICOMM_SEARCHWIDGET_H

#include <QQuickWidget>

class ScintillaWidget;

class SearchWidget final : public QQuickWidget {
    Q_OBJECT

public:
    explicit SearchWidget(QWidget *parent = nullptr);

    void frontendInit(ScintillaWidget *scintillaWidget);

    void search();

    void replace();

protected:
    void hideEvent(QHideEvent *event) override;
};

#endif //UNICOMM_SEARCHWIDGET_H
