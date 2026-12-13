#include "predicate_internal.hpp"

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace predicate_explorer::internal {
namespace {

enum class TokenKind {
    End,
    Word,
    Quoted,
    Colon,
    And,
    Or,
    LeftParen,
    RightParen,
    Inward,
    Outward
};

struct Token {
    TokenKind kind;
    std::string text;
    size_t position;
};

std::string parserError(const std::string& expression, size_t position, const std::string& detail) {
    std::ostringstream message;
    message << "invalid predicate at position " << position << ": " << detail
            << " in '" << expression << "'";
    return message.str();
}

std::vector<Token> tokenize(const std::string& expression) {
    std::vector<Token> tokens;
    size_t index = 0;

    while (index < expression.size()) {
        const unsigned char current = static_cast<unsigned char>(expression[index]);
        if (std::isspace(current)) {
            ++index;
            continue;
        }

        const size_t position = index;
        switch (expression[index]) {
            case ':':
                tokens.push_back({TokenKind::Colon, ":", position});
                ++index;
                continue;
            case '&':
                tokens.push_back({TokenKind::And, "&", position});
                ++index;
                continue;
            case '|':
                tokens.push_back({TokenKind::Or, "|", position});
                ++index;
                continue;
            case '(':
                tokens.push_back({TokenKind::LeftParen, "(", position});
                ++index;
                continue;
            case ')':
                tokens.push_back({TokenKind::RightParen, ")", position});
                ++index;
                continue;
            case '/':
                tokens.push_back({TokenKind::Inward, "/", position});
                ++index;
                continue;
            case '\\':
                tokens.push_back({TokenKind::Outward, "\\", position});
                ++index;
                continue;
            case '\'':
            case '"': {
                const char quote = expression[index++];
                std::string value;
                bool closed = false;
                while (index < expression.size()) {
                    const char character = expression[index++];
                    if (character == quote) {
                        if (index < expression.size() && expression[index] == quote) {
                            value.push_back(quote);
                            ++index;
                        } else {
                            closed = true;
                            break;
                        }
                    } else {
                        value.push_back(character);
                    }
                }
                if (!closed) {
                    throw std::invalid_argument(
                        parserError(expression, position, "unterminated quoted value"));
                }
                tokens.push_back({TokenKind::Quoted, std::move(value), position});
                continue;
            }
            default:
                break;
        }

        const size_t begin = index;
        while (index < expression.size()) {
            const char character = expression[index];
            if (std::isspace(static_cast<unsigned char>(character)) ||
                character == ':' || character == '&' || character == '|' ||
                character == '(' || character == ')' || character == '/' ||
                character == '\\') {
                break;
            }
            ++index;
        }
        if (begin == index) {
            throw std::invalid_argument(
                parserError(expression, position, "unexpected character"));
        }
        tokens.push_back({TokenKind::Word, expression.substr(begin, index - begin), begin});
    }

    tokens.push_back({TokenKind::End, std::string(), expression.size()});
    return tokens;
}

bool startsPrimary(const Token& token) {
    return token.kind == TokenKind::Word || token.kind == TokenKind::LeftParen;
}

bool parseLongDouble(const std::string& text, long double& value) {
    if (text.empty()) {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    value = std::strtold(text.c_str(), &end);
    return errno != ERANGE && end == text.c_str() + text.size() && std::isfinite(value);
}

bool parseLongLong(const std::string& text, long long& value) {
    if (text.empty()) {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    value = std::strtoll(text.c_str(), &end, 10);
    return errno != ERANGE && end == text.c_str() + text.size();
}

bool parseNumericValue(const std::string& text, NumericValue& value) {
    // Decimal and exponent forms retain the floating-point interpretation
    // they have always had. Plain integer literals stay exact whenever they
    // fit in the signed or unsigned 64-bit payload types.
    if (text.find_first_of(".eE") == std::string::npos) {
        long long signedValue = 0;
        if (parseLongLong(text, signedValue)) {
            value.kind = NumericKind::SignedInteger;
            value.signedValue = static_cast<int64_t>(signedValue);
            return true;
        }

        if (text.empty() || text.front() != '-') {
            errno = 0;
            char* end = nullptr;
            const unsigned long long unsignedValue = std::strtoull(text.c_str(), &end, 10);
            if (errno != ERANGE && end == text.c_str() + text.size() &&
                unsignedValue <= std::numeric_limits<uint64_t>::max()) {
                value.kind = NumericKind::UnsignedInteger;
                value.unsignedValue = static_cast<uint64_t>(unsignedValue);
                return true;
            }
        }
    }

    long double floatingValue = 0.0L;
    if (!parseLongDouble(text, floatingValue)) {
        return false;
    }
    value.kind = NumericKind::FloatingPoint;
    value.floatingValue = floatingValue;
    return true;
}

struct ParsedComparison {
    Comparison comparison;
    std::string value;
};

ParsedComparison splitComparison(
    const std::string& value) {

    if (value.rfind(">=", 0) == 0) {
        return {Comparison::GreaterEqual, value.substr(2)};
    }
    if (value.rfind("<=", 0) == 0) {
        return {Comparison::LessEqual, value.substr(2)};
    }
    if (value.rfind(">", 0) == 0) {
        return {Comparison::Greater, value.substr(1)};
    }
    if (value.rfind("<", 0) == 0) {
        return {Comparison::Less, value.substr(1)};
    }
    if (value.rfind("=", 0) == 0) {
        return {Comparison::Equal, value.substr(1)};
    }
    return {Comparison::Equal, value};
}

class Parser {
public:
    explicit Parser(const std::string& expression)
        : _expression(expression), _tokens(tokenize(expression)) {}

    std::vector<Step> parse() {
        std::vector<Step> steps;
        while (peek().kind != TokenKind::End) {
            Step::Direction direction;
            if (accept(TokenKind::Inward)) {
                direction = Step::Direction::Inward;
            } else if (accept(TokenKind::Outward)) {
                direction = Step::Direction::Outward;
            } else {
                fail(peek(), "expected '/' or '\\' traversal direction");
            }

            // ``//predicate`` and ``\\\\predicate`` are accepted as a
            // convenient one-line spelling for a single directional block.
            // This keeps compatibility with the original cgnsvi search
            // sketches while preserving the unambiguous step syntax.
            if ((direction == Step::Direction::Inward && peek().kind == TokenKind::Inward) ||
                (direction == Step::Direction::Outward && peek().kind == TokenKind::Outward)) {
                ++_index;
            }

            if (!startsPrimary(peek())) {
                fail(peek(), "expected a predicate after traversal direction");
            }
            steps.push_back({direction, parseOr()});
        }
        if (steps.empty()) {
            throw std::invalid_argument(parserError(_expression, 0, "predicate is empty"));
        }
        return steps;
    }

private:
    const Token& peek() const {
        return _tokens[_index];
    }

    bool accept(const TokenKind kind) {
        if (peek().kind != kind) {
            return false;
        }
        ++_index;
        return true;
    }

    [[noreturn]] void fail(const Token& token, const std::string& detail) const {
        throw std::invalid_argument(parserError(_expression, token.position, detail));
    }

    std::shared_ptr<Expression> parseOr() {
        auto result = parseAnd();
        while (accept(TokenKind::Or)) {
            if (!startsPrimary(peek())) {
                fail(peek(), "expected a predicate after '|'");
            }
            auto parent = std::make_shared<Expression>();
            parent->kind = Expression::Kind::Or;
            parent->left = result;
            parent->right = parseAnd();
            result = std::move(parent);
        }
        return result;
    }

    std::shared_ptr<Expression> parseAnd() {
        auto result = parsePrimary();
        while (true) {
            const bool explicitAnd = accept(TokenKind::And);
            const bool implicitAnd = !explicitAnd && startsPrimary(peek());
            if (!explicitAnd && !implicitAnd) {
                break;
            }
            if (!startsPrimary(peek())) {
                fail(peek(), "expected a predicate after '&'");
            }
            auto parent = std::make_shared<Expression>();
            parent->kind = Expression::Kind::And;
            parent->left = result;
            parent->right = parsePrimary();
            result = std::move(parent);
        }
        return result;
    }

    std::shared_ptr<Expression> parsePrimary() {
        if (accept(TokenKind::LeftParen)) {
            auto result = parseOr();
            if (!accept(TokenKind::RightParen)) {
                fail(peek(), "expected ')' to close predicate group");
            }
            return result;
        }
        return parseAtom();
    }

    std::shared_ptr<Expression> parseAtom() {
        const Token field = peek();
        if (field.kind != TokenKind::Word) {
            fail(field, "expected predicate field ('n', 't', 'd', or 'l')");
        }
        ++_index;
        if (!accept(TokenKind::Colon)) {
            fail(peek(), "expected ':' after predicate field");
        }
        const Token value = peek();
        if (value.kind != TokenKind::Word && value.kind != TokenKind::Quoted) {
            fail(value, "expected predicate value");
        }
        ++_index;

        Atom atom;
        if (field.text == "n") {
            atom.kind = AtomKind::Name;
            atom.pattern = value.text;
        } else if (field.text == "t") {
            atom.kind = AtomKind::Type;
            atom.pattern = value.text;
        } else if (field.text == "d") {
            atom.kind = AtomKind::Data;
            atom.pattern = value.text;
            const bool quoted = value.kind == TokenKind::Quoted;
            const ParsedComparison comparison = splitComparison(value.text);
            NumericValue numericValue;
            const bool hasComparisonPrefix = value.text.rfind("<", 0) == 0 ||
                value.text.rfind(">", 0) == 0 || value.text.rfind("=", 0) == 0;
            if (!quoted && parseNumericValue(comparison.value, numericValue)) {
                atom.numeric = true;
                atom.comparison = comparison.comparison;
                atom.numericValue = numericValue;
            } else if (!quoted && hasComparisonPrefix) {
                fail(value, "numeric data comparison has an invalid number");
            }
        } else if (field.text == "l") {
            atom.kind = AtomKind::Level;
            const ParsedComparison comparison = splitComparison(value.text);
            long long level = 0;
            if (value.kind == TokenKind::Quoted || !parseLongLong(comparison.value, level) || level < 0) {
                fail(value, "level must be a non-negative integer comparison");
            }
            atom.comparison = comparison.comparison;
            atom.levelValue = level;
        } else {
            fail(field, "unknown predicate field '" + field.text + "'");
        }

        auto result = std::make_shared<Expression>();
        result->atom = std::move(atom);
        return result;
    }

    const std::string& _expression;
    std::vector<Token> _tokens;
    size_t _index = 0;
};


} // namespace

std::vector<Step> parsePredicate(const std::string& expression) {
    return Parser(expression).parse();
}

} // namespace predicate_explorer::internal
