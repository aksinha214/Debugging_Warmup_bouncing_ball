#include "BouncingBallsWidget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <algorithm>
#include <cmath>

namespace {
constexpr int kBallCount = 10;
constexpr int kFrameIntervalMs = 20; // 50 frames per second, as in Tone Matrix Studio.
}

BouncingBallsWidget::BouncingBallsWidget(QWidget *parent)
    : QWidget(parent), m_audioOutput(this)
{
    setMinimumSize(760, 460);
    setAutoFillBackground(false);
    setAttribute(Qt::WA_OpaquePaintEvent);

    for (auto &pending : m_pendingCollisions) pending.store(false);

    m_timer.setInterval(kFrameIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &BouncingBallsWidget::advanceFrame);

    // On WebAssembly, Qt reports output devices asynchronously. If the user
    // pressed Resume before enumeration completed, retry when the device list
    // arrives. The user can also pause/resume once more if the browser requires
    // a fresh user gesture to unlock its audio context.
    connect(&m_audioOutput, &AudioOutput::outputDevicesChanged, this, [this] {
        if (m_timer.isActive() && m_soundEnabled && !m_audioOutput.isRunning())
            startAudio();
    });
    connect(&m_audioOutput, &AudioOutput::streamFailed, this, [this](const QString &message) {
        m_audioStatus = message;
        updateStatus();
    });
}

BouncingBallsWidget::~BouncingBallsWidget()
{
    m_timer.stop();
    stopAudio();
}

BallBounds BouncingBallsWidget::currentBounds() const
{
    return {0, 0, width(), height()};
}

void BouncingBallsWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!m_initialized) {
        createBalls();
        m_initialized = true;
        updateStatus();
    }
}

void BouncingBallsWidget::createBalls()
{
    m_timer.stop();
    stopAudio();
    m_balls.clear();

    const BallBounds bounds = currentBounds();
    if (bounds.width < Ball::Diameter || bounds.height < Ball::Diameter) {
        update();
        return;
    }

    m_balls.reserve(kBallCount);
    for (int id = 0; id < kBallCount; ++id)
        m_balls.emplace_back(id, bounds, m_random);

    update();
}

std::vector<int> BouncingBallsWidget::ballIds() const
{
    std::vector<int> ids;
    ids.reserve(m_balls.size());
    for (const Ball &ball : m_balls) ids.push_back(ball.id());
    return ids;
}

void BouncingBallsWidget::resume()
{
    if (m_balls.empty()) createBalls();
    if (m_balls.empty()) {
        emit statusChanged(QStringLiteral("Canvas is too small for the balls."));
        return;
    }

    if (!m_timer.isActive()) {
        m_timer.start();
        if (m_soundEnabled) startAudio();
    }
    updateStatus();
}

void BouncingBallsWidget::pause()
{
    m_timer.stop();
    stopAudio();
    updateStatus();
}

void BouncingBallsWidget::stopSimulation()
{
    m_timer.stop();
    stopAudio();
    m_balls.clear();
    update();
    emit statusChanged(QStringLiteral("Stopped • 0 balls"));
}

void BouncingBallsWidget::resetSimulation()
{
    createBalls();
    updateStatus();
}

void BouncingBallsWidget::setCollisionSoundEnabled(bool enabled)
{
    m_soundEnabled = enabled;
    if (!enabled) {
        stopAudio();
    } else if (m_timer.isActive()) {
        startAudio();
    }
}

void BouncingBallsWidget::setCollisionVolume(int value)
{
    m_volume.store(std::clamp(value, 0, 100) / 100.0, std::memory_order_relaxed);
}

void BouncingBallsWidget::setBasePitch(int value)
{
    m_basePitch = std::clamp(value, 100, 800);
    const bool shouldRestart = m_audioOutput.isRunning();
    if (shouldRestart) stopAudio();
    else {
        for (auto &pending : m_pendingCollisions)
            pending.store(false, std::memory_order_release);
    }
    createCollisionInstruments();
    if (shouldRestart && m_timer.isActive() && m_soundEnabled) startAudio();
}

void BouncingBallsWidget::createCollisionInstruments()
{
    m_collisionInstruments.clear();
    const int rate = m_audioOutput.sampleRate();
    m_instrumentSampleRate = rate;
    m_collisionInstruments.reserve(kBallCount);

    for (int id = 0; id < kBallCount; ++id) {
        const double frequency = collisionVoiceFrequency(static_cast<double>(m_basePitch), id);
        m_collisionInstruments.emplace_back(std::make_unique<StringInstrument>(frequency, rate));
    }
}

void BouncingBallsWidget::startAudio()
{
    if (!m_soundEnabled || !m_timer.isActive() || m_audioOutput.isRunning()) return;

    QString errorMessage;
    if (!m_audioOutput.prepare(&errorMessage)) {
        m_audioStatus = QStringLiteral("Audio unavailable • %1").arg(errorMessage);
        updateStatus();
        return;
    }

    if (m_collisionInstruments.empty() || m_instrumentSampleRate != m_audioOutput.sampleRate())
        createCollisionInstruments();

    const bool started = m_audioOutput.start([this](double *buffer, int toRead) {
        // This callback runs on Qt Multimedia's audio pull path. Match the
        // previous project exactly: atomic pluck requests, ten Karplus-Strong
        // voices, sum, gain, then tanh soft limiting.
        const double gain = m_volume.load(std::memory_order_relaxed);
        for (int sample = 0; sample < toRead; ++sample) {
            double mixed = 0.0;
            for (size_t i = 0; i < m_collisionInstruments.size(); ++i) {
                if (m_pendingCollisions[i].exchange(false, std::memory_order_acquire))
                    m_collisionInstruments[i]->pluck();
                mixed += m_collisionInstruments[i]->nextSample();
            }
            buffer[sample] = std::tanh(mixed * gain * 5.0);
        }
    }, &errorMessage);

    if (!started) {
        m_audioStatus = QStringLiteral("Audio unavailable • %1").arg(errorMessage);
    } else {
        m_audioStatus.clear();
    }
    updateStatus();
}

void BouncingBallsWidget::stopAudio()
{
    m_audioOutput.stop();
    for (auto &instrument : m_collisionInstruments) {
        if (instrument) instrument->silence();
    }
    for (auto &pending : m_pendingCollisions) pending.store(false, std::memory_order_release);
}

void BouncingBallsWidget::advanceFrame()
{
    if (!m_timer.isActive()) return;

    for (Ball &ball : m_balls) {
        if (ball.moveAndReportCollision() && m_soundEnabled) {
            // One independent voice per ball. The audio callback consumes the
            // atomic flag and plucks that ball's Karplus-Strong string.
            m_pendingCollisions[static_cast<size_t>(ball.id())].store(true, std::memory_order_release);
        }
    }
    update();
}

void BouncingBallsWidget::updateStatus()
{
    const QString state = m_timer.isActive() ? QStringLiteral("Running") : QStringLiteral("Paused");
    QString message = QStringLiteral("%1 • %2 balls").arg(state).arg(ballCount());
    if (!m_audioStatus.isEmpty() && m_timer.isActive()) message = m_audioStatus;
    emit statusChanged(message);
}

void BouncingBallsWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), Qt::white);

    for (const Ball &ball : m_balls) {
        const QRectF circle(ball.x(), ball.y(), Ball::Diameter, Ball::Diameter);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 255));
        painter.drawEllipse(circle);

        painter.setPen(Qt::white);
        QFont font = painter.font();
        font.setBold(true);
        font.setPointSize(14);
        painter.setFont(font);
        painter.drawText(circle, Qt::AlignCenter, QString::number(ball.id()));
    }
}

void BouncingBallsWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_initialized) {
        const bool wasRunning = m_timer.isActive();
        createBalls();
        if (wasRunning) resume();
        else updateStatus();
    }
}
