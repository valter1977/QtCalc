#include "Expression.h"
#include "Evaluator.h"

#include <QCoreApplication>
#include <QString>

namespace {
double requireFinite(double value) {
	if (!std::isfinite(value)) {
		throw ArithmeticException(QCoreApplication::translate(
			"Expression", "Arithmetic overflow or invalid numeric result").toStdString());
	}
	return value;
}
}

double BinaryExpression::evaluate(const Evaluator &evaluator) const {
	const double left = m_left->evaluate(evaluator);
	const double right = m_right->evaluate(evaluator);
	double result = 0.0;

	if (m_op == BinaryOperator::Add) {
		result = left + right;
	} else if (m_op == BinaryOperator::Subtract) {
		result = left - right;
	} else if (m_op == BinaryOperator::Multiply) {
		result = left * right;
	} else if (m_op == BinaryOperator::Divide) {
		if (right == 0.0) throw ArithmeticException(QCoreApplication::translate(
			"Expression", "Division by zero").toStdString());
		result = left / right;
	} else if (m_op == BinaryOperator::Modulo) {
		if (right == 0.0) throw ArithmeticException(QCoreApplication::translate(
			"Expression", "Modulo by zero").toStdString());
		result = std::fmod(left, right);
	} else {
		result = std::pow(left, right);
	}

	return requireFinite(result);
}

double VariableExpression::evaluate(const Evaluator &evaluator) const {
	const QString name = QString::fromStdString(m_name);
	if (evaluator.hasVariable(name)) {
		return evaluator.variables().value(name).value;
	}
	if (evaluator.hasConstant(name)) {
		return evaluator.constants().value(name).value;
	}
	throw UndefinedNameException(QCoreApplication::translate(
		"Expression", "Undefined variable or constant '%1'").arg(name).toStdString());
}

double FunctionExpression::evaluate(const Evaluator &evaluator) const {
	std::vector<double> values;
	values.reserve(m_arguments.size());
	for (const ExpressionPtr &argument : m_arguments) {
		values.push_back(argument->evaluate(evaluator));
	}
	return evaluator.callFunction(QString::fromStdString(m_name), values);
}
