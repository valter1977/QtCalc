#ifndef EVALUATOR_H
#define EVALUATOR_H

#include "FunctionRegistry.h"
#include "NumericValue.h"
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
    Clear,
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
    NumericValue numericValue = 0.0;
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
    NumericValue evaluateExpressionText(const QString &text);
    NumericValue evaluateExpression(const Expression &expression) const;

    void clearVariables();
    void removeVariable(const QString &name);

    const QMap<QString, VariableInfo> &variables() const;
    const QMap<QString, VariableInfo> &constants() const;
    const QMap<QString, FunctionDefinition> &functions() const;

    void setVariable(const QString &name, double value, const QString &description = QString());
    void setVariable(const QString &name, NumericValue value, const QString &description = QString());
    void registerFunction(const QString &name, FunctionDefinition definition);
    bool hasVariable(const QString &name) const;
    bool hasConstant(const QString &name) const;
    bool hasFunction(const QString &name) const;
    NumericValue callFunction(const QString &name, const std::vector<NumericValue> &arguments) const;
    double callFunction(const QString &name, const std::vector<double> &arguments) const;

private:
    VariableStore m_store;
    FunctionRegistry m_functionRegistry;
};

#endif // EVALUATOR_H
