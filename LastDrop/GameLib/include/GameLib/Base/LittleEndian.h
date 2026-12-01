#ifndef INCLUDED_GAMELIB_BASE_LITTLEENDIAN_H
#define INCLUDED_GAMELIB_BASE_LITTLEENDIAN_H

#include <climits>
#include <cstdint>
#include <type_traits>

// ファイルのバイト列から、リトルエンディアン（下の桁のバイトが先）の符号なしの数を読む
// 1 バイトずつ組み立てるので、メモリの並び方にも、読む位置が 4 の倍数かにも関係なく読める
// .pak の目次・FileIO::InFile・IBinaryStream・DDS と TGA の頭が同じ読み方をするので、ここだけに書く
// 参考：https://en.cppreference.com/w/cpp/language/implicit_conversion.html （整数昇格）

namespace GameLib{

namespace LittleEndian{
	///bytes から sizeof( TUnsigned ) バイトを読む。bytes の先にそのバイト数が残っていること（ここでは確かめない）
	template< class TUnsigned > inline TUnsigned readUnsigned( const void* bytes ){
		static_assert( std::is_unsigned_v< TUnsigned >, "LittleEndian::readUnsigned : TUnsigned must be unsigned." );	// 符号付きで組み立てると、上のバイトが符号ビットに入る
		const unsigned char* p = static_cast< const unsigned char* >( bytes );
		TUnsigned r = 0;
		for ( int i = 0; i < static_cast< int >( sizeof( TUnsigned ) ); ++i ){
			r = static_cast< TUnsigned >( r | ( static_cast< TUnsigned >( p[ i ] ) << ( i * CHAR_BIT ) ) );	// 先に目的の型にしてからずらす。int のままだと 4 バイト目が符号ビットに入る
		}
		return r;
	}

	inline std::uint32_t readUint32( const void* bytes ){
		return readUnsigned< std::uint32_t >( bytes );
	}

	inline std::uint16_t readUint16( const void* bytes ){
		return readUnsigned< std::uint16_t >( bytes );
	}
}

} //namespace GameLib

#endif
