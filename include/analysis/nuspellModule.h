#ifndef UNICOMM_NUSPELLMODULE_H
#define UNICOMM_NUSPELLMODULE_H

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>
#include <nuspell/dictionary.hxx>
#include <vector>

#include "types/scintillaType.h"

class NuspellModule final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("NuspellModule is created by C++.")

public:
    explicit NuspellModule(QObject *parent = nullptr);

    ~NuspellModule() override = default;

    [[nodiscard]] QList<Utf16IndexRange> check(const QString &text) const;

    Q_INVOKABLE QStringList suggest(const QString &word, int limit) const;

private:
    std::vector<nuspell::Dictionary> m_dicts{};
};

#endif //UNICOMM_NUSPELLMODULE_H
