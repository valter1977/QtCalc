#ifndef EVAL_EXCEPTIONS_H
#define EVAL_EXCEPTIONS_H

#include "Evaluator.h"

#include <cstddef>
#include <stdexcept>
#include <string>

class EvalException : public std::runtime_error {
public:
	EvalException(EvalErrorCategory category, const std::string &message, std::size_t position = 0)
		: std::runtime_error(message), m_category(category), m_position(position) {}

	EvalErrorCategory category() const noexcept { return m_category; }
	std::size_t position() const noexcept { return m_position; }

private:
	EvalErrorCategory m_category;
	std::size_t m_position;
};

class SyntaxException : public EvalException {
public:
	SyntaxException(const std::string &message, std::size_t position = 0)
		: EvalException(EvalErrorCategory::Syntax, message, position) {}
};

class UndefinedNameException : public EvalException {
public:
	UndefinedNameException(const std::string &message, std::size_t position = 0)
		: EvalException(EvalErrorCategory::UndefinedName, message, position) {}
};

class DomainException : public EvalException {
public:
	DomainException(const std::string &message, std::size_t position = 0)
		: EvalException(EvalErrorCategory::Domain, message, position) {}
};

class ArithmeticException : public EvalException {
public:
	ArithmeticException(const std::string &message, std::size_t position = 0)
		: EvalException(EvalErrorCategory::Arithmetic, message, position) {}
};

#endif
