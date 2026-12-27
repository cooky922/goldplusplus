// <gold/bits/tuples/apply_each.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

// note: internal header

#pragma once
#ifndef __GOLD_BITS_TUPLES_APPLY_EACH_HPP
#define __GOLD_BITS_TUPLES_APPLY_EACH_HPP

#include <tuple>
#include <gold/bits/tuples/get.hpp>
#include <gold/bits/tuples/concepts.hpp>
#include <gold/bits/functional/invoke.hpp>

namespace gold::tuples {

    namespace __tuples {

        /// __tuples::index_seq_for_apply_each
        template <typename... Tuples>
        using index_seq_for_apply_each = std::make_index_sequence<__tuples::min_size<__tuples::decayed_tuple_size<Tuples>...>>;

        /// __tuples::apply_each_result_at
        template <std::size_t I, typename F, typename... Tuples>
        using apply_each_result_at = std::invoke_result_t<F, __tuples::get_result_t<Tuples, I>...>;

        /// __tuples::apply_each_at
        template <std::size_t I, typename F, typename... Tuples>
        constexpr __tuples::apply_each_result_at<I, F, Tuples...> apply_each_at(F&& f, Tuples&&... ops)
            noexcept(std::is_nothrow_invocable_v<F, __tuples::get_result_t<Tuples, I>...>)
        { return gold::invoke(std::forward<F>(f), tuples::get<I>(std::forward<Tuples>(ops))...); }

        /// __tuples::canonicalize_result_impl
        template <typename... Rs>
        struct canonicalize_result_impl {
            using type = std::conditional_t<(std::is_void_v<Rs> || ...), void, std::tuple<Rs...>>;
            static constexpr bool valid = std::is_void_v<type> || requires { type{std::declval<Rs>()...}; };
            static constexpr bool nothrow = std::is_void_v<type> || requires { { type{std::declval<Rs>()...} } noexcept; };
        };

    } // namespace __tuples

    namespace __cpo_access {

        /// __tuples::apply_each_fn
        struct apply_each_fn {
          private:
            template <typename F, typename... Tuples>
            static constexpr auto call(std::index_sequence<>, F&& f, Tuples&&...)
                noexcept(noexcept(gold::invoke(std::forward<F>(f))))
            -> decltype(gold::invoke(std::forward<F>(f)))
            { return gold::invoke(std::forward<F>(f)); }

            template <std::size_t... Is, typename F, typename... Tuples,
                      typename Out = __tuples::canonicalize_result_impl<__tuples::apply_each_result_at<Is, F, Tuples...>...>>
                requires (sizeof...(Is) > 0 && Out::valid)
            static constexpr auto call(std::index_sequence<Is...>, F&& f, Tuples&&... ops)
                noexcept(Out::nothrow && (noexcept(__tuples::apply_each_at<Is>(std::forward<F>(f), std::forward<Tuples>(ops)...)) && ...))
            {
                using R = typename Out::type;
                if constexpr (std::is_void_v<R>)
                    (static_cast<void>(__tuples::apply_each_at<Is>(std::forward<F>(f), std::forward<Tuples>(ops)...)), ...);
                else
                    return R{__tuples::apply_each_at<Is>(std::forward<F>(f), std::forward<Tuples>(ops)...)...};
            }

          public:
            template <typename F, tuples::tuple_like... Tuples, typename Seq = __tuples::index_seq_for_apply_each<Tuples...>>
            static constexpr auto operator()(F&& f, Tuples&&... ops)
                noexcept(noexcept(call(Seq(), std::forward<F>(f), std::forward<Tuples>(ops)...)))
            -> decltype(call(Seq(), std::forward<F>(f), std::forward<Tuples>(ops)...))
            { return call(Seq(), std::forward<F>(f), std::forward<Tuples>(ops)...); }
        };

    } // namespace __cpo_access

    inline namespace __cpo {

        /// tuples::apply_each
        inline constexpr __cpo_access::apply_each_fn apply_each {};

    } // inline namespace __cpo

    /// tuples::apply_each_result
    template <typename, typename...>
    struct apply_each_result {};

    template <typename F, typename... Tuples>
        requires requires { tuples::apply_each(std::declval<F>(), std::declval<Tuples>()...); }
    struct apply_each_result<F, Tuples...> {
        using type = decltype(tuples::apply_each(std::declval<F>(), std::declval<Tuples>()...));
    };

    /// tuples::apply_each_result_t
    template <typename F, tuples::tuple_like... Tuples>
        requires requires { tuples::apply_each(std::declval<F>(), std::declval<Tuples>()...); }
    using apply_each_result_t = apply_each_result<F, Tuples...>::type;

} // namespace gold::tuples

#endif // __GOLD_BITS_TUPLES_APPLY_EACH_HPP
