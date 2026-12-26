#include "AudioOutput.h"

#include <QMediaDevices>
#include <QIODevice>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

namespace {
constexpr int kMaxFramesPerRead = 4000; // same callback block size as the earlier AudioSystem adapter
}

class AudioReadDevice final : public QIODevice
{
public:
    AudioReadDevice(const QAudioFormat &format,
                    AudioOutput::AudioCallback callback,
                    QObject *parent = nullptr)
        : QIODevice(parent), m_format(format), m_callback(std::move(callback))
    {
    }

    bool isSequential() const override { return false; }

    qint64 bytesAvailable() const override
    {
        // The sink continuously pulls generated data; this is a live stream.
        return std::numeric_limits<qint64>::max();
    }

protected:
    qint64 readData(char *data, qint64 maxSize) override
    {
        const int frameBytes = m_format.bytesPerFrame();
        const int channels = m_format.channelCount();
        const int sampleBytes = m_format.bytesPerSample();
        if (frameBytes <= 0 || channels <= 0 || sampleBytes <= 0 || !m_callback)
            return -1;

        const qint64 requestedFrames = maxSize / frameBytes;
        const int frames = static_cast<int>(std::clamp<qint64>(requestedFrames, 0, kMaxFramesPerRead));
        if (frames <= 0) return 0;

        m_callback(m_samples.data(), frames);
        char *destination = data;

        for (int frame = 0; frame < frames; ++frame) {
            const double bounded = std::clamp(m_samples[static_cast<size_t>(frame)], -1.0, 1.0);
            for (int channel = 0; channel < channels; ++channel) {
                switch (m_format.sampleFormat()) {
                case QAudioFormat::Float: {
                    const float value = static_cast<float>(bounded);
                    std::memcpy(destination, &value, sizeof(value));
                    break;
                }
                case QAudioFormat::Int16: {
                    const auto value = static_cast<std::int16_t>(std::lrint(bounded * 32767.0));
                    std::memcpy(destination, &value, sizeof(value));
                    break;
                }
                case QAudioFormat::Int32: {
                    const auto value = static_cast<std::int32_t>(std::llround(bounded * 2147483647.0));
                    std::memcpy(destination, &value, sizeof(value));
                    break;
                }
                case QAudioFormat::UInt8: {
                    const auto value = static_cast<std::uint8_t>(std::clamp(
                        static_cast<int>(std::lrint((bounded + 1.0) * 127.5)), 0, 255));
                    std::memcpy(destination, &value, sizeof(value));
                    break;
                }
                case QAudioFormat::Unknown:
                default:
                    return -1;
                }
                destination += sampleBytes;
            }
        }
        return static_cast<qint64>(frames) * frameBytes;
    }

    qint64 writeData(const char *, qint64) override { return -1; }

private:
    QAudioFormat m_format;
    AudioOutput::AudioCallback m_callback;
    std::array<double, kMaxFramesPerRead> m_samples{};
};

AudioOutput::AudioOutput(QObject *parent)
    : QObject(parent), m_mediaDevices(new QMediaDevices(this))
{
    // Qt documents that WebAssembly audio-device enumeration is asynchronous.
    // Watch for the notification instead of assuming the output exists at
    // application startup.
    connect(m_mediaDevices, &QMediaDevices::audioOutputsChanged, this, [this] {
        if (!m_sink) {
            m_prepared = false;
            m_outputDevice = QAudioDevice();
        }
        emit outputDevicesChanged();
    });
}

AudioOutput::~AudioOutput()
{
    stop();
}

bool AudioOutput::prepare(QString *errorMessage)
{
    if (m_prepared && !m_outputDevice.isNull()) return true;

    m_outputDevice = QMediaDevices::defaultAudioOutput();
    if (m_outputDevice.isNull()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                "The browser audio output is not ready yet. Qt WebAssembly enumerates audio devices asynchronously. "
                "Wait for device initialization, then click Resume again.");
        }
        return false;
    }

    // Match the previous Tone Matrix Studio's AudioSystem format exactly:
    // 44.1 kHz, mono, 32-bit floating-point samples.
    QAudioFormat requested;
    requested.setSampleRate(44100);
    requested.setChannelCount(1);
    requested.setSampleFormat(QAudioFormat::Float);

    if (!m_outputDevice.isFormatSupported(requested)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                "The default audio output does not support the reference format (44,100 Hz, mono, Float32). "
                "The previous Tone Matrix Studio used this same format.");
        }
        m_prepared = false;
        return false;
    }

    m_format = requested;
    m_prepared = true;
    return true;
}

bool AudioOutput::start(AudioCallback callback, QString *errorMessage)
{
    if (isRunning()) return true;
    if (!prepare(errorMessage)) return false;
    if (!callback) {
        if (errorMessage) *errorMessage = QStringLiteral("The audio callback is empty.");
        return false;
    }

    stop();
    m_readDevice = new AudioReadDevice(m_format, std::move(callback), this);
    if (!m_readDevice->open(QIODevice::ReadOnly)) {
        if (errorMessage) *errorMessage = QStringLiteral("Could not open the audio sample stream.");
        delete m_readDevice;
        m_readDevice = nullptr;
        return false;
    }

    m_sink = new QAudioSink(m_outputDevice, m_format, this);
    connect(m_sink, &QAudioSink::stateChanged, this, [this](QAudio::State state) {
        if (state == QAudio::StoppedState && m_sink && m_sink->error() != QAudio::NoError) {
            m_running = false;
            const QString message = QStringLiteral("Qt Multimedia audio stream stopped (error %1).")
                                        .arg(static_cast<int>(m_sink->error()));
            emit streamFailed(message);
        }
    });

    m_running = true;
    m_sink->start(m_readDevice);

    if (m_sink->error() != QAudio::NoError) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Qt Multimedia could not start audio (error %1).")
                                .arg(static_cast<int>(m_sink->error()));
        }
        stop();
        return false;
    }
    return true;
}

void AudioOutput::stop()
{
    m_running = false;
    // Stop the consumer before destroying the QIODevice it reads from.
    if (m_sink) {
        m_sink->stop();
        delete m_sink;
        m_sink = nullptr;
    }
    if (m_readDevice) {
        m_readDevice->close();
        delete m_readDevice;
        m_readDevice = nullptr;
    }
}

bool AudioOutput::isRunning() const
{
    return m_running && m_sink && m_sink->error() == QAudio::NoError;
}

int AudioOutput::sampleRate() const
{
    return m_prepared && m_format.sampleRate() > 0 ? m_format.sampleRate() : 44100;
}
