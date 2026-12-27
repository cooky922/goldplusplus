// <gold/bits/tuples/zip.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

// note: internal header

#pragma once
#ifndef __GOLD_BITS_TUPLES_ZIP_HPP
#define __GOLD_BITS_TUPLES_ZIP_HPP

#include <tuple>
#include <gold/bits/tuples/get.hpp>
#include <gold/bits/tuples/concepts.hpp>

namespace gold::tuples {

    namespace __tuples {

        /// __tuples::min_size
        template <std::size_t First, std::size_t... Rest>
        inline constexpr std::size_t min_size = [] {
            auto n = First;
            ((n = Rest < n ? Rest : n), ...);
            return n;
        }();

        /// __tuples::index_seq_for_zip
        template <typename... Tuples>
        using index_seq_for_zip = std::make_index_sequence<__tuples::min_size<__tuples::decayed_tuple_size<Tuples>...>>;

        /// __tuples::declared_element_t
        template <std::size_t I, typename Tuple>
        using declared_element_t = tuples::tuple_element_t<I, std::remove_cvref_t<Tuple>>;

        /// __tuples::zipped_element_impl
        template <std::size_t I, typename Tuple>
        consteval auto zipped_element_impl() {
            using D = __tuples::declared_element_t<I, Tuple>;
            if constexpr (std::is_reference_v<D>)
                return ^^D;
            else if constexpr (std::is_lvalue_reference_v<Tuple>)
                return ^^__tuples::get_result_t<Tuple, I>;
            else
                return ^^std::remove_reference_t<__tuples::get_result_t<Tuple, I>>;
        }

        /// __tuples::zipped_element_t
        template <std::size_t I, typename Tuple>
        using zipped_element_t = [: __tuples::zipped_element_impl<I, Tuple>() :];

        /// __tuples::get_zipped_element
        template <std::size_t I, typename Tuple>
        constexpr decltype(auto) get_zipped_element(Tuple&& op) noexcept {
            using D = __tuples::declared_element_t<I, Tuple>;
            if constexpr (std::is_rvalue_reference_v<D>)
                return static_cast<D>(tuples::get<I>(std::forward<Tuple>(op)));
            // array_like access uses operator[], which can yield T& even for
            // a temporary array. Own its values instead of borrowing them.
            else if constexpr (!std::is_reference_v<D> &&
                               !std::is_lvalue_reference_v<Tuple> &&
                               std::is_lvalue_reference_v<__tuples::get_result_t<Tuple, I>>)
                return std::move(tuples::get<I>(std::forward<Tuple>(op)));
            else
                return tuples::get<I>(std::forward<Tuple>(op));
        }

        /// __tuples::zipped_row
        template <std::size_t I, typename... Tuples, typename R = std::tuple<__tuples::zipped_element_t<I, Tuples>...>>
        constexpr auto zipped_row(Tuples&&... ops)
            noexcept(noexcept(R{__tuples::get_zipped_element<I>(std::forward<Tuples>(ops))...}))
        -> decltype(R{__tuples::get_zipped_element<I>(std::forward<Tuples>(ops))...})
        { return R{__tuples::get_zipped_element<I>(std::forward<Tuples>(ops))...}; }

    } // namespace __tuples

    namespace __cpo_access {

        /// __cpo_access::zip_fn
        struct zip_fn {
          private:
            template <std::size_t... Is, typename... Tuples,
                      typename R = std::tuple<decltype(__tuples::zipped_row<Is>(std::declval<Tuples>()...))...>>
            static constexpr auto call(std::index_sequence<Is...>, Tuples&&... tuples)
                noexcept(noexcept(R{__tuples::zipped_row<Is>(std::forward<Tuples>(tuples)...)...}))
            -> decltype(R{__tuples::zipped_row<Is>(std::forward<Tuples>(tuples)...)...})
            { return R{__tuples::zipped_row<Is>(std::forward<Tuples>(tuples)...)...}; }

          public:
            static constexpr std::tuple<> operator()() noexcept { return {}; }

            template <tuples::tuple_like Tuple>
                requires std::is_convertible_v<Tuple&&, std::decay_t<Tuple>>
            static constexpr std::decay_t<Tuple> operator()(Tuple&& op)
                noexcept(std::is_nothrow_convertible_v<Tuple&&, std::decay_t<Tuple>>)
            { return std::forward<Tuple>(op); }

            template <tuples::tuple_like... Tuples, typename Seq = __tuples::index_seq_for_zip<Tuples...>>
                requires (sizeof...(Tuples) >= 2)
            static constexpr auto operator()(Tuples&&... ops)
                noexcept(noexcept(call(Seq(), std::forward<Tuples>(ops)...)))
            -> decltype(call(Seq(), std::forward<Tuples>(ops)...))
            { return call(Seq(), std::forward<Tuples>(ops)...); }

        };

    } // namespace __cpo_access

    inline namespace __cpo {

        /// tuples::zip
        inline constexpr __cpo_access::zip_fn zip {};

    } // inline namespace __cpo

} // namespace gold::tuples

#endif // __GOLD_BITS_TUPLES_ZIP_HPP
