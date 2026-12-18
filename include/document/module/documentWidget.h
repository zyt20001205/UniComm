#ifndef UNICOMM_DOCUMENTWIDGET_H
#define UNICOMM_DOCUMENTWIDGET_H

#include <QUrl>
#include <QWidget>

#include "types/logTypes.h"

class DocumentWidget : public QWidget {
    Q_OBJECT

public:
    explicit DocumentWidget(const QUrl &documentUrl, QWidget *parent = nullptr)
        : QWidget(parent), m_documentUrl(documentUrl) {
        setWindowTitle(documentUrl.fileName());
    }

    [[nodiscard]] QUrl documentUrl() const { return m_documentUrl; }

    virtual void frontendInit() {}

    [[nodiscard]] virtual QString documentSave() { return {}; }

    [[nodiscard]] virtual bool documentModified() const { return false; }

signals:
    void appendLog(LogType::Value type, const QString &prefix, const QString &message);

    void changeSavepoint(bool status);

    void changeSelection(const QVariantHash &selection);

protected:
    QUrl m_documentUrl{};
};

#endif //UNICOMM_DOCUMENTWIDGET_H
