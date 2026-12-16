#ifndef VARIABLE_STORE_H
#define VARIABLE_STORE_H

#include "NumericValue.h"

#include <QMap>
#include <QString>

#include <utility>

struct VariableInfo {
	double value = 0.0;
	QString description;
	NumericValue numericValue = 0.0;

	VariableInfo() = default;
	VariableInfo(NumericValue numericValue, QString description = QString())
		: value(realPart(numericValue)), description(std::move(description)), numericValue(std::move(numericValue)) {}
};

class VariableStore {
public:
	VariableStore();

	const QMap<QString, VariableInfo> &variables() const;
	const QMap<QString, VariableInfo> &constants() const;

	void setVariable(const QString &name, double value, const QString &description = QString());
	void setVariable(const QString &name, NumericValue value, const QString &description = QString());
	void removeVariable(const QString &name);
	void clearVariables();
	bool hasVariable(const QString &name) const;
	bool hasConstant(const QString &name) const;
	double variableValue(const QString &name) const;
	double constantValue(const QString &name) const;

private:
	QMap<QString, VariableInfo> m_constants;
	QMap<QString, VariableInfo> m_variables;

	void initConstants();
};

#endif
