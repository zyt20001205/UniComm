#ifndef UNICOMM_AUDIO_H
#define UNICOMM_AUDIO_H

#include <QObject>
#include <QString>

class AudioService final : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;

    static void speak(const QString &text);
};

#endif //UNICOMM_AUDIO_H
