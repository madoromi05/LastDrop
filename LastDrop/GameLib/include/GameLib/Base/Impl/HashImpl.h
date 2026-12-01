#ifndef INCLUDED_GAMELIB_HASHIMPL_H
#define INCLUDED_GAMELIB_HASHIMPL_H

#include "GameLib/Base/Hash.h"
#include "GameLib/Base/RefString.h"
#include <bit>
#include <cstdint>
#include <string>


namespace GameLib{

//標準版
template< class T > inline unsigned Hash< T >::value( const T& v, unsigned m ) const {
	const unsigned char* p = reinterpret_cast< const unsigned char* >( &v );
	unsigned h = 0;
	for ( int i = 0; i < sizeof( T ); ++i ){
		h *= 137;
		h += p[ i ];
	}
	h %= m;
	return h;
}

template< class T > inline bool Hash< T >::isEqual( const T& a, const T& b ) const {
	return ( a == b );
}

//ポインタ用特別版
template<> inline bool Hash< const char* >::isEqual( const char* const& a, const char* const& b ) const {
	const char* pa = a;
	const char* pb = b;

	while ( *pa == *pb ){ //片方が先に終わってしまう時も検出できる
		if ( *pa == '\0' ){ //ここまで等しくて同時に0になったってことは等しいってことだ
			return true;
		}
		++pa;
		++pb;
	}
	return false;
}

template<> inline bool Hash< const std::string* >::isEqual( const std::string* const& a, const std::string* const& b ) const {
	if ( a->size() != b->size() ){ //なくてもいいが、これで早く終われる可能性は高い
		return false;
	}
	//サイズは一緒
	const char* pa = a->c_str();
	const char* pb = b->c_str();

	while ( *pa == *pb ){ //片方が先に終わってしまう時も検出できる
		if ( *pa == '\0' ){ //ここまで等しくて同時に0になったってことは等しいってことだ
			return true;
		}
		++pa;
		++pb;
	}
	return false;
}

template<> inline bool Hash< const RefString* >::isEqual( const RefString* const& a, const RefString* const& b ) const {
	if ( a->size() != b->size() ){ //なくてもいいが、これで早く終われる可能性は高い
		return false;
	}
	//サイズは一緒
	const char* pa = a->get();
	const char* pb = b->get();

	while ( *pa == *pb ){ //片方が先に終わってしまう時も検出できる
		if ( *pa == '\0' ){ //ここまで等しくて同時に0になったってことは等しいってことだ
			return true;
		}
		++pa;
		++pb;
	}
	return false;
}

//特別バージョンを一通り用意
template<> inline unsigned Hash< int >::value( const int& v, unsigned m ) const {
	return static_cast< unsigned >( v ) % m;
}

template<> inline unsigned Hash< unsigned > ::value( const unsigned& v, unsigned m ) const {
	return v % m;
}

template<> inline unsigned Hash< long >::value( const long& v, unsigned m ) const {
	return static_cast< unsigned >( v ) % m;
}

template<> inline unsigned Hash< unsigned long >::value( const unsigned long& v, unsigned m ) const {
	return static_cast< unsigned >( v ) % m;
}

template<> inline unsigned Hash< short >::value( const short& v, unsigned m ) const {
	return v % m;
}

template<> inline unsigned Hash< unsigned short >::value( const unsigned short& v, unsigned m ) const {
	return v % m;
}

template<> inline unsigned Hash< char >::value( const char& v, unsigned m ) const {
	return v % m;
}

template<> inline unsigned Hash< unsigned char >::value( const unsigned char& v, unsigned m ) const {
	return v % m;
}

template<> inline unsigned Hash< float >::value( const float& v, unsigned m ) const {
	return std::bit_cast< std::uint32_t >( v ) % m;	// float のビットの並びを、そのまま 32 ビットの数として使う
}

template<> inline unsigned Hash< double >::value( const double& v, unsigned m ) const {
	constexpr int kHalfBits = 32;	// 64 ビットを下と上の 32 ビットに分けて混ぜる
	const std::uint64_t bits = std::bit_cast< std::uint64_t >( v );
	const std::uint32_t low = static_cast< std::uint32_t >( bits );
	const std::uint32_t high = static_cast< std::uint32_t >( bits >> kHalfBits );
	unsigned h = low * 137 + high;
	h %= m;
	return h;
}

template<> inline unsigned Hash< const char* >::value( const char* const& v, unsigned m ) const {
	const unsigned char* p = reinterpret_cast< const unsigned char* >( v );
	unsigned h = 0;
	for ( int i = 0; p[ i ] != '\0'; ++i ){
		h *= 137;
		h += p[ i ];
	}
	h %= m;
	return h;
}

template<> inline unsigned Hash< std::string >::value( const std::string& v, unsigned m ) const {
	const unsigned char* p = reinterpret_cast< const unsigned char* >( v.c_str() );
	unsigned h = 0;
	for ( int i = 0; p[ i ] != '\0'; ++i ){
		h *= 137;
		h += p[ i ];
	}
	h %= m;
	return h;
}

template<> inline unsigned Hash< const std::string* >::value( const std::string* const& v, unsigned m ) const {
	const unsigned char* p = reinterpret_cast< const unsigned char* >( v->c_str() );
	unsigned h = 0;
	for ( int i = 0; p[ i ] != '\0'; ++i ){
		h *= 137;
		h += p[ i ];
	}
	h %= m;
	return h;
}

template<> inline unsigned Hash< RefString >::value( const RefString& v, unsigned m ) const {
	const unsigned char* p = reinterpret_cast< const unsigned char* >( v.get() );
	unsigned h = 0;
	for ( int i = 0; i < v.size(); ++i ){
		h *= 137;
		h += p[ i ];
	}
	h %= m;
	return h;
}

template<> inline unsigned Hash< const RefString* >::value( const RefString* const& v, unsigned m ) const {
	const unsigned char* p = reinterpret_cast< const unsigned char* >( v->get() );
	unsigned h = 0;
	for ( int i = 0; i < v->size(); ++i ){
		h *= 137;
		h += p[ i ];
	}
	h %= m;
	return h;
}

} //namespace GameLib

#endif
