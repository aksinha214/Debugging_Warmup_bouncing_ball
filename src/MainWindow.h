#pragma once

#include <QMainWindow>
#include <QString>

class BouncingBallsWidget;
class QLabel;
class QPushButton;
class QSlider;
class QCheckBox;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void runTests();
    void selectBouncingBalls();
    void toggleResumePause();
    void stopSimulation();
    void resetSimulation();
    void updateTransportLabel();

private:
    void showTestReport(const QString &summary, const QString &details);

    BouncingBallsWidget *m_canvas = nullptr;
    QLabel *m_status = nullptr;
    QPushButton *m_resumeButton = nullptr;
    QSlider *m_volumeSlider = nullptr;
    QSlider *m_pitchSlider = nullptr;
    QCheckBox *m_soundCheck = nullptr;
};
