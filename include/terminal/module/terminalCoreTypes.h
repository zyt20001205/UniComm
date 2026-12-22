#ifndef UNICOMM_TERMINALCORETYPES_H
#define UNICOMM_TERMINALCORETYPES_H

#include <QColor>
#include <QList>
#include <QString>

struct TerminalCell {
    int width{};
    QString text{};
    bool bold{};
    bool underline{};
    bool italic{};
    bool strike{};
    QColor foreground{};
    QColor background{};
    int uri{};
    bool dim{};
    bool overline{};
};

struct TerminalLine {
    QList<TerminalCell> cells{};
    bool continuation{};
};

struct TerminalSelection {
    qint64 anchorRow{-1};
    int anchorCol{};
    qint64 extentRow{-1};
    int extentCol{};
};

#endif //UNICOMM_TERMINALCORETYPES_H
