#ifndef UNICOMM_MOUSE_H
#define UNICOMM_MOUSE_H

#include <QObject>
#include <QPoint>
#include <optional>

class LuaInterpreter;

class Mouse final : public QObject {
    Q_OBJECT

public:
    static void bind(LuaInterpreter *interpreter);

    explicit Mouse(QObject *parent = nullptr);

    ~Mouse() override;

    [[nodiscard]] static QPoint position();

    static void move(int x, int y);

    void down(const std::optional<std::string> &button);

    void up(const std::optional<std::string> &button);

    void click(int x, int y, const std::optional<std::string> &button);

    void doubleClick(int x, int y, const std::optional<std::string> &button);

    static void scroll(int x, int y, int steps);

private:
    enum class Button {
        Left,
        Right,
        Middle
    };

    [[nodiscard]] static Button buttonGet(const std::optional<std::string> &button);

    [[nodiscard]] static unsigned long buttonFlag(Button button, bool down);

    [[nodiscard]] bool &buttonState(Button button);

    static void inputSend(unsigned long flags, long data = 0);

    bool m_leftPressed{};
    bool m_rightPressed{};
    bool m_middlePressed{};
};

#endif //UNICOMM_MOUSE_H
