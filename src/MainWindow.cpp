#include "MainWindow.h"
#include "BouncingBallsWidget.h"
#include "DebugTests.h"

#include <QCheckBox>
#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Tone Matrix"));
    resize(1280, 720);
    setMinimumSize(960, 600);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(3, 3, 3, 3);
    root->setSpacing(0);

    auto *toolbar = new QWidget(central);
    toolbar->setObjectName(QStringLiteral("toolbar"));
    auto *top = new QHBoxLayout(toolbar);
    top->setContentsMargins(22, 10, 22, 10);
    top->setSpacing(10);

    auto makeButton = [toolbar](const QString &text) {
        auto *button = new QPushButton(text, toolbar);
        button->setMinimumHeight(42);
        button->setMinimumWidth(126);
        button->setCursor(Qt::PointingHandCursor);
        return button;
    };

    auto *testsButton = makeButton(QStringLiteral("Run Tests"));
    auto *ballsButton = makeButton(QStringLiteral("Bouncing Balls"));
    m_resumeButton = makeButton(QStringLiteral("Resume"));
    auto *stopButton = makeButton(QStringLiteral("Stop"));
    auto *resetButton = makeButton(QStringLiteral("Reset"));

    top->addWidget(testsButton);
    top->addWidget(ballsButton);
    top->addStretch(1);
    top->addWidget(m_resumeButton);
    top->addWidget(stopButton);
    top->addWidget(resetButton);

    m_soundCheck = new QCheckBox(QStringLiteral("Collision sound"), toolbar);
    m_soundCheck->setChecked(true);
    m_soundCheck->setStyleSheet(QStringLiteral("color: white; font-size: 16px;"));
    top->addWidget(m_soundCheck);

    m_canvas = new BouncingBallsWidget(central);
    m_canvas->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto *bottom = new QWidget(central);
    bottom->setObjectName(QStringLiteral("bottomBar"));
    auto *bottomLayout = new QHBoxLayout(bottom);
    bottomLayout->setContentsMargins(70, 16, 70, 16);
    bottomLayout->setSpacing(14);

    auto *volumeLabel = new QLabel(QStringLiteral("Collision volume"), bottom);
    volumeLabel->setObjectName(QStringLiteral("bottomLabel"));
    m_volumeSlider = new QSlider(Qt::Horizontal, bottom);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(55); // Same starting volume as the previous project.
    m_volumeSlider->setFixedWidth(230);

    auto *pitchLabel = new QLabel(QStringLiteral("Base pitch (Hz)"), bottom);
    pitchLabel->setObjectName(QStringLiteral("bottomLabel"));
    m_pitchSlider = new QSlider(Qt::Horizontal, bottom);
    m_pitchSlider->setRange(100, 800);
    m_pitchSlider->setValue(220); // Same range and default as the previous project.
    m_pitchSlider->setFixedWidth(230);

    m_status = new QLabel(QStringLiteral("Paused • 10 balls"), bottom);
    m_status->setObjectName(QStringLiteral("bottomLabel"));
    m_status->setMinimumWidth(240);

    bottomLayout->addWidget(volumeLabel);
    bottomLayout->addWidget(m_volumeSlider);
    bottomLayout->addSpacing(6);
    bottomLayout->addWidget(pitchLabel);
    bottomLayout->addWidget(m_pitchSlider);
    bottomLayout->addStretch(1);
    bottomLayout->addWidget(m_status);

    root->addWidget(toolbar);
    root->addWidget(m_canvas, 1);
    root->addWidget(bottom);
    setCentralWidget(central);

    setStyleSheet(QStringLiteral(
        "QWidget#toolbar, QWidget#bottomBar { background: #303030; }"
        "QPushButton { color: #f5f5f5; background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #555,stop:1 #333);"
        " border: 1px solid #666; border-radius: 3px; padding: 7px 12px; font-size: 16px; }"
        "QPushButton:hover { background: #626262; }"
        "QPushButton:pressed { background: #242424; }"
        "QLabel#bottomLabel { color: #eeeeee; font-size: 16px; }"
        "QSlider::groove:horizontal { height: 5px; background: #171717; border: 1px solid #444; }"
        "QSlider::sub-page:horizontal { background: #168bd0; }"
        "QSlider::handle:horizontal { background: #777; width: 14px; margin: -7px 0; border: 1px solid #222; border-radius: 2px; }"
    ));

    connect(testsButton, &QPushButton::clicked, this, &MainWindow::runTests);
    connect(ballsButton, &QPushButton::clicked, this, &MainWindow::selectBouncingBalls);
    connect(m_resumeButton, &QPushButton::clicked, this, &MainWindow::toggleResumePause);
    connect(stopButton, &QPushButton::clicked, this, &MainWindow::stopSimulation);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::resetSimulation);
    connect(m_soundCheck, &QCheckBox::toggled, m_canvas, &BouncingBallsWidget::setCollisionSoundEnabled);
    connect(m_volumeSlider, &QSlider::valueChanged, m_canvas, &BouncingBallsWidget::setCollisionVolume);
    connect(m_pitchSlider, &QSlider::valueChanged, m_canvas, &BouncingBallsWidget::setBasePitch);
    connect(m_canvas, &BouncingBallsWidget::statusChanged, m_status, &QLabel::setText);
}

void MainWindow::runTests()
{
    // The suite is pure and safe: it does not start audio or run undefined
    // behaviour. It tests the real live ball IDs and the collision sound model.
    const TestReport report = runWarmupTests(m_canvas->ballIds());
    const QString summary = QStringLiteral("%1 passed, %2 failed")
                                .arg(report.passed).arg(report.failed);

    QString details;
    for (const std::string &line : report.lines)
        details += QString::fromStdString(line) + QLatin1Char('\n');

    m_status->setText(QStringLiteral("Tests • %1/%2 passed")
                          .arg(report.passed).arg(report.passed + report.failed));
    showTestReport(summary, details);
}

void MainWindow::showTestReport(const QString &summary, const QString &details)
{
    // NON-MODAL: show() is intentional. Never call QDialog::exec() or a
    // blocking QMessageBox in the WebAssembly build.
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("Run Tests"));
    dialog->setWindowModality(Qt::NonModal);
    dialog->resize(560, 360);

    auto *layout = new QVBoxLayout(dialog);
    auto *heading = new QLabel(QStringLiteral("Test report — %1").arg(summary), dialog);
    heading->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600;"));
    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setPlainText(details);
    auto *closeButton = new QPushButton(QStringLiteral("Close"), dialog);
    closeButton->setMinimumHeight(36);

    layout->addWidget(heading);
    layout->addWidget(output, 1);
    layout->addWidget(closeButton, 0, Qt::AlignRight);
    connect(closeButton, &QPushButton::clicked, dialog, &QDialog::close);
    dialog->show();
}

void MainWindow::selectBouncingBalls()
{
    m_canvas->setFocus();
    if (!m_canvas->hasBalls()) m_canvas->resetSimulation();
    m_status->setText(m_canvas->isRunning()
                          ? QStringLiteral("Running • %1 balls").arg(m_canvas->ballCount())
                          : QStringLiteral("Paused • %1 balls").arg(m_canvas->ballCount()));
}

void MainWindow::toggleResumePause()
{
    if (m_canvas->isRunning()) {
        m_canvas->pause();
    } else {
        m_canvas->resume();
    }
    updateTransportLabel();
}

void MainWindow::stopSimulation()
{
    m_canvas->stopSimulation();
    updateTransportLabel();
}

void MainWindow::resetSimulation()
{
    m_canvas->resetSimulation();
    updateTransportLabel();
}

void MainWindow::updateTransportLabel()
{
    if (m_canvas->isRunning()) {
        m_resumeButton->setText(QStringLiteral("Pause"));
    } else if (m_canvas->hasBalls()) {
        m_resumeButton->setText(QStringLiteral("Resume"));
    } else {
        m_resumeButton->setText(QStringLiteral("Start"));
    }
}
