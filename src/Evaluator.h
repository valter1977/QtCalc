#ifndef EVALUATOR_H
#define EVALUATOR_H

#include "VariableStore.h"

#include <QString>
#include <QMap>
#include <cstddef>

class Expression;

enum class EvalKind {
    Comment,
    Value,
    Assignment,
    Plot,
    Error
};

enum class EvalErrorCategory {
    Syntax,
    UndefinedName,
    Domain,
    Arithmetic,
    Unknown
};

struct EvalResult {
    bool success = true;
    EvalKind kind = EvalKind::Value;
    double value = 0.0;
    QString errorMessage;
    QString varName;
    QString expressionText;
    QString secondExpressionText;
    QString variableName;
    double plotMinimum = 0.0;
    double plotMaximum = 0.0;
    bool isParametricPlot = false;
    bool isAssignment = false;
    EvalErrorCategory errorCategory = EvalErrorCategory::Unknown;
    std::size_t sourcePosition = 0;
};

class Evaluator {
public:
    Evaluator();

    EvalResult evaluateLine(const QString &line);
    double evaluateExpressionText(const QString &text);
    double evaluateExpression(const Expression &expression) const;

    void clearVariables();
    void removeVariable(const QString &name);

    const QMap<QString, VariableInfo> &variables() const;
    const QMap<QString, VariableInfo> &constants() const;

    void setVariable(const QString &name, double value, const QString &description = QString());
    bool hasVariable(const QString &name) const;
    bool hasConstant(const QString &name) const;

private:
    VariableStore m_store;
};

#endif // EVALUATOR_H
