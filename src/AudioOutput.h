#pragma once

#include <QObject>
#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <functional>
#include <QString>

class AudioReadDevice;
class QMediaDevices;

// Pull-based Qt Multimedia output, matching the QAudioSink/QIODevice path
// used in the working Tone Matrix Studio project.
class AudioOutput : public QObject
{
    Q_OBJECT
public:
    using AudioCallback = std::function<void(double *, int)>;

    explicit AudioOutput(QObject *parent = nullptr);
    ~AudioOutput() override;

    bool prepare(QString *errorMessage = nullptr);
    bool start(AudioCallback callback, QString *errorMessage = nullptr);
    void stop();

    bool isRunning() const;
    int sampleRate() const;

signals:
    void outputDevicesChanged();
    void streamFailed(const QString &message);

private:
    QMediaDevices *m_mediaDevices = nullptr;
    QAudioDevice m_outputDevice;
    QAudioFormat m_format;
    QAudioSink *m_sink = nullptr;
    AudioReadDevice *m_readDevice = nullptr;
    bool m_prepared = false;
    bool m_running = false;
};
