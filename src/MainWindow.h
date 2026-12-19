#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "Evaluator.h"
#include "ScriptEngine.h"

class LineNumberedEdit;
class QAction;
class QLabel;
class QCheckBox;
class QComboBox;
class HelpDialog;
class PlotDialog;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

    LineNumberedEdit *inputEdit() const { return m_inputEdit; }
    LineNumberedEdit *outputEdit() const { return m_outputEdit; }

public slots:
    void evaluateExpressions();

private slots:
    void showVariablesDialog();
    void showFunctionsDialog();
    void showHelpDialog();
    void showAboutDialog();
    void showSettingsDialog();
    void resetVariables();
    void clearAll();
    void copyResults();
    void loadSampleNotebook();
    void loadScript();
    void saveScript();
    void showPlotDialog();

public:
    void loadScriptFromFile(const QString &fileName);
    void saveScriptToFile(const QString &fileName);

private:
    void setupUi();
    void setupToolbar();
    void setupConnections();
    void updateStatusBar();

    Evaluator m_evaluator;
    ScriptEngine m_scriptEngine;

    LineNumberedEdit *m_inputEdit = nullptr;
    LineNumberedEdit *m_outputEdit = nullptr;

    QAction *m_actVariables = nullptr;
    QAction *m_actFunctions = nullptr;
    QAction *m_actHelp = nullptr;
    QAction *m_actAbout = nullptr;
    QAction *m_actSettings = nullptr;
    QAction *m_actReset = nullptr;
    QAction *m_actClear = nullptr;
    QAction *m_actCopyResults = nullptr;
    QAction* m_actRun = nullptr;
    QAction *m_actSample = nullptr;
    QAction *m_actOpen = nullptr;
    QAction *m_actSave = nullptr;
    QAction *m_actPlot = nullptr;

    QLabel *m_statusLabel = nullptr;
    QCheckBox *m_keepOutputCheckBox = nullptr;
    QComboBox *m_precisionComboBox = nullptr;
    bool m_syncingScroll = false;
    HelpDialog *m_helpDialog = nullptr;
    PlotDialog *m_plotDialog = nullptr;
};

#endif // MAINWINDOW_H
