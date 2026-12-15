#ifndef UNICOMM_UI_H
#define UNICOMM_UI_H

#include <QObject>
#include <sol/table.hpp>

#include <optional>
#include <string>

class LuaInterpreter;
class UiQml;
class UiWeb;

class Ui final : public QObject {
    Q_OBJECT

public:
    [[nodiscard]] static Ui *bind(LuaInterpreter *interpreter);

    explicit Ui(QObject *parent = nullptr);

    [[nodiscard]] UiQml *qml(const std::string &path, const sol::table &handlers);

    [[nodiscard]] UiWeb *web(const std::string &path, const sol::table &handlers, const std::optional<sol::table> &options);

    void opened();

    void closed();

    [[nodiscard]] bool empty() const { return m_windowCount == 0; }

signals:
    void stdOut(const QByteArray &data) const;

    void stdErr(const QByteArray &data) const;

    void exit() const;

    void close() const;

private:
    int m_windowCount = 0;
};

#endif //UNICOMM_UI_H
