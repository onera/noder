#ifndef TEMPLATE_DISPATCHER_HPP
#define TEMPLATE_DISPATCHER_HPP

#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "utils/data_types.hpp"

namespace utils {

namespace detail {

template <typename Result, typename... Types, typename Function>
Result dispatchByTypeNameImpl(
    const std::string& typeName,
    TypeList<Types...>,
    Function&& function) {
    std::optional<Result> result;
    bool matched = false;

    auto tryType = [&]<typename T>() {
        if (!matched && typeName == getTypeName<T>()) {
            result.emplace(function(TypeTag<T>{}));
            matched = true;
        }
    };
    (tryType.template operator()<Types>(), ...);

    if (!matched) {
        throw std::invalid_argument("unsupported dtype '" + typeName + "'");
    }

    return std::move(*result);
}

} // namespace detail

/** Call a function with the type selected by its canonical Python dtype name. */
template <typename T, typename... Remaining, typename Function>
auto dispatchByTypeName(
    const std::string& typeName,
    TypeList<T, Remaining...> types,
    Function&& function) -> std::invoke_result_t<Function, TypeTag<T>> {
    using Result = std::invoke_result_t<Function, TypeTag<T>>;
    return detail::dispatchByTypeNameImpl<Result>(
        typeName,
        types,
        std::forward<Function>(function));
}

} // namespace utils

#endif
