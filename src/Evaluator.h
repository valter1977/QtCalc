#ifndef EVALUATOR_H
#define EVALUATOR_H

#include <QString>
#include <QMap>
#include <string>
#include <vector>

struct EvalResult {
    bool success = true;
    double value = 0.0;
    QString errorMessage;
    QString varName;
    bool isAssignment = false;
};

struct VariableInfo {
    double value = 0.0;
    QString description;
};

class Evaluator {
public:
    Evaluator();

    // Evaluates a single expression or variable assignment statement line
    EvalResult evaluateLine(const QString &line);

    // Resets user variables, keeping built-in constants
    void clearVariables();

    // Variable management
    const QMap<QString, VariableInfo> &variables() const { return m_variables; }
    const QMap<QString, VariableInfo> &constants() const { return m_constants; }

    void setVariable(const QString &name, double value, const QString &description = QString());
    bool hasVariable(const QString &name) const;

private:
    QMap<QString, VariableInfo> m_constants;
    QMap<QString, VariableInfo> m_variables;

    void initConstants();

    enum class TokenType {
        Number,
        Identifier,
        Plus,       // +
        Minus,      // -
        Star,       // *
        Slash,      // /
        Percent,    // %
        Pow,        // ^ or **
        Assign,     // =
        LParen,     // (
        RParen,     // )
        Comma,      // ,
        Eof,
        Invalid
    };

    struct Token {
        TokenType type;
        std::string text;
        double numberValue = 0.0;
        size_t position = 0;
    };

    class Parser {
    public:
        Parser(const std::string &input, Evaluator &evaluator, const std::string &comment = "");
        EvalResult parseStatement();

    private:
        std::string m_input;
        std::string m_comment;
        size_t m_pos = 0;
        Token m_currentToken;
        Evaluator &m_evaluator;

        void nextToken();
        Token scanToken();
        void skipWhitespace();

        double parseExpression();
        double parseTerm();
        double parseFactor();
        double parsePower();
        double parsePrimary();

        double callFunction(const std::string &name, const std::vector<double> &args, size_t pos);
        bool isBuiltInFunction(const std::string &name) const;
    };
};

#endif // EVALUATOR_H
