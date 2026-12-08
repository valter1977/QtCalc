#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "Evaluator.h"

class LineNumberedEdit;
class QAction;
class QLabel;
class QCheckBox;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void evaluateExpressions();
    void showVariablesDialog();
    void showHelpDialog();
    void clearAll();
    void copyResults();
    void loadSampleNotebook();

private:
    void setupUi();
    void setupToolbar();
    void setupConnections();
    void updateStatusBar();

    Evaluator m_evaluator;

    LineNumberedEdit *m_inputEdit = nullptr;
    LineNumberedEdit *m_outputEdit = nullptr;

    QAction *m_actVariables = nullptr;
    QAction *m_actFunctions = nullptr;
    QAction *m_actClear = nullptr;
    QAction *m_actCopyResults = nullptr;
    QAction *m_actSample = nullptr;

    QLabel *m_statusLabel = nullptr;
    QCheckBox *m_keepOutputCheckBox = nullptr;
    bool m_syncingScroll = false;
};

#endif // MAINWINDOW_H
