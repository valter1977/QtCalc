#include "MainWindow.h"
#include "LineNumberedEdit.h"
#include "VariablesDialog.h"
#include "FunctionsDialog.h"
#include "HelpDialog.h"
#include "AboutDialog.h"
#include "SettingsDialog.h"
#include "ThemedSvgIconEngine.h"
#include "PlotDialog.h"

#include <QToolBar>
#include <QMenu>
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
#include <QAbstractButton>
#include <QFileDialog>
#include <QStringConverter>
#include <QFile>
#include <QTextStream>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QtMath>
#include "AppMetadata.h"


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_scriptEngine(m_evaluator) {
    setWindowTitle(QString::fromUtf8(AppMetadata::name));
    resize(720, 480);

    setupUi();
    setupToolbar();
    setupConnections();
}

void MainWindow::setupUi() {
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(6, 6, 6, 6);
    centralWidget->setStyleSheet(QStringLiteral(
        "QToolButton { padding: 2px; margin: 0px; }"));

    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);

    // Left Panel: Math Input
    QWidget *inputPanel = new QWidget(this);
    QVBoxLayout *inputLayout = new QVBoxLayout(inputPanel);
    inputLayout->setContentsMargins(0, 0, 0, 0);

    QWidget *inputHeaderWidget = new QWidget(this);
    QHBoxLayout *inputHeaderLayout = new QHBoxLayout(inputHeaderWidget);
    inputHeaderLayout->setContentsMargins(0, 0, 0, 0);
    inputHeaderLayout->setSpacing(0);

    QLabel *inputHeader = new QLabel(tr("<b>SCRIPT</b>"), this);
    inputHeader->setMargin(4);

    m_actRun = new QAction(ThemedIcon::fromResource(QStringLiteral(":/icons/play.svg")), tr("Run"), this);
    m_actRun->setToolTip(tr("Execute script"));

    QToolButton* runBtn = new QToolButton(this);
    runBtn->setDefaultAction(m_actRun);
    runBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    runBtn->setAutoRaise(true);

    m_actSample = new QAction(ThemedIcon::fromResource(QStringLiteral(":/icons/document.svg")), tr("Example"), this);
    m_actSample->setToolTip(tr("Load sample script"));

    QToolButton *sampleBtn = new QToolButton(this);
    sampleBtn->setDefaultAction(m_actSample);
    sampleBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    sampleBtn->setAutoRaise(true);

    m_actOpen = new QAction(ThemedIcon::fromResource(QStringLiteral(":/icons/open.svg")), tr("Open"), this);
    m_actOpen->setToolTip(tr("Load script from file"));

    QToolButton *openBtn = new QToolButton(this);
    openBtn->setDefaultAction(m_actOpen);
    openBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    openBtn->setAutoRaise(true);

    m_actSave = new QAction(ThemedIcon::fromResource(QStringLiteral(":/icons/save.svg")), tr("Save"), this);
    m_actSave->setToolTip(tr("Save script to file"));
    m_actSave->setEnabled(false);

    QToolButton *saveBtn = new QToolButton(this);
    saveBtn->setDefaultAction(m_actSave);
    saveBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    saveBtn->setAutoRaise(true);

    inputHeaderLayout->addWidget(inputHeader);
    inputHeaderLayout->addStretch();
    inputHeaderLayout->addWidget(runBtn);
    inputHeaderLayout->addWidget(openBtn);
    inputHeaderLayout->addWidget(saveBtn);
    inputHeaderLayout->addWidget(sampleBtn);

    m_inputEdit = new LineNumberedEdit(this);
    m_inputEdit->setPlaceholderText(tr("Enter expressions,\none per line"));

    inputLayout->addWidget(inputHeaderWidget);
    inputLayout->addWidget(m_inputEdit);

    // Right Panel: Results Output
    QWidget *outputPanel = new QWidget(this);
    QVBoxLayout *outputLayout = new QVBoxLayout(outputPanel);
    outputLayout->setContentsMargins(0, 0, 0, 0);

    QWidget *outputHeaderWidget = new QWidget(this);
    QHBoxLayout *outputHeaderLayout = new QHBoxLayout(outputHeaderWidget);
    outputHeaderLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *outputHeader = new QLabel(tr("<b>RESULTS</b>"), this);
    outputHeader->setMargin(4);

    m_actCopyResults = new QAction(ThemedIcon::fromResource(QStringLiteral(":/icons/copy.svg")), tr("Copy"), this);
    m_actCopyResults->setToolTip(tr("Copy results to clipboard"));

    QToolButton *copyBtn = new QToolButton(this);
    copyBtn->setDefaultAction(m_actCopyResults);
    copyBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    copyBtn->setAutoRaise(true);

    m_keepOutputCheckBox = new QCheckBox(tr("Append"), this);
    m_keepOutputCheckBox->setChecked(false);
    m_keepOutputCheckBox->setToolTip(tr("Append new results instead of replacing the old ones"));

    m_precisionComboBox = new QComboBox(this);
    m_precisionComboBox->addItem(QStringLiteral("4"), 4);
    m_precisionComboBox->addItem(QStringLiteral("8"), 8);
    m_precisionComboBox->addItem(QStringLiteral("12"), 12);
    m_precisionComboBox->addItem(tr("full"), 17);
    m_precisionComboBox->setCurrentIndex(1);
    m_precisionComboBox->setToolTip(tr("Significant digits"));

    outputHeaderLayout->addWidget(outputHeader);
    outputHeaderLayout->addStretch();
    outputHeaderLayout->addWidget(m_precisionComboBox);
    outputHeaderLayout->addWidget(m_keepOutputCheckBox);
    outputHeaderLayout->addWidget(copyBtn);
    outputHeaderLayout->setSpacing(0);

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
    QToolBar *toolbar = addToolBar(tr("Main Toolbar"));
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    m_actVariables = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/list.svg")), tr("Variables"));
    m_actVariables->setToolTip(tr("List variables & constants"));

    m_actFunctions = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/list.svg")), tr("Functions"));
    m_actFunctions->setToolTip(tr("List functions"));

    m_actPlot = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/plot.svg")), tr("Plotter"));
    m_actPlot->setToolTip(tr("Open plotter"));

    toolbar->addSeparator();

    m_actClear = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/clear.svg")), tr("Clear"));
    m_actClear->setToolTip(tr("Clear input & output"));

    m_actReset = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/reset.svg")), tr("Reset"));
    m_actReset->setToolTip(tr("Clear all variables"));
    m_actReset->setEnabled(false);

    toolbar->addSeparator();

    m_actSettings = toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/settings.svg")), tr("Settings"));
    m_actSettings->setToolTip(tr("Configure editor font and colors"));

    auto* menu = new QMenu(this);
    m_actHelp = menu->addAction(style()->standardIcon(QStyle::SP_DialogHelpButton), tr("Help"));
    m_actHelp->setToolTip(tr("Show help file"));
    m_actAbout = menu->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/info.svg")), tr("About"));

    auto* button = new QToolButton(this);
    button->setIcon(style()->standardIcon(QStyle::SP_DialogHelpButton));
    button->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonIconOnly);
    button->setMenu(menu);
    button->setPopupMode(QToolButton::InstantPopup);
    toolbar->addWidget(button);

    connect(m_actVariables, &QAction::triggered, this, &MainWindow::showVariablesDialog);
    connect(m_actFunctions, &QAction::triggered, this, &MainWindow::showFunctionsDialog);
    connect(m_actHelp, &QAction::triggered, this, &MainWindow::showHelpDialog);
    connect(m_actAbout, &QAction::triggered, this, &MainWindow::showAboutDialog);
    connect(m_actSettings, &QAction::triggered, this, &MainWindow::showSettingsDialog);
    connect(m_actPlot, &QAction::triggered, this, &MainWindow::showPlotDialog);
    connect(m_actCopyResults, &QAction::triggered, this, &MainWindow::copyResults);
    connect(m_actRun, &QAction::triggered, this, &MainWindow::evaluateExpressions);
    connect(m_actSample, &QAction::triggered, this, &MainWindow::loadSampleNotebook);
    connect(m_actOpen, &QAction::triggered, this, &MainWindow::loadScript);
    connect(m_actSave, &QAction::triggered, this, &MainWindow::saveScript);
    connect(m_actReset, &QAction::triggered, this, &MainWindow::resetVariables);
    connect(m_actClear, &QAction::triggered, this, &MainWindow::clearAll);
}

void MainWindow::setupConnections() {
    // Evaluate expressions on Return key press
    connect(m_inputEdit, &LineNumberedEdit::returnPressed, this, &MainWindow::evaluateExpressions);

    connect(m_inputEdit, &QPlainTextEdit::textChanged, this, [this]() {
        if (m_actSave) {
            m_actSave->setEnabled(!m_inputEdit->toPlainText().isEmpty());
        }
        updateStatusBar();
    });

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
    if (m_plotDialog) {
        m_plotDialog->clearPlots();
    }

    const bool keepOutput = m_keepOutputCheckBox && m_keepOutputCheckBox->isChecked();
    const int scrollPos = m_outputEdit->verticalScrollBar()->value();

    if (!keepOutput) {
        m_outputEdit->clear();
    }

    QTextCursor cursor(m_outputEdit->document());
    cursor.movePosition(QTextCursor::End);

    bool firstInsert = !keepOutput || m_outputEdit->toPlainText().isEmpty();
    const ScriptResult scriptResult = m_scriptEngine.evaluate(m_inputEdit->toPlainText());

    if (!scriptResult.plots.isEmpty()) {
        if (!m_plotDialog) {
            m_plotDialog = new PlotDialog(this);
        }
        m_plotDialog->setPlotFont(m_inputEdit->font());
    }
    for (const PlotLine &plot : scriptResult.plots) {
        if (plot.isParametric) {
            m_plotDialog->addParametricPlot(plot.expression, plot.secondExpression, plot.points);
        } else {
            m_plotDialog->addPlot(plot.expression, plot.variableName,
                                  plot.minimum, plot.maximum, plot.points);
        }
    }

    if (!scriptResult.plots.isEmpty() && !m_plotDialog->isVisible()) {
        showPlotDialog();
    }

    const int precision = m_precisionComboBox
        ? m_precisionComboBox->currentData().toInt()
        : 8;

    for (const ScriptLineResult &line : scriptResult.lines) {
        if (line.kind == ScriptLineKind::Plot || line.kind == ScriptLineKind::Clear ||
            line.kind == ScriptLineKind::Comment) {
            continue;
        }
        if (line.source.trimmed().isEmpty()) {
            continue;
        }
        if (!firstInsert) {
            cursor.insertBlock();
        }
        firstInsert = false;

        QTextCharFormat format;
        if (line.kind == ScriptLineKind::Error) {
            format.setForeground(QColor("#d32f2f"));
            format.setFontWeight(QFont::Bold);
            cursor.insertText(line.text, format);
        } else {
            const QString value = formatNumericValue(line.numericValue, precision);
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
    m_statusLabel->setText(tr("Lines: %1 | Variables in memory: %2")
                               .arg(linesCount)
                               .arg(varsCount));
    m_actReset->setEnabled(varsCount > 0);
}

void MainWindow::showPlotDialog() {
    if (!m_plotDialog) {
        m_plotDialog = new PlotDialog(this);
    }

    for (QToolBar *toolbar : findChildren<QToolBar *>()) {
        QWidget *plotButton = toolbar->widgetForAction(m_actPlot);
        if (plotButton) {
            m_plotDialog->move(plotButton->mapToGlobal(QPoint(plotButton->width(), 0)));
            break;
        }
    }

    m_plotDialog->show();
    m_plotDialog->raise();
    m_plotDialog->activateWindow();
}

void MainWindow::showVariablesDialog() {
    VariablesDialog dialog(m_evaluator.variables(), m_evaluator.constants(), this);
    connect(&dialog, &VariablesDialog::clearVariablesRequested, this, [this]() {
        m_evaluator.clearVariables();
        updateStatusBar();
    });
    dialog.exec();
}

void MainWindow::showFunctionsDialog() {
    FunctionsDialog dialog(m_evaluator.functions(), this);
    dialog.exec();
}

void MainWindow::showHelpDialog() {
    if (m_helpDialog == nullptr) {
        m_helpDialog = new HelpDialog(this);
    }
    m_helpDialog->show();
    m_helpDialog->raise();
    m_helpDialog->activateWindow();
}

void MainWindow::showAboutDialog() {
    AboutDialog dialog(this);
    dialog.exec();
}

void MainWindow::showSettingsDialog() {
    SettingsDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        m_inputEdit->applySettings();
        m_outputEdit->applySettings();
        if (m_helpDialog != nullptr) {
            m_helpDialog->updateEditorFont();
        }
    }
}

void MainWindow::resetVariables() {
    QMessageBox confirmation(this);
    confirmation.setWindowTitle(tr("Reset Variables"));
    confirmation.setText(tr("Clear all variables?"));
    confirmation.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    confirmation.setDefaultButton(QMessageBox::No);
    confirmation.button(QMessageBox::Yes)->setText(tr("Yes"));
    confirmation.button(QMessageBox::No)->setText(tr("No"));
    if (confirmation.exec() != QMessageBox::Yes) {
        return;
    }

    m_evaluator.clearVariables();
    updateStatusBar();
}

void MainWindow::clearAll() {
    m_inputEdit->clear();
    m_outputEdit->clear();
    if (m_plotDialog) {
        m_plotDialog->clearPlots();
    }
    updateStatusBar();
}

void MainWindow::copyResults() {
    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(m_outputEdit->toPlainText());
    statusBar()->showMessage(tr("Results copied to clipboard"), 2000);
}

void MainWindow::loadSampleNotebook() {
    QString sampleText =
        "# Example Notebook\n\n"
        "clear *\n\n"
        "# Variables\n"
        "radius := 4.7\n"
        "area := pi * radius^2\n\n"
        "# Constants and Units\n"
        "sin(30*deg)\n"
        "me * qe^4 / (8 * h^2 * ε0^2) / eV\n\n"
        "# Plotting\n"
        "plot sqrt(abs(x)), x, -radius, radius\n"
        "para radius * sin(t), radius * cos(t)\n";

    m_inputEdit->setPlainText(sampleText);
    evaluateExpressions();
}

void MainWindow::loadScript() {
    const QString fileName = QFileDialog::getOpenFileName(this, tr("Open Script"), QString(),
        tr("Calculator Scripts (*.txt *.calc);;All Files (*.*)"));
    if (!fileName.isEmpty()) {
        loadScriptFromFile(fileName);
    }
}

void MainWindow::loadScriptFromFile(const QString &fileName) {
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox warning(this);
        warning.setIcon(QMessageBox::Warning);
        warning.setWindowTitle(tr("Error"));
        warning.setText(tr("Could not open file for reading:\n%1").arg(file.errorString()));
        warning.setStandardButtons(QMessageBox::Ok);
        warning.button(QMessageBox::Ok)->setText(tr("OK"));
        warning.exec();
        return;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    m_inputEdit->setPlainText(in.readAll());
    statusBar()->showMessage(tr("Script loaded from %1").arg(fileName), 2000);
}

void MainWindow::saveScript() {
    const QString fileName = QFileDialog::getSaveFileName(this, tr("Save Script"), QString(),
        tr("Calculator Scripts (*.txt *.calc);;All Files (*.*)"));
    if (!fileName.isEmpty()) {
        saveScriptToFile(fileName);
    }
}

void MainWindow::saveScriptToFile(const QString &fileName) {
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox warning(this);
        warning.setIcon(QMessageBox::Warning);
        warning.setWindowTitle(tr("Error"));
        warning.setText(tr("Could not open file for writing:\n%1").arg(file.errorString()));
        warning.setStandardButtons(QMessageBox::Ok);
        warning.button(QMessageBox::Ok)->setText(tr("OK"));
        warning.exec();
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << m_inputEdit->toPlainText();
    statusBar()->showMessage(tr("Script saved to %1").arg(fileName), 2000);
}
