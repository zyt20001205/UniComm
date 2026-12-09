#include "document/module/scintilla/scintillaWidget.h"

#include <QTimer>

// public: margin
void ScintillaWidget::marginDefine(const int type, const QVariantHash &session) const {
    const auto end = session.cend();
    if (const auto it = session.constFind("type"); it != end) send(SCI_SETMARGINTYPEN, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("width"); it != end) send(SCI_SETMARGINWIDTHN, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("mask"); it != end) send(SCI_SETMARGINMASKN, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("sensitive"); it != end) send(SCI_SETMARGINSENSITIVEN, type, it->toBool()); // NOLINT
    // if (const auto it = session.constFind("cursor"); it != end) send(SCI_SETMARGINCURSORN, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("back"); it != end) send(SCI_SETMARGINBACKN, type, colorGet(it->toString())); // NOLINT

    // Per-line settings require a line number.
    // if (const auto it = session.constFind("text"); it != end) send(SCI_MARGINSETTEXT, line, reinterpret_cast<sptr_t>(it->toString().toUtf8().constData())); // NOLINT
    // if (const auto it = session.constFind("style"); it != end) send(SCI_MARGINSETSTYLE, line, it->toInt()); // NOLINT
}

void ScintillaWidget::marginTextSet(const int line, const QString &text) const {
    send(SCI_MARGINSETTEXT, line, reinterpret_cast<sptr_t>(text.toUtf8().constData())); // NOLINT
}

int ScintillaWidget::marginCountGet() const {
    return send(SCI_GETMARGINS); // NOLINT
}

int ScintillaWidget::marginWidthGet(const int col) const {
    if (col == -1) {
        const int count = marginCountGet();
        int width = 0;
        for (int current = 0; current < count; ++current) {
            width += send(SCI_GETMARGINWIDTHN, current);
        }
        return width;
    }
    return static_cast<int>(send(SCI_GETMARGINWIDTHN, col));
}

// public: marker
void ScintillaWidget::markerDefine(const ScintillaMarker::Value type, const QVariantHash &session) const {
    const auto end = session.cend();
    if (const auto it = session.constFind("symbol"); it != end) send(SCI_MARKERDEFINE, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("fore"); it != end) send(SCI_MARKERSETFORE, type, colorGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("foreTranslucent"); it != end) send(SCI_MARKERSETFORETRANSLUCENT, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("back"); it != end) send(SCI_MARKERSETBACK, type, colorGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("backTranslucent"); it != end) send(SCI_MARKERSETBACKTRANSLUCENT, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("backSelected"); it != end) send(SCI_MARKERSETBACKSELECTED, type, colorGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("backSelectedTranslucent"); it != end) send(SCI_MARKERSETBACKSELECTEDTRANSLUCENT, type, it->toInt()); // NOLINT
    // if (const auto it = session.constFind("strokeWidth"); it != end) send(SCI_MARKERSETSTROKEWIDTH, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("layer"); it != end) send(SCI_MARKERSETLAYER, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("alpha"); it != end) send(SCI_MARKERSETALPHA, type, it->toInt()); // NOLINT
}

void ScintillaWidget::markerAdd(const ScintillaMarker::Value type, const int line, const int time) const {
    const auto handle = send(SCI_MARKERADD, line, type); // NOLINT
    if (type != ScintillaMarker::Debug && type != ScintillaMarker::DebugLine) send(SCI_ENSUREVISIBLE, line); // NOLINT
    if (time == -1 || handle == -1) return;
    QTimer::singleShot(time, this, [this, handle] { send(SCI_MARKERDELETEHANDLE, handle); }); // NOLINT
}

void ScintillaWidget::markerDelete(const ScintillaMarker::Value type, const int line) const {
    if (line == -1) send(SCI_MARKERDELETEALL, type); // NOLINT
    else send(SCI_MARKERDELETE, line, type); // NOLINT
}

int ScintillaWidget::markerGet(const int line) const {
    return static_cast<int>(send(SCI_MARKERGET, line));
}
