// <gold/bits/tuples/concat.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

// note: internal header

#pragma once
#ifndef __GOLD_BITS_TUPLES_CONCAT_HPP
#define __GOLD_BITS_TUPLES_CONCAT_HPP

#include <tuple>
#include <gold/bits/tuples/get.hpp>
#include <gold/bits/__util/mini_array.hpp>

namespace gold::tuples {

    namespace __tuples {

        /// __tuples::concat_size
        template <std::size_t... Ns>
        inline constexpr std::size_t concat_size = (0uz + ... + Ns);

        /// __tuples::concat_size_map
        template <typename... Tuples>
        inline constexpr std::size_t concat_size_map = __tuples::concat_size<__tuples::decayed_tuple_size<Tuples>...>;

        /// __tuples::index_seq_for_concat
        template <typename... Tuples>
        using index_seq_for_concat = std::make_index_sequence<__tuples::concat_size_map<Tuples...>>;

        /// __tuples::concat_index
        struct concat_index {
            std::size_t outer, inner;
        };

        /// __tuples::concat_indices
        template <std::size_t... Ns>
        inline constexpr auto concat_indices = [] {
            __util::mini_array<__tuples::concat_index, __tuples::concat_size<Ns...>> result {};
            std::size_t i = 0, k = 0;
            for (std::size_t n : __util::mini_array<std::size_t, sizeof...(Ns)>{Ns...}) {
                for (std::size_t j = 0; j < n; ++j)
                    result[k++] = {i, j};
                ++i;
            }
            return result;
        }();

        /// __tuples::concat_indices_map
        template <typename... Tuples>
        inline constexpr auto& concat_indices_map = __tuples::concat_indices<__tuples::decayed_tuple_size<Tuples>...>;

        /// __tuples::concat_element_t
        template <std::size_t K, typename... Tuples>
        using concat_element_t = tuples::tuple_element_t<
            __tuples::concat_indices_map<Tuples...>[K].inner,
            std::remove_cvref_t<Tuples...[__tuples::concat_indices_map<Tuples...>[K].outer]>
        >;

        /// __tuples::concat_result_impl
        template <typename... Tuples, std::size_t... Ks>
        auto concat_result_impl(std::index_sequence<Ks...>)
            -> std::tuple<__tuples::concat_element_t<Ks, Tuples...>...>;

        /// __tuples::concat_result_t
        template <typename... Tuples>
        using concat_result_t = decltype(__tuples::concat_result_impl<Tuples...>(__tuples::index_seq_for_concat<Tuples...>()));

    } // namespace __tuples

    namespace __cpo_access {

        /// __cpo_access::concat_fn
        struct concat_fn {
          private:
            template <std::size_t... Ks, typename... Tuples,
                      auto& Map  = __tuples::concat_indices_map<Tuples...>,
                      typename R = __tuples::concat_result_t<Tuples...>>
            static constexpr auto call(std::index_sequence<Ks...>, Tuples&&... ops)
                noexcept(noexcept(R{tuples::get<Map[Ks].inner>(std::forward<Tuples...[Map[Ks].outer]>(ops...[Map[Ks].outer]))...}))
            -> decltype(R{tuples::get<Map[Ks].inner>(std::forward<Tuples...[Map[Ks].outer]>(ops...[Map[Ks].outer]))...})
            { return R{tuples::get<Map[Ks].inner>(std::forward<Tuples...[Map[Ks].outer]>(ops...[Map[Ks].outer]))...}; }

          public:
            template <tuples::tuple_like... Tuples, typename Seq = __tuples::index_seq_for_concat<Tuples...>>
            static constexpr auto operator()(Tuples&&... ops)
                noexcept(noexcept(call(Seq(), std::forward<Tuples>(ops)...)))
            -> decltype(call(Seq(), std::forward<Tuples>(ops)...))
            { return call(Seq(), std::forward<Tuples>(ops)...); }
        };

    } // namespace __cpo_access

    inline namespace __cpo {

        /// tuples::concat
        inline constexpr __cpo_access::concat_fn concat {};

    } // inline namespace __cpo

} // namespace gold::tuples

#endif // __GOLD_BITS_TUPLES_CONCAT_HPP
