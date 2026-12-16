#ifndef NUMERIC_VALUE_H
#define NUMERIC_VALUE_H

#include <QString>

#include <cmath>
#include <complex>
#include <variant>

using NumericValue = std::variant<double, std::complex<double>>;

inline bool isReal(const NumericValue &value) {
    return std::holds_alternative<double>(value);
}

inline std::complex<double> toComplex(const NumericValue &value) {
    if (const auto *real = std::get_if<double>(&value)) {
        return {*real, 0.0};
    }
    return std::get<std::complex<double>>(value);
}

inline double realPart(const NumericValue &value) {
    return isReal(value) ? std::get<double>(value) : std::get<std::complex<double>>(value).real();
}

inline double imaginaryPart(const NumericValue &value) {
    return isReal(value) ? 0.0 : std::get<std::complex<double>>(value).imag();
}

inline bool isFinite(const NumericValue &value) {
    if (isReal(value)) {
        return std::isfinite(std::get<double>(value));
    }
    const std::complex<double> complexValue = std::get<std::complex<double>>(value);
    return std::isfinite(complexValue.real()) && std::isfinite(complexValue.imag());
}

inline NumericValue fromComplex(std::complex<double> value, bool keepComplex = true) {
    if (!keepComplex && value.imag() == 0.0) {
        return value.real();
    }
    return value;
}

inline QString formatNumericValue(const NumericValue &value, int precision) {
    const double real = realPart(value);
    const double imaginary = imaginaryPart(value);
    if (imaginary == 0.0) {
        return QString::number(real, 'g', precision);
    }

    const QString imaginaryMagnitude = QString::number(std::abs(imaginary), 'g', precision);
    if (real == 0.0) {
        return QString(imaginary < 0.0 ? QStringLiteral("-") : QString()) + imaginaryMagnitude + QLatin1Char('j');
    }
    return QString::number(real, 'g', precision)
        + (imaginary < 0.0 ? QStringLiteral("-") : QStringLiteral("+"))
        + imaginaryMagnitude + QLatin1Char('j');
}

#endif
