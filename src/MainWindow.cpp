#include "MainWindow.h"
#include "LineNumberedEdit.h"
#include "VariablesDialog.h"
#include "HelpDialog.h"
#include "SettingsDialog.h"
#include "ThemedSvgIconEngine.h"

#include <QToolBar>
#include <QToolButton>
#include <QCheckBox>
#include <QComboBox>
#include <QSplitter>
#include <QVBoxLayout>
#include <QLabel>
#include <QStatusBar>
#include <QApplication>
#include <QClipboard>
#include <QScrollBar>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QStyle>
#include <QMessageBox>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QtMath>

namespace {
QIcon createSettingsIcon() {
    constexpr int iconSize = 32;
    constexpr qreal center = iconSize / 2.0;
    constexpr qreal pi = 3.14159265358979323846;
    constexpr qreal radii[] = {12.0, 12.0, 9.0, 9.0};
    constexpr int toothCount = 12;
    constexpr int pointsPerTooth = 4;

    QPainterPath gear;
    for (int i = 0; i < toothCount * pointsPerTooth; ++i) {
        const qreal angle = 2.0 * pi * i / (toothCount * pointsPerTooth) - pi / 2.0;
        const qreal radius = radii[i % pointsPerTooth];
        const QPointF point(center + radius * qCos(angle), center + radius * qSin(angle));
        if (i == 0) {
            gear.moveTo(point);
        } else {
            gear.lineTo(point);
        }
    }
    gear.closeSubpath();
    gear.addEllipse(QPointF(center, center), 4.0, 4.0);
    gear.setFillRule(Qt::OddEvenFill);

    QPixmap pixmap(iconSize, iconSize);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QApplication::palette().color(QPalette::WindowText));
    painter.drawPath(gear);
    return QIcon(pixmap);
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_scriptEngine(m_evaluator) {
    setWindowTitle("Qt Calculator");
    resize(960, 640);

    setupUi();
    setupToolbar();
    setupConnections();
}

void MainWindow::setupUi() {
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(6, 6, 6, 6);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);

    // Left Panel: Math Input
    QWidget *inputPanel = new QWidget(this);
    QVBoxLayout *inputLayout = new QVBoxLayout(inputPanel);
    inputLayout->setContentsMargins(0, 0, 0, 0);

    QWidget *inputHeaderWidget = new QWidget(this);
    QHBoxLayout *inputHeaderLayout = new QHBoxLayout(inputHeaderWidget);
    inputHeaderLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *inputHeader = new QLabel("<b>SCRIPT</b>", this);
    inputHeader->setMargin(4);

    m_actSample = new QAction(ThemedIcon::fromResource(QStringLiteral(":/icons/document.svg")), "Example", this);
    m_actSample->setToolTip("Load sample script");

    QToolButton *sampleBtn = new QToolButton(this);
    sampleBtn->setDefaultAction(m_actSample);
    sampleBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    sampleBtn->setAutoRaise(true);

    inputHeaderLayout->addWidget(inputHeader);
    inputHeaderLayout->addStretch();
    inputHeaderLayout->addWidget(sampleBtn);

    m_inputEdit = new LineNumberedEdit(this);
    m_inputEdit->setPlaceholderText("Enter expressions, one per line\n\nExample:\nradius := 4.7   # radius of circle\npi * radius ** 2");

    inputLayout->addWidget(inputHeaderWidget);
    inputLayout->addWidget(m_inputEdit);

    // Right Panel: Results Output
    QWidget *outputPanel = new QWidget(this);
    QVBoxLayout *outputLayout = new QVBoxLayout(outputPanel);
    outputLayout->setContentsMargins(0, 0, 0, 0);

    QWidget *outputHeaderWidget = new QWidget(this);
    QHBoxLayout *outputHeaderLayout = new QHBoxLayout(outputHeaderWidget);
    outputHeaderLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *outputHeader = new QLabel("<b>RESULTS</b>", this);
    outputHeader->setMargin(4);

    m_actCopyResults = new QAction(ThemedIcon::fromResource(QStringLiteral(":/icons/list.svg")), "Copy", this);
    m_actCopyResults->setToolTip("Copy results to clipboard");

    QToolButton *copyBtn = new QToolButton(this);
    copyBtn->setDefaultAction(m_actCopyResults);
    copyBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    copyBtn->setAutoRaise(true);

    m_keepOutputCheckBox = new QCheckBox("Keep output", this);
    m_keepOutputCheckBox->setChecked(false);
    m_keepOutputCheckBox->setToolTip("Append new results to output instead of replacing the old ones");

    m_precisionComboBox = new QComboBox(this);
    m_precisionComboBox->addItems({"4", "8", "12", "full"});
    m_precisionComboBox->setCurrentText("8");
    m_precisionComboBox->setToolTip("Significant digits");

    outputHeaderLayout->addWidget(outputHeader);
    outputHeaderLayout->addStretch();
    outputHeaderLayout->addWidget(m_precisionComboBox);
    outputHeaderLayout->addWidget(m_keepOutputCheckBox);
    outputHeaderLayout->addWidget(copyBtn);

    m_outputEdit = new LineNumberedEdit(this);
    m_outputEdit->setReadOnly(true);

    outputLayout->addWidget(outputHeaderWidget);
    outputLayout->addWidget(m_outputEdit);

    splitter->addWidget(inputPanel);
    splitter->addWidget(outputPanel);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);
    setCentralWidget(centralWidget);

    // Status bar
    m_statusLabel = new QLabel(this);
    statusBar()->addWidget(m_statusLabel);
}

void MainWindow::setupToolbar() {
    QToolBar *toolbar = addToolBar("Main Toolbar");
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    m_actVariables = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/list.svg")), "Variables");
    m_actVariables->setToolTip("List variables & constants");

    m_actHelp = toolbar->addAction(style()->standardIcon(QStyle::SP_DialogHelpButton), "Help");
    m_actHelp->setToolTip("Show help file");

    m_actSettings = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/settings.svg")), "Settings");
    m_actSettings->setToolTip("Configure editor font and colors");

    toolbar->addSeparator();

    m_actClear = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/clear.svg")), "Clear");
    m_actClear->setToolTip("Clear input & output");

    m_actReset = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/reset.svg")), "Reset");
    m_actReset->setToolTip("Clear all variables");
    m_actReset->setEnabled(false);

    connect(m_actVariables, &QAction::triggered, this, &MainWindow::showVariablesDialog);
    connect(m_actHelp, &QAction::triggered, this, &MainWindow::showHelpDialog);
    connect(m_actSettings, &QAction::triggered, this, &MainWindow::showSettingsDialog);
    connect(m_actCopyResults, &QAction::triggered, this, &MainWindow::copyResults);
    connect(m_actSample, &QAction::triggered, this, &MainWindow::loadSampleNotebook);
    connect(m_actReset, &QAction::triggered, this, &MainWindow::resetVariables);
    connect(m_actClear, &QAction::triggered, this, &MainWindow::clearAll);
}

void MainWindow::setupConnections() {
    // Evaluate expressions on Return key press
    connect(m_inputEdit, &LineNumberedEdit::returnPressed, this, &MainWindow::evaluateExpressions);

    // Synchronize vertical scrolling between input and output edits
    connect(m_inputEdit->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int val) {
        if (!m_syncingScroll) {
            m_syncingScroll = true;
            m_outputEdit->verticalScrollBar()->setValue(val);
            m_syncingScroll = false;
        }
    });

    connect(m_outputEdit->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int val) {
        if (!m_syncingScroll) {
            m_syncingScroll = true;
            m_inputEdit->verticalScrollBar()->setValue(val);
            m_syncingScroll = false;
        }
    });

    connect(m_precisionComboBox, &QComboBox::currentTextChanged, this, [this](const QString &) {
        evaluateExpressions();
    });
}

void MainWindow::evaluateExpressions() {
    const bool keepOutput = m_keepOutputCheckBox && m_keepOutputCheckBox->isChecked();
    const int scrollPos = m_outputEdit->verticalScrollBar()->value();

    if (!keepOutput) {
        m_outputEdit->clear();
    }

    QTextCursor cursor(m_outputEdit->document());
    cursor.movePosition(QTextCursor::End);

    bool firstInsert = !keepOutput || m_outputEdit->toPlainText().isEmpty();
    const ScriptResult scriptResult = m_scriptEngine.evaluate(m_inputEdit->toPlainText());

    int precision = 8;
    if (m_precisionComboBox) {
        const QString precisionText = m_precisionComboBox->currentText();
        if (precisionText == "4") precision = 4;
        else if (precisionText == "8") precision = 8;
        else if (precisionText == "12") precision = 12;
        else if (precisionText == "full") precision = 17;
    }

    for (const ScriptLineResult &line : scriptResult.lines) {
        if (!firstInsert) {
            cursor.insertBlock();
        }
        firstInsert = false;

        QTextCharFormat format;
        if (line.kind == ScriptLineKind::Comment) {
            if (line.text.isEmpty()) {
                continue;
            }
            cursor.insertText(line.source);
        } else if (line.kind == ScriptLineKind::Error) {
            format.setForeground(QColor("#d32f2f"));
            format.setFontWeight(QFont::Bold);
            cursor.insertText(line.text, format);
        } else {
            const QString value = QString::number(line.value, 'g', precision);
            if (line.kind == ScriptLineKind::Assignment) {
                cursor.insertText(QString("%1 = %2").arg(line.text, value), format);
            } else {
                cursor.insertText(value, format);
            }
        }
    }

    if (!keepOutput) {
        m_outputEdit->verticalScrollBar()->setValue(scrollPos);
    } else {
        m_outputEdit->verticalScrollBar()->setValue(m_outputEdit->verticalScrollBar()->maximum());
    }

    updateStatusBar();
}

void MainWindow::updateStatusBar() {
    const int varsCount = m_evaluator.variables().size();
    const int linesCount = m_inputEdit->blockCount();
    m_statusLabel->setText(QString("Lines: %1 | Variables in memory: %2")
                               .arg(linesCount)
                               .arg(varsCount));
    m_actReset->setEnabled(varsCount > 0);
}

void MainWindow::showVariablesDialog() {
    VariablesDialog dialog(m_evaluator.variables(), m_evaluator.constants(), this);
    connect(&dialog, &VariablesDialog::clearVariablesRequested, this, [this]() {
        m_evaluator.clearVariables();
        evaluateExpressions();
    });
    dialog.exec();
}

void MainWindow::showHelpDialog() {
    HelpDialog dialog(this);
    dialog.exec();
}

void MainWindow::showSettingsDialog() {
    SettingsDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        m_inputEdit->applySettings();
        m_outputEdit->applySettings();
    }
}

void MainWindow::resetVariables() {
    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, "Reset Variables", "Are you sure you want to clear all variables?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    m_evaluator.clearVariables();
    updateStatusBar();
}

void MainWindow::clearAll() {
    m_inputEdit->clear();
    m_outputEdit->clear();
    updateStatusBar();
}

void MainWindow::copyResults() {
    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(m_outputEdit->toPlainText());
    statusBar()->showMessage("Results copied to clipboard", 2000);
}

void MainWindow::loadSampleNotebook() {
    QString sampleText =
        "# Qt Calculator Example Notebook\n"
        "# Real numbers and arithmetic exponentiation (^ or **)\n"
        "2^10 + 2**10\n"
        "\n"
        "# Variables\n"
        "radius := 5.5           # radius of cylinder base\n"
        "height := 12.0          # height of cylinder\n"
        "area := pi * radius^2   # area of circular base\n"
        "volume := area * height # total volume of cylinder\n"
        "\n"
        "# Mathematical functions\n"
        "sqrt(volume)\n"
        "log(1000) + ln(e)\n"
        "sin(pi / 4) + cos(pi / 4)\n"
        "\n"
        "# Multi-argument functions\n"
        "hypot(3, 4)\n"
        "max(volume, 1000)\n";

    m_inputEdit->setPlainText(sampleText);
    evaluateExpressions();
}
