#ifndef FUNCTION_REGISTRY_H
#define FUNCTION_REGISTRY_H

#include <string>
#include <vector>

class FunctionRegistry {
public:
	static bool isBuiltIn(const std::string &name);
	static double call(const std::string &name, const std::vector<double> &args);

private:
	static double callUnchecked(const std::string &name, const std::vector<double> &args);
};

#endif
