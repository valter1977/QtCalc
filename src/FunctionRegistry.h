#ifndef FUNCTION_REGISTRY_H
#define FUNCTION_REGISTRY_H

#include <QMap>
#include <QString>
#include <QStringList>

#include <functional>
#include <vector>

struct FunctionDefinition {
	QStringList parameters;
	QString description;
	std::function<double(const std::vector<double> &)> implementation;

	QString callPattern(const QString &name) const;
};

class FunctionRegistry {
public:
	FunctionRegistry();

	const QMap<QString, FunctionDefinition> &functions() const;
	bool hasFunction(const QString &name) const;
	double call(const QString &name, const std::vector<double> &args) const;
	void registerFunction(const QString &name, FunctionDefinition definition);

private:
	QMap<QString, FunctionDefinition> m_functions;
};

#endif
