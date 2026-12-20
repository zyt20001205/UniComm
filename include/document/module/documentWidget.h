#ifndef UNICOMM_DOCUMENTWIDGET_H
#define UNICOMM_DOCUMENTWIDGET_H

#include <QUrl>
#include <QVariant>
#include <QWidget>

#include "types/documentTypes.h"
#include "types/logTypes.h"

class DocumentWidget : public QWidget {
    Q_OBJECT

public:
    explicit DocumentWidget(const QUrl &documentUrl, QWidget *parent = nullptr)
        : QWidget(parent), m_documentUrl(documentUrl) {
        setWindowTitle(documentUrl.fileName());
    }

    [[nodiscard]] QUrl documentUrl() const {
        return m_documentUrl;
    }

    virtual void frontendInit() {
    }

    [[nodiscard]] virtual QString documentSave() {
        return {};
    }

    [[nodiscard]] virtual bool documentModified() const {
        return false;
    }

    [[nodiscard]] virtual QVariant actionGet(const DocumentAction::Value action) const {
        switch (action) {
            case DocumentAction::DocumentUrl: return m_documentUrl;
            case DocumentAction::DocumentName: return m_documentUrl.fileName();
            default: return {};
        }
    }

    virtual void actionSet(DocumentAction::Value) {
    }

signals:
    void appendLog(LogType::Value type, const QString &prefix, const QString &message);

    void changeSavepoint(bool status);

    void changeSelection(const QVariantHash &selection);

protected:
    QUrl m_documentUrl{};
};

#endif //UNICOMM_DOCUMENTWIDGET_H
