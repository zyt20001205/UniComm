#ifndef UNICOMM_FILEMODULE_H
#define UNICOMM_FILEMODULE_H

#include <QUrl>
#include <QVariantHash>
#include <QtQmlIntegration/qqmlintegration.h>

#include "types/scintillaType.h"

class FileModule final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("FileModule is created by C++.")
    Q_PROPERTY(QObject *dialog READ dialogGet CONSTANT)

public:
    explicit FileModule(QObject *parent = nullptr);

    ~FileModule() override = default;

    void frontendInit();

    [[nodiscard]] QObject *dialogGet() const {
        return m_dialog;
    }

    Q_INVOKABLE void fileOpenInExplorer(const QUrl &fileUrl);

    Q_INVOKABLE void fileOpenInApplication(const QUrl &fileUrl);

    Q_INVOKABLE static QVariantHash fileInfo(const QUrl &fileUrl);

    Q_INVOKABLE void fileCopy(const QList<QUrl> &sourceUrls, const QUrl &directoryUrl);

    Q_INVOKABLE bool fileRename(const QUrl &sourceUrl, const QUrl &targetUrl);

    Q_INVOKABLE void fileWritable(const QUrl &fileUrl, bool status);

    Q_INVOKABLE void copyToClipboard(const QString &text) const;

    static int lineCountGet(const QUrl &documentUrl);

    static QString linesGet(const QUrl &documentUrl, int startLine, int lineCount);

    static QString textGet(const QUrl &documentUrl, const Utf16IndexRange &range = FullRange);

    // void textSet();

signals:
    void permissionChanged(const QUrl &documentUrl);

private:
    void processStart(const QString &command, const QStringList &args, const QString &message);

    QObject *m_dialog{};
};

#endif //UNICOMM_FILEMODULE_H
