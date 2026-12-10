#ifndef EVALUATOR_H
#define EVALUATOR_H

#include "VariableStore.h"

#include <QString>
#include <QMap>

enum class EvalKind {
    Comment,
    Value,
    Assignment,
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
    bool isAssignment = false;
    EvalErrorCategory errorCategory = EvalErrorCategory::Unknown;
    std::size_t sourcePosition = 0;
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
