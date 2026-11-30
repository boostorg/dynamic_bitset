//
// Copyright (C) 2018 James E. King III
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//

#include "boost/core/lightweight_test.hpp"
#include "boost/cstdint.hpp"
#include "boost/dynamic_bitset/detail/lowest_highest_bit.hpp"

int
main( int, char *[] )
{
    for ( boost::int32_t i = 0; i < 32; ++i ) {
        BOOST_TEST_EQ( i, boost::detail::dynamic_bitset_impl::lowest_bit( 1u << i ) );
    }

    BOOST_TEST_EQ( 2, boost::detail::dynamic_bitset_impl::lowest_bit( 123456788 ) );
    BOOST_TEST_EQ( 30, boost::detail::dynamic_bitset_impl::lowest_bit( static_cast< boost::int64_t >( 1507208177123328 ) ) );

    for ( boost::int32_t i = 0; i < 32; ++i ) {
        BOOST_TEST_EQ( i, boost::detail::dynamic_bitset_impl::highest_bit( 1u << i ) );
    }

    BOOST_TEST_EQ( 26, boost::detail::dynamic_bitset_impl::highest_bit( 123456788 ) );
    BOOST_TEST_EQ( 50, boost::detail::dynamic_bitset_impl::highest_bit( static_cast< boost::int64_t >( 1507208177123328 ) ) );
    BOOST_TEST_EQ( 0, boost::detail::dynamic_bitset_impl::highest_bit( static_cast< unsigned char >( 1 ) ) );
    BOOST_TEST_EQ( 7, boost::detail::dynamic_bitset_impl::highest_bit( static_cast< unsigned char >( 0x80 ) ) );
    BOOST_TEST_EQ( 15, boost::detail::dynamic_bitset_impl::highest_bit( static_cast< unsigned short >( 0x8000 ) ) );

    return boost::report_errors();
}
