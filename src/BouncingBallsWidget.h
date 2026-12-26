#pragma once

#include "AudioOutput.h"
#include "Ball.h"
#include "StringInstrument.h"

#include <QElapsedTimer>
#include <QTimer>
#include <QString>
#include <QWidget>
#include <array>
#include <atomic>
#include <memory>
#include <random>
#include <vector>

class QPaintEvent;
class QResizeEvent;
class QShowEvent;

class BouncingBallsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit BouncingBallsWidget(QWidget *parent = nullptr);
    ~BouncingBallsWidget() override;

    int ballCount() const { return static_cast<int>(m_balls.size()); }
    std::vector<int> ballIds() const;
    bool isRunning() const { return m_timer.isActive(); }
    bool hasBalls() const { return !m_balls.empty(); }

    void resume();
    void pause();
    void stopSimulation();
    void resetSimulation();
    void setCollisionSoundEnabled(bool enabled);
    void setCollisionVolume(int value);
    void setBasePitch(int value);

signals:
    void statusChanged(const QString &message);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private slots:
    void advanceFrame();

private:
    BallBounds currentBounds() const;
    void createBalls();
    void createCollisionInstruments();
    void startAudio();
    void stopAudio();
    void updateStatus();

    QTimer m_timer;
    std::vector<Ball> m_balls;
    std::mt19937 m_random{380};
    AudioOutput m_audioOutput;
    std::vector<std::unique_ptr<StringInstrument>> m_collisionInstruments;
    std::array<std::atomic_bool, 10> m_pendingCollisions{};
    std::atomic<double> m_volume{0.55};
    int m_basePitch = 220;
    int m_instrumentSampleRate = 0;
    bool m_soundEnabled = true;
    bool m_initialized = false;
    QString m_audioStatus;
};
