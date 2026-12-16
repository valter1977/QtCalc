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
	const auto makeRealAdapter = [](const std::function<NumericValue(const std::vector<NumericValue> &)> &implementation) {
		return [implementation](const std::vector<double> &arguments) {
			std::vector<NumericValue> numericArguments(arguments.begin(), arguments.end());
			const NumericValue result = implementation(numericArguments);
			if (!isReal(result)) {
				throw DomainException(QCoreApplication::translate(
					"FunctionRegistry", "Function result is complex").toStdString());
			}
			return std::get<double>(result);
		};
	};
	const auto unary = [this, &makeRealAdapter](const QString &name, const QString &parameter,
										 const QString &description,
										 std::function<NumericValue(const std::vector<NumericValue> &)> implementation) {
		FunctionDefinition definition{{parameter}, description, makeRealAdapter(implementation)};
		definition.numericImplementation = std::move(implementation);
		registerFunction(name, std::move(definition));
	};
	const auto binary = [this, &makeRealAdapter](const QString &name, const QString &firstParameter,
										  const QString &secondParameter, const QString &description,
										  std::function<NumericValue(const std::vector<NumericValue> &)> implementation) {
		FunctionDefinition definition{{firstParameter, secondParameter}, description, makeRealAdapter(implementation)};
		definition.numericImplementation = std::move(implementation);
		registerFunction(name, std::move(definition));
	};
	const auto realArgument = [](const NumericValue &value, const QString &name) {
		if (!isReal(value)) {
			throw DomainException(QCoreApplication::translate(
				"FunctionRegistry", "Function '%1' does not accept complex arguments").arg(name).toStdString());
		}
		return std::get<double>(value);
	};
	const auto componentwise = [](const NumericValue &value, double (*function)(double)) -> NumericValue {
		if (isReal(value)) return function(std::get<double>(value));
		const std::complex<double> z = std::get<std::complex<double>>(value);
		return std::complex<double>(function(z.real()), function(z.imag()));
	};
	const auto logarithm = [](const NumericValue &value, const QString &name, double (*realFunction)(double)) -> NumericValue {
		if (isReal(value)) {
			const double real = std::get<double>(value);
			if (real > 0.0) return realFunction(real);
			if (real == 0.0) {
				throw DomainException(QCoreApplication::translate(
					"FunctionRegistry", "Domain error: %1 of zero").arg(name).toStdString());
			}
		}
		return std::log(toComplex(value));
	};

	unary("sqrt", "x", QCoreApplication::translate("FunctionRegistry", "Square root of x"), [](const auto &a) -> NumericValue {
		if (isReal(a[0])) {
			const double x = std::get<double>(a[0]);
			if (x >= 0.0) return std::sqrt(x);
		}
		return std::sqrt(toComplex(a[0]));
	});
	unary("cbrt", "x", QCoreApplication::translate("FunctionRegistry", "Cube root of x"), [](const auto &a) -> NumericValue {
		if (isReal(a[0])) return std::cbrt(std::get<double>(a[0]));
		return std::pow(toComplex(a[0]), std::complex<double>(1.0 / 3.0, 0.0));
	});
	unary("abs", "x", QCoreApplication::translate("FunctionRegistry", "Absolute value of x"), [](const auto &a) -> NumericValue { return std::abs(toComplex(a[0])); });
	unary("Re", "z", QCoreApplication::translate("FunctionRegistry", "Real part of z"), [](const auto &a) -> NumericValue { return realPart(a[0]); });
	unary("Im", "z", QCoreApplication::translate("FunctionRegistry", "Imaginary part of z"), [](const auto &a) -> NumericValue { return imaginaryPart(a[0]); });
	unary("sin", "x", QCoreApplication::translate("FunctionRegistry", "Sine of x (angle in radians)"), [](const auto &a) -> NumericValue {
		return isReal(a[0]) ? NumericValue(std::sin(std::get<double>(a[0]))) : NumericValue(std::sin(toComplex(a[0])));
	});
	unary("cos", "x", QCoreApplication::translate("FunctionRegistry", "Cosine of x (angle in radians)"), [](const auto &a) -> NumericValue {
		return isReal(a[0]) ? NumericValue(std::cos(std::get<double>(a[0]))) : NumericValue(std::cos(toComplex(a[0])));
	});
	unary("tan", "x", QCoreApplication::translate("FunctionRegistry", "Tangent of x (angle in radians)"), [](const auto &a) -> NumericValue {
		if (isReal(a[0])) {
			const double x = std::get<double>(a[0]);
			if (std::abs(std::cos(x)) < 1e-15) throw DomainException(QCoreApplication::translate(
				"FunctionRegistry", "Domain error: tan undefined at angle").toStdString());
			return std::tan(x);
		}
		return std::tan(toComplex(a[0]));
	});
	unary("asin", "x", QCoreApplication::translate("FunctionRegistry", "Inverse sine of x"), [](const auto &a) -> NumericValue {
		if (isReal(a[0])) {
			const double x = std::get<double>(a[0]);
			if (x >= -1.0 && x <= 1.0) return std::asin(x);
		}
		return std::asin(toComplex(a[0]));
	});
	unary("acos", "x", QCoreApplication::translate("FunctionRegistry", "Inverse cosine of x"), [](const auto &a) -> NumericValue {
		if (isReal(a[0])) {
			const double x = std::get<double>(a[0]);
			if (x >= -1.0 && x <= 1.0) return std::acos(x);
		}
		return std::acos(toComplex(a[0]));
	});
	unary("atan", "x", QCoreApplication::translate("FunctionRegistry", "Inverse tangent of x"), [](const auto &a) -> NumericValue {
		return isReal(a[0]) ? NumericValue(std::atan(std::get<double>(a[0]))) : NumericValue(std::atan(toComplex(a[0])));
	});
	binary("atan2", "y", "x", QCoreApplication::translate("FunctionRegistry", "Angle in radians from the positive x-axis to the point (x, y)"),
		[realArgument](const auto &a) -> NumericValue { return std::atan2(realArgument(a[0], "atan2"), realArgument(a[1], "atan2")); });
	unary("sinh", "x", QCoreApplication::translate("FunctionRegistry", "Hyperbolic sine of x"), [](const auto &a) -> NumericValue {
		return isReal(a[0]) ? NumericValue(std::sinh(std::get<double>(a[0]))) : NumericValue(std::sinh(toComplex(a[0])));
	});
	unary("cosh", "x", QCoreApplication::translate("FunctionRegistry", "Hyperbolic cosine of x"), [](const auto &a) -> NumericValue {
		return isReal(a[0]) ? NumericValue(std::cosh(std::get<double>(a[0]))) : NumericValue(std::cosh(toComplex(a[0])));
	});
	unary("tanh", "x", QCoreApplication::translate("FunctionRegistry", "Hyperbolic tangent of x"), [](const auto &a) -> NumericValue {
		return isReal(a[0]) ? NumericValue(std::tanh(std::get<double>(a[0]))) : NumericValue(std::tanh(toComplex(a[0])));
	});
	unary("exp", "x", QCoreApplication::translate("FunctionRegistry", "The exponential function e^x"), [](const auto &a) -> NumericValue {
		return isReal(a[0]) ? NumericValue(std::exp(std::get<double>(a[0]))) : NumericValue(std::exp(toComplex(a[0])));
	});
	unary("log", "x", QCoreApplication::translate("FunctionRegistry", "Natural logarithm"), [logarithm](const auto &a) -> NumericValue { return logarithm(a[0], "log", std::log); });
	unary("ln", "x", QCoreApplication::translate("FunctionRegistry", "Natural logarithm (alias for log)"), [logarithm](const auto &a) -> NumericValue { return logarithm(a[0], "ln", std::log); });
	unary("log10", "x", QCoreApplication::translate("FunctionRegistry", "Base-10 logarithm"), [](const auto &a) -> NumericValue {
		if (isReal(a[0]) && std::get<double>(a[0]) > 0.0) return std::log10(std::get<double>(a[0]));
		if (isReal(a[0]) && std::get<double>(a[0]) == 0.0) throw DomainException(QCoreApplication::translate(
			"FunctionRegistry", "Domain error: log10 of zero").toStdString());
		return std::log(toComplex(a[0])) / std::log(10.0);
	});
	unary("log2", "x", QCoreApplication::translate("FunctionRegistry", "Base-2 logarithm"), [](const auto &a) -> NumericValue {
		if (isReal(a[0]) && std::get<double>(a[0]) > 0.0) return std::log2(std::get<double>(a[0]));
		if (isReal(a[0]) && std::get<double>(a[0]) == 0.0) throw DomainException(QCoreApplication::translate(
			"FunctionRegistry", "Domain error: log2 of zero").toStdString());
		return std::log(toComplex(a[0])) / std::log(2.0);
	});
	binary("pow", "a", "x", QCoreApplication::translate("FunctionRegistry", "Raises a to the power x"), [](const auto &a) -> NumericValue {
		if (isReal(a[0]) && isReal(a[1])) {
			const double result = std::pow(std::get<double>(a[0]), std::get<double>(a[1]));
			if (std::isfinite(result)) return result;
		}
		return std::pow(toComplex(a[0]), toComplex(a[1]));
	});
	unary("floor", "x", QCoreApplication::translate("FunctionRegistry", "Rounds x down to the nearest integer"), [componentwise](const auto &a) { return componentwise(a[0], std::floor); });
	unary("ceil", "x", QCoreApplication::translate("FunctionRegistry", "Rounds x up to the nearest integer"), [componentwise](const auto &a) { return componentwise(a[0], std::ceil); });
	unary("round", "x", QCoreApplication::translate("FunctionRegistry", "Rounds x to the nearest integer"), [componentwise](const auto &a) { return componentwise(a[0], std::round); });
	unary("trunc", "x", QCoreApplication::translate("FunctionRegistry", "Truncates x toward zero"), [componentwise](const auto &a) { return componentwise(a[0], std::trunc); });
	binary("min", "a", "b", QCoreApplication::translate("FunctionRegistry", "Returns the smaller of a and b"), [realArgument](const auto &a) -> NumericValue { return std::min(realArgument(a[0], "min"), realArgument(a[1], "min")); });
	binary("max", "a", "b", QCoreApplication::translate("FunctionRegistry", "Returns the larger of a and b"), [realArgument](const auto &a) -> NumericValue { return std::max(realArgument(a[0], "max"), realArgument(a[1], "max")); });
	binary("hypot", "x", "y", QCoreApplication::translate("FunctionRegistry", "Returns the length of the hypotenuse for legs x and y"), [realArgument](const auto &a) -> NumericValue { return std::hypot(realArgument(a[0], "hypot"), realArgument(a[1], "hypot")); });
}

const QMap<QString, FunctionDefinition> &FunctionRegistry::functions() const {
	return m_functions;
}

bool FunctionRegistry::hasFunction(const QString &name) const {
	return m_functions.contains(name);
}

NumericValue FunctionRegistry::call(const QString &name, const std::vector<NumericValue> &args) const {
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

	NumericValue result;
	if (it.value().numericImplementation) {
		result = it.value().numericImplementation(args);
	} else {
		std::vector<double> realArguments;
		realArguments.reserve(args.size());
		for (const NumericValue &argument : args) {
			if (!isReal(argument)) {
				throw DomainException(QCoreApplication::translate(
					"FunctionRegistry", "Function '%1' does not accept complex arguments").arg(name).toStdString());
			}
			realArguments.push_back(std::get<double>(argument));
		}
		result = it.value().implementation(realArguments);
	}
	if (!isFinite(result)) {
		throw ArithmeticException(QCoreApplication::translate(
			"FunctionRegistry", "Arithmetic overflow or invalid numeric result").toStdString());
	}
	return result;
}

double FunctionRegistry::call(const QString &name, const std::vector<double> &args) const {
	std::vector<NumericValue> numericArguments(args.begin(), args.end());
	const NumericValue result = call(name, numericArguments);
	if (!isReal(result)) {
		throw DomainException(QCoreApplication::translate(
			"FunctionRegistry", "Function result is complex").toStdString());
	}
	return std::get<double>(result);
}

void FunctionRegistry::registerFunction(const QString &name, FunctionDefinition definition) {
	if (name.isEmpty() || definition.description.trimmed().isEmpty() ||
		(!definition.implementation && !definition.numericImplementation)) {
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
