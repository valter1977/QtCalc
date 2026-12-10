#include "FunctionRegistry.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

bool FunctionRegistry::isBuiltIn(const std::string &name) {
	static const std::vector<std::string> functions = {
		"sqrt", "cbrt", "abs", "fabs", "sin", "cos", "tan", "asin", "acos", "atan", "atan2",
		"sinh", "cosh", "tanh", "exp", "log", "ln", "log10", "log2", "pow", "floor",
		"ceil", "round", "trunc", "min", "max", "hypot", "rad", "deg"
	};
	return std::find(functions.begin(), functions.end(), name) != functions.end();
}

double FunctionRegistry::call(const std::string &name, const std::vector<double> &args) {
	const double result = callUnchecked(name, args);
	if (!std::isfinite(result)) {
		throw std::runtime_error("Arithmetic overflow or invalid numeric result");
	}
	return result;
}

double FunctionRegistry::callUnchecked(const std::string &name, const std::vector<double> &args) {
	auto checkArgs = [&](std::size_t expected) {
		if (args.size() != expected) {
			throw std::runtime_error("Function '" + name + "' expects " +
									 std::to_string(expected) + " argument(s), got " +
									 std::to_string(args.size()));
		}
	};

	if (name == "sqrt") { checkArgs(1); if (args[0] < 0) throw std::runtime_error("Domain error: sqrt of negative number"); return std::sqrt(args[0]); }
	if (name == "cbrt") { checkArgs(1); return std::cbrt(args[0]); }
	if (name == "abs" || name == "fabs") { checkArgs(1); return std::abs(args[0]); }
	if (name == "sin") { checkArgs(1); return std::sin(args[0]); }
	if (name == "cos") { checkArgs(1); return std::cos(args[0]); }
	if (name == "tan") { checkArgs(1); if (std::abs(std::cos(args[0])) < 1e-15) throw std::runtime_error("Domain error: tan undefined at angle"); return std::tan(args[0]); }
	if (name == "asin") { checkArgs(1); if (args[0] < -1.0 || args[0] > 1.0) throw std::runtime_error("Domain error: asin out of range [-1, 1]"); return std::asin(args[0]); }
	if (name == "acos") { checkArgs(1); if (args[0] < -1.0 || args[0] > 1.0) throw std::runtime_error("Domain error: acos out of range [-1, 1]"); return std::acos(args[0]); }
	if (name == "atan") { checkArgs(1); return std::atan(args[0]); }
	if (name == "atan2") { checkArgs(2); return std::atan2(args[0], args[1]); }
	if (name == "sinh") { checkArgs(1); return std::sinh(args[0]); }
	if (name == "cosh") { checkArgs(1); return std::cosh(args[0]); }
	if (name == "tanh") { checkArgs(1); return std::tanh(args[0]); }
	if (name == "exp") { checkArgs(1); return std::exp(args[0]); }
	if (name == "log" || name == "ln") { checkArgs(1); if (args[0] <= 0) throw std::runtime_error("Domain error: log of non-positive number"); return std::log(args[0]); }
	if (name == "log10") { checkArgs(1); if (args[0] <= 0) throw std::runtime_error("Domain error: log10 of non-positive number"); return std::log10(args[0]); }
	if (name == "log2") { checkArgs(1); if (args[0] <= 0) throw std::runtime_error("Domain error: log2 of non-positive number"); return std::log2(args[0]); }
	if (name == "pow") { checkArgs(2); return std::pow(args[0], args[1]); }
	if (name == "floor") { checkArgs(1); return std::floor(args[0]); }
	if (name == "ceil") { checkArgs(1); return std::ceil(args[0]); }
	if (name == "round") { checkArgs(1); return std::round(args[0]); }
	if (name == "trunc") { checkArgs(1); return std::trunc(args[0]); }
	if (name == "min") { checkArgs(2); return std::min(args[0], args[1]); }
	if (name == "max") { checkArgs(2); return std::max(args[0], args[1]); }
	if (name == "hypot") { checkArgs(2); return std::hypot(args[0], args[1]); }
	if (name == "rad") { checkArgs(1); return args[0] * 3.14159265358979323846 / 180.0; }
	if (name == "deg") { checkArgs(1); return args[0] * 180.0 / 3.14159265358979323846; }

	throw std::runtime_error("Unknown function '" + name + "'");
}
