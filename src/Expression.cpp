#include "Expression.h"
#include "Evaluator.h"

#include <QCoreApplication>
#include <QString>

namespace {
NumericValue requireFinite(NumericValue value) {
	if (!isFinite(value)) {
		throw ArithmeticException(QCoreApplication::translate(
			"Expression", "Arithmetic overflow or invalid numeric result").toStdString());
	}
	return value;
}
}

NumericValue BinaryExpression::evaluate(const Evaluator &evaluator) const {
	const NumericValue left = m_left->evaluate(evaluator);
	const NumericValue right = m_right->evaluate(evaluator);
	if (m_op == BinaryOperator::Modulo) {
		if (!isReal(right)) {
			throw DomainException(QCoreApplication::translate(
				"Expression", "Modulo divisor must be real").toStdString());
		}
		const double divisor = std::get<double>(right);
		if (divisor == 0.0) throw ArithmeticException(QCoreApplication::translate(
			"Expression", "Modulo by zero").toStdString());
		if (isReal(left)) return requireFinite(std::fmod(std::get<double>(left), divisor));
		const std::complex<double> z = std::get<std::complex<double>>(left);
		return requireFinite(std::complex<double>(std::fmod(z.real(), divisor), std::fmod(z.imag(), divisor)));
	}

	if (m_op == BinaryOperator::Power) {
		if (isReal(left) && isReal(right)) {
			const double result = std::pow(std::get<double>(left), std::get<double>(right));
			if (std::isfinite(result)) return result;
		}
		return requireFinite(std::pow(toComplex(left), toComplex(right)));
	}

	if (isReal(left) && isReal(right)) {
		const double realLeft = std::get<double>(left);
		const double realRight = std::get<double>(right);
		if (m_op == BinaryOperator::Add) return requireFinite(realLeft + realRight);
		if (m_op == BinaryOperator::Subtract) return requireFinite(realLeft - realRight);
		if (m_op == BinaryOperator::Multiply) return requireFinite(realLeft * realRight);
		if (realRight == 0.0) throw ArithmeticException(QCoreApplication::translate(
			"Expression", "Division by zero").toStdString());
		return requireFinite(realLeft / realRight);
	}

	const std::complex<double> complexLeft = toComplex(left);
	const std::complex<double> complexRight = toComplex(right);
	if (m_op == BinaryOperator::Add) return requireFinite(complexLeft + complexRight);
	if (m_op == BinaryOperator::Subtract) return requireFinite(complexLeft - complexRight);
	if (m_op == BinaryOperator::Multiply) return requireFinite(complexLeft * complexRight);
	if (complexRight == std::complex<double>(0.0, 0.0)) throw ArithmeticException(QCoreApplication::translate(
		"Expression", "Division by zero").toStdString());
	return requireFinite(complexLeft / complexRight);
}

NumericValue VariableExpression::evaluate(const Evaluator &evaluator) const {
	const QString name = QString::fromStdString(m_name);
	if (evaluator.hasVariable(name)) {
		return evaluator.variables().value(name).numericValue;
	}
	if (evaluator.hasConstant(name)) {
		return evaluator.constants().value(name).numericValue;
	}
	throw UndefinedNameException(QCoreApplication::translate(
		"Expression", "Undefined variable or constant '%1'").arg(name).toStdString());
}

NumericValue FunctionExpression::evaluate(const Evaluator &evaluator) const {
	std::vector<NumericValue> values;
	values.reserve(m_arguments.size());
	for (const ExpressionPtr &argument : m_arguments) {
		values.push_back(argument->evaluate(evaluator));
	}
	return evaluator.callFunction(QString::fromStdString(m_name), values);
}
