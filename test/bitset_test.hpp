// -----------------------------------------------------------
//              Copyright (c) 2001 Jeremy Siek
//      Copyright (c) 2003-2006, 2008, 2025 Gennaro Prota
//             Copyright (c) 2014 Ahmed Charles
//            Copyright (c) 2014 Riccardo Marcangelo
//             Copyright (c) 2018 Evgeny Shulgin
//
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)
//
// -----------------------------------------------------------

#ifndef BOOST_BITSET_TEST_HPP_GP_20040319
#define BOOST_BITSET_TEST_HPP_GP_20040319

#include "boost/config.hpp"
#include "boost/container/small_vector.hpp"
#include "boost/core/lightweight_test.hpp"
#include "boost/dynamic_bitset/dynamic_bitset.hpp"
#include "boost/filesystem.hpp"
#include <algorithm>
#include <assert.h> // <cassert> is sometimes macro-guarded :-(
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

// Clang 15 and earlier can't compile the views of libstdc++, and
// Clang 16 can't compile the <ranges> header of libstdc++ 13 and later
// in C++23 mode. In those cases, we don't include <ranges>, and don't
// test the iterators with views.
#if defined( __clang__ ) && defined( _GLIBCXX_RELEASE ) \
    && ( __clang_major__ < 16 || ( __clang_major__ == 16 && _GLIBCXX_RELEASE >= 13 && __cplusplus > 202002L ) )
#    define BOOST_DYNAMIC_BITSET_TEST_NO_VIEWS
#endif

#if defined( __cpp_lib_ranges ) && ! defined( BOOST_DYNAMIC_BITSET_TEST_NO_VIEWS )
#    include <ranges>
#endif

template< typename T >
using small_vector = boost::container::small_vector< T, 8 >;

// The exception thrown by a throwing_iterator.
class iterator_exception
{
};

// An input iterator over an array of T, which throws an
// iterator_exception when it is incremented to the end of the array,
// i.e. after its last element has been read.
template< typename T >
class throwing_iterator
{
public:
    typedef std::input_iterator_tag iterator_category;
    typedef T                       value_type;
    typedef std::ptrdiff_t          difference_type;
    typedef const T *               pointer;
    typedef const T &               reference;

    throwing_iterator( const T * p, const T * end )
        : m_p( p ), m_end( end )
    {
    }

    reference
    operator*() const
    {
        return *m_p;
    }

    throwing_iterator &
    operator++()
    {
        if ( ++m_p == m_end ) {
            throw iterator_exception();
        }
        return *this;
    }

    friend bool
    operator==( const throwing_iterator & a, const throwing_iterator & b )
    {
        return a.m_p == b.m_p;
    }

    friend bool
    operator!=( const throwing_iterator & a, const throwing_iterator & b )
    {
        return ! ( a == b );
    }

private:
    const T * m_p;
    const T * m_end;
};

template< typename Block >
bool
nth_bit( Block num, std::size_t n )
{
#ifndef NDEBUG
    int block_width = std::numeric_limits< Block >::digits;
    assert( n < (std::size_t)block_width );
#endif

    return ( num >> n ) & 1;
}

// A long, 'irregular', string useful for various tests
std::string
get_long_string()
{
    const char * const p =
      //    6         5         4         3         2         1
      // 3210987654321098765432109876543210987654321098765432109876543210
        "1110011100011110000011110000011111110000000000000110101110000000"
        "1010101000011100011101010111110000101011111000001111100011100011"
        "0000000110000001000000111100000111100010101111111000000011100011"
        "1111111111111111111111111111111111111111111111111111111111111100"
        "1000001100000001111111111111110000000011111000111100001010100000"
        "101000111100011010101110011011000000010";

    return std::string( p );
}

class scoped_temp_file
{
public:
    scoped_temp_file()
        : m_path( boost::filesystem::unique_path() )
    {
    }

    scoped_temp_file( const scoped_temp_file & )             = delete;
    scoped_temp_file & operator=( const scoped_temp_file & ) = delete;

    ~scoped_temp_file()
    {
        boost::filesystem::remove( m_path );
    }

    const boost::filesystem::path &
    path() const
    {
        return m_path;
    }

private:
    boost::filesystem::path m_path;
};

template< typename Stream, typename Ch >
bool
is_one_or_zero( const Stream & s, Ch c )
{
    typedef typename Stream::traits_type Tr;
    const Ch                             zero = s.widen( '0' );
    const Ch                             one  = s.widen( '1' );

    return Tr::eq( c, one ) || Tr::eq( c, zero );
}
template< typename Stream, typename Ch >
bool
is_white_space( const Stream & s, Ch c )
{
    return std::isspace( c, s.getloc() );
}

template< typename Stream >
bool
has_flags( const Stream & s, std::ios::iostate flags )
{
    return ( s.rdstate() & flags ) != std::ios::goodbit;
}

// Tells whether a is a subset of b, by testing each bit.
template< typename Bitset >
bool
is_subset_bitwise( const Bitset & a, const Bitset & b )
{
    for ( std::size_t i = 0; i < a.size(); ++i ) {
        if ( a.test( i ) && ! b.test( i ) ) {
            return false;
        }
    }
    return true;
}

// constructors
//   default (can't do this generically)

template< typename Bitset >
struct bitset_test
{
    typedef typename Bitset::block_type Block;
    static constexpr int bits_per_block = Bitset::bits_per_block;

    // from an integer
    //
    // Note: this is templatized so that we check that the do-the-right-thing
    // constructor dispatch is working correctly: the first bitset below is
    // constructed from the arguments as they are, which selects the
    // constructor from a range of blocks if NumBits and Value are the same
    // type.
    //
    template< typename NumBits, typename Value >
    static void
    from_integer( NumBits num_bits, Value num )
    {
        typedef typename Bitset::size_type size_type;
        const size_type                    sz    = static_cast< size_type >( num_bits );
        const unsigned long long           value = static_cast< unsigned long long >( num );

        check_from_integer( Bitset( num_bits, num ), sz, value );
        check_from_integer( Bitset( sz, value ), sz, value );
    }

    static void
    check_from_integer( const Bitset & b, typename Bitset::size_type sz, unsigned long long value )
    {
        // b must have size sz, and:
        // - the first m bit positions must have the corresponding bit
        //   values in value (m being the smaller of sz and the width of
        //   unsigned long long)
        //
        // - any remaining bit positions must be zero
        //
        typedef typename Bitset::size_type size_type;
        const size_type                    ullong_width = std::numeric_limits< unsigned long long >::digits;
        const size_type                    m            = (std::min)( sz, ullong_width );

        BOOST_TEST( b.size() == sz );

        size_type i = 0;
        for ( ; i < m; ++i )
            BOOST_TEST( b.test( i ) == nth_bit( value, i ) );
        for ( ; i < sz; ++i )
            BOOST_TEST( b.test( i ) == 0 );
    }

    // from string
    //
    // Note: The corresponding function in dynamic_bitset (constructor
    // from a string) has several default arguments. Actually we don't
    // test the correct working of those defaults here (except for the
    // default of num_bits). I'm not sure what to do in this regard.
    //
    template< typename Ch, typename Tr, typename Al >
    static void
    from_string( const std::basic_string< Ch, Tr, Al > & str, std::size_t pos, std::size_t max_char, std::size_t num_bits = static_cast< std::size_t >( -1 ) )
    {
        std::size_t       rlen             = (std::min)( max_char, str.size() - pos );

        // The resulting size N of the bitset is num_bits, if
        // that is different from the default arg, rlen otherwise.
        // Put M = the smaller of N and rlen, then character
        // position pos + M - 1 corresponds to bit position zero.
        // Subsequent decreasing character positions correspond to
        // increasing bit positions.

        const bool        size_upon_string = num_bits == static_cast< std::size_t >( -1 );
        Bitset            b                = size_upon_string ? Bitset( str, pos, max_char )
                                                              : Bitset( str, pos, max_char, num_bits );

        const std::size_t actual_size      = size_upon_string ? rlen : num_bits;
        BOOST_TEST( b.size() == actual_size );
        std::size_t m = (std::min)( num_bits, rlen );
        std::size_t j;
        for ( j = 0; j < m; ++j )
            BOOST_TEST( b[ j ] == ( str[ pos + m - 1 - j ] == '1' ) );
        // If M < N, remaining bit positions are zero
        for ( ; j < actual_size; ++j )
            BOOST_TEST( b[ j ] == 0 );

        BOOST_TEST( Bitset( str.c_str() + pos, max_char, num_bits ) == b );
#if ! defined( BOOST_NO_CXX17_HDR_STRING_VIEW )
        BOOST_TEST( Bitset( std::basic_string_view< Ch, Tr >( str ).substr( pos, rlen ), num_bits ) == b );
#endif
    }

    static void
    iterate_forward( const Bitset & b )
    {
        std::ptrdiff_t i = 0;
        for ( auto it = b.begin(); it != b.end(); ++it ) {
            BOOST_TEST( *it == b[ i ] );
            ++i;
        }
    }

    static void
    iterate_backward( const Bitset & b )
    {
        std::ptrdiff_t i = static_cast< std::ptrdiff_t >( b.size() ) - 1;
        for ( auto it = b.rbegin(); it != b.rend(); ++it ) {
            BOOST_TEST( *it == b[ i ] );
            --i;
        }
    }

    static void
    iterator_operations( const Bitset & b )
    {
        if ( b.size() >= 1 ) {
            BOOST_TEST( *( b.end() - 1 ) == b[ b.size() - 1 ] );
            BOOST_TEST( b.begin() < b.end() );
            BOOST_TEST( b.begin() <= b.end() );
            BOOST_TEST( b.end() > b.begin() );
            BOOST_TEST( b.end() >= b.begin() );

            BOOST_TEST( b.rbegin() < b.rend() );
            BOOST_TEST( b.rbegin() <= b.rend() );
            BOOST_TEST( b.rend() > b.rbegin() );
            BOOST_TEST( b.rend() >= b.rbegin() );

            typename Bitset::const_iterator it = b.begin();
            it += b.size() / 2;
            BOOST_TEST( *it == b[ b.size() / 2 ] );
            it -= b.size() / 2;
            BOOST_TEST( *it == b[ 0 ] );
        } else {
            BOOST_TEST( b.begin() == b.end() );
            BOOST_TEST( b.rbegin() == b.rend() );
        }

        if ( b.size() > 1 ) {
            BOOST_TEST( *( b.begin() + 1 ) == b[ 1 ] );
            BOOST_TEST( *( 1 + b.begin() ) == b[ 1 ] );
            BOOST_TEST( *( b.end() - 1 ) == b[ b.size() - 1 ] );
        }

        BOOST_TEST( b.end() - b.begin() == static_cast< std::ptrdiff_t >( b.size() ) );
    }

    // Moves an iterator backward from end() by each distance in
    // [1, b.size()]. Some of the targets are the first bit of a block.
    static void
    iterator_backward_offsets( const Bitset & b )
    {
        const std::ptrdiff_t n = static_cast< std::ptrdiff_t >( b.size() );
        for ( std::ptrdiff_t k = 1; k <= n; ++k ) {
            BOOST_TEST( ( b.end() - k ) - b.begin() == n - k );
        }
    }

    // The iterators of the bitset wrap those of the underlying
    // container, and the standard requires value-initialized iterators
    // of a container to compare equal only since C++14.
    static void
    value_initialized_iterators()
    {
#if BOOST_CXX_VERSION >= 201402L
        typedef typename Bitset::iterator               iterator;
        typedef typename Bitset::const_iterator         const_iterator;
        typedef typename Bitset::reverse_iterator       reverse_iterator;
        typedef typename Bitset::const_reverse_iterator const_reverse_iterator;

        BOOST_TEST( iterator() == iterator() );
        BOOST_TEST( const_iterator() == const_iterator() );
        BOOST_TEST( const_iterator( iterator() ) == const_iterator() );
        BOOST_TEST( reverse_iterator() == reverse_iterator() );
        BOOST_TEST( const_reverse_iterator() == const_reverse_iterator() );
        BOOST_TEST( const_reverse_iterator( reverse_iterator() ) == const_reverse_iterator() );
#endif
    }

    // Gets const iterators from a non-const bitset, both by conversion
    // and via cbegin() and friends.
    static void
    const_iterators_of_non_const( const Bitset & b )
    {
        Bitset                                  c( b );
        const Bitset &                          cc  = c;
        typename Bitset::const_iterator         ci  = c.begin();
        typename Bitset::const_reverse_iterator cri = c.rbegin();

        BOOST_TEST( ci == cc.begin() );
        BOOST_TEST( typename Bitset::const_iterator( c.end() ) == cc.end() );
        BOOST_TEST( cri == cc.rbegin() );
        BOOST_TEST( typename Bitset::const_reverse_iterator( c.rend() ) == cc.rend() );
        if ( c.size() > 0 ) {
            BOOST_TEST( *ci == b[ 0 ] );
            BOOST_TEST( *cri == b[ b.size() - 1 ] );
        }

        typename Bitset::iterator it;
        it = c.end();
        ci = it;
        BOOST_TEST( ci == cc.end() );

        BOOST_TEST( c.cbegin() == cc.begin() );
        BOOST_TEST( c.cend() == cc.end() );
        BOOST_TEST( c.crbegin() == cc.rbegin() );
        BOOST_TEST( c.crend() == cc.rend() );
    }

    static void
    iterate_with_cbegin_and_crbegin( const Bitset & b )
    {
        typedef typename Bitset::const_iterator         const_iterator;
        typedef typename Bitset::const_reverse_iterator const_reverse_iterator;

        static_assert( std::is_same< decltype( b.cbegin() ), const_iterator >::value, "" );
        static_assert( std::is_same< decltype( b.crbegin() ), const_reverse_iterator >::value, "" );

        std::size_t i = 0;
        for ( const_iterator it = b.cbegin(); it != b.cend(); ++it, ++i ) {
            BOOST_TEST( *it == b[ i ] );
        }
        BOOST_TEST( i == b.size() );
        for ( const_reverse_iterator it = b.crbegin(); it != b.crend(); ++it ) {
            --i;
            BOOST_TEST( *it == b[ i ] );
        }
        BOOST_TEST( i == 0 );
    }

    // Writes through the iterators of a copy of b.
    static void
    write_through_iterators( const Bitset & b )
    {
        Bitset c( b );
        for ( typename Bitset::iterator it = c.begin(); it != c.end(); ++it ) {
            *it = ! *it;
        }
        BOOST_TEST( c == ~b );

        const typename Bitset::iterator first = c.begin();
        const std::ptrdiff_t            n     = static_cast< std::ptrdiff_t >( c.size() );
        for ( std::ptrdiff_t i = 0; i < n; ++i ) {
            first[ i ] = b[ static_cast< typename Bitset::size_type >( i ) ];
        }
        BOOST_TEST( c == b );
    }

    static void
    mutating_std_algorithms( const Bitset & b )
    {
        Bitset c( b );
        std::fill( c.begin(), c.end(), true );
        BOOST_TEST( c.all() );
        std::fill( c.rbegin(), c.rend(), false );
        BOOST_TEST( c.none() );
        BOOST_TEST( std::find( c.rbegin(), c.rend(), true ) == c.rend() );

        std::copy( b.begin(), b.end(), c.rbegin() );
        for ( std::size_t i = 0; i < b.size(); ++i ) {
            BOOST_TEST( c[ i ] == b[ b.size() - 1 - i ] );
        }
    }

    // Returns b with its bits in reverse order.
    static Bitset
    reversed( const Bitset & b )
    {
        Bitset r( b.size() );
        for ( std::size_t i = 0; i < b.size(); ++i ) {
            r[ i ] = b[ b.size() - 1 - i ];
        }
        return r;
    }

    // Returns b with its bits sorted in ascending order, i.e. with all
    // the zeros at the lowest positions.
    static Bitset
    sorted( const Bitset & b )
    {
        Bitset s( b.size() );
        for ( std::size_t i = b.size() - b.count(); i < s.size(); ++i ) {
            s[ i ] = true;
        }
        return s;
    }

    // Swaps the first and the last bit of a copy of b, which are made
    // different first, through named references and through the
    // references returned by operator[].
    static void
    swap_references( const Bitset & b )
    {
        if ( b.size() >= 2 ) {
            Bitset                     c( b );
            const std::size_t          last = c.size() - 1;
            const bool                 x    = ! c[ last ];
            typename Bitset::reference r0   = c[ 0 ];
            typename Bitset::reference r1   = c[ last ];
            r0                              = x;

            using std::swap;
            swap( r0, r1 );
            BOOST_TEST( c[ 0 ] == ! x && c[ last ] == x );
            swap( c[ 0 ], c[ last ] );
            BOOST_TEST( c[ 0 ] == x && c[ last ] == ! x );
            static_assert( noexcept( swap( r0, r1 ) ), "" );
        }
    }

    static void
    swapping_std_algorithms( const Bitset & b )
    {
        Bitset c( b );
        std::reverse( c.begin(), c.end() );
        BOOST_TEST( c == reversed( b ) );
        std::sort( c.begin(), c.end() );
        BOOST_TEST( c == sorted( b ) );

        if ( b.size() >= 2 ) {
            c = b;
            std::iter_swap( c.begin(), c.end() - 1 );
            BOOST_TEST( c[ 0 ] == b[ b.size() - 1 ] && c[ b.size() - 1 ] == b[ 0 ] );
        }
    }

    static void
    iterator_concepts()
    {
#if defined( __cpp_lib_ranges )
        typedef typename Bitset::iterator       iterator;
        typedef typename Bitset::const_iterator const_iterator;

        static_assert( std::random_access_iterator< iterator > );
        static_assert( std::random_access_iterator< const_iterator > );
        static_assert( std::random_access_iterator< typename Bitset::reverse_iterator > );
        static_assert( std::random_access_iterator< typename Bitset::const_reverse_iterator > );
        static_assert( std::sentinel_for< iterator, iterator > );
        static_assert( std::sentinel_for< const_iterator, const_iterator > );
        static_assert( std::ranges::range< const Bitset > );
        static_assert( std::ranges::random_access_range< Bitset > );
        static_assert( std::ranges::random_access_range< const Bitset > );
#endif
    }

    static void
    mutating_iterator_concepts()
    {
#if defined( __cpp_lib_ranges )
        typedef typename Bitset::iterator iterator;

        static_assert( std::indirectly_writable< iterator, bool > );
        static_assert( std::output_iterator< iterator, bool > );
        static_assert( std::ranges::output_range< Bitset, bool > );
        static_assert( std::indirectly_copyable< iterator, iterator > );
        static_assert( std::indirectly_swappable< iterator > );
        static_assert( std::permutable< iterator > );
        static_assert( std::sortable< iterator > );
        static_assert( std::swappable< typename Bitset::reference > );
#endif
    }

    // Uses the ranges algorithms which assign elements, with both a
    // const and a non-const source.
    static void
    assigning_ranges_algorithms( const Bitset & b )
    {
#if defined( __cpp_lib_ranges )
        Bitset c( b.size() );
        std::ranges::fill( c, true );
        BOOST_TEST( c.all() );
        std::ranges::fill( c.begin(), c.end(), false );
        BOOST_TEST( c.none() );
        std::ranges::copy( b, c.begin() );
        BOOST_TEST( c == b );

        Bitset d( ~b );
        std::ranges::copy( d, c.begin() );
        BOOST_TEST( c == ~b );
#else
        (void)b;
#endif
    }

    // Uses the ranges algorithms which swap elements.
    static void
    swapping_ranges_algorithms( const Bitset & b )
    {
#if defined( __cpp_lib_ranges )
        Bitset c( b );
        std::ranges::reverse( c );
        BOOST_TEST( c == reversed( b ) );
        std::ranges::sort( c );
        BOOST_TEST( c == sorted( b ) );

        if ( b.size() >= 2 ) {
            c = b;
            std::ranges::iter_swap( c.begin(), c.end() - 1 );
            BOOST_TEST( c[ 0 ] == b[ b.size() - 1 ] && c[ b.size() - 1 ] == b[ 0 ] );
            std::ranges::swap( c[ 0 ], c[ b.size() - 1 ] );
            BOOST_TEST( c == b );
        }
#else
        (void)b;
#endif
    }

    // Uses ranges algorithms and views on a const bitset.
    static void
    iterators_with_ranges( const Bitset & b )
    {
#if defined( __cpp_lib_ranges )
        const std::size_t first = b.find_first();
        const std::size_t found = first == Bitset::npos ? b.size() : first;
        BOOST_TEST( std::ranges::count( b, true ) == static_cast< std::ptrdiff_t >( b.count() ) );
        BOOST_TEST( std::ranges::find( b, true ) - b.begin() == static_cast< std::ptrdiff_t >( found ) );

#    if ! defined( BOOST_DYNAMIC_BITSET_TEST_NO_VIEWS )
        std::ranges::subrange< typename Bitset::iterator >       s;
        std::ranges::subrange< typename Bitset::const_iterator > cs;
        BOOST_TEST( s.empty() && cs.empty() );

        std::size_t i = b.size();
        for ( bool x : b | std::views::reverse ) {
            --i;
            BOOST_TEST( x == b[ i ] );
        }
        BOOST_TEST( i == 0 );
#    endif
#else
        (void)b;
#endif
    }

    // Compares and subtracts iterators and const_iterators into a copy
    // of b, and does the same with the corresponding reverse iterators.
    static void
    mixed_iterator_operations( const Bitset & b )
    {
        Bitset               c( b );
        const std::ptrdiff_t n = static_cast< std::ptrdiff_t >( c.size() );
        compare_mixed( c.begin(), c.cbegin(), 0 );
        compare_mixed( c.begin(), c.cend(), -n );
        compare_mixed( c.rend(), c.crbegin(), n );
    }

    // Checks all the comparisons between x and y, in both orders, and
    // their differences, given that x - y is expected to be d.
    template< typename Iterator, typename ConstIterator >
    static void
    compare_mixed( Iterator x, ConstIterator y, std::ptrdiff_t d )
    {
        BOOST_TEST( ( x == y ) == ( d == 0 ) );
        BOOST_TEST( ( y == x ) == ( d == 0 ) );
        BOOST_TEST( ( x != y ) == ( d != 0 ) );
        BOOST_TEST( ( y != x ) == ( d != 0 ) );
        BOOST_TEST( ( x < y ) == ( d < 0 ) );
        BOOST_TEST( ( y < x ) == ( d > 0 ) );
        BOOST_TEST( ( x <= y ) == ( d <= 0 ) );
        BOOST_TEST( ( y <= x ) == ( d >= 0 ) );
        BOOST_TEST( ( x > y ) == ( d > 0 ) );
        BOOST_TEST( ( y > x ) == ( d < 0 ) );
        BOOST_TEST( ( x >= y ) == ( d >= 0 ) );
        BOOST_TEST( ( y >= x ) == ( d <= 0 ) );
        BOOST_TEST( x - y == d );
        BOOST_TEST( y - x == -d );
    }

    // For a bitset whose underlying container provides only
    // bidirectional iterators: checks that its iterators work as
    // bidirectional iterators and don't provide the random-access
    // operations.
    static void
    bidirectional_iterators( const Bitset & b )
    {
        const std::ptrdiff_t n = static_cast< std::ptrdiff_t >( b.size() );
        Bitset               c( b );
        BOOST_TEST( std::distance( b.begin(), b.end() ) == n );
        BOOST_TEST( std::distance( c.begin(), c.end() ) == n );
        iterate_forward( b );
        iterate_backward( b );

        typename Bitset::iterator it = c.begin();
        std::advance( it, n );
        BOOST_TEST( it == c.end() );
        std::reverse( c.begin(), c.end() );
        BOOST_TEST( c == reversed( b ) );

        bidirectional_iterator_concepts();
        bidirectional_ranges( b );
    }

    static void
    bidirectional_iterator_concepts()
    {
#if defined( __cpp_lib_ranges )
        typedef typename Bitset::iterator       iterator;
        typedef typename Bitset::const_iterator const_iterator;

        static_assert( std::bidirectional_iterator< iterator > );
        static_assert( std::bidirectional_iterator< const_iterator > );
        static_assert( ! std::random_access_iterator< iterator > );
        static_assert( ! std::random_access_iterator< const_iterator > );
        static_assert( ! std::totally_ordered< iterator > );
        static_assert( ! std::totally_ordered< const_iterator > );
        static_assert( ! std::totally_ordered_with< iterator, const_iterator > );
        static_assert( ! std::sized_sentinel_for< iterator, iterator > );
        static_assert( ! std::sized_sentinel_for< const_iterator, const_iterator > );
        static_assert( ! std::sized_sentinel_for< const_iterator, iterator > );
        static_assert( ! std::sized_sentinel_for< typename Bitset::reverse_iterator, typename Bitset::reverse_iterator > );

        static_assert( ! requires( iterator i ) { i += 1; } );
        static_assert( ! requires( iterator i ) { i -= 1; } );
        static_assert( ! requires( iterator i ) { i + 1; } );
        static_assert( ! requires( iterator i ) { 1 + i; } );
        static_assert( ! requires( iterator i ) { i - 1; } );
        static_assert( ! requires( iterator i ) { i[ 1 ]; } );
        static_assert( ! requires( const_iterator i ) { i += 1; } );
        static_assert( ! requires( const_iterator i ) { i -= 1; } );
        static_assert( ! requires( const_iterator i ) { i + 1; } );
        static_assert( ! requires( const_iterator i ) { 1 + i; } );
        static_assert( ! requires( const_iterator i ) { i - 1; } );
        static_assert( ! requires( const_iterator i ) { i[ 1 ]; } );
#endif
    }

    // Checks that the ranges facilities work with the iterators, which
    // are only bidirectional.
    static void
    bidirectional_ranges( const Bitset & b )
    {
#if defined( __cpp_lib_ranges )
        const std::ptrdiff_t n = static_cast< std::ptrdiff_t >( b.size() );
        Bitset               c( b );
        BOOST_TEST( std::ranges::distance( b.begin(), b.end() ) == n );
        BOOST_TEST( std::ranges::distance( c.begin(), c.end() ) == n );
        BOOST_TEST( std::ranges::distance( c.begin(), c.cend() ) == n );

        typename Bitset::const_iterator it = b.begin();
        BOOST_TEST( std::ranges::advance( it, n + 1, b.end() ) == 1 );
        BOOST_TEST( it == b.end() );

        BOOST_TEST( std::ranges::equal( b.begin(), b.end(), c.begin(), c.end() ) );
        std::ranges::reverse( c );
        BOOST_TEST( c == reversed( b ) );
#else
        (void)b;
#endif
    }

    // For a bitset whose underlying container provides
    // LegacyRandomAccessIterators which don't model
    // std::random_access_iterator: checks that its iterators work as
    // random-access iterators, with both the classic algorithms and the
    // ranges ones.
    static void
    legacy_random_access_iterators( const Bitset & b )
    {
        const std::ptrdiff_t n = static_cast< std::ptrdiff_t >( b.size() );
        Bitset               c( b );
        BOOST_TEST( std::distance( b.begin(), b.end() ) == n );
        BOOST_TEST( std::distance( c.begin(), c.end() ) == n );

        typename Bitset::iterator it = c.begin();
        std::advance( it, n );
        BOOST_TEST( it == c.end() );
        typename Bitset::const_iterator cit = b.end();
        std::advance( cit, -n );
        BOOST_TEST( cit == b.begin() );

        iterator_operations( b );
        iterator_backward_offsets( b );
        mixed_iterator_operations( b );
        swapping_std_algorithms( b );
        iterators_with_ranges( b );
    }

    static void
    to_block_range( const Bitset & b /*, BlockOutputIterator result*/ )
    {
        typedef typename Bitset::size_type size_type;

        Block                              sentinel = 0xF0;
        int                                s        = 8; // number of sentinels (must be *even*)
        int                                offset   = s / 2;
        std::vector< Block >               v( b.num_blocks() + s, sentinel );

        boost::to_block_range( b, v.begin() + offset );

        assert( v.size() >= (size_type)s && ( s >= 2 ) && ( s % 2 == 0 ) );
        // check sentinels at both ends
        for ( int i = 0; i < s / 2; ++i ) {
            BOOST_TEST( v[ i ] == sentinel );
            BOOST_TEST( v[ v.size() - 1 - i ] == sentinel );
        }

        typename std::vector< Block >::const_iterator p = v.begin() + offset;
        for ( size_type n = 0; n < b.num_blocks(); ++n, ++p ) {
            for ( int i = 0; i < bits_per_block; ++i ) {
                size_type bit = n * bits_per_block + i;
                BOOST_TEST( nth_bit( *p, i ) == ( bit < b.size() ? b[ bit ] : 0 ) );
            }
        }
    }

    // TODO from_block_range (below) should be splitted
    static void
    from_block_range( const std::vector< Block > & blocks )
    {
        { // test constructor from block range
            Bitset      bset( blocks.begin(), blocks.end() );
            std::size_t n = blocks.size();
            for ( std::size_t b = 0; b < n; ++b ) {
                for ( int i = 0; i < bits_per_block; ++i ) {
                    std::size_t bit = b * bits_per_block + i;
                    BOOST_TEST( bset[ bit ] == nth_bit( blocks[ b ], i ) );
                }
            }
            BOOST_TEST( bset.size() == n * bits_per_block );
        }
        { // test boost::from_block_range
            const typename Bitset::size_type n = blocks.size();
            Bitset                           bset( n == 0 ? 0 : n * bits_per_block - 1 );
            boost::from_block_range( blocks.begin(), blocks.end(), bset );
            for ( std::size_t i = 0; i < bset.size(); ++i ) {
                std::size_t b = i / bits_per_block;
                int         j = i % bits_per_block;
                BOOST_TEST( bset[ i ] == nth_bit( blocks[ b ], j ) );
            }
            BOOST_TEST( n <= bset.num_blocks() );
        }
    }

    // Copies blocks into a bitset which has as many blocks and one unused
    // bit, through iterators which throw after the last block has been
    // written, and checks that the unused bit is zero anyway.
    // PRE: ! blocks.empty()
    static void
    from_block_range_throwing( const std::vector< Block > & blocks )
    {
        typedef throwing_iterator< Block > iterator;

        const Block * const                first = blocks.data();
        const Block * const                last  = first + blocks.size();
        Bitset                             b( blocks.size() * bits_per_block - 1 );
        Bitset                             expected( b.size() );
        boost::from_block_range( blocks.begin(), blocks.end(), expected );
        try {
            boost::from_block_range( iterator( first, last ), iterator( last, last ), b );
        } catch ( const iterator_exception & ) {
        }
        BOOST_TEST( b == expected );
    }

    // copy constructor (absent from std::bitset)
    static void
    copy_constructor( const Bitset & b )
    {
        Bitset copy( b );
        BOOST_TEST( b == copy );

        // Changes to the copy do not affect the original
        if ( b.size() > 0 ) {
            std::size_t pos = copy.size() / 2;
            copy.flip( pos );
            BOOST_TEST( copy[ pos ] != b[ pos ] );
        }
    }

    // copy assignment operator (absent from std::bitset)
    static void
    copy_assignment_operator( const Bitset & lhs, const Bitset & rhs )
    {
        Bitset         b( lhs );
        const Bitset & self( b ); // an alias, to avoid a self-assignment warning
        b = rhs;
        b = self; // self assignment check
        BOOST_TEST( b == rhs );

        // Changes to the copy do not affect the original
        if ( b.size() > 0 ) {
            std::size_t pos = b.size() / 2;
            b.flip( pos );
            BOOST_TEST( b[ pos ] != rhs[ pos ] );
        }
    }

    // Checks that max_size() is a whole number of blocks, and that the
    // difference of any two iterators is representable.
    static void
    max_size( const Bitset & b )
    {
        BOOST_TEST( b.max_size() > 0 );
        BOOST_TEST( b.max_size() >= b.size() );
        BOOST_TEST( b.max_size() % bits_per_block == 0 );
        BOOST_TEST( b.max_size() <= static_cast< std::uintmax_t >( ( std::numeric_limits< typename Bitset::difference_type >::max )() ) );
    }

    // move constructor (absent from std::bitset)
    static void
    move_constructor( const Bitset & b )
    {
        static_assert( std::is_nothrow_move_constructible< Bitset >::value == std::is_nothrow_move_constructible< typename Bitset::buffer_type >::value, "" );

        Bitset copy( b );
        Bitset b2( std::move( copy ) );
        BOOST_TEST( b2 == b );
        check_moved_from( copy );
    }

    // move assignment operator (absent from std::bitset)
    static void
    move_assignment_operator( const Bitset & lhs, const Bitset & rhs )
    {
        static_assert( std::is_nothrow_move_assignable< Bitset >::value == std::is_nothrow_move_assignable< typename Bitset::buffer_type >::value, "" );

        Bitset   b( lhs );
        Bitset   c( rhs );
        Bitset & self( b ); // an alias, to avoid a self-move warning
        b = std::move( c );
        b = std::move( self ); // self assignment check
        BOOST_TEST( b == rhs );
        check_moved_from( c );
    }

    // a moved-from bitset is empty, and usable as such
    static void
    check_moved_from( Bitset & b )
    {
        BOOST_TEST( b.size() == 0 );
        BOOST_TEST( b.num_blocks() == 0 );
        BOOST_TEST( b.count() == 0 );
        BOOST_TEST( b == Bitset() );

        b &= Bitset();
        BOOST_TEST( b.size() == 0 );

        b.push_back( true );
        BOOST_TEST( b.size() == 1 );
        BOOST_TEST( b.num_blocks() == 1 );
        BOOST_TEST( b.count() == 1 );

        b.resize( 3 * Bitset::bits_per_block );
        BOOST_TEST( b.num_blocks() == 3 );
        BOOST_TEST( b.count() == 1 );
    }

    static void
    swap( const Bitset & lhs, const Bitset & rhs )
    {
        // bitsets must be swapped
        Bitset copy1( lhs );
        Bitset copy2( rhs );
        copy1.swap( copy2 );

        BOOST_TEST( copy1 == rhs );
        BOOST_TEST( copy2 == lhs );

        for ( typename Bitset::size_type i = 0; i < lhs.size(); ++i ) {
            Bitset                     b1( lhs );
            Bitset                     b2( rhs );
            typename Bitset::reference ref = b1[ i ];
            const bool                 x   = ref;
            if ( i < b2.size() )
                b2[ i ] = ! x; // make sure b2[i] is different
            b1.swap( b2 );
            BOOST_TEST( b2[ i ] == x ); // now it must be equal
            // b2.flip( i );
            // Since we transformed the Allocator parameter into
            // AllocatorOrContainer, the following is no longer true (think e.g.
            // of boost::container::small_vector).
            // BOOST_TEST( ref == b2[ i ] ); // .. and ref must be into b2
            // BOOST_TEST( ref == ! x );
        }
    }

    static void
    resize( const Bitset & lhs )
    {
        Bitset b( lhs );

        // Test no change in size
        b.resize( lhs.size(), true);
        BOOST_TEST( b == lhs );
        b.resize( lhs.size(), false );
        BOOST_TEST( b == lhs );

        // Test increase in size with new bits to true
        b.resize( lhs.size() * 2, true );
        BOOST_TEST( b.size() == lhs.size() * 2 );

        std::size_t i;
        for ( i = 0; i < lhs.size(); ++i )
            BOOST_TEST( b[ i ] == lhs[ i ] );
        for ( ; i < b.size(); ++i )
            BOOST_TEST( b[ i ] == true );

        // Test decrease in size
        b.resize( lhs.size() );
        BOOST_TEST( b.size() == lhs.size() );
        for ( i = 0; i < lhs.size(); ++i )
            BOOST_TEST( b[ i ] == lhs[ i ] );

        // Test increase in size with new bits to false
        b.resize( lhs.size() * 2, false );
        BOOST_TEST( b.size() == lhs.size() * 2 );
        for ( i = 0; i < lhs.size(); ++i )
            BOOST_TEST( b[ i ] == lhs[ i ] );
        for ( ; i < b.size(); ++i )
            BOOST_TEST( b[ i ] == false );
    }

    static void
    clear( const Bitset & lhs )
    {
        Bitset b( lhs );
        b.clear();
        BOOST_TEST( b.size() == 0 );
    }

    static void
    pop_back( const Bitset & lhs )
    {
        Bitset b( lhs );
        b.pop_back();
        BOOST_TEST( b.size() == lhs.size() - 1 );
        for ( std::size_t i = 0; i < b.size(); ++i )
            BOOST_TEST( b[ i ] == lhs[ i ] );

        b.pop_back();
        BOOST_TEST( b.size() == lhs.size() - 2 );
        for ( std::size_t j = 0; j < b.size(); ++j )
            BOOST_TEST( b[ j ] == lhs[ j ] );
    }

    static void
    pop_front( const Bitset & lhs )
    {
        Bitset b( lhs );
        b.pop_front();
        BOOST_TEST( b.size() == lhs.size() - 1 );
        for ( std::size_t i = 0; i < b.size(); ++i )
            BOOST_TEST( b[ i ] == lhs[ i + 1 ] );
        
        b.pop_front();
        BOOST_TEST( b.size() == lhs.size() - 2 );
        for ( std::size_t j = 0; j < b.size(); ++j )
            BOOST_TEST( b[ j ] == lhs[ j + 2 ] );
    }
    
    static void
    append_bit( const Bitset & lhs )
    {
        Bitset b( lhs );
        b.push_back( true );
        BOOST_TEST( b.size() == lhs.size() + 1 );
        BOOST_TEST( b[ b.size() - 1 ] == true );
        for ( std::size_t i = 0; i < lhs.size(); ++i )
            BOOST_TEST( b[ i ] == lhs[ i ] );

        b.push_back( false );
        BOOST_TEST( b.size() == lhs.size() + 2 );
        BOOST_TEST( b[ b.size() - 1 ] == false );
        BOOST_TEST( b[ b.size() - 2 ] == true );
        for ( std::size_t j = 0; j < lhs.size(); ++j )
            BOOST_TEST( b[ j ] == lhs[ j ] );
    }

    static void
    prepend_bit( const Bitset & lhs )
    {
        Bitset b( lhs );
        b.push_front( true );
        BOOST_TEST( b.size() == lhs.size() + 1 );
        BOOST_TEST( b[ 0 ] == true );
        for ( std::size_t i = 0; i < lhs.size(); ++i )
            BOOST_TEST( b[ i + 1 ] == lhs[ i ] );
        b.push_front( false );
        BOOST_TEST( b.size() == lhs.size() + 2 );
        BOOST_TEST( b[ 0 ] == false );
        BOOST_TEST( b[ 1 ] == true );
        for ( std::size_t j = 0; j < lhs.size(); ++j )
            BOOST_TEST( b[ j + 2 ] == lhs[ j ] );
    }

    static void
    append_block( const Bitset & lhs )
    {
        Bitset b( lhs );
        Block  value( 128 );
        b.append( value );
        BOOST_TEST( b.size() == lhs.size() + bits_per_block );
        for ( int i = 0; i < bits_per_block; ++i )
            BOOST_TEST( b[ lhs.size() + i ] == nth_bit( value, i ) );
    }

    // Compares append( first, last ) with a sequence of append( Block )
    // calls. If T is not Block, this also tests that each element is
    // converted to Block before being shifted.
    template< typename T >
    static void
    append_block_range( const Bitset & lhs, const std::vector< T > & v )
    {
        Bitset b( lhs ), c( lhs );
        b.append( v.begin(), v.end() );
        for ( typename std::vector< T >::const_iterator i = v.begin();
              i != v.end();
              ++i )
            c.append( *i );
        BOOST_TEST( b == c );
    }

    static void
    append_block_range_input_iter( const Bitset & lhs )
    {
        if ( ! std::is_same< Block, unsigned char >::value ) {
            Bitset b( lhs ), c( lhs );
            std::istringstream ss( "1 2 3" );
            b.append( std::istream_iterator< Block >( ss ), std::istream_iterator< Block >() );
            c.append( 1 );
            c.append( 2 );
            c.append( 3 );
            BOOST_TEST( b == c );
        }
    }

    static void
    reference_traits()
    {
        typedef typename Bitset::reference reference;

        static_assert( std::is_trivially_copy_constructible< reference >::value, "" );
        static_assert( std::is_nothrow_copy_constructible< reference >::value, "" );
        static_assert( std::is_assignable< const reference &, bool >::value, "" );
#if defined( __cpp_lib_is_swappable )
        static_assert( std::is_nothrow_swappable< reference >::value, "" );
#endif
    }

    // operator[] and reference members
    // PRE: b[i] == bit_vec[i]
    static void
    operator_bracket( const Bitset & lhs, const std::vector< bool > & bit_vec )
    {
        Bitset      b( lhs );
        std::size_t i, j, k;

        // x = b[i]
        // x = ~b[i]
        for ( i = 0; i < b.size(); ++i ) {
            bool x = b[ i ];
            BOOST_TEST( x == bit_vec[ i ] );
            x = ~b[ i ];
            BOOST_TEST( x == ! bit_vec[ i ] );
        }
        Bitset prev( b );

        // b[i] = x
        for ( j = 0; j < b.size(); ++j ) {
            bool x = ! prev[ j ];
            b[ j ] = x;
            for ( k = 0; k < b.size(); ++k )
                if ( j == k )
                    BOOST_TEST( b[ k ] == x );
                else
                    BOOST_TEST( b[ k ] == prev[ k ] );
            b[ j ] = prev[ j ];
        }
        b.flip();

        // b[i] = b[j]
        for ( i = 0; i < b.size(); ++i ) {
            b[ i ] = prev[ i ];
            for ( j = 0; j < b.size(); ++j ) {
                if ( i == j )
                    BOOST_TEST( b[ j ] == prev[ j ] );
                else
                    BOOST_TEST( b[ j ] == ! prev[ j ] );
            }
            b[ i ] = ! prev[ i ];
        }

        // b[i].flip()
        for ( i = 0; i < b.size(); ++i ) {
            b[ i ].flip();
            for ( j = 0; j < b.size(); ++j ) {
                if ( i == j )
                    BOOST_TEST( b[ j ] == prev[ j ] );
                else
                    BOOST_TEST( b[ j ] == ! prev[ j ] );
            }
            b[ i ].flip();
        }
    }

    //===========================================================================
    // bitwise operators

    // bitwise and assignment

    // PRE: b.size() == rhs.size()
    static void
    and_assignment( const Bitset & b, const Bitset & rhs )
    {
        Bitset lhs( b );
        Bitset prev( lhs );
        lhs &= rhs;
        // Clears each bit in lhs for which the corresponding bit in rhs is
        // clear, and leaves all other bits unchanged.
        for ( std::size_t I = 0; I < lhs.size(); ++I )
            if ( rhs[ I ] == 0 )
                BOOST_TEST( lhs[ I ] == 0 );
            else
                BOOST_TEST( lhs[ I ] == prev[ I ] );
    }

    // PRE: b.size() == rhs.size()
    static void
    or_assignment( const Bitset & b, const Bitset & rhs )
    {
        Bitset lhs( b );
        Bitset prev( lhs );
        lhs |= rhs;
        // Sets each bit in lhs for which the corresponding bit in rhs is set, and
        // leaves all other bits unchanged.
        for ( std::size_t I = 0; I < lhs.size(); ++I )
            if ( rhs[ I ] == 1 )
                BOOST_TEST( lhs[ I ] == 1 );
            else
                BOOST_TEST( lhs[ I ] == prev[ I ] );
    }

    // PRE: b.size() == rhs.size()
    static void
    xor_assignment( const Bitset & b, const Bitset & rhs )
    {
        Bitset lhs( b );
        Bitset prev( lhs );
        lhs ^= rhs;
        // Flips each bit in lhs for which the corresponding bit in rhs is set,
        // and leaves all other bits unchanged.
        for ( std::size_t I = 0; I < lhs.size(); ++I )
            if ( rhs[ I ] == 1 )
                BOOST_TEST( lhs[ I ] == ! prev[ I ] );
            else
                BOOST_TEST( lhs[ I ] == prev[ I ] );
    }

    // PRE: b.size() == rhs.size()
    static void
    sub_assignment( const Bitset & b, const Bitset & rhs )
    {
        Bitset lhs( b );
        Bitset prev( lhs );
        lhs -= rhs;
        // Resets each bit in lhs for which the corresponding bit in rhs is set,
        // and leaves all other bits unchanged.
        for ( std::size_t I = 0; I < lhs.size(); ++I )
            if ( rhs[ I ] == 1 )
                BOOST_TEST( lhs[ I ] == 0 );
            else
                BOOST_TEST( lhs[ I ] == prev[ I ] );
    }

    // Checks &=, |=, ^= and -= when both operands are the same object.
    static void
    compound_assignments_to_self( const Bitset & b )
    {
        Bitset         lhs( b );
        const Bitset & rhs = lhs;
        lhs &= rhs;
        BOOST_TEST( lhs == b );
        lhs |= rhs;
        BOOST_TEST( lhs == b );
        lhs ^= rhs;
        BOOST_TEST( lhs.size() == b.size() && lhs.none() );
        lhs = b;
        lhs -= rhs;
        BOOST_TEST( lhs.size() == b.size() && lhs.none() );
    }

    static void
    shift_left_assignment( const Bitset & b, std::size_t pos )
    {
        Bitset lhs( b );
        Bitset prev( lhs );
        lhs <<= pos;
        // Replaces each bit at position I in lhs with the following value:
        // - If I < pos, the new value is zero
        // - If I >= pos, the new value is the previous value of the bit at
        //   position I - pos
        for ( std::size_t I = 0; I < lhs.size(); ++I )
            if ( I < pos )
                BOOST_TEST( lhs[ I ] == 0 );
            else
                BOOST_TEST( lhs[ I ] == prev[ I - pos ] );
    }

    static void
    shift_right_assignment( const Bitset & b, std::size_t pos )
    {
        Bitset lhs( b );
        Bitset prev( lhs );
        lhs >>= pos;
        // Replaces each bit at position I in lhs with the following value:
        // - If pos >= N - I, the new value is zero
        // - If pos < N - I, the new value is the previous value of the bit at
        //    position I + pos
        std::size_t N = lhs.size();
        for ( std::size_t I = 0; I < N; ++I )
            if ( pos >= N - I )
                BOOST_TEST( lhs[ I ] == 0 );
            else
                BOOST_TEST( lhs[ I ] == prev[ I + pos ] );
    }

    static void
    set_all( const Bitset & b )
    {
        Bitset lhs( b );
        lhs.set();
        for ( std::size_t I = 0; I < lhs.size(); ++I )
            BOOST_TEST( lhs[ I ] == 1 );
    }

    static void
    set_one( const Bitset & b, std::size_t pos, bool value )
    {
        Bitset      lhs( b );
        std::size_t N = lhs.size();
        if ( pos < N ) {
            Bitset prev( lhs );
            // Stores a new value in the bit at position pos in lhs.
            lhs.set( pos, value );
            BOOST_TEST( lhs[ pos ] == value );

            // All other values of lhs remain unchanged
            for ( std::size_t I = 0; I < N; ++I )
                if ( I != pos )
                    BOOST_TEST( lhs[ I ] == prev[ I ] );
        } else {
            // Not in range, doesn't satisfy precondition.
        }
    }

    static void
    set_segment( const Bitset & b, std::size_t pos, std::size_t len, bool value )
    {
        Bitset      lhs( b );
        std::size_t N = lhs.size();
        Bitset      prev( lhs );
        lhs.set( pos, len, value );
        for ( std::size_t I = 0; I < N; ++I ) {
            if ( I < pos || I >= pos + len )
                BOOST_TEST( lhs[ I ] == prev[ I ] );
            else
                BOOST_TEST( lhs[ I ] == value );
        }
    }

    static void
    reset_all( const Bitset & b )
    {
        Bitset lhs( b );
        // Resets all bits in lhs
        lhs.reset();
        for ( std::size_t I = 0; I < lhs.size(); ++I )
            BOOST_TEST( lhs[ I ] == 0 );
    }

    static void
    reset_one( const Bitset & b, std::size_t pos )
    {
        Bitset      lhs( b );
        std::size_t N = lhs.size();
        if ( pos < N ) {
            Bitset prev( lhs );
            lhs.reset( pos );
            // Resets the bit at position pos in lhs
            BOOST_TEST( lhs[ pos ] == 0 );

            // All other values of lhs remain unchanged
            for ( std::size_t I = 0; I < N; ++I )
                if ( I != pos )
                    BOOST_TEST( lhs[ I ] == prev[ I ] );
        } else {
            // Not in range, doesn't satisfy precondition.
        }
    }

    static void
    reset_segment( const Bitset & b, std::size_t pos, std::size_t len )
    {
        Bitset      lhs( b );
        std::size_t N = lhs.size();
        Bitset      prev( lhs );
        lhs.reset( pos, len );
        for ( std::size_t I = 0; I < N; ++I ) {
            if ( I < pos || I >= pos + len )
                BOOST_TEST( lhs[ I ] == prev[ I ] );
            else
                BOOST_TEST( ! lhs[ I ] );
        }
    }

    static void
    operator_flip( const Bitset & b )
    {
        Bitset lhs( b );
        Bitset x( lhs );
        BOOST_TEST( ~lhs == x.flip() );
    }

    static void
    flip_all( const Bitset & b )
    {
        Bitset      lhs( b );
        std::size_t N = lhs.size();
        Bitset      prev( lhs );
        lhs.flip();
        BOOST_TEST( lhs.size() == N );
        // Toggles all the bits in lhs
        for ( std::size_t I = 0; I < N; ++I )
            BOOST_TEST( lhs[ I ] == ! prev[ I ] );
    }

    static void
    flip_one( const Bitset & b, std::size_t pos )
    {
        Bitset      lhs( b );
        std::size_t N = lhs.size();
        if ( pos < N ) {
            Bitset prev( lhs );
            lhs.flip( pos );
            BOOST_TEST( lhs.size() == N );
            // Toggles the bit at position pos in lhs
            BOOST_TEST( lhs[ pos ] == ! prev[ pos ] );

            // All other values of lhs remain unchanged
            for ( std::size_t I = 0; I < N; ++I )
                if ( I != pos )
                    BOOST_TEST( lhs[ I ] == prev[ I ] );
        } else {
            // Not in range, doesn't satisfy precondition.
        }
    }

    static void
    flip_segment( const Bitset & b, std::size_t pos, std::size_t len )
    {
        Bitset      lhs( b );
        std::size_t N = lhs.size();
        Bitset      prev( lhs );
        lhs.flip( pos, len );
        for ( std::size_t I = 0; I < N; ++I ) {
            if ( I < pos || I >= pos + len )
                BOOST_TEST( lhs[ I ] == prev[ I ] );
            else
                BOOST_TEST( lhs[ I ] != prev[ I ] );
        }
    }

    // empty
    static void
    empty( const Bitset & b )
    {
        BOOST_TEST( b.empty() == ( b.size() == 0 ) );
    }

    // to_ulong()
    static void
    to_ulong( const Bitset & lhs )
    {
        typedef unsigned long result_type;
        std::size_t           n             = std::numeric_limits< result_type >::digits;
        std::size_t           sz            = lhs.size();

        bool                  will_overflow = false;
        for ( std::size_t i = n; i < sz; ++i ) {
            if ( lhs.test( i ) != 0 ) {
                will_overflow = true;
                break;
            }
        }
        if ( will_overflow ) {
            try {
                (void)lhs.to_ulong();
                BOOST_TEST( false ); // It should have thrown an exception
            } catch ( std::overflow_error & ex ) {
                // Good!
                BOOST_TEST( ! ! ex.what() );
            } catch ( ... ) {
                BOOST_TEST( false ); // threw the wrong exception
            }
        } else {
            result_type num = lhs.to_ulong();
            // Be sure the number is right
            if ( sz == 0 )
                BOOST_TEST( num == 0 );
            else {
                for ( std::size_t i = 0; i < sz; ++i )
                    BOOST_TEST( lhs[ i ] == ( i < n ? nth_bit( num, i ) : 0 ) );
            }
        }
    }

    // to_number<T>()
    template< typename T >
    static void
    to_number( const Bitset & lhs )
    {
        std::size_t n              = std::numeric_limits< T >::digits;
        std::size_t sz             = lhs.size();

        bool        will_overflow  = false;
        for ( std::size_t i = n; i < sz; ++i ) {
            if ( lhs.test( i ) != 0 ) {
                will_overflow = true;
                break;
            }
        }
        if ( will_overflow ) {
            try {
                (void)lhs.template to_number< T >();
                BOOST_TEST( false ); // It should have thrown an exception
            } catch ( std::overflow_error & ex ) {
                // Good!
                BOOST_TEST( ! ! ex.what() );
            } catch ( ... ) {
                BOOST_TEST( false ); // threw the wrong exception
            }
        } else {
            T num = lhs.template to_number< T >();
            // Be sure the number is right
            if ( sz == 0 )
                BOOST_TEST( num == 0 );
            else {
                for ( std::size_t i = 0; i < sz; ++i )
                    BOOST_TEST( lhs[ i ] == ( i < n ? nth_bit( num, i ) : 0 ) );
            }
        }
    }

    template< typename String >
    static void
    to_string_of_type( const Bitset & b )
    {
        typedef typename String::value_type Ch;

        const String                        str = b.template to_string< Ch >();
        BOOST_TEST( str.size() == b.size() );
        for ( std::size_t i = 0; i < b.size(); ++i )
            BOOST_TEST( str[ b.size() - 1 - i ] == Ch( b.test( i ) ? '1' : '0' ) );

        const String other_digits = b.template to_string< Ch >( Ch( 'x' ), Ch( 'y' ) );
        BOOST_TEST( other_digits.size() == b.size() );
        for ( std::size_t i = 0; i < b.size(); ++i )
            BOOST_TEST( other_digits[ b.size() - 1 - i ] == Ch( b.test( i ) ? 'y' : 'x' ) );

        // The deprecated namespace-scope to_string().
        String s;
        boost::to_string( b, s );
        BOOST_TEST( s == str );
    }

    static void
    to_string( const Bitset & b )
    {
        static_assert( std::is_same< decltype( b.to_string() ), std::string >::value, "" );
        to_string_of_type< std::string >( b );
        to_string_of_type< std::wstring >( b );
        to_string_of_type< std::u16string >( b );
        to_string_of_type< std::u32string >( b );
#if defined( __cpp_lib_char8_t ) && __cpp_lib_char8_t >= 201811L
        to_string_of_type< std::u8string >( b );
#endif
    }

    static void
    count( const Bitset & b )
    {
        std::size_t c      = b.count();
        std::size_t actual = 0;
        for ( std::size_t i = 0; i < b.size(); ++i )
            if ( b[ i ] )
                ++actual;
        BOOST_TEST( c == actual );
    }

    static void
    size( const Bitset & b )
    {
        BOOST_TEST( Bitset( b ).set().count() == b.size() );
    }

    static void
    capacity( const Bitset & lhs )
    {
        Bitset b( lhs );
        b.resize( 200 );
        BOOST_TEST( b.capacity() >= 200 );
    }

    static void
    reserve_test_one( const Bitset & lhs )
    {
        // empty bitset
        Bitset b( lhs );
        b.reserve( 16 );
        BOOST_TEST( b.capacity() >= 16 );
    }

    static void
    reserve_test_two( const Bitset & lhs )
    {
        // bitset constructed with size "100"
        Bitset b( lhs );
        BOOST_TEST( b.capacity() >= 100 );
        b.reserve( 60 );
        BOOST_TEST( b.size() == 100 );
        BOOST_TEST( b.capacity() >= 100 );
        b.reserve( 160 );
        BOOST_TEST( b.size() == 100 );
        BOOST_TEST( b.capacity() >= 160 );
    }

    static void
    shrink_to_fit_test_one( const Bitset & lhs )
    {
        // empty bitset
        Bitset b( lhs );
        b.shrink_to_fit();
        BOOST_TEST( b.size() == 0 );
        BOOST_TEST( b.capacity() == Bitset().capacity() );
    }

    static void
    shrink_to_fit_test_two( const Bitset & lhs )
    {
        // bitset constructed with size "100"
        Bitset b( lhs );
        b.shrink_to_fit();
        BOOST_TEST( b.capacity() >= 100 );
        BOOST_TEST( b.size() == 100 );
        b.reserve( 550 );
        BOOST_TEST( b.capacity() >= 550 );
        BOOST_TEST( b.size() == 100 );
        b.shrink_to_fit();
        BOOST_TEST( b.capacity() < 550 );
        BOOST_TEST( b.size() == 100 );
    }

    static void
    all( const Bitset & b )
    {
        BOOST_TEST( b.all() == ( b.count() == b.size() ) );
        bool result = true;
        for ( std::size_t i = 0; i < b.size(); ++i )
            if ( ! b[ i ] ) {
                result = false;
                break;
            }
        BOOST_TEST( b.all() == result );
    }

    static void
    any( const Bitset & b )
    {
        BOOST_TEST( b.any() == ( b.count() != 0 ) );
        bool result = false;
        for ( std::size_t i = 0; i < b.size(); ++i )
            if ( b[ i ] ) {
                result = true;
                break;
            }
        BOOST_TEST( b.any() == result );
    }

    static void
    none( const Bitset & b )
    {
        bool result = true;
        for ( std::size_t i = 0; i < b.size(); ++i ) {
            if ( b[ i ] ) {
                result = false;
                break;
            }
        }
        BOOST_TEST( b.none() == result );

        // sanity
        BOOST_TEST( b.none() == ! b.any() );
        BOOST_TEST( b.none() == ( b.count() == 0 ) );
    }

    static void
    subset( const Bitset & a, const Bitset & b )
    {
        BOOST_TEST( a.size() == b.size() ); // PRE

        if ( b.size() == 0 ) {
            // sanity
            BOOST_TEST( a.count() == 0 );
            BOOST_TEST( a.any() == false );
        }

        BOOST_TEST( a.is_subset_of( b ) == is_subset_bitwise( a, b ) );
    }

    static void
    proper_subset( const Bitset & a, const Bitset & b )
    {
        // PRE: a.size() == b.size()
        BOOST_TEST( a.size() == b.size() );

        // a is a proper subset of b iff it is a subset of b and b has
        // some bit that a doesn't have, i.e. b isn't a subset of a.
        const bool is_proper = is_subset_bitwise( a, b ) && ! is_subset_bitwise( b, a );
        if ( is_proper ) {
            // sanity
            BOOST_TEST( a.count() < b.count() );
            BOOST_TEST( b.any() );
        }

        BOOST_TEST( a.is_proper_subset_of( b ) == is_proper );
        if ( is_proper )
            BOOST_TEST( b.is_proper_subset_of( a ) != is_proper ); // antisymmetry
    }

    static void
    intersects( const Bitset & a, const Bitset & b )
    {
        bool                       have_intersection = false;

        typename Bitset::size_type m                 = a.size() < b.size() ? a.size() : b.size();
        for ( typename Bitset::size_type i = 0; i < m && ! have_intersection; ++i )
            if ( a[ i ] == true && b[ i ] == true )
                have_intersection = true;

        BOOST_TEST( a.intersects( b ) == have_intersection );
        // also check commutativity
        BOOST_TEST( b.intersects( a ) == have_intersection );
    }

    static void
    find_first( const Bitset & b, typename Bitset::size_type offset = 0, bool value = true )
    {
        const typename Bitset::size_type result = value
            ? b.find_first( offset )
            : b.find_first_off( offset );

        // find first bit with value `value` from offset onwards, if any
        typename Bitset::size_type i = offset;
        while ( i < b.size() && b[ i ] != value )
            ++i;

        if ( i >= b.size() )
            BOOST_TEST( result == Bitset::npos ); // not found;
        else {
            BOOST_TEST( result == i );
            BOOST_TEST( b.test( i ) == value );
        }
    }

    static void
    find_pos( const Bitset & b, typename Bitset::size_type pos, bool value = true )
    {
        find_first( b, pos, value);
        if ( value ) {
            BOOST_TEST( next_bit_on( b, pos ) == b.find_next( pos ) );
        } else {
            BOOST_TEST( next_bit_off( b, pos ) == b.find_next_off( pos ) );
        }
        find_previous( b, pos, value );
    }

    // Also checks find_last() or find_last_off(), if pos >= b.size().
    static void
    find_previous( const Bitset & b, typename Bitset::size_type pos, bool value = true )
    {
        typename Bitset::size_type i = pos < b.size() ? pos : b.size();
        while ( i > 0 && b[ i - 1 ] != value ) {
            --i;
        }
        const typename Bitset::size_type expected = i == 0 ? Bitset::npos : i - 1;

        BOOST_TEST( ( value ? b.find_previous( pos ) : b.find_previous_off( pos ) ) == expected );
        if ( pos >= b.size() ) {
            BOOST_TEST( ( value ? b.find_last() : b.find_last_off() ) == expected );
        }
    }

    static void
    operator_equal( const Bitset & a, const Bitset & b )
    {
        if ( a == b ) {
            for ( std::size_t I = 0; I < a.size(); ++I )
                BOOST_TEST( a[ I ] == b[ I ] );
        } else {
            if ( a.size() == b.size() ) {
                bool diff = false;
                for ( std::size_t I = 0; I < a.size(); ++I )
                    if ( a[ I ] != b[ I ] ) {
                        diff = true;
                        break;
                    }
                BOOST_TEST( diff );
            }
        }
    }

    static void
    operator_not_equal( const Bitset & a, const Bitset & b )
    {
        if ( a != b ) {
            if ( a.size() == b.size() ) {
                bool diff = false;
                for ( std::size_t I = 0; I < a.size(); ++I )
                    if ( a[ I ] != b[ I ] ) {
                        diff = true;
                        break;
                    }
                BOOST_TEST( diff );
            }
        } else {
            BOOST_TEST( a.size() == b.size() );
            for ( std::size_t I = 0; I < a.size(); ++I )
                BOOST_TEST( a[ I ] == b[ I ] );
        }
    }

    static bool
    less_than( const Bitset & a, const Bitset & b )
    {
        typedef typename Bitset::size_type size_type;

        size_type                          asize( a.size() );
        size_type                          bsize( b.size() );

        if ( ! bsize ) {
            return false;
        } else if ( ! asize ) {
            return true;
        } else {
            // Compare from most significant to least.

            size_type leqsize( std::min BOOST_PREVENT_MACRO_SUBSTITUTION( asize, bsize ) );
            size_type I;
            for ( I = 0; I < leqsize; ++I, --asize, --bsize ) {
                size_type i = asize - 1;
                size_type j = bsize - 1;

                if ( a[ i ] < b[ j ] )
                    return true;
                else if ( a[ i ] > b[ j ] )
                    return false;
                // if (a[i] = b[j]) skip to next
            }
            return a.size() < b.size();
        }
    }

    static typename Bitset::size_type
    next_bit_on( const Bitset & b, typename Bitset::size_type prev )
    {
        // helper function for find_next()
        //

        if ( b.none() == true || prev == Bitset::npos )
            return Bitset::npos;

        ++prev;

        if ( prev >= b.size() )
            return Bitset::npos;

        typename Bitset::size_type i = prev;
        while ( i < b.size() && b[ i ] == 0 )
            ++i;

        return i == b.size() ? Bitset::npos : i;
    }

    static typename Bitset::size_type
    next_bit_off( const Bitset & b, typename Bitset::size_type prev )
    {
        // helper function for find_pos()
        //
        
        if ( b.all() || prev == Bitset::npos ) {
            return Bitset::npos;
        }
        
        ++prev;
        
        if ( prev >= b.size() ) {
            return Bitset::npos;
        }
        
        typename Bitset::size_type i = prev;
        while ( i < b.size() && b[ i ] ) {
            ++i;
        }
        
        return i == b.size()
            ? Bitset::npos
            : i;
    }

    static void
    operator_less_than( const Bitset & a, const Bitset & b )
    {
        if ( less_than( a, b ) )
            BOOST_TEST( a < b );
        else
            BOOST_TEST( ! ( a < b ) );
    }

    static void
    operator_greater_than( const Bitset & a, const Bitset & b )
    {
        if ( less_than( a, b ) || a == b )
            BOOST_TEST( ! ( a > b ) );
        else
            BOOST_TEST( a > b );
    }

    static void
    operator_less_than_eq( const Bitset & a, const Bitset & b )
    {
        if ( less_than( a, b ) || a == b )
            BOOST_TEST( a <= b );
        else
            BOOST_TEST( ! ( a <= b ) );
    }

    static void
    operator_greater_than_eq( const Bitset & a, const Bitset & b )
    {
        if ( less_than( a, b ) )
            BOOST_TEST( ! ( a >= b ) );
        else
            BOOST_TEST( a >= b );
    }

    static void
    test_bit( const Bitset & b, std::size_t pos )
    {
        if ( pos < b.size() ) {
            // Compare against the underlying blocks.
            std::vector< Block > blocks( b.num_blocks() );
            boost::to_block_range( b, blocks.begin() );
            const Block block = blocks[ pos / bits_per_block ];
            BOOST_TEST( b.test( pos ) == nth_bit( block, pos % bits_per_block ) );
        } else {
            // Not in range, doesn't satisfy precondition.
        }
    }

    static void
    test_set_bit( const Bitset & b, std::size_t pos, bool value )
    {
        Bitset      lhs( b );
        std::size_t N = lhs.size();
        if ( pos < N ) {
            Bitset prev( lhs );
            // Stores a new value in the bit at position pos in lhs.
            BOOST_TEST( lhs.test_set( pos, value ) == prev[ pos ] );
            BOOST_TEST( lhs[ pos ] == value );

            // All other values of lhs remain unchanged
            for ( std::size_t I = 0; I < N; ++I )
                if ( I != pos )
                    BOOST_TEST( lhs[ I ] == prev[ I ] );
        } else {
            // Not in range, doesn't satisfy precondition.
        }
    }

    static void
    operator_shift_left( const Bitset & lhs, std::size_t pos )
    {
        Bitset x( lhs );
        BOOST_TEST( ( lhs << pos ) == ( x <<= pos ) );
    }

    static void
    operator_shift_right( const Bitset & lhs, std::size_t pos )
    {
        Bitset x( lhs );
        BOOST_TEST( ( lhs >> pos ) == ( x >>= pos ) );
    }

    static void
    extract( const Bitset & b, std::size_t pos, std::size_t len )
    {
        if ( pos > b.size() ) {
            // Doesn't satisfy the precondition.
            return;
        }
        const Bitset      r    = b.extract( pos, len );
        const std::size_t rlen = (std::min)( len, b.size() - pos );
        BOOST_TEST_EQ( r.size(), rlen );
        for ( std::size_t i = 0; i < rlen; ++i ) {
            BOOST_TEST( r[ i ] == b[ pos + i ] );
        }
    }

    static void
    at( const Bitset & lhs, const std::vector< bool > & bit_vec )
    {
        Bitset      b( lhs );
        std::size_t i, j, k;

        // x = b.at(i)
        // x = ~b.at(i)
        for ( i = 0; i < b.size(); ++i ) {
            bool x = b.at( i );
            BOOST_TEST( x == bit_vec.at( i ) );
            x = ~b.at( i );
            BOOST_TEST( x == ! bit_vec.at( i ) );
        }
        Bitset prev( b );

        // b.at(i) = x
        for ( j = 0; j < b.size(); ++j ) {
            bool x    = ! prev.at( j );
            b.at( j ) = x;
            for ( k = 0; k < b.size(); ++k )
                if ( j == k )
                    BOOST_TEST( b.at( k ) == x );
                else
                    BOOST_TEST( b.at( k ) == prev.at( k ) );
            b.at( j ) = prev.at( j );
        }
        b.flip();

        // b.at(i) = b.at(j)
        for ( i = 0; i < b.size(); ++i ) {
            b.at( i ) = prev.at( i );
            for ( j = 0; j < b.size(); ++j ) {
                if ( i == j )
                    BOOST_TEST( b.at( j ) == prev.at( j ) );
                else
                    BOOST_TEST( b.at( j ) == ! prev.at( j ) );
            }
            b.at( i ) = ! prev.at( i );
        }

        // b.at(i).flip()
        for ( i = 0; i < b.size(); ++i ) {
            b.at( i ).flip();
            for ( j = 0; j < b.size(); ++j ) {
                if ( i == j )
                    BOOST_TEST( b.at( j ) == prev.at( j ) );
                else
                    BOOST_TEST( b.at( j ) == ! prev.at( j ) );
            }
            b.at( i ).flip();
        }

        // b.at(b.size())
        try {
            b.at( b.size() );
            BOOST_TEST( false ); // It should have thrown an exception
        } catch ( const std::out_of_range & ex ) {
            // Good!
            BOOST_TEST( ! ! ex.what() );
        } catch ( ... ) {
            BOOST_TEST( false ); // threw the wrong exception
        }
    }

    // operator|
    static void
    operator_or( const Bitset & lhs, const Bitset & rhs )
    {
        Bitset x( lhs );
        BOOST_TEST( ( lhs | rhs ) == ( x |= rhs ) );
    }

    // operator&
    static void
    operator_and( const Bitset & lhs, const Bitset & rhs )
    {
        Bitset x( lhs );
        BOOST_TEST( ( lhs & rhs ) == ( x &= rhs ) );
    }

    // operator^
    static void
    operator_xor( const Bitset & lhs, const Bitset & rhs )
    {
        Bitset x( lhs );
        BOOST_TEST( ( lhs ^ rhs ) == ( x ^= rhs ) );
    }

    // operator-
    static void
    operator_sub( const Bitset & lhs, const Bitset & rhs )
    {
        Bitset x( lhs );
        BOOST_TEST( ( lhs - rhs ) == ( x -= rhs ) );
    }

    //------------------------------------------------------------------------------
    //                               I/O TESTS
    // The following tests assume the results of extraction (i.e.: contents,
    // state and width of is, contents of b) only depend on input (the string
    // str). In other words, they don't consider "unexpected" errors such as
    // stream corruption or out of memory. The reason is simple: if e.g. the
    // stream buffer throws, the stream layer may eat the exception and
    // transform it into a badbit. But we can't trust the stream state here,
    // because one of the things that we want to test is exactly whether it
    // is set correctly. Similarly for insertion.
    //
    // To provide for these cases would require that the test functions know
    // in advance whether the stream buffer and/or allocations will fail, and
    // when; that is, we should write both a special allocator and a special
    // stream buffer capable of throwing "on demand" and pass them here.

    // Seems overkill for these kinds of unit tests.
    //-------------------------------------------------------------------------

    // operator<<( [basic_]ostream,
    template< typename Stream >
    static void
    stream_inserter( const Bitset & b, Stream & s, const char * file_name )
    {
        typedef typename Stream::char_type       char_type;
        typedef std::basic_string< char_type >   string_type;
        typedef std::basic_ifstream< char_type > corresponding_input_stream_type;

        std::ios::iostate                        except = s.exceptions();

        typedef typename Bitset::size_type       size_type;
        std::streamsize                          w               = s.width();
        char_type                                fill_char       = s.fill();
        std::ios::iostate                        oldstate        = s.rdstate();
        bool                                     stream_was_good = s.good();

        bool                                     did_throw       = false;
        try {
            s << b;
        } catch ( const std::ios_base::failure & ) {
            BOOST_TEST( ( except & s.rdstate() ) != 0 );
            did_throw = true;
        } catch ( ... ) {
            did_throw = true;
        }

        BOOST_TEST( did_throw || ! stream_was_good || ( s.width() == 0 ) );

        if ( ! stream_was_good ) {
            BOOST_TEST( s.good() == false );

            // this should actually be oldstate == s.rdstate()
            // but some implementations add badbit in the
            // sentry constructor
            //
            BOOST_TEST( ( oldstate & s.rdstate() ) == oldstate );
            BOOST_TEST( s.width() == w );
        } else {
            if ( ! did_throw )
                BOOST_TEST( s.width() == 0 );

            size_type         total_len = w <= 0 || static_cast< size_type >( w ) < b.size() ? b.size() : static_cast< size_type >( w );
            const string_type padding( total_len - b.size(), fill_char );
            string_type       expected = b.template to_string< char_type >();
            if ( ( s.flags() & std::ios::adjustfield ) != std::ios::left )
                expected = padding + expected;
            else
                expected = expected + padding;

            assert( expected.length() == total_len );

            // close, and reopen the file stream to verify contents
            s.close();
            corresponding_input_stream_type is( file_name );
            string_type                     contents;
            std::getline( is, contents, char_type() );
            BOOST_TEST( contents == expected );
        }
    }

    // operator>>( [basic_]istream
    template< typename Stream, typename String >
    static void
    stream_extractor( Bitset & b, Stream & is, const String & str )
    {
        // save necessary info then do extraction
        //
        const std::streamsize   w = is.width();
        Bitset                  a_copy( b );
        bool                    stream_was_good       = is.good();

        bool                    did_throw             = false;

        const std::ios::iostate except                = is.exceptions();
        try {
            is >> b;
        } catch ( const std::ios::failure & ) {
            did_throw = true;
        }

        // postconditions
        BOOST_TEST( except == is.exceptions() ); // paranoid
        //------------------------------------------------------------------

        // postconditions
        BOOST_TEST( b.size() <= b.max_size() );
        if ( w > 0 )
            BOOST_TEST( b.size() <= static_cast< typename Bitset::size_type >( w ) );

        // throw if and only if required
        const bool exceptional_state = has_flags( is, is.exceptions() );
        BOOST_TEST( exceptional_state == did_throw );

        typedef typename String::size_type  size_type;
        typedef typename String::value_type Ch;
        size_type                           after_digits = 0;

        if ( ! stream_was_good ) {
            BOOST_TEST( has_flags( is, std::ios::failbit ) );
            BOOST_TEST( b == a_copy );
            BOOST_TEST( is.width() == ( did_throw ? w : 0 ) );
        } else {
            // stream was good(), parse the string;
            // it may contain three parts, all of which are optional
            // {spaces}   {digits}   {non-digits}
            //        opt        opt            opt
            //
            // The values of b.max_size() and is.width() may lead to
            // ignore part of the digits, if any.

            size_type pos = 0;
            size_type len = str.length();
            // {spaces}
            for ( ; pos < len && is_white_space( is, str[ pos ] ); ++pos ) {
            }
            size_type                        after_spaces = pos;
            // {digits} or part of them
            const typename Bitset::size_type max_digits =
                w > 0 && static_cast< typename Bitset::size_type >( w ) < b.max_size()
                    ? static_cast< typename Bitset::size_type >( w )
                    : b.max_size();

            for ( ; pos < len && ( pos - after_spaces ) < max_digits; ++pos ) {
                if ( ! is_one_or_zero( is, str[ pos ] ) )
                    break;
            }
            after_digits         = pos;
            size_type num_digits = after_digits - after_spaces;

            // eofbit
            if ( ( after_digits == len && max_digits > num_digits ) )
                BOOST_TEST( has_flags( is, std::ios::eofbit ) );
            else
                BOOST_TEST( ! has_flags( is, std::ios::eofbit ) );

            // failbit <=> there are no digits, except for the library
            // issue explained below.
            //
            if ( num_digits == 0 ) {
                if ( after_digits == len && ( is.exceptions() & std::ios::eofbit ) != std::ios::goodbit ) {
                    // This is a special case related to library issue 195:
                    // reaching eof when skipping whitespaces in the sentry ctor.
                    // The resolution says the sentry constructor should set *both*
                    // eofbit and failbit; but many implementations deliberately
                    // set eofbit only. See for instance:
                    //  http://gcc.gnu.org/ml/libstdc++/2000-q1/msg00086.html
                    //
                    BOOST_TEST( did_throw );

                } else {
                    BOOST_TEST( has_flags( is, std::ios::failbit ) );
                }
            } else
                BOOST_TEST( ! has_flags( is, std::ios::failbit ) );

            if ( num_digits == 0 && after_digits == len ) {
                BOOST_TEST( b == a_copy );
            } else {
                String sub = str.substr( after_spaces, num_digits );
                BOOST_TEST( b == Bitset( sub ) );
            }

            // check width
            BOOST_TEST( is.width() == 0 || ( after_digits == len && num_digits == 0 && did_throw ) );
        }

        // clear the stream to allow further reading then
        // retrieve any remaining chars with a single getline()
        is.exceptions( std::ios::goodbit );
        is.clear();
        String remainder;
        std::getline( is, remainder, Ch() );
        if ( stream_was_good )
            BOOST_TEST( remainder == str.substr( after_digits ) );
        else
            BOOST_TEST( remainder == str );
    }
};

#endif // include guard
