// <gold/bits/tuples/fold.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

// note: internal header

#pragma once
#ifndef __GOLD_BITS_TUPLES_FOLD_HPP
#define __GOLD_BITS_TUPLES_FOLD_HPP

#include <gold/pack>
#include <gold/bits/tuples/concepts.hpp>

namespace gold::tuples {

    namespace __cpo_access {

        /// tuples::__cpo_access::indices_for
        template <typename Tuple>
        using indices_for = std::make_index_sequence<__tuples::decayed_tuple_size<Tuple>>;

        /// tuples::__cpo_access::fold_fn
        // if Left == true, fold_left_*
        // otherwise, fold_right_*

        // if Seeded == true, fold_* (takes one initial argument)
        // otherwise, fold_*_first
        template <bool Left, bool Seeded>
        struct fold_fn {
          private:
            // call left
            template <std::size_t... Is, typename F, typename Tuple, typename... Init>
                requires (Left)
            static constexpr auto call(std::index_sequence<Is...>, F&& f, Tuple&& op, Init&&... init)
                noexcept(noexcept(gold::pack_fold_left(std::forward<F>(f), std::forward<Init>(init)..., tuples::get<Is>(std::forward<Tuple>(op))...)))
            -> decltype(gold::pack_fold_left(std::forward<F>(f), std::forward<Init>(init)..., tuples::get<Is>(std::forward<Tuple>(op))...))
            { return gold::pack_fold_left(std::forward<F>(f), std::forward<Init>(init)..., tuples::get<Is>(std::forward<Tuple>(op))...); }

            // call right
            template <std::size_t... Is, typename F, typename Tuple, typename... Init>
                requires (!Left)
            static constexpr auto call(std::index_sequence<Is...>, F&& f, Tuple&& op, Init&&... init)
                noexcept(noexcept(gold::pack_fold_right(std::forward<F>(f), tuples::get<Is>(std::forward<Tuple>(op))..., std::forward<Init>(init)...)))
            -> decltype(gold::pack_fold_right(std::forward<F>(f), tuples::get<Is>(std::forward<Tuple>(op))..., std::forward<Init>(init)...))
            { return gold::pack_fold_right(std::forward<F>(f), tuples::get<Is>(std::forward<Tuple>(op))..., std::forward<Init>(init)...); }

            // match argument count
            template <typename Tuple, typename... Init>
            static constexpr bool match_count =
                (sizeof...(Init) == (Seeded ? 1u : 0u)) &&
                (__tuples::decayed_tuple_size<Tuple> >= (Seeded ? 1u : 2u));

          public:
            template <typename F, tuples::tuple_like Tuple, std::move_constructible... Init>
                requires match_count<Tuple, Init...>
            static constexpr auto operator()(F&& f, Tuple&& op, Init... init)
                noexcept(noexcept(call(indices_for<Tuple>(), std::forward<F>(f), std::forward<Tuple>(op), std::forward<Init>(init)...)))
            -> decltype(call(indices_for<Tuple>(), std::forward<F>(f), std::forward<Tuple>(op), std::forward<Init>(init)...))
            { return call(indices_for<Tuple>(), std::forward<F>(f), std::forward<Tuple>(op), std::forward<Init>(init)...); }
        };

        using fold_left_fn = fold_fn<true, true>;
        using fold_left_first_fn = fold_fn<true, false>;
        using fold_right_fn = fold_fn<false, true>;
        using fold_right_last_fn = fold_fn<false, false>;

    } // namespace ____cpo_access

    inline namespace __cpo {

        /// tuples::fold_left_first
        inline constexpr __cpo_access::fold_left_first_fn fold_left_first {};

        /// tuples::fold_right_last
        inline constexpr __cpo_access::fold_right_last_fn fold_right_last {};

        /// tuples::fold_left
        inline constexpr __cpo_access::fold_left_fn fold_left {};

        /// tuples::fold_right
        inline constexpr __cpo_access::fold_right_fn fold_right {};

    } // inline namespace __cpo

} // namespace gold::tuples

#endif // __GOLD_BITS_TUPLES_FOLD_HPP
