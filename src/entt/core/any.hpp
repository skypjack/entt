#ifndef ENTT_CORE_ANY_HPP
#define ENTT_CORE_ANY_HPP

#include "../config/config.h"
#include "../core/concepts.hpp"
#include "../stl/concepts.hpp"
#include "../stl/cstddef.hpp"
#include "../stl/cstdint.hpp"
#include "../stl/memory.hpp"
#include "../stl/type_traits.hpp"
#include "../stl/utility.hpp"
#include "fwd.hpp"
#include "type_info.hpp"
#include "type_traits.hpp"
#include "utility.hpp"

namespace entt {

/*! @cond ENTT_INTERNAL */
namespace internal {

enum class any_request : stl::uint8_t {
    transfer,
    assign,
    compare,
    copy,
    move
};

template<stl::size_t Len, stl::size_t Align>
struct basic_any_storage {
    static constexpr bool has_buffer = true;
    union {
        const void *instance{};
        // NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays, modernize-avoid-c-arrays)
        alignas(Align) stl::byte buffer[Len];
    };
};

template<stl::size_t Align>
struct basic_any_storage<0u, Align> {
    static constexpr bool has_buffer = false;
    const void *instance{};
};

template<typename Type, stl::size_t Len, stl::size_t Align>
// NOLINTNEXTLINE(bugprone-sizeof-expression)
constexpr bool in_situ_v = (Len != 0u) && (alignof(Type) <= Align) && (sizeof(Type) <= Len) && stl::is_nothrow_move_constructible_v<Type>;

// Specialization for void type
template<stl::size_t Len, stl::size_t Align>
constexpr bool in_situ_v<void, Len, Align> = false;

} // namespace internal
/*! @endcond */

/**
 * @brief A SBO friendly, type-safe container for single values of any type.
 * @tparam Len Size of the buffer reserved for the small buffer optimization.
 * @tparam Align Optional alignment requirement.
 */
template<stl::size_t Len, stl::size_t Align>
class basic_any: private internal::basic_any_storage<Len, Align> {
    using request = internal::any_request;
    using base_type = internal::basic_any_storage<Len, Align>;

    struct vtable_type {
        const void *(*op)(const request, const basic_any &, const void *){};
        const type_info &(*type)() noexcept {};
        void (*destroy)(const basic_any &){};
    };

    template<typename Type>
    static constexpr bool in_situ_v = internal::in_situ_v<Type, Len, Align>;

    template<cvref_unqualified Type>
    static const void *basic_op(const request req, const basic_any &value, const void *other) {
        switch(req) {
            using enum internal::any_request;
        case transfer:
            if constexpr(stl::is_move_assignable_v<Type>) {
                // NOLINTNEXTLINE(bugprone-casting-through-void)
                *const_cast<Type *>(static_cast<const Type *>(value.data())) = stl::move(*static_cast<Type *>(const_cast<void *>(other)));
                return other;
            }
            [[fallthrough]];
        case assign:
            if constexpr(stl::is_copy_assignable_v<Type>) {
                *const_cast<Type *>(static_cast<const Type *>(value.data())) = *static_cast<const Type *>(other);
                return other;
            }
            break;
        case compare:
            if constexpr(!stl::is_function_v<Type> && !stl::is_array_v<Type> && is_equality_comparable_v<Type>) {
                return (*static_cast<const Type *>(value.data()) == *static_cast<const Type *>(other)) ? other : nullptr;
            } else {
                return (value.data() == other) ? other : nullptr;
            }
        case copy:
            if constexpr(stl::is_copy_constructible_v<Type>) {
                // NOLINTNEXTLINE(bugprone-casting-through-void)
                static_cast<basic_any *>(const_cast<void *>(other))->initialize<Type>(*static_cast<const Type *>(value.data()));
            }
            break;
        case move:
            ENTT_ASSERT(value.mode == any_policy::embedded, "Unexpected policy");
            if constexpr(in_situ_v<Type>) {
                // NOLINTNEXTLINE(bugprone-casting-through-void, bugprone-multi-level-implicit-pointer-conversion)
                return ::new(&static_cast<basic_any *>(const_cast<void *>(other))->buffer) Type{stl::move(*const_cast<Type *>(static_cast<const Type *>(value.data())))};
            }
        }

        return nullptr;
    }

    template<cvref_unqualified Type>
    static void basic_deleter(const basic_any &value) {
        ENTT_ASSERT((value.mode == any_policy::dynamic) || ((value.mode == any_policy::embedded) && !stl::is_trivially_destructible_v<Type>), "Unexpected policy");

        const auto *elem = static_cast<const Type *>(value.data());

        if constexpr(in_situ_v<Type>) {
            (value.mode == any_policy::embedded) ? elem->~Type() : (delete elem);
        } else if constexpr(stl::is_array_v<Type>) {
            delete[] elem;
        } else {
            delete elem;
        }
    }

    template<typename Type>
    decltype(auto) initialize([[maybe_unused]] auto &&...args) {
        using plain_type = stl::remove_cvref_t<Type>;

        if constexpr(stl::is_void_v<Type>) {
            vtable.op = basic_op<plain_type>;
            vtable.type = &type_id<plain_type>;
            underlying_type = type_hash<plain_type>::value();
            vtable.destroy = nullptr;
            mode = any_policy::empty;
            this->instance = nullptr;
        } else if constexpr(stl::is_lvalue_reference_v<Type>) {
            static_assert((stl::is_lvalue_reference_v<decltype(args)> && ...) && (sizeof...(args) == 1u), "Invalid arguments");
            // NOLINTNEXTLINE(bugprone-multi-level-implicit-pointer-conversion)
            this->instance = (stl::addressof(args), ...);
            vtable.op = basic_op<plain_type>;
            vtable.type = &type_id<plain_type>;
            underlying_type = type_hash<plain_type>::value();
            vtable.destroy = nullptr;
            using non_reference_type = stl::remove_reference_t<Type>;
            mode = stl::is_const_v<non_reference_type> ? any_policy::cref : any_policy::ref;
            return *static_cast<non_reference_type *>(const_cast<constness_as_t<void, non_reference_type> *>(this->instance));
        } else if constexpr(in_situ_v<plain_type>) {
            plain_type *elem = nullptr;

            if constexpr(stl::is_aggregate_v<plain_type> && (sizeof...(args) != 0u || !stl::is_default_constructible_v<plain_type>)) {
                elem = ::new(&this->buffer) plain_type{stl::forward<decltype(args)>(args)...};
            } else {
                // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-array-to-pointer-decay)
                elem = ::new(&this->buffer) plain_type(stl::forward<decltype(args)>(args)...);
            }

            if constexpr(stl::is_trivially_destructible_v<plain_type>) {
                vtable.destroy = nullptr;
            } else {
                vtable.destroy = &basic_deleter<plain_type>;
            }

            vtable.op = basic_op<plain_type>;
            vtable.type = &type_id<plain_type>;
            underlying_type = type_hash<plain_type>::value();
            mode = any_policy::embedded;
            return *elem;
        } else {
            plain_type *elem = nullptr;

            if constexpr(stl::is_aggregate_v<plain_type> && (sizeof...(args) != 0u || !stl::is_default_constructible_v<plain_type>)) {
                elem = new plain_type{stl::forward<decltype(args)>(args)...};
            } else if constexpr(stl::is_array_v<plain_type>) {
                static_assert(sizeof...(args) == 0u, "Invalid arguments");
                elem = new plain_type[stl::extent_v<plain_type>]();
            } else {
                elem = new plain_type(stl::forward<decltype(args)>(args)...);
            }

            this->instance = elem;
            vtable.op = basic_op<plain_type>;
            vtable.type = &type_id<plain_type>;
            underlying_type = type_hash<plain_type>::value();
            vtable.destroy = &basic_deleter<plain_type>;
            mode = any_policy::dynamic;
            return *elem;
        }
    }

    void invoke_deleter_if_exists() {
        if(vtable.destroy != nullptr) {
            vtable.destroy(*this);
        }
    }

public:
    /*! @brief Size of the internal buffer. */
    static constexpr auto length = Len;
    /*! @brief Alignment requirement. */
    static constexpr auto alignment = Align;

    /*! @brief Default constructor. */
    constexpr basic_any() noexcept
        : basic_any{stl::in_place_type<void>} {}

    /**
     * @brief Constructs a wrapper by directly initializing the new object.
     * @tparam Type Type of object to use to initialize the wrapper.
     * @param args Parameters to use to construct the instance.
     */
    template<typename Type>
    explicit basic_any(stl::in_place_type_t<Type>, auto &&...args)
        : base_type{} {
        initialize<Type>(stl::forward<decltype(args)>(args)...);
    }

    /**
     * @brief Constructs a wrapper taking ownership of the passed object.
     * @tparam Type Type of object to use to initialize the wrapper.
     * @param value A pointer to an object to take ownership of.
     */
    template<typename Type>
    requires (!stl::is_const_v<Type> && !stl::is_void_v<Type>)
    explicit basic_any(stl::in_place_t, Type *value)
        : base_type{} {
        if(value == nullptr) {
            initialize<void>();
        } else {
            initialize<Type &>(*value);
            vtable.destroy = &basic_deleter<Type>;
            mode = any_policy::dynamic;
        }
    }

    /**
     * @brief Constructs a wrapper from a given value.
     * @tparam Type Type of object to use to initialize the wrapper.
     * @param value An instance of an object to use to initialize the wrapper.
     */
    template<typename Type>
    requires (!stl::same_as<stl::remove_cvref_t<Type>, basic_any>)
    basic_any(Type &&value)
        : basic_any{stl::in_place_type<stl::decay_t<Type>>, stl::forward<Type>(value)} {}

    /**
     * @brief Copy constructor.
     * @param other The instance to copy from.
     */
    basic_any(const basic_any &other)
        : basic_any{} {
        other.vtable.op(request::copy, other, this);
    }

    /**
     * @brief Move constructor.
     * @param other The instance to move from.
     */
    basic_any(basic_any &&other) noexcept
        : base_type{},
          vtable{other.vtable},
          underlying_type{other.underlying_type},
          mode{other.mode} {
        if(other.mode == any_policy::embedded) {
            other.vtable.op(request::move, other, this);
        } else if(other.mode != any_policy::empty) {
            this->instance = stl::exchange(other.instance, nullptr);
        }
    }

    /*! @brief Frees the internal buffer, whatever it means. */
    ~basic_any() {
        invoke_deleter_if_exists();
    }

    /**
     * @brief Copy assignment operator.
     * @param other The instance to copy from.
     * @return This any object.
     */
    basic_any &operator=(const basic_any &other) {
        if(this != &other) {
            invoke_deleter_if_exists();
            initialize<void>();

            if(other) {
                other.vtable.op(request::copy, other, this);
            }
        }

        return *this;
    }

    /**
     * @brief Move assignment operator.
     * @param other The instance to move from.
     * @return This any object.
     */
    basic_any &operator=(basic_any &&other) noexcept {
        if(this != &other) {
            invoke_deleter_if_exists();

            if(other.mode == any_policy::embedded) {
                other.vtable.op(request::move, other, this);
            } else if(other.mode != any_policy::empty) {
                this->instance = stl::exchange(other.instance, nullptr);
            }

            vtable = other.vtable;
            underlying_type = other.underlying_type;
            mode = other.mode;
        }

        return *this;
    }

    /**
     * @brief Value assignment operator.
     * @param value An instance of an object to use to initialize the wrapper.
     * @return This any object.
     */
    // NOLINTNEXTLINE(cppcoreguidelines-c-copy-assignment-signature,misc-unconventional-assign-operator)
    basic_any &operator=(auto &&value)
    requires (!stl::same_as<stl::remove_cvref_t<decltype(value)>, basic_any>) {
        emplace<stl::decay_t<decltype(value)>>(stl::forward<decltype(value)>(value));
        return *this;
    }

    /**
     * @brief Returns false if a wrapper is empty, true otherwise.
     * @return False if the wrapper is empty, true otherwise.
     */
    [[nodiscard]] bool has_value() const noexcept {
        return (mode != any_policy::empty);
    }

    /**
     * @brief Returns false if the wrapper does not contain the expected type,
     * true otherwise.
     * @param req Expected type.
     * @return False if the wrapper does not contain the expected type, true
     * otherwise.
     */
    [[nodiscard]] bool has_value(const type_info &req) const noexcept {
        return (underlying_type == req.hash());
    }

    /**
     * @brief Returns false if the wrapper does not contain the expected type,
     * true otherwise.
     * @tparam Type Expected type.
     * @return False if the wrapper does not contain the expected type, true
     * otherwise.
     */
    template<cvref_unqualified Type>
    [[nodiscard]] bool has_value() const noexcept {
        return (underlying_type == type_hash<Type>::value()) || (vtable.type == static_cast<decltype(vtable.type)>(&type_id<Type>));
    }

    /**
     * @brief Returns the object type info if any, `type_id<void>()` otherwise.
     * @return The object type info if any, `type_id<void>()` otherwise.
     */
    [[nodiscard]] const type_info &info() const noexcept {
        return vtable.type();
    }

    /**
     * @brief Returns an opaque pointer to the contained instance.
     * @return An opaque pointer the contained instance, if any.
     */
    [[nodiscard]] const void *data() const noexcept {
        if constexpr(base_type::has_buffer) {
            return (mode == any_policy::embedded) ? &this->buffer : this->instance;
        } else {
            return this->instance;
        }
    }

    /**
     * @brief Returns an opaque pointer to the contained instance.
     * @return An opaque pointer the contained instance, if any.
     */
    [[nodiscard]] void *data() noexcept {
        return (mode == any_policy::cref) ? nullptr : const_cast<void *>(stl::as_const(*this).data());
    }

    /**
     * @brief Returns an opaque pointer to the contained instance.
     * @param req Expected type.
     * @return An opaque pointer the contained instance, if any.
     */
    [[nodiscard]] const void *data(const type_info &req) const noexcept {
        return has_value(req) ? data() : nullptr;
    }

    /**
     * @brief Returns an opaque pointer to the contained instance.
     * @param req Expected type.
     * @return An opaque pointer the contained instance, if any.
     */
    [[nodiscard]] void *data(const type_info &req) noexcept {
        return (mode == any_policy::cref) ? nullptr : const_cast<void *>(stl::as_const(*this).data(req));
    }

    /**
     * @brief Returns an opaque pointer to the contained instance.
     * @tparam Type Expected type.
     * @return An opaque pointer the contained instance, if any.
     */
    template<typename Type>
    [[nodiscard]] const Type *data() const noexcept {
        return has_value<stl::remove_const_t<Type>>() ? static_cast<const Type *>(data()) : nullptr;
    }

    /**
     * @brief Returns an opaque pointer to the contained instance.
     * @tparam Type Expected type.
     * @return An opaque pointer the contained instance, if any.
     */
    template<typename Type>
    [[nodiscard]] Type *data() noexcept {
        if constexpr(stl::is_const_v<Type>) {
            return stl::as_const(*this).template data<stl::remove_const_t<Type>>();
        } else {
            return (mode == any_policy::cref) ? nullptr : const_cast<Type *>(stl::as_const(*this).template data<stl::remove_const_t<Type>>());
        }
    }

    /**
     * @brief Replaces the contained object by creating a new instance directly.
     * @tparam Type Type of object to use to initialize the wrapper.
     * @param args Parameters to use to construct the instance.
     * @return A reference to the newly created object, if any.
     */
    template<typename Type>
    decltype(auto) emplace(auto &&...args) {
        invoke_deleter_if_exists();
        initialize<void>();
        return initialize<Type>(stl::forward<decltype(args)>(args)...);
    }

    /**
     * @brief Assigns a value to the contained object without replacing it.
     * @param other The value to assign to the contained object.
     * @return True in case of success, false otherwise.
     */
    bool assign(const basic_any &other) {
        if(other && (mode != any_policy::cref) && (underlying_type == other.underlying_type)) {
            return (vtable.op(request::assign, *this, other.data()) != nullptr);
        }

        return false;
    }

    /*! @copydoc assign */
    // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
    bool assign(basic_any &&other) {
        if(other && (mode != any_policy::cref) && (underlying_type == other.underlying_type)) {
            return (other.mode == any_policy::cref) ? (vtable.op(request::assign, *this, stl::as_const(other).data()) != nullptr) : (vtable.op(request::transfer, *this, other.data()) != nullptr);
        }

        return false;
    }

    /*! @brief Destroys contained object */
    void reset() {
        invoke_deleter_if_exists();
        initialize<void>();
    }

    /**
     * @brief Returns false if a wrapper is empty, true otherwise.
     * @return False if the wrapper is empty, true otherwise.
     */
    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }

    /**
     * @brief Checks if two wrappers differ in their content.
     * @param other Wrapper with which to compare.
     * @return False if the two objects differ in their content, true otherwise.
     */
    [[nodiscard]] bool operator==(const basic_any &other) const noexcept {
        if(other && (underlying_type == other.underlying_type)) {
            return (vtable.op(request::compare, *this, other.data()) != nullptr);
        }

        return (!*this && !other);
    }

    /**
     * @brief Aliasing constructor.
     * @return A wrapper that shares a reference to an unmanaged object.
     */
    [[nodiscard]] basic_any as_ref() noexcept {
        basic_any other = stl::as_const(*this).as_ref();
        other.mode = (has_value() && (mode != any_policy::cref)) ? any_policy::ref : mode;
        return other;
    }

    /*! @copydoc as_ref */
    [[nodiscard]] basic_any as_ref() const noexcept {
        basic_any other{};
        other.instance = data();
        other.vtable = vtable;
        other.vtable.destroy = nullptr;
        other.underlying_type = underlying_type;
        other.mode = has_value() ? any_policy::cref : mode;
        return other;
    }

    /**
     * @brief Returns true if a wrapper owns its object, false otherwise.
     * @return True if the wrapper owns its object, false otherwise.
     */
    [[nodiscard]] bool owner() const noexcept {
        return (mode == any_policy::dynamic || mode == any_policy::embedded);
    }

    /**
     * @brief Returns the current mode of an any object.
     * @return The current mode of the any object.
     */
    [[nodiscard]] any_policy policy() const noexcept {
        return mode;
    }

private:
    vtable_type vtable{};
    id_type underlying_type{};
    any_policy mode{};
};

/**
 * @brief Performs type-safe access to the contained object.
 * @tparam Type Type to which conversion is required.
 * @tparam Len Size of the buffer reserved for the small buffer optimization.
 * @tparam Align Alignment requirement.
 * @param data Target any object.
 * @return The element converted to the requested type.
 */
template<typename Type, stl::size_t Len, stl::size_t Align>
[[nodiscard]] stl::remove_const_t<Type> any_cast(const basic_any<Len, Align> &data) noexcept {
    const auto *const instance = any_cast<stl::remove_reference_t<Type>>(&data);
    ENTT_ASSERT(instance, "Invalid instance");
    return static_cast<Type>(*instance);
}

/*! @copydoc any_cast */
template<typename Type, stl::size_t Len, stl::size_t Align>
[[nodiscard]] stl::remove_const_t<Type> any_cast(basic_any<Len, Align> &data) noexcept {
    // forces const on non-reference types to make them work also with wrappers for const references
    auto *const instance = any_cast<stl::remove_reference_t<const Type>>(&data);
    ENTT_ASSERT(instance, "Invalid instance");
    return static_cast<Type>(*instance);
}

/*! @copydoc any_cast */
template<typename Type, stl::size_t Len, stl::size_t Align>
// NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
[[nodiscard]] stl::remove_const_t<Type> any_cast(basic_any<Len, Align> &&data) noexcept {
    if constexpr(stl::is_copy_constructible_v<stl::remove_cvref_t<Type>>) {
        if(auto *const instance = any_cast<stl::remove_reference_t<Type>>(&data); instance) {
            return static_cast<Type>(stl::move(*instance));
        }

        return any_cast<Type>(data);
    } else {
        auto *const instance = any_cast<stl::remove_reference_t<Type>>(&data);
        ENTT_ASSERT(instance, "Invalid instance");
        return static_cast<Type>(stl::move(*instance));
    }
}

/*! @copydoc any_cast */
template<typename Type, stl::size_t Len, stl::size_t Align>
[[nodiscard]] const Type *any_cast(const basic_any<Len, Align> *data) noexcept {
    return data->template data<stl::remove_const_t<Type>>();
}

/*! @copydoc any_cast */
template<typename Type, stl::size_t Len, stl::size_t Align>
[[nodiscard]] Type *any_cast(basic_any<Len, Align> *data) noexcept {
    if constexpr(stl::is_const_v<Type>) {
        // last attempt to make wrappers for const references return their values
        return any_cast<Type>(&stl::as_const(*data));
    } else {
        return data->template data<Type>();
    }
}

/**
 * @brief Constructs a wrapper from a given type, passing it all arguments.
 * @tparam Type Type of object to use to initialize the wrapper.
 * @tparam Len Size of the buffer reserved for the small buffer optimization.
 * @tparam Align Optional alignment requirement.
 * @param args Parameters to use to construct the instance.
 * @return A properly initialized wrapper for an object of the given type.
 */
template<typename Type, stl::size_t Len = basic_any<>::length, stl::size_t Align = basic_any<Len>::alignment>
[[nodiscard]] basic_any<Len, Align> make_any(auto &&...args) {
    return basic_any<Len, Align>{stl::in_place_type<Type>, stl::forward<decltype(args)>(args)...};
}

/**
 * @brief Forwards its argument and avoids copies for lvalue references.
 * @tparam Len Size of the buffer reserved for the small buffer optimization.
 * @tparam Align Optional alignment requirement.
 * @tparam Type Type of argument to use to construct the new instance.
 * @param value Parameter to use to construct the instance.
 * @return A properly initialized and not necessarily owning wrapper.
 */
template<stl::size_t Len = basic_any<>::length, stl::size_t Align = basic_any<Len>::alignment, typename Type>
[[nodiscard]] basic_any<Len, Align> forward_as_any(Type &&value) {
    return basic_any<Len, Align>{stl::in_place_type<Type &&>, stl::forward<Type>(value)};
}

} // namespace entt

#endif
