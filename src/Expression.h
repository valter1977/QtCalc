#ifndef EXPRESSION_H
#define EXPRESSION_H

#include "EvalExceptions.h"
#include "NumericValue.h"
#include "VariableStore.h"

#include <cmath>
#include <memory>
#include <string>
#include <vector>

class Evaluator;

class Expression {
public:
	virtual ~Expression() = default;
	virtual NumericValue evaluate(const Evaluator &evaluator) const = 0;
};

using ExpressionPtr = std::unique_ptr<Expression>;

class NumberExpression : public Expression {
public:
	explicit NumberExpression(NumericValue value) : m_value(std::move(value)) {}
	NumericValue evaluate(const Evaluator &) const override { return m_value; }

private:
	NumericValue m_value;
};

enum class UnaryOperator { Plus, Minus };

class UnaryExpression : public Expression {
public:
	UnaryExpression(UnaryOperator op, ExpressionPtr operand)
		: m_op(op), m_operand(std::move(operand)) {}

	NumericValue evaluate(const Evaluator &evaluator) const override {
		const NumericValue value = m_operand->evaluate(evaluator);
		const NumericValue result = isReal(value)
			? NumericValue(m_op == UnaryOperator::Plus ? std::get<double>(value) : -std::get<double>(value))
			: NumericValue(m_op == UnaryOperator::Plus
				? std::get<std::complex<double>>(value) : -std::get<std::complex<double>>(value));
		if (!isFinite(result)) {
			throw ArithmeticException("Arithmetic overflow or invalid numeric result");
		}
		return result;
	}

private:
	UnaryOperator m_op;
	ExpressionPtr m_operand;
};

enum class BinaryOperator { Add, Subtract, Multiply, Divide, Modulo, Power };

class BinaryExpression : public Expression {
public:
	BinaryExpression(BinaryOperator op, ExpressionPtr left, ExpressionPtr right)
		: m_op(op), m_left(std::move(left)), m_right(std::move(right)) {}

	NumericValue evaluate(const Evaluator &evaluator) const override;

private:
	BinaryOperator m_op;
	ExpressionPtr m_left;
	ExpressionPtr m_right;
};

class VariableExpression : public Expression {
public:
	explicit VariableExpression(std::string name) : m_name(std::move(name)) {}
	NumericValue evaluate(const Evaluator &evaluator) const override;

private:
	std::string m_name;
};

class FunctionExpression : public Expression {
public:
	FunctionExpression(std::string name, std::vector<ExpressionPtr> arguments)
		: m_name(std::move(name)), m_arguments(std::move(arguments)) {}

	NumericValue evaluate(const Evaluator &evaluator) const override;

private:
	std::string m_name;
	std::vector<ExpressionPtr> m_arguments;
};

#endif
