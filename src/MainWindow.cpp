#include "MainWindow.h"
#include "LineNumberedEdit.h"
#include "VariablesDialog.h"
#include "HelpDialog.h"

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

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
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

    QLabel *inputHeader = new QLabel("<b>Script (Input)</b>", this);
    inputHeader->setMargin(4);

    m_actSample = new QAction(style()->standardIcon(QStyle::SP_FileIcon), "Example", this);
    m_actSample->setToolTip("Load example script");

    QToolButton *sampleBtn = new QToolButton(this);
    sampleBtn->setDefaultAction(m_actSample);
    sampleBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    sampleBtn->setAutoRaise(true);

    inputHeaderLayout->addWidget(inputHeader);
    inputHeaderLayout->addStretch();
    inputHeaderLayout->addWidget(sampleBtn);

    m_inputEdit = new LineNumberedEdit(this);
    m_inputEdit->setPlaceholderText("Enter expressions, one per line\n\nExample:\nradius = 4.7   # radius of circle\npi * radius ** 2");

    inputLayout->addWidget(inputHeaderWidget);
    inputLayout->addWidget(m_inputEdit);

    // Right Panel: Results Output
    QWidget *outputPanel = new QWidget(this);
    QVBoxLayout *outputLayout = new QVBoxLayout(outputPanel);
    outputLayout->setContentsMargins(0, 0, 0, 0);

    QWidget *outputHeaderWidget = new QWidget(this);
    QHBoxLayout *outputHeaderLayout = new QHBoxLayout(outputHeaderWidget);
    outputHeaderLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *outputHeader = new QLabel("<b>Results (Output)</b>", this);
    outputHeader->setMargin(4);

    m_actCopyResults = new QAction(style()->standardIcon(QStyle::SP_DialogSaveButton), "Copy", this);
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

    m_actVariables = toolbar->addAction(style()->standardIcon(QStyle::SP_FileDialogContentsView), "List Variables");
    m_actVariables->setToolTip("View all variables and constants currently stored in memory");

    m_actFunctions = toolbar->addAction(style()->standardIcon(QStyle::SP_MessageBoxInformation), "Help");
    m_actFunctions->setToolTip("Show documentation for mathematical functions, operators, and constants");

    toolbar->addSeparator();

    m_actClear = toolbar->addAction(style()->standardIcon(QStyle::SP_DialogDiscardButton), "Clear");
    m_actClear->setToolTip("Clear input, output and variables");

    connect(m_actVariables, &QAction::triggered, this, &MainWindow::showVariablesDialog);
    connect(m_actFunctions, &QAction::triggered, this, &MainWindow::showHelpDialog);
    connect(m_actCopyResults, &QAction::triggered, this, &MainWindow::copyResults);
    connect(m_actSample, &QAction::triggered, this, &MainWindow::loadSampleNotebook);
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
    QString text = m_inputEdit->toPlainText();
    QStringList lines = text.split('\n');

    bool keepOutput = m_keepOutputCheckBox && m_keepOutputCheckBox->isChecked();
    int scrollPos = m_outputEdit->verticalScrollBar()->value();

    if (!keepOutput) {
        m_outputEdit->clear();
    }

    QTextCursor cursor(m_outputEdit->document());
    cursor.movePosition(QTextCursor::End);

    bool firstInsert = true;
    if (keepOutput && !m_outputEdit->toPlainText().isEmpty()) {
        firstInsert = false;
    }

    int lineCount = lines.size();
    int evalCount = 0;
    int errorCount = 0;

    for (int i = 0; i < lineCount; ++i) {
        if (!firstInsert || i > 0) {
            cursor.insertBlock();
        }
        firstInsert = false;

        QString line = lines[i];
        QString trimmed = line.trimmed();

        if (trimmed.isEmpty() || trimmed.startsWith('#') || trimmed.startsWith("//")) {
            // Keep comment or empty line intact
            if (!trimmed.isEmpty()) {
                QTextCharFormat fmt;
                fmt.setForeground(palette().color(QPalette::PlaceholderText));
                cursor.setBlockCharFormat(fmt);
                cursor.insertText(line, fmt);
            }
            continue;
        }

        evalCount++;
        EvalResult res = m_evaluator.evaluateLine(line);

        QTextCharFormat fmt;
        if (res.success) {
            fmt.setForeground(palette().color(QPalette::Text));
            int precision = 8;
            if (m_precisionComboBox) {
                QString precText = m_precisionComboBox->currentText();
                if (precText == "4") {
                    precision = 4;
                } else if (precText == "8") {
                    precision = 8;
                } else if (precText == "12") {
                    precision = 12;
                } else if (precText == "full") {
                    precision = 17;
                } else {
                    bool ok = false;
                    int p = precText.toInt(&ok);
                    if (ok) precision = p;
                }
            }
            QString valStr = QString::number(res.value, 'g', precision);
            if (res.isAssignment) {
                cursor.insertText(QString("%1 = %2").arg(res.varName, valStr), fmt);
            } else {
                cursor.insertText(valStr, fmt);
            }
        } else {
            errorCount++;
            fmt.setForeground(QColor("#d32f2f")); // Red color for errors
            fmt.setFontWeight(QFont::Bold);
            cursor.insertText(res.errorMessage, fmt);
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
    int varsCount = m_evaluator.variables().size();
    int linesCount = m_inputEdit->blockCount();
    m_statusLabel->setText(QString("Lines: %1 | Variables in memory: %2")
                               .arg(linesCount)
                               .arg(varsCount));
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

void MainWindow::clearAll() {
    m_inputEdit->clear();
    m_outputEdit->clear();
    m_evaluator.clearVariables();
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
        "# Variable definitions\n"
        "radius = 5.5 // Radius of the cylinder base\n"
        "height = 12.0 # Height of the cylinder\n"
        "base_area = pi * radius^2 // Area of circular base\n"
        "volume = base_area * height # Total volume of cylinder\n"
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
