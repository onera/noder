#include "node/predicate_explorer.hpp"
#include "predicate_internal.hpp"

#include "node/node.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace predicate_explorer {
namespace {

using internal::Step;
using internal::Expression;
using internal::matchesExpression;

void appendUnique(
    const std::shared_ptr<Node>& node,
    std::vector<std::shared_ptr<Node>>& matches,
    std::unordered_set<const Node*>& seen) {
    if (node && seen.insert(node.get()).second) {
        matches.push_back(node);
    }
}

void visitInward(
    const std::shared_ptr<Node>& parent,
    const std::shared_ptr<Expression>& expression,
    size_t level,
    std::vector<std::shared_ptr<Node>>& matches,
    std::unordered_set<const Node*>& seen) {

    const std::vector<std::shared_ptr<Node>> children = parent->children();
    for (const auto& child : children) {
        if (!child) {
            continue;
        }
        if (matchesExpression(expression, *child, level)) {
            appendUnique(child, matches, seen);
        }
        visitInward(child, expression, level + 1, matches, seen);
    }
}

void visitOutward(
    const std::shared_ptr<Node>& start,
    const std::shared_ptr<Expression>& expression,
    std::vector<std::shared_ptr<Node>>& matches,
    std::unordered_set<const Node*>& seen) {

    std::shared_ptr<Node> current = start->parent().lock();
    size_t level = 1;
    while (current) {
        if (matchesExpression(expression, *current, level)) {
            appendUnique(current, matches, seen);
        }
        current = current->parent().lock();
        ++level;
    }
}

} // namespace


std::vector<std::shared_ptr<Node>> allByPredicate(
    Node& start,
    const std::string& expression) {

    const std::vector<Step> steps = internal::parsePredicate(expression);
    std::shared_ptr<Node> startPointer = start.selfPtr();
    if (!startPointer) {
        throw std::invalid_argument(
            "predicate explorer requires the starting Node to be managed by shared_ptr");
    }

    std::vector<std::shared_ptr<Node>> current{std::move(startPointer)};
    for (const Step& step : steps) {
        if (current.empty()) {
            return {};
        }

        std::vector<std::shared_ptr<Node>> next;
        std::unordered_set<const Node*> seen;
        for (const auto& node : current) {
            if (step.direction == Step::Direction::Inward) {
                visitInward(node, step.expression, 1, next, seen);
            } else {
                visitOutward(node, step.expression, next, seen);
            }
        }
        current = std::move(next);
    }
    return current;
}

std::shared_ptr<Node> byPredicate(Node& start, const std::string& expression) {
    const auto matches = allByPredicate(start, expression);
    return matches.empty() ? nullptr : matches.front();
}

} // namespace predicate_explorer
