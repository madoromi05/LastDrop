#ifndef INCLUDED_GAMELIB_IBINARYSTREAM_H
#define INCLUDED_GAMELIB_IBINARYSTREAM_H

#include "GameLib/Base/RefString.h"

#include <cstdint>

namespace GameLib{

class RefString;

///バイナリファイルの読み込みを楽にするためのクラス
/*!
基本的にコピーは行わない。したがって、元の文字列は保持されている必要がある
*/
class IBinaryStream{
public:
	IBinaryStream( const char* );
	IBinaryStream( const char*, int size );
	IBinaryStream( const RefString& );
	~IBinaryStream();
	int read( char*, int size );	///戻り値は読めたバイト数
	///各種組み込み整数型用のバージョン。成功失敗は引数に返るが、渡さなければ何もしない
	///ファイルの並びのバイト数で読むので固定幅。残りが足りなければ 0 を返し、位置は進めない
	std::int32_t readInt( bool* succeeded = 0 );
	std::uint32_t readUnsigned( bool* succeeded = 0 );
	std::int16_t readShort( bool* succeeded = 0 );
	std::uint16_t readUnsignedShort( bool* succeeded = 0 );
	char readChar( bool* succeeded = 0 );
	unsigned char readUnsignedChar( bool* succeeded = 0 );

	bool isEnd() const;
	void setPosition( int = 0 );
	int position() const;
	int size() const;
private:
	bool canRead( int byteNumber, bool* succeeded ) const;	// 今の位置から byteNumber バイト残っているか。succeeded があれば結果も入れる
	const char* mBuffer;
	int mSize;
	int mPosition;
};

} //namespace GameLib

#endif