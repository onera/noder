#include "predicate_internal.hpp"

#include "array/array.hpp"
#include "node/node.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace predicate_explorer::internal {
namespace {

bool globMatch(const std::string& pattern, const std::string& value) {
    size_t patternIndex = 0;
    size_t valueIndex = 0;
    size_t starIndex = std::string::npos;
    size_t backtrackValueIndex = 0;

    while (valueIndex < value.size()) {
        if (patternIndex < pattern.size() &&
            (pattern[patternIndex] == '?' || pattern[patternIndex] == value[valueIndex])) {
            ++patternIndex;
            ++valueIndex;
        } else if (patternIndex < pattern.size() && pattern[patternIndex] == '*') {
            starIndex = patternIndex++;
            backtrackValueIndex = valueIndex;
        } else if (starIndex != std::string::npos) {
            patternIndex = starIndex + 1;
            valueIndex = ++backtrackValueIndex;
        } else {
            return false;
        }
    }

    while (patternIndex < pattern.size() && pattern[patternIndex] == '*') {
        ++patternIndex;
    }
    return patternIndex == pattern.size();
}

enum class NumericOrder { Less, Equal, Greater, Unordered };

NumericOrder compareFloatingPoint(long double left, long double right) {
    if (std::isnan(left) || std::isnan(right)) {
        return NumericOrder::Unordered;
    }
    if (left < right) {
        return NumericOrder::Less;
    }
    if (left > right) {
        return NumericOrder::Greater;
    }
    return NumericOrder::Equal;
}

NumericOrder compareSignedAndUnsigned(int64_t left, uint64_t right) {
    if (left < 0) {
        return NumericOrder::Less;
    }
    const uint64_t unsignedLeft = static_cast<uint64_t>(left);
    if (unsignedLeft < right) {
        return NumericOrder::Less;
    }
    if (unsignedLeft > right) {
        return NumericOrder::Greater;
    }
    return NumericOrder::Equal;
}

NumericOrder compareIntegerAndFloatingPoint(int64_t integer, long double floatingPoint) {
    if (std::isnan(floatingPoint)) {
        return NumericOrder::Unordered;
    }

    const long double lowerBound = -std::ldexp(1.0L, 63);
    const long double upperBound = std::ldexp(1.0L, 63);
    if (floatingPoint < lowerBound) {
        return NumericOrder::Greater;
    }
    if (floatingPoint >= upperBound) {
        return NumericOrder::Less;
    }

    const int64_t truncated = static_cast<int64_t>(floatingPoint);
    if (integer < truncated) {
        return NumericOrder::Less;
    }
    if (integer > truncated) {
        return NumericOrder::Greater;
    }
    return compareFloatingPoint(static_cast<long double>(truncated), floatingPoint);
}

NumericOrder compareIntegerAndFloatingPoint(uint64_t integer, long double floatingPoint) {
    if (std::isnan(floatingPoint)) {
        return NumericOrder::Unordered;
    }
    if (floatingPoint < 0.0L) {
        return NumericOrder::Greater;
    }

    const long double upperBound = std::ldexp(1.0L, 64);
    if (floatingPoint >= upperBound) {
        return NumericOrder::Less;
    }

    const uint64_t truncated = static_cast<uint64_t>(floatingPoint);
    if (integer < truncated) {
        return NumericOrder::Less;
    }
    if (integer > truncated) {
        return NumericOrder::Greater;
    }
    return compareFloatingPoint(static_cast<long double>(truncated), floatingPoint);
}

NumericOrder compareNumericValues(const NumericValue& left, const NumericValue& right) {
    if (left.kind == NumericKind::SignedInteger) {
        if (right.kind == NumericKind::SignedInteger) {
            if (left.signedValue < right.signedValue) return NumericOrder::Less;
            if (left.signedValue > right.signedValue) return NumericOrder::Greater;
            return NumericOrder::Equal;
        }
        if (right.kind == NumericKind::UnsignedInteger) {
            return compareSignedAndUnsigned(left.signedValue, right.unsignedValue);
        }
        return compareIntegerAndFloatingPoint(left.signedValue, right.floatingValue);
    }

    if (left.kind == NumericKind::UnsignedInteger) {
        if (right.kind == NumericKind::SignedInteger) {
            const NumericOrder order = compareSignedAndUnsigned(right.signedValue, left.unsignedValue);
            if (order == NumericOrder::Less) return NumericOrder::Greater;
            if (order == NumericOrder::Greater) return NumericOrder::Less;
            return order;
        }
        if (right.kind == NumericKind::UnsignedInteger) {
            if (left.unsignedValue < right.unsignedValue) return NumericOrder::Less;
            if (left.unsignedValue > right.unsignedValue) return NumericOrder::Greater;
            return NumericOrder::Equal;
        }
        return compareIntegerAndFloatingPoint(left.unsignedValue, right.floatingValue);
    }

    if (right.kind == NumericKind::SignedInteger) {
        const NumericOrder order = compareIntegerAndFloatingPoint(right.signedValue, left.floatingValue);
        if (order == NumericOrder::Less) return NumericOrder::Greater;
        if (order == NumericOrder::Greater) return NumericOrder::Less;
        return order;
    }
    if (right.kind == NumericKind::UnsignedInteger) {
        const NumericOrder order = compareIntegerAndFloatingPoint(right.unsignedValue, left.floatingValue);
        if (order == NumericOrder::Less) return NumericOrder::Greater;
        if (order == NumericOrder::Greater) return NumericOrder::Less;
        return order;
    }
    return compareFloatingPoint(left.floatingValue, right.floatingValue);
}

long double approximateNumericValue(const NumericValue& value) {
    switch (value.kind) {
        case NumericKind::SignedInteger: return static_cast<long double>(value.signedValue);
        case NumericKind::UnsignedInteger: return static_cast<long double>(value.unsignedValue);
        case NumericKind::FloatingPoint: return value.floatingValue;
    }
    return 0.0L;
}

bool compareFloatingPointWithTolerance(long double left, long double right) {
    // Payload floating-point values may have been rounded to their storage
    // type while the predicate literal was parsed as a long double. Treat
    // values equal at that representation precision as equal, including
    // literals such as 1e-3.
    const long double scale = std::max({1.0L, std::abs(left), std::abs(right)});
    const long double tolerance =
        8.0L * std::numeric_limits<long double>::epsilon() * scale;
    return std::abs(left - right) <= tolerance;
}

bool compare(const NumericValue& left, Comparison comparison, const NumericValue& right) {
    if (comparison == Comparison::Equal) {
        const bool bothIntegers = left.kind != NumericKind::FloatingPoint &&
            right.kind != NumericKind::FloatingPoint;
        if (bothIntegers) {
            return compareNumericValues(left, right) == NumericOrder::Equal;
        }
        return compareFloatingPointWithTolerance(
            approximateNumericValue(left), approximateNumericValue(right));
    }

    const NumericOrder order = compareNumericValues(left, right);
    switch (comparison) {
        case Comparison::Equal: return order == NumericOrder::Equal;
        case Comparison::Less: return order == NumericOrder::Less;
        case Comparison::LessEqual: return order == NumericOrder::Less || order == NumericOrder::Equal;
        case Comparison::Greater: return order == NumericOrder::Greater;
        case Comparison::GreaterEqual: return order == NumericOrder::Greater || order == NumericOrder::Equal;
    }
    return false;
}

bool compare(long long left, Comparison comparison, long long right) {
    switch (comparison) {
        case Comparison::Equal: return left == right;
        case Comparison::Less: return left < right;
        case Comparison::LessEqual: return left <= right;
        case Comparison::Greater: return left > right;
        case Comparison::GreaterEqual: return left >= right;
    }
    return false;
}

bool numericValue(const Data& data, NumericValue& value) {
    const auto* array = dynamic_cast<const Array*>(&data);
    if (array == nullptr || !array->isScalar() || array->size() == 0) {
        return false;
    }

    switch (array->typeId()) {
        case ArrayTypeId::Bool:
            value.kind = NumericKind::UnsignedInteger;
            value.unsignedValue = array->getItemAtIndex<bool>(0) ? 1U : 0U;
            return true;
        case ArrayTypeId::Int8:
        case ArrayTypeId::Int16:
        case ArrayTypeId::Int32:
        case ArrayTypeId::Int64:
            value.kind = NumericKind::SignedInteger;
            switch (array->typeId()) {
                case ArrayTypeId::Int8: value.signedValue = array->getItemAtIndex<int8_t>(0); break;
                case ArrayTypeId::Int16: value.signedValue = array->getItemAtIndex<int16_t>(0); break;
                case ArrayTypeId::Int32: value.signedValue = array->getItemAtIndex<int32_t>(0); break;
                case ArrayTypeId::Int64: value.signedValue = array->getItemAtIndex<int64_t>(0); break;
                default: return false;
            }
            return true;
        case ArrayTypeId::UInt8:
        case ArrayTypeId::UInt16:
        case ArrayTypeId::UInt32:
        case ArrayTypeId::UInt64:
            value.kind = NumericKind::UnsignedInteger;
            switch (array->typeId()) {
                case ArrayTypeId::UInt8: value.unsignedValue = array->getItemAtIndex<uint8_t>(0); break;
                case ArrayTypeId::UInt16: value.unsignedValue = array->getItemAtIndex<uint16_t>(0); break;
                case ArrayTypeId::UInt32: value.unsignedValue = array->getItemAtIndex<uint32_t>(0); break;
                case ArrayTypeId::UInt64: value.unsignedValue = array->getItemAtIndex<uint64_t>(0); break;
                default: return false;
            }
            return true;
        case ArrayTypeId::Float32:
            value.kind = NumericKind::FloatingPoint;
            value.floatingValue = static_cast<long double>(array->getItemAtIndex<float>(0));
            return true;
        case ArrayTypeId::Float64:
            value.kind = NumericKind::FloatingPoint;
            value.floatingValue = static_cast<long double>(array->getItemAtIndex<double>(0));
            return true;
        case ArrayTypeId::Complex64:
        case ArrayTypeId::Complex128:
        case ArrayTypeId::None:
        case ArrayTypeId::Bytes:
        case ArrayTypeId::Unicode:
            return false;
    }
    return false;
}

class SearchPayloadGuard {
public:
    explicit SearchPayloadGuard(const Node& node)
        : _node(node), _unload(node.hasData() && !node.dataIsLoaded()) {}

    ~SearchPayloadGuard() {
        if (_unload) {
            try {
                const_cast<Node&>(_node).unloadData();
            } catch (...) {
            }
        }
    }

    SearchPayloadGuard(const SearchPayloadGuard&) = delete;
    SearchPayloadGuard& operator=(const SearchPayloadGuard&) = delete;

private:
    const Node& _node;
    bool _unload;
};

bool matchesAtom(const Atom& atom, const Node& node, const size_t level) {
    switch (atom.kind) {
        case AtomKind::Name:
            return globMatch(atom.pattern, node.name());
        case AtomKind::Type:
            return globMatch(atom.pattern, node.type());
        case AtomKind::Level:
            if (level > static_cast<size_t>(std::numeric_limits<long long>::max())) {
                return atom.comparison == Comparison::Less ||
                    atom.comparison == Comparison::LessEqual;
            }
            return compare(static_cast<long long>(level), atom.comparison, atom.levelValue);
        case AtomKind::Data:
            break;
    }

    if (!node.hasData()) {
        return false;
    }

    if (!atom.numeric) {
        const std::optional<bool> isString = node.dataIsString();
        if (isString.has_value() && !isString.value()) {
            return false;
        }
        const Data& data = node.data();
        return data.hasString() && globMatch(atom.pattern, data.extractString());
    }

    const std::optional<bool> scalar = node.dataIsScalar();
    if (scalar.has_value() && !scalar.value()) {
        return false;
    }
    const Data& data = node.data();
    NumericValue value;
    return numericValue(data, value) && compare(value, atom.comparison, atom.numericValue);
}

bool matchesExpressionImpl(
    const std::shared_ptr<Expression>& expression,
    const Node& node,
    size_t level) {
    if (expression->kind == Expression::Kind::Atom) {
        return matchesAtom(expression->atom, node, level);
    }
    if (expression->kind == Expression::Kind::And) {
        return matchesExpressionImpl(expression->left, node, level) &&
            matchesExpressionImpl(expression->right, node, level);
    }
    return matchesExpressionImpl(expression->left, node, level) ||
        matchesExpressionImpl(expression->right, node, level);
}


} // namespace

bool matchesExpression(
    const std::shared_ptr<Expression>& expression,
    const Node& node,
    const size_t level) {
    const SearchPayloadGuard payloadGuard(node);
    return matchesExpressionImpl(expression, node, level);
}


} // namespace predicate_explorer::internal
