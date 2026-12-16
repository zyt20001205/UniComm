#ifndef UNICOMM_PREVIEWWIDGET_H
#define UNICOMM_PREVIEWWIDGET_H

#include <QWidget>

class WebviewWidget;

class PreviewWidget final : public QWidget {
    Q_OBJECT

public:
    explicit PreviewWidget(QWidget *parent = nullptr);

    void propertySet();

    void contentSet(const QString &html);

    [[nodiscard]] bool isMenuActive() const { return m_hold; }

    void menuPopup(QObject *menu, const QPoint &position);

signals:
    void linkActivated(const QUrl &url);

    void hideRequested();

protected:
    void hideEvent(QHideEvent *event) override;

private:
    void templateLoad() const;

    WebviewWidget *m_webview{};
    QString m_background{};
    QString m_content{};
    QMetaObject::Connection m_hold{};
};

#endif //UNICOMM_PREVIEWWIDGET_H
