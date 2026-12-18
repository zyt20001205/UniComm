#ifndef UNICOMM_SEARCHWINDOW_H
#define UNICOMM_SEARCHWINDOW_H

#include <QUrl>
#include <QWidget>
#include <QtQmlIntegration/qqmlintegration.h>

#include "types/scintillaType.h"

class QQuickWidget;
class QSplitter;

class SearchWindow final : public QWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("SearchWindow is created by C++.")
    Q_PROPERTY(QString pattern MEMBER m_pattern NOTIFY searchChanged)
    Q_PROPERTY(bool matchCase MEMBER m_matchCase NOTIFY searchChanged)
    Q_PROPERTY(bool wholeWord MEMBER m_wholeWord NOTIFY searchChanged)
    Q_PROPERTY(bool wordStart MEMBER m_wordStart NOTIFY searchChanged)
    Q_PROPERTY(bool regExp MEMBER m_regExp NOTIFY searchChanged)
    Q_PROPERTY(QVariantList model READ modelGet NOTIFY modelChanged)

public:
    explicit SearchWindow(QWidget *parent = nullptr);

    void frontendInit();

    [[nodiscard]] QVariantList modelGet() const {
        return m_model;
    }

    void open();

    Q_INVOKABLE void search();

    Q_INVOKABLE void searchPreview(const QUrl &documentUrl);

    Q_INVOKABLE void searchNavigate(int index);

signals:
    void searchChanged();

    void modelChanged();

    void setIndex(const QUrl &documentUrl, const Utf16Index &index);

    void addMarker(const QUrl &documentUrl, ScintillaMarker::Value type, int line, int time);

protected:
    void hideEvent(QHideEvent *event) override;

private:
    QSplitter *m_splitter{};
    QQuickWidget *m_widget{};
    QWidget *m_preview{};
    QUrl m_previewUrl{};
    QString m_pattern;
    bool m_matchCase{};
    bool m_wholeWord{};
    bool m_wordStart{};
    bool m_regExp{};
    quint64 m_id{};
    QVariantList m_model{};
};

#endif //UNICOMM_SEARCHWINDOW_H
