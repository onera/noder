#ifndef NODE_PREDICATE_EXPLORER_INTERNAL_HPP
#define NODE_PREDICATE_EXPLORER_INTERNAL_HPP

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class Node;

namespace predicate_explorer::internal {

enum class AtomKind { Name, Type, Data, Level };
enum class Comparison { Equal, Less, LessEqual, Greater, GreaterEqual };
enum class NumericKind { SignedInteger, UnsignedInteger, FloatingPoint };

struct NumericValue {
    NumericKind kind = NumericKind::FloatingPoint;
    int64_t signedValue = 0;
    uint64_t unsignedValue = 0;
    long double floatingValue = 0.0L;
};

struct Atom {
    AtomKind kind;
    std::string pattern;
    bool numeric = false;
    Comparison comparison = Comparison::Equal;
    NumericValue numericValue;
    long long levelValue = 0;
};

struct Expression {
    enum class Kind { Atom, And, Or };

    Kind kind = Kind::Atom;
    Atom atom{};
    std::shared_ptr<Expression> left;
    std::shared_ptr<Expression> right;
};

struct Step {
    enum class Direction { Inward, Outward };

    Direction direction;
    std::shared_ptr<Expression> expression;
};

std::vector<Step> parsePredicate(const std::string& expression);
bool matchesExpression(
    const std::shared_ptr<Expression>& expression,
    const Node& node,
    std::size_t level);

} // namespace predicate_explorer::internal

#endif // NODE_PREDICATE_EXPLORER_INTERNAL_HPP
