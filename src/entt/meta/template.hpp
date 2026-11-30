// IWYU pragma: always_keep

#ifndef ENTT_META_TEMPLATE_HPP
#define ENTT_META_TEMPLATE_HPP

#include "../config/config.h"
#include "../core/type_traits.hpp"
#include "../stl/type_traits.hpp"
#include "type_traits.hpp"

namespace entt {

/*! @cond ENTT_INTERNAL */
namespace internal {

template<typename Type, typename Arg>
[[nodiscard]] ENTT_CONSTEVAL bool keep_template_arg() {
    if constexpr(!requires { typename Type::value_type; } && !requires { typename Type::key_type; } && !requires { typename Type::mapped_type; } && !requires { typename Type::element_type; }) {
        return true;
    } else if constexpr(requires { requires stl::is_same_v<typename Type::value_type, Arg>; }) {
        return true;
    } else if constexpr(requires { requires stl::is_same_v<typename Type::key_type, Arg>; }) {
        return true;
    } else if constexpr(requires { requires stl::is_same_v<typename Type::mapped_type, Arg>; }) {
        return true;
    } else if constexpr(requires { requires stl::is_same_v<typename Type::element_type, Arg>; }) {
        return true;
    } else {
        return false;
    }
}

} // namespace internal
/*! @endcond */

/*! @brief Utility class to disambiguate class templates. */
template<template<typename...> class>
struct meta_class_template_tag {};

/*! @brief Type used to indicate a skipped template argument. */
struct meta_skipped_arg {};

/**
 * @brief Traits class template to be specialized to customize which template
 * arguments are resolved as meta types.
 * @tparam Type Class template type.
 * @tparam Arg Template argument type.
 */
template<typename Type, typename Arg>
struct meta_template_argument_traits {
    /*! @brief Resolved template argument type. */
    using type = stl::conditional_t<internal::keep_template_arg<Type, Arg>(), Arg, meta_skipped_arg>;
};

/**
 * @brief General purpose traits class for generating meta template information.
 * @tparam Clazz Type of class template.
 * @tparam Args Types of template arguments.
 */
template<template<typename...> class Clazz, typename... Args>
struct meta_template_traits<Clazz<Args...>> {
    /*! @brief Wrapped class template. */
    using class_type = meta_class_template_tag<Clazz>;
    /*! @brief List of template arguments. */
    using args_type = type_list<typename meta_template_argument_traits<Clazz<Args...>, Args>::type...>;
};

} // namespace entt

#endif
