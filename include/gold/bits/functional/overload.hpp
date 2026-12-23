// <gold/bits/functional/overload.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

// note: internal header

#pragma once
#ifndef __GOLD_BITS_FUNCTIONAL_OVERLOAD_HPP
#define __GOLD_BITS_FUNCTIONAL_OVERLOAD_HPP

#include <gold/bits/constant_arg.hpp>
#include <gold/bits/functional/unref.hpp>

namespace gold {

    namespace __functional {

        /// __functional::maybe_wrap
        template <typename R, bool Noexcept, typename... Args>
            requires std::is_invocable_v<R(*)(Args...) noexcept(Noexcept), Args...>
        constexpr auto maybe_wrap(R (*fn)(Args...) noexcept(Noexcept)) noexcept {
            return [fn](Args... args) noexcept(std::is_nothrow_invocable_v<decltype(fn), Args...>) -> R {
                return fn(static_cast<Args&&>(args)...);
            };
        }

        template <auto Fn, typename R, bool Noexcept, typename... Args>
            requires std::is_invocable_v<decltype(Fn), Args...>
        constexpr auto wrap_function_ptr_impl(R(*)(Args...) noexcept(Noexcept)) noexcept {
            return [](Args... args) static noexcept(std::is_nothrow_invocable_v<decltype(Fn), Args...>) -> R {
                return Fn(static_cast<Args&&>(args)...);
            };
        }

        template <auto Fn>
            requires (std::is_pointer_v<decltype(Fn)> &&
                      Fn != nullptr &&
                      requires { wrap_function_ptr_impl<Fn>(Fn); })
        constexpr auto maybe_wrap(gold::constant_arg_t<Fn>) noexcept {
            return wrap_function_ptr_impl<Fn>(Fn);
        }

        /// __functional::is_tag_v
        template <typename>
        inline constexpr bool is_tag_v = false;

        template <auto V>
        inline constexpr bool is_tag_v<gold::constant_arg_t<V>> = true;

        template <typename F, typename T = std::remove_cvref_t<F>>
            requires (std::is_class_v<T> && !std::is_final_v<T> && !is_tag_v<T>)
        constexpr decltype(auto) maybe_wrap(F&& f) noexcept {
            return std::forward<F>(f);
        }

        /// __functional::maybe_wrap_result
        template <typename F>
        using maybe_wrap_result = std::remove_cvref_t<decltype(maybe_wrap(std::declval<F>()))>;

        /// __functional::distinct_types
        template <typename... Ts>
        inline constexpr bool distinct_types_v = [] consteval {
            using Info = decltype(^^int);
            constexpr std::size_t N = sizeof...(Ts);
            constexpr Info types[N] {^^Ts...};
            for (std::size_t i = 0; i < N; ++i)
                for (std::size_t j = i + 1; j < N; ++j)
                    if (types[i] == types[j])
                        return false;
            return true;
        }();

        /// __functional::is_ref_wrapper
        template <typename T>
        inline constexpr bool is_ref_wrapper_v = false;

        template <typename T>
        inline constexpr bool is_ref_wrapper_v<std::reference_wrapper<T>> = true;

        /// __functional::overload_candidates
        template <typename... Fs>
        struct overload_candidates : Fs... {
            using Fs::operator() ...;
        };

        /// __functional::overload
        template <typename... Fs>
        struct overload : overload_candidates<Fs...> {
            using Base = overload_candidates<Fs...>;
            using Base::operator();

            template <typename... Args>
                requires ((is_ref_wrapper_v<std::remove_cvref_t<Args>> || ...) &&
                           requires (const Base& fn, Args&&... args) { fn(gold::unwrap_ref(std::forward<Args>(args))...); })
            constexpr decltype(auto) operator()(Args&&... args) const
                noexcept(noexcept(std::declval<const Base&>()(gold::unwrap_ref(std::forward<Args>(args))...)))
            { return static_cast<const Base&>(*this)(gold::unwrap_ref(std::forward<Args>(args))...); }
        };

        /// __functional::overload_set
        template <typename... Fs>
        using overload_set = overload<maybe_wrap_result<Fs>...>;

        /// __functional::overloadable
        template <typename... Fs>
        concept overloadable = sizeof...(Fs) > 0 &&
            (requires (Fs&& fs) { maybe_wrap(std::forward<Fs>(fs)); } && ...) &&
             distinct_types_v<maybe_wrap_result<Fs>...> &&
             requires (Fs&&... fs) { overload_set<Fs...>{{maybe_wrap(std::forward<Fs>(fs))...}}; };

    } // namespace __functional

    // NOTE: no pointer to member is allowed
    /// make_overload
    template <typename... Fs>
        requires __functional::overloadable<Fs...>
    constexpr auto make_overload(Fs&&... fs)
        noexcept(noexcept(__functional::overload_set<Fs...>{{__functional::maybe_wrap(std::forward<Fs>(fs))...}}))
    { return __functional::overload_set<Fs...>{{__functional::maybe_wrap(std::forward<Fs>(fs))...}}; }

    // deleted overload
    void make_overload() = delete;

} // namespace gold

#endif // __GOLD_BITS_FUNCTIONAL_OVERLOAD_HPP
