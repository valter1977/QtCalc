#include "FunctionRegistry.h"
#include "EvalExceptions.h"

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

	unary("sqrt", "x", "Square root of a non-negative number.", [](const auto &a) {
		if (a[0] < 0) throw DomainException("Domain error: sqrt of negative number");
		return std::sqrt(a[0]);
	});
	unary("cbrt", "x", "Cube root of x", [](const auto &a) { return std::cbrt(a[0]); });
	unary("abs", "x", "Absolute value of x", [](const auto &a) { return std::abs(a[0]); });
	unary("sin", "x", "Sine of x (angle in radians)", [](const auto &a) { return std::sin(a[0]); });
	unary("cos", "x", "Cosine of x (angle in radians)", [](const auto &a) { return std::cos(a[0]); });
	unary("tan", "x", "Tangent of x (angle in radians)", [](const auto &a) {
		if (std::abs(std::cos(a[0])) < 1e-15) throw DomainException("Domain error: tan undefined at angle");
		return std::tan(a[0]);
	});
	unary("asin", "x", "Inverse sine of x, for x in [-1, 1]", [](const auto &a) {
		if (a[0] < -1.0 || a[0] > 1.0) throw DomainException("Domain error: asin out of range [-1, 1]");
		return std::asin(a[0]);
	});
	unary("acos", "x", "Inverse cosine of x, for x in [-1, 1]", [](const auto &a) {
		if (a[0] < -1.0 || a[0] > 1.0) throw DomainException("Domain error: acos out of range [-1, 1]");
		return std::acos(a[0]);
	});
	unary("atan", "x", "Inverse tangent of x", [](const auto &a) { return std::atan(a[0]); });
	binary("atan2", "y", "x", "Angle in radians from the positive x-axis to the point (x, y)",
		   [](const auto &a) { return std::atan2(a[0], a[1]); });
	unary("sinh", "x", "Hyperbolic sine of x", [](const auto &a) { return std::sinh(a[0]); });
	unary("cosh", "x", "Hyperbolic cosine of x", [](const auto &a) { return std::cosh(a[0]); });
	unary("tanh", "x", "Hyperbolic tangent of x", [](const auto &a) { return std::tanh(a[0]); });
	unary("exp", "x", "The exponential function e^x", [](const auto &a) { return std::exp(a[0]); });
	unary("log", "x", "Natural logarithm of a positive number", [](const auto &a) {
		if (a[0] <= 0) throw DomainException("Domain error: log of non-positive number");
		return std::log(a[0]);
	});
	unary("ln", "x", "Natural logarithm of a positive number (alias for log)", [](const auto &a) {
		if (a[0] <= 0) throw DomainException("Domain error: log of non-positive number");
		return std::log(a[0]);
	});
	unary("log10", "x", "Base-10 logarithm of a positive number", [](const auto &a) {
		if (a[0] <= 0) throw DomainException("Domain error: log10 of non-positive number");
		return std::log10(a[0]);
	});
	unary("log2", "x", "Base-2 logarithm of a positive number", [](const auto &a) {
		if (a[0] <= 0) throw DomainException("Domain error: log2 of non-positive number");
		return std::log2(a[0]);
	});
	binary("pow", "a", "x", "Raises a to the power x",
		   [](const auto &a) { return std::pow(a[0], a[1]); });
	unary("floor", "x", "Rounds x down to the nearest integer", [](const auto &a) { return std::floor(a[0]); });
	unary("ceil", "x", "Rounds x up to the nearest integer", [](const auto &a) { return std::ceil(a[0]); });
	unary("round", "x", "Rounds x to the nearest integer", [](const auto &a) { return std::round(a[0]); });
	unary("trunc", "x", "Truncates x toward zero", [](const auto &a) { return std::trunc(a[0]); });
	binary("min", "a", "b", "Returns the smaller of a and b",
		   [](const auto &a) { return std::min(a[0], a[1]); });
	binary("max", "a", "b", "Returns the larger of a and b",
		   [](const auto &a) { return std::max(a[0], a[1]); });
	binary("hypot", "x", "y", "Returns the length of the hypotenuse for legs x and y",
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
		throw UndefinedNameException("Unknown function '" + name.toStdString() + "'");
	}
	if (args.size() != static_cast<std::size_t>(it.value().parameters.size())) {
		throw SyntaxException("Function '" + name.toStdString() + "' expects " +
							  std::to_string(it.value().parameters.size()) + " argument(s), got " +
							  std::to_string(args.size()));
	}

	const double result = it.value().implementation(args);
	if (!std::isfinite(result)) {
		throw ArithmeticException("Arithmetic overflow or invalid numeric result");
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
