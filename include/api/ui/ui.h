#ifndef UNICOMM_UI_H
#define UNICOMM_UI_H

#include <QObject>
#include <sol/table.hpp>

#include <string>

class UiQml;

class Ui final : public QObject {
    Q_OBJECT

public:
    explicit Ui(QObject *parent = nullptr);

    [[nodiscard]] UiQml *qml(const std::optional<std::string> &title, const std::string &path, const sol::table &handlers);

    void opened();

    void closed();

    [[nodiscard]] bool empty() const { return m_windowCount == 0; }

signals:
    void callbackError(const QByteArray &error) const;

    void exit() const;

    void close() const;

private:
    int m_windowCount = 0;
};

#endif //UNICOMM_UI_H
