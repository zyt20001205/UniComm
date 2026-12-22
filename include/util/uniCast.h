#ifndef UNICOMM_UNICAST_H
#define UNICOMM_UNICAST_H

#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QSet>
#include <QUrl>
#include <QVariant>
#include <opencv2/core/mat.hpp>
#include <sol/object.hpp>
#include <type_traits>

#include "util/uniCastBase.h"

// lsp -> qt
struct LspUri {
    QString value;

    LspUri(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

template<>
[[nodiscard]] QUrl uni_cast<QUrl, LspUri>(const LspUri &from);

// qt -> lsp
template<>
[[nodiscard]] LspUri uni_cast<LspUri, QUrl>(const QUrl &from);

// lua -> qt
struct LPath {
    QString value;

    LPath(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

template<>
[[nodiscard]] QUrl uni_cast<QUrl, LPath>(const LPath &from);

// sol -> qt
template<typename To>
[[nodiscard]] To uni_cast(const sol::object &from, int depth = 0);

template<>
[[nodiscard]] QString uni_cast<QString>(const sol::object &from, int depth);

template<>
[[nodiscard]] QVariant uni_cast<QVariant>(const sol::object &from, int depth);

template<typename To>
[[nodiscard]] To uni_cast(const sol::table &from, int depth = 0);

template<>
[[nodiscard]] QJsonObject uni_cast<QJsonObject>(const sol::table &from, int depth);

template<>
[[nodiscard]] QVariantList uni_cast<QVariantList, sol::variadic_args>(const sol::variadic_args &from);

// qt -> sol
template<typename To, typename From>
[[nodiscard]] To uni_cast(sol::this_state ts, const From &from, int depth = 0);

template<>
[[nodiscard]] sol::object uni_cast<sol::object, QVariant>(sol::this_state ts, const QVariant &from, int depth);

template<>
[[nodiscard]] sol::object uni_cast<sol::object, QVariantMap>(sol::this_state ts, const QVariantMap &from, int depth);

template<>
[[nodiscard]] sol::object uni_cast<sol::object, QVariantList>(sol::this_state ts, const QVariantList &from, int depth);

template<>
[[nodiscard]] sol::object uni_cast<sol::object, QVariantHash>(sol::this_state ts, const QVariantHash &from, int depth);

template<>
[[nodiscard]] sol::table uni_cast<sol::table, QSet<QString> >(sol::this_state ts, const QSet<QString> &from, int depth);

template<>
[[nodiscard]] sol::table uni_cast<sol::table, QList<QVariant> >(sol::this_state ts, const QList<QVariant> &from, int depth);

// qt -> qt
struct MarkdownTable {
    struct Alignment {
        enum {
            Left = Qt::AlignLeft,
            Center = Qt::AlignHCenter,
            Right = Qt::AlignRight
        };
    };

    QStringList header{};
    QList<QStringList> rows{};
    QList<int> alignments{};

    bool operator==(const MarkdownTable &) const = default;
};

struct MarkdownBlock {
    struct Type {
        enum {
            Markdown,
            Code,
            Table
        };
    };

    int type{};
    QString content{};
    QString language{};
    MarkdownTable table{};
};

struct QFileIcon {
    QUrl value;

    QFileIcon(QUrl from) : value(std::move(from)) {
    }

    operator QUrl() const { return value; }
};

struct QHtmlFragment {
    QString value;

    QHtmlFragment(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

struct QStyledHtmlFragment {
    QString value;

    QStyledHtmlFragment(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

struct QDuration {
    QString value;

    QDuration(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

struct QCompactNumber {
    QString value;

    QCompactNumber(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

struct QBluetoothUuidNormalized {
    QString value;

    QBluetoothUuidNormalized(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

struct QBluetoothUuidShort {
    QString value;

    QBluetoothUuidShort(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

struct QBluetoothUuidName {
    QString value;

    QBluetoothUuidName(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

template<>
[[nodiscard]] QList<MarkdownBlock> uni_cast<QList<MarkdownBlock>, QString>(const QString &from);

template<>
[[nodiscard]] QFileIcon uni_cast<QFileIcon, QUrl>(const QUrl &from);

template<>
[[nodiscard]] QIcon uni_cast<QIcon, QUrl>(const QUrl &from);

template<>
[[nodiscard]] QHtmlFragment uni_cast<QHtmlFragment, QString>(const QString &from);

template<>
[[nodiscard]] QStyledHtmlFragment uni_cast<QStyledHtmlFragment, QString>(const QString &from);

template<>
[[nodiscard]] QDuration uni_cast<QDuration, qint64>(const qint64 &from);

template<>
[[nodiscard]] QCompactNumber uni_cast<QCompactNumber, qint64>(const qint64 &from);

template<>
[[nodiscard]] QBluetoothUuidNormalized uni_cast<QBluetoothUuidNormalized, QString>(const QString &from);

template<>
[[nodiscard]] QBluetoothUuidShort uni_cast<QBluetoothUuidShort, QString>(const QString &from);

template<>
[[nodiscard]] QBluetoothUuidName uni_cast<QBluetoothUuidName, QString>(const QString &from);

// qt -> suffix
struct ModbusCRC {
    QByteArray value;

    ModbusCRC(QByteArray from) : value(std::move(from)) {
    }

    operator QByteArray() const { return value; }
};

template<>
[[nodiscard]] ModbusCRC uni_cast<ModbusCRC, QByteArray>(const QByteArray &from);

struct ModbusLRC {
    QByteArray value;

    ModbusLRC(QByteArray from) : value(std::move(from)) {
    }

    operator QByteArray() const { return value; }
};

template<>
[[nodiscard]] ModbusLRC uni_cast<ModbusLRC, QByteArray>(const QByteArray &from);

// opencv -> qt
template<typename To>
[[nodiscard]] To uni_cast(const cv::Mat &from, QImage::Format format);

template<>
[[nodiscard]] QImage uni_cast<QImage>(const cv::Mat &from, QImage::Format format);

// qt -> opencv
template<typename To, typename From>
    requires (std::is_same_v<To, cv::Mat> && std::is_same_v<From, QImage>)
To uni_cast(const From &&) = delete;

template<>
[[nodiscard]] cv::Mat uni_cast<cv::Mat, QImage>(const QImage &from);

#endif //UNICOMM_UNICAST_H
