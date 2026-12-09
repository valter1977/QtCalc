#include "Evaluator.h"
#include <cmath>
#include <cctype>
#include <stdexcept>
#include <algorithm>

Evaluator::Evaluator() {
    initConstants();
}

void Evaluator::initConstants() {
    m_constants.clear();
    // Mathematical constants
    m_constants["pi"]  = {3.14159265358979323846, "Archimedes' constant (the ratio of a circle's circumference to its diameter)"};
    m_constants["π"]  = {3.14159265358979323846, "Archimedes' constant (the ratio of a circle's circumference to its diameter)"};
    m_constants["e"]   = {2.71828182845904523536, "Euler's number (base of natural logarithms)"};
    m_constants["tau"] = {6.28318530717958647692, "Circle constant (2π)"};
    m_constants["phi"] = {1.61803398874989484820, "Golden ratio"};
    m_constants["deg"] = {3.14159265358979323846 / 180.0, "Value of a degree in radians"};

    // Fundamental physical constants
    m_constants["c"]    = {299792458.0, "Speed of light in vacuum (m/s)"};
    m_constants["h"]    = {6.62607015e-34, "Planck's constant (J·s)"};
    m_constants["ħ"]    = {1.054571817e-34, "Reduced Planck's constant (J·s)"};
    m_constants["hbar"] = {1.054571817e-34, "Reduced Planck's constant (J·s)"};
    m_constants["G"]    = {6.67430e-11, "Newtonian constant of gravitation (m³/(kg·s²))"};
    m_constants["g"]    = {9.80665, "Standard acceleration due to gravity (m/s²)"};
    m_constants["kb"]   = {1.380649e-23, "Boltzmann constant (J/K)"};
    m_constants["Na"]   = {6.02214076e23, "Avogadro constant (1/mol)"};
    m_constants["R"]    = {8.314462618, "Molar gas constant (J/(mol·K))"};
    m_constants["me"]   = {9.1093837e-31, "Electron rest mass (kg)"};
    m_constants["mp"]   = {1.67262192e-27, "Proton rest mass (kg)"};
    m_constants["eps0"] = {8.854187817e-12, "Vacuum permittivity (F/m)"};
    m_constants["mu0"]  = {1.25663706212e-6, "Vacuum permeability (N/A²)"};
}

void Evaluator::clearVariables() {
    m_variables.clear();
}

void Evaluator::setVariable(const QString &name, double value, const QString &description) {
    m_variables[name] = {value, description};
}

bool Evaluator::hasVariable(const QString &name) const {
    return m_variables.contains(name);
}

EvalResult Evaluator::evaluateLine(const QString &line) {
    QString code = line;
    QString comment;

    int hashIdx = line.indexOf('#');
    int slashIdx = line.indexOf("//");

    int commentIdx = -1;
    if (hashIdx != -1 && slashIdx != -1) {
        commentIdx = std::min(hashIdx, slashIdx);
    } else if (hashIdx != -1) {
        commentIdx = hashIdx;
    } else if (slashIdx != -1) {
        commentIdx = slashIdx;
    }

    if (commentIdx != -1) {
        code = line.left(commentIdx);
        QString rawComment = line.mid(commentIdx);
        if (rawComment.startsWith("//")) {
            comment = rawComment.mid(2).trimmed();
        } else if (rawComment.startsWith('#')) {
            comment = rawComment.mid(1).trimmed();
        }
    }

    QString trimmed = code.trimmed();
    if (trimmed.isEmpty() || trimmed.startsWith('#') || trimmed.startsWith("//")) {
        EvalResult res;
        res.success = true;
        res.errorMessage = "";
        return res;
    }

    try {
        Parser parser(trimmed, *this, comment);
        return parser.parseStatement();
    } catch (const std::exception &e) {
        EvalResult res;
        res.success = false;
        res.errorMessage = QString("Error: %1").arg(e.what());
        return res;
    }
}

// ---------------- Parser Implementation ----------------

Evaluator::Parser::Parser(const QString &input, Evaluator &evaluator, const QString &comment)
    : m_input(input), m_comment(comment), m_evaluator(evaluator) {
    nextToken();
}

void Evaluator::Parser::skipWhitespace() {
    while (m_pos < m_input.size() && m_input[m_pos].isSpace()) {
        m_pos++;
    }
}

Evaluator::Token Evaluator::Parser::scanToken() {
    skipWhitespace();

    if (m_pos >= m_input.size()) {
        return {TokenType::Eof, "", 0.0, static_cast<size_t>(m_pos)};
    }

    size_t startPos = m_pos;
    QChar c = m_input[m_pos];

    // Power exponentiation: '**'
    if (c == '*') {
        if (m_pos + 1 < m_input.size() && m_input[m_pos + 1] == '*') {
            m_pos += 2;
            return {TokenType::Pow, "**", 0.0, startPos};
        }
        m_pos++;
        return {TokenType::Star, "*", 0.0, startPos};
    }

    // Power exponentiation: '^'
    if (c == '^') {
        m_pos++;
        return {TokenType::Pow, "^", 0.0, startPos};
    }

    if (c == '+') { m_pos++; return {TokenType::Plus, "+", 0.0, startPos}; }
    if (c == '-') { m_pos++; return {TokenType::Minus, "-", 0.0, startPos}; }
    if (c == '/') { m_pos++; return {TokenType::Slash, "/", 0.0, startPos}; }
    if (c == '%') { m_pos++; return {TokenType::Percent, "%", 0.0, startPos}; }
    if (c == '=') { m_pos++; return {TokenType::Assign, "=", 0.0, startPos}; }
    if (c == '(') { m_pos++; return {TokenType::LParen, "(", 0.0, startPos}; }
    if (c == ')') { m_pos++; return {TokenType::RParen, ")", 0.0, startPos}; }
    if (c == ',') { m_pos++; return {TokenType::Comma, ",", 0.0, startPos}; }

    // Number literal
    if (c.isDigit() || c == '.') {
        size_t dotCount = 0;
        QString numStr;

        while (m_pos < m_input.size()) {
            QChar ch = m_input[m_pos];
            if (ch == '.') {
                dotCount++;
                if (dotCount > 1) break;
                numStr += ch;
                m_pos++;
            } else if (ch.isDigit()) {
                numStr += ch;
                m_pos++;
            } else if ((ch == 'e' || ch == 'E') && !numStr.isEmpty() && numStr != ".") {
                QString expPart;
                expPart += ch;
                int peek = m_pos + 1;
                if (peek < m_input.size() && (m_input[peek] == '+' || m_input[peek] == '-')) {
                    expPart += m_input[peek];
                    peek++;
                }
                if (peek < m_input.size() && m_input[peek].isDigit()) {
                    m_pos = peek;
                    while (m_pos < m_input.size() && m_input[m_pos].isDigit()) {
                        expPart += m_input[m_pos];
                        m_pos++;
                    }
                    numStr += expPart;
                } else {
                    break;
                }
            } else {
                break;
            }
        }

        if (numStr == ".") {
            return {TokenType::Invalid, ".", 0.0, startPos};
        }

        try {
            bool ok = false;
            double val = numStr.toDouble(&ok);
            if (!ok) {
                return {TokenType::Invalid, numStr.toStdString(), 0.0, startPos};
            }
            return {TokenType::Number, numStr.toStdString(), val, startPos};
        } catch (...) {
            return {TokenType::Invalid, numStr.toStdString(), 0.0, startPos};
        }
    }

    // Identifier
    if (c.isLetter() || c == '_') {
        QString idStr;
        while (m_pos < m_input.size() &&
               (m_input[m_pos].isLetterOrNumber() || m_input[m_pos] == '_')) {
            idStr += m_input[m_pos];
            m_pos++;
        }
        return {TokenType::Identifier, idStr.toStdString(), 0.0, startPos};
    }

    m_pos++;
    return {TokenType::Invalid, QString(c).toUtf8().toStdString(), 0.0, startPos};
}

void Evaluator::Parser::nextToken() {
    m_currentToken = scanToken();
}

bool Evaluator::Parser::isBuiltInFunction(const std::string &name) const {
    static const std::vector<std::string> funcs = {
        "sqrt", "cbrt", "abs", "fabs", "sin", "cos", "tan", "asin", "acos", "atan", "atan2",
        "sinh", "cosh", "tanh", "exp", "log", "ln", "log10", "log2", "pow", "floor",
        "ceil", "round", "trunc", "min", "max", "hypot", "rad", "deg"
    };
    return std::find(funcs.begin(), funcs.end(), name) != funcs.end();
}

EvalResult Evaluator::Parser::parseStatement() {
    // Check if token pattern is: Identifier = Expression
    if (m_currentToken.type == TokenType::Identifier) {
        size_t savedPos = m_pos;
        Token nextTok = scanToken();
        m_pos = savedPos; // restore scan position

        if (nextTok.type == TokenType::Assign) {
            std::string varName = m_currentToken.text;
            if (isBuiltInFunction(varName)) {
                throw std::runtime_error("Cannot assign to built-in function '" + varName + "'");
            }

            nextToken(); // consume Identifier
            nextToken(); // consume '='

            double val = parseExpression();
            if (m_currentToken.type != TokenType::Eof) {
                throw std::runtime_error("Unexpected tokens after expression");
            }

            m_evaluator.setVariable(QString::fromStdString(varName), val, m_comment);

            EvalResult res;
            res.success = true;
            res.value = val;
            res.varName = QString::fromStdString(varName);
            res.isAssignment = true;
            return res;
        }
    }

    double val = parseExpression();
    if (m_currentToken.type != TokenType::Eof) {
        throw std::runtime_error("Unexpected tokens after expression");
    }

    EvalResult res;
    res.success = true;
    res.value = val;
    res.isAssignment = false;
    return res;
}

double Evaluator::Parser::parseExpression() {
    double left = parseTerm();

    while (m_currentToken.type == TokenType::Plus || m_currentToken.type == TokenType::Minus) {
        TokenType op = m_currentToken.type;
        nextToken();
        double right = parseTerm();
        if (op == TokenType::Plus) {
            left += right;
        } else {
            left -= right;
        }
    }

    return left;
}

double Evaluator::Parser::parseTerm() {
    double left = parseFactor();

    while (m_currentToken.type == TokenType::Star ||
           m_currentToken.type == TokenType::Slash ||
           m_currentToken.type == TokenType::Percent) {
        TokenType op = m_currentToken.type;
        nextToken();
        double right = parseFactor();

        if (op == TokenType::Star) {
            left *= right;
        } else if (op == TokenType::Slash) {
            if (std::abs(right) < 1e-15) {
                throw std::runtime_error("Division by zero");
            }
            left /= right;
        } else if (op == TokenType::Percent) {
            if (std::abs(right) < 1e-15) {
                throw std::runtime_error("Modulo by zero");
            }
            left = std::fmod(left, right);
        }
    }

    return left;
}

double Evaluator::Parser::parseFactor() {
    if (m_currentToken.type == TokenType::Plus) {
        nextToken();
        return parseFactor();
    }
    if (m_currentToken.type == TokenType::Minus) {
        nextToken();
        return -parseFactor();
    }
    return parsePower();
}

double Evaluator::Parser::parsePower() {
    double left = parsePrimary();

    if (m_currentToken.type == TokenType::Pow) {
        nextToken();
        double right = parsePower(); // Right associative: 2^3^2 = 2^(3^2)
        left = std::pow(left, right);
    }

    return left;
}

double Evaluator::Parser::parsePrimary() {
    if (m_currentToken.type == TokenType::Number) {
        double val = m_currentToken.numberValue;
        nextToken();
        return val;
    }

    if (m_currentToken.type == TokenType::LParen) {
        nextToken();
        double val = parseExpression();
        if (m_currentToken.type != TokenType::RParen) {
            throw std::runtime_error("Expected ')'");
        }
        nextToken();
        return val;
    }

    if (m_currentToken.type == TokenType::Identifier) {
        std::string id = m_currentToken.text;
        size_t pos = m_currentToken.position;
        nextToken();

        // Function call: func(...)
        if (m_currentToken.type == TokenType::LParen) {
            nextToken(); // consume '('
            std::vector<double> args;
            if (m_currentToken.type != TokenType::RParen) {
                args.push_back(parseExpression());
                while (m_currentToken.type == TokenType::Comma) {
                    nextToken();
                    args.push_back(parseExpression());
                }
            }
            if (m_currentToken.type != TokenType::RParen) {
                throw std::runtime_error("Expected ')' after function arguments");
            }
            nextToken(); // consume ')'
            return callFunction(id, args, pos);
        }

        // Variable or Constant reference
        QString qid = QString::fromStdString(id);
        if (m_evaluator.hasVariable(qid)) {
            return m_evaluator.variables()[qid].value;
        }
        if (m_evaluator.constants().contains(qid)) {
            return m_evaluator.constants()[qid].value;
        }

        throw std::runtime_error("Undefined variable or constant '" + id + "'");
    }

    if (m_currentToken.type == TokenType::Invalid) {
        throw std::runtime_error("Invalid character or symbol '" + m_currentToken.text + "'");
    }

    throw std::runtime_error("Syntax error near '" + m_currentToken.text + "'");
}

double Evaluator::Parser::callFunction(const std::string &name, const std::vector<double> &args, size_t pos) {
    (void)pos;

    auto checkArgs = [&](size_t expected) {
        if (args.size() != expected) {
            throw std::runtime_error("Function '" + name + "' expects " +
                                     std::to_string(expected) + " argument(s), got " +
                                     std::to_string(args.size()));
        }
    };

    if (name == "sqrt") {
        checkArgs(1);
        if (args[0] < 0) throw std::runtime_error("Domain error: sqrt of negative number");
        return std::sqrt(args[0]);
    }
    if (name == "cbrt") {
        checkArgs(1);
        return std::cbrt(args[0]);
    }
    if (name == "abs" || name == "fabs") {
        checkArgs(1);
        return std::abs(args[0]);
    }
    if (name == "sin") {
        checkArgs(1);
        return std::sin(args[0]);
    }
    if (name == "cos") {
        checkArgs(1);
        return std::cos(args[0]);
    }
    if (name == "tan") {
        checkArgs(1);
        if (std::abs(std::cos(args[0])) < 1e-15) {
            throw std::runtime_error("Domain error: tan undefined at angle");
        }
        return std::tan(args[0]);
    }
    if (name == "asin") {
        checkArgs(1);
        if (args[0] < -1.0 || args[0] > 1.0) throw std::runtime_error("Domain error: asin out of range [-1, 1]");
        return std::asin(args[0]);
    }
    if (name == "acos") {
        checkArgs(1);
        if (args[0] < -1.0 || args[0] > 1.0) throw std::runtime_error("Domain error: acos out of range [-1, 1]");
        return std::acos(args[0]);
    }
    if (name == "atan") {
        checkArgs(1);
        return std::atan(args[0]);
    }
    if (name == "atan2") {
        checkArgs(2);
        return std::atan2(args[0], args[1]);
    }
    if (name == "sinh") {
        checkArgs(1);
        return std::sinh(args[0]);
    }
    if (name == "cosh") {
        checkArgs(1);
        return std::cosh(args[0]);
    }
    if (name == "tanh") {
        checkArgs(1);
        return std::tanh(args[0]);
    }
    if (name == "exp") {
        checkArgs(1);
        return std::exp(args[0]);
    }
    if (name == "log" || name == "ln") {
        checkArgs(1);
        if (args[0] <= 0) throw std::runtime_error("Domain error: log of non-positive number");
        return std::log(args[0]);
    }
    if (name == "log10") {
        checkArgs(1);
        if (args[0] <= 0) throw std::runtime_error("Domain error: log10 of non-positive number");
        return std::log10(args[0]);
    }
    if (name == "log2") {
        checkArgs(1);
        if (args[0] <= 0) throw std::runtime_error("Domain error: log2 of non-positive number");
        return std::log2(args[0]);
    }
    if (name == "pow") {
        checkArgs(2);
        return std::pow(args[0], args[1]);
    }
    if (name == "floor") {
        checkArgs(1);
        return std::floor(args[0]);
    }
    if (name == "ceil") {
        checkArgs(1);
        return std::ceil(args[0]);
    }
    if (name == "round") {
        checkArgs(1);
        return std::round(args[0]);
    }
    if (name == "trunc") {
        checkArgs(1);
        return std::trunc(args[0]);
    }
    if (name == "min") {
        checkArgs(2);
        return std::min(args[0], args[1]);
    }
    if (name == "max") {
        checkArgs(2);
        return std::max(args[0], args[1]);
    }
    if (name == "hypot") {
        checkArgs(2);
        return std::hypot(args[0], args[1]);
    }
    if (name == "rad") {
        checkArgs(1);
        return args[0] * 3.14159265358979323846 / 180.0;
    }
    if (name == "deg") {
        checkArgs(1);
        return args[0] * 180.0 / 3.14159265358979323846;
    }

    throw std::runtime_error("Unknown function '" + name + "'");
}
