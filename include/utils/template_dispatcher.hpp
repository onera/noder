#ifndef TEMPLATE_DISPATCHER_HPP
#define TEMPLATE_DISPATCHER_HPP

#include <stdexcept>
#include <string>
#include <utility>

#include "utils/data_types.hpp"

namespace utils {

/** Call a function with the type selected by its canonical Python dtype name. */
template <typename T, typename... Remaining, typename Function>
auto dispatchByTypeName(
    const std::string& typeName,
    TypeList<T, Remaining...>,
    Function&& function) {

    if (typeName == getTypeName<T>()) {
        return std::forward<Function>(function)(TypeTag<T>{});
    }

    if constexpr (sizeof...(Remaining) > 0) {
        return dispatchByTypeName(
            typeName,
            TypeList<Remaining...>{},
            std::forward<Function>(function));
    } else {
        throw std::invalid_argument("unsupported dtype '" + typeName + "'");
    }
}

} // namespace utils

#endif
