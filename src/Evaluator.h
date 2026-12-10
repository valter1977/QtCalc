#ifndef EVALUATOR_H
#define EVALUATOR_H

#include "VariableStore.h"

#include <QString>
#include <QMap>

struct EvalResult {
    bool success = true;
    double value = 0.0;
    QString errorMessage;
    QString varName;
    bool isAssignment = false;
};

class Evaluator {
public:
    Evaluator();

    EvalResult evaluateLine(const QString &line);

    void clearVariables();

    const QMap<QString, VariableInfo> &variables() const;
    const QMap<QString, VariableInfo> &constants() const;

    void setVariable(const QString &name, double value, const QString &description = QString());
    bool hasVariable(const QString &name) const;
    bool hasConstant(const QString &name) const;

private:
    VariableStore m_store;
};

#endif // EVALUATOR_H
