#include "FunctionRegistry.h"
#include "EvalExceptions.h"

#include <QCoreApplication>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

QString FunctionDefinition::callPattern(const QString &name) const {
	return QStringLiteral("%1(%2)").arg(name, parameters.join(QStringLiteral(", ")));
}

FunctionRegistry::FunctionRegistry() {
	const auto unary = [this](const QString &name, const QString &parameter,
							  const QString &description,
							  std::function<double(const std::vector<double> &)> implementation) {
		registerFunction(name, {{parameter}, description, std::move(implementation)});
	};
	const auto binary = [this](const QString &name, const QString &firstParameter,
							   const QString &secondParameter, const QString &description,
							   std::function<double(const std::vector<double> &)> implementation) {
		registerFunction(name, {{firstParameter, secondParameter}, description, std::move(implementation)});
	};

	unary("sqrt", "x", QCoreApplication::translate("FunctionRegistry", "Square root of a non-negative number."), [](const auto &a) {
		if (a[0] < 0) throw DomainException(QCoreApplication::translate("FunctionRegistry", "Domain error: sqrt of negative number").toStdString());
		return std::sqrt(a[0]);
	});
	unary("cbrt", "x", QCoreApplication::translate("FunctionRegistry", "Cube root of x"), [](const auto &a) { return std::cbrt(a[0]); });
	unary("abs", "x", QCoreApplication::translate("FunctionRegistry", "Absolute value of x"), [](const auto &a) { return std::abs(a[0]); });
	unary("sin", "x", QCoreApplication::translate("FunctionRegistry", "Sine of x (angle in radians)"), [](const auto &a) { return std::sin(a[0]); });
	unary("cos", "x", QCoreApplication::translate("FunctionRegistry", "Cosine of x (angle in radians)"), [](const auto &a) { return std::cos(a[0]); });
	unary("tan", "x", QCoreApplication::translate("FunctionRegistry", "Tangent of x (angle in radians)"), [](const auto &a) {
		if (std::abs(std::cos(a[0])) < 1e-15) throw DomainException(QCoreApplication::translate("FunctionRegistry", "Domain error: tan undefined at angle").toStdString());
		return std::tan(a[0]);
	});
	unary("asin", "x", QCoreApplication::translate("FunctionRegistry", "Inverse sine of x, for x in [-1, 1]"), [](const auto &a) {
		if (a[0] < -1.0 || a[0] > 1.0) throw DomainException(QCoreApplication::translate("FunctionRegistry", "Domain error: asin out of range [-1, 1]").toStdString());
		return std::asin(a[0]);
	});
	unary("acos", "x", QCoreApplication::translate("FunctionRegistry", "Inverse cosine of x, for x in [-1, 1]"), [](const auto &a) {
		if (a[0] < -1.0 || a[0] > 1.0) throw DomainException(QCoreApplication::translate("FunctionRegistry", "Domain error: acos out of range [-1, 1]").toStdString());
		return std::acos(a[0]);
	});
	unary("atan", "x", QCoreApplication::translate("FunctionRegistry", "Inverse tangent of x"), [](const auto &a) { return std::atan(a[0]); });
	binary("atan2", "y", "x", QCoreApplication::translate("FunctionRegistry", "Angle in radians from the positive x-axis to the point (x, y)"),
			  [](const auto &a) { return std::atan2(a[0], a[1]); });
		   unary("sinh", "x", QCoreApplication::translate("FunctionRegistry", "Hyperbolic sine of x"), [](const auto &a) { return std::sinh(a[0]); });
		   unary("cosh", "x", QCoreApplication::translate("FunctionRegistry", "Hyperbolic cosine of x"), [](const auto &a) { return std::cosh(a[0]); });
		   unary("tanh", "x", QCoreApplication::translate("FunctionRegistry", "Hyperbolic tangent of x"), [](const auto &a) { return std::tanh(a[0]); });
	unary("exp", "x", QCoreApplication::translate("FunctionRegistry", "The exponential function e^x"), [](const auto &a) { return std::exp(a[0]); });
	unary("log", "x", QCoreApplication::translate("FunctionRegistry", "Natural logarithm of a positive number"), [](const auto &a) {
		if (a[0] <= 0) throw DomainException(QCoreApplication::translate("FunctionRegistry", "Domain error: log of non-positive number").toStdString());
		return std::log(a[0]);
	});
	unary("ln", "x", QCoreApplication::translate("FunctionRegistry", "Natural logarithm of a positive number (alias for log)"), [](const auto &a) {
		if (a[0] <= 0) throw DomainException(QCoreApplication::translate("FunctionRegistry", "Domain error: log of non-positive number").toStdString());
		return std::log(a[0]);
	});
	unary("log10", "x", QCoreApplication::translate("FunctionRegistry", "Base-10 logarithm of a positive number"), [](const auto &a) {
		if (a[0] <= 0) throw DomainException(QCoreApplication::translate("FunctionRegistry", "Domain error: log10 of non-positive number").toStdString());
		return std::log10(a[0]);
	});
	unary("log2", "x", QCoreApplication::translate("FunctionRegistry", "Base-2 logarithm of a positive number"), [](const auto &a) {
		if (a[0] <= 0) throw DomainException(QCoreApplication::translate("FunctionRegistry", "Domain error: log2 of non-positive number").toStdString());
		return std::log2(a[0]);
	});
	binary("pow", "a", "x", QCoreApplication::translate("FunctionRegistry", "Raises a to the power x"),
		   [](const auto &a) { return std::pow(a[0], a[1]); });
	unary("floor", "x", QCoreApplication::translate("FunctionRegistry", "Rounds x down to the nearest integer"), [](const auto &a) { return std::floor(a[0]); });
	unary("ceil", "x", QCoreApplication::translate("FunctionRegistry", "Rounds x up to the nearest integer"), [](const auto &a) { return std::ceil(a[0]); });
	unary("round", "x", QCoreApplication::translate("FunctionRegistry", "Rounds x to the nearest integer"), [](const auto &a) { return std::round(a[0]); });
	unary("trunc", "x", QCoreApplication::translate("FunctionRegistry", "Truncates x toward zero"), [](const auto &a) { return std::trunc(a[0]); });
	binary("min", "a", "b", QCoreApplication::translate("FunctionRegistry", "Returns the smaller of a and b"),
		   [](const auto &a) { return std::min(a[0], a[1]); });
	binary("max", "a", "b", QCoreApplication::translate("FunctionRegistry", "Returns the larger of a and b"),
		   [](const auto &a) { return std::max(a[0], a[1]); });
	binary("hypot", "x", "y", QCoreApplication::translate("FunctionRegistry", "Returns the length of the hypotenuse for legs x and y"),
		   [](const auto &a) { return std::hypot(a[0], a[1]); });
}

const QMap<QString, FunctionDefinition> &FunctionRegistry::functions() const {
	return m_functions;
}

bool FunctionRegistry::hasFunction(const QString &name) const {
	return m_functions.contains(name);
}

double FunctionRegistry::call(const QString &name, const std::vector<double> &args) const {
	const auto it = m_functions.constFind(name);
	if (it == m_functions.constEnd()) {
		throw UndefinedNameException(QCoreApplication::translate(
			"FunctionRegistry", "Unknown function '%1'").arg(name).toStdString());
	}
	if (args.size() != static_cast<std::size_t>(it.value().parameters.size())) {
		throw SyntaxException(QCoreApplication::translate(
			"FunctionRegistry", "Function '%1' expects %2 argument(s), got %3")
			.arg(name)
			.arg(it.value().parameters.size())
			.arg(args.size()).toStdString());
	}

	const double result = it.value().implementation(args);
	if (!std::isfinite(result)) {
		throw ArithmeticException(QCoreApplication::translate(
			"FunctionRegistry", "Arithmetic overflow or invalid numeric result").toStdString());
	}
	return result;
}

void FunctionRegistry::registerFunction(const QString &name, FunctionDefinition definition) {
	if (name.isEmpty() || definition.description.trimmed().isEmpty() || !definition.implementation) {
		throw std::invalid_argument("A function requires a name, description, and implementation");
	}
	for (int i = 0; i < definition.parameters.size(); ++i) {
		if (definition.parameters[i].trimmed().isEmpty() || definition.parameters.count(definition.parameters[i]) != 1) {
			throw std::invalid_argument("Function parameter names must be non-empty and unique");
		}
	}
	if (m_functions.contains(name)) {
		throw std::invalid_argument("Function name is already registered: " + name.toStdString());
	}
	m_functions.insert(name, std::move(definition));
}
