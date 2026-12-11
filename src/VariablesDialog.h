#ifndef VARIABLESDIALOG_H
#define VARIABLESDIALOG_H

#include <QDialog>
#include <QMap>
#include <QString>
#include "Evaluator.h"

class QTableWidget;
class QPushButton;
class VariablesDialog : public QDialog {
    Q_OBJECT

public:
    explicit VariablesDialog(const QMap<QString, VariableInfo> &variables,
                            const QMap<QString, VariableInfo> &constants,
                            QWidget *parent = nullptr);

    QTableWidget *variablesTable() const { return m_varsTable; }
    QTableWidget *constantsTable() const { return m_constsTable; }

signals:
    void clearVariablesRequested();

private:
    void setupUi();
    void populateTables();

    QMap<QString, VariableInfo> m_variables;
    QMap<QString, VariableInfo> m_constants;

    QTableWidget *m_varsTable = nullptr;
    QTableWidget *m_constsTable = nullptr;
    QPushButton *m_clearBtn = nullptr;
    QPushButton *m_closeBtn = nullptr;
};

#endif // VARIABLESDIALOG_H
