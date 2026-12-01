#include "GameLib/Base/IBinaryStream.h"
#include "GameLib/Base/LittleEndian.h"

namespace GameLib{

namespace{
	const int kInt32Bytes = static_cast< int >( sizeof( std::uint32_t ) );
	const int kInt16Bytes = static_cast< int >( sizeof( std::uint16_t ) );
	const int kCharBytes = static_cast< int >( sizeof( char ) );
}

IBinaryStream::IBinaryStream( const char* s ) : mBuffer( s ), mSize( 0 ), mPosition( 0 ){
	if ( s ){
		while ( *s ){
			++mSize;
			++s;
		}
	}
}

IBinaryStream::IBinaryStream( const char* s, int size ) : mBuffer( s ), mSize( size ), mPosition( 0 ){
}

IBinaryStream::IBinaryStream( const RefString& s ) : 
mBuffer( s.get() ), 
mSize( s.size() ), 
mPosition( 0 ){
}

IBinaryStream::~IBinaryStream(){
	mBuffer = 0;
	mSize = mPosition = 0;
}

int IBinaryStream::read( char* dst, int size ){
	if ( size > mSize - mPosition ){
		size = mSize - mPosition;
	}
	for ( int i = 0; i < size; ++i ){
		dst[ i ] = mBuffer[ mPosition + i ];
	}
	mPosition += size;
	return size;
}

std::int32_t IBinaryStream::readInt( bool* succeeded ){
	return static_cast< std::int32_t >( readUnsigned( succeeded ) );	// ビットの並びは同じなので、符号なしで組み立ててから符号付きにする
}

std::uint32_t IBinaryStream::readUnsigned( bool* succeeded ){
	if ( !canRead( kInt32Bytes, succeeded ) ){
		return 0;
	}
	const std::uint32_t r = LittleEndian::readUint32( mBuffer + mPosition );
	mPosition += kInt32Bytes;
	return r;
}

std::int16_t IBinaryStream::readShort( bool* succeeded ){
	return static_cast< std::int16_t >( readUnsignedShort( succeeded ) );
}

std::uint16_t IBinaryStream::readUnsignedShort( bool* succeeded ){
	if ( !canRead( kInt16Bytes, succeeded ) ){
		return 0;
	}
	const std::uint16_t r = LittleEndian::readUint16( mBuffer + mPosition );
	mPosition += kInt16Bytes;
	return r;
}

char IBinaryStream::readChar( bool* succeeded ){
	if ( !canRead( kCharBytes, succeeded ) ){
		return 0;
	}
	++mPosition;
	return mBuffer[ mPosition - 1 ];
}

unsigned char IBinaryStream::readUnsignedChar( bool* succeeded ){
	if ( !canRead( kCharBytes, succeeded ) ){
		return 0;
	}
	const unsigned char* p;
	p = reinterpret_cast< const unsigned char* >( mBuffer + mPosition );
	++mPosition;
	return *p;
}

bool IBinaryStream::isEnd() const {
	return ( mPosition >= mSize );
}

int IBinaryStream::position() const {
	return mPosition;
}

int IBinaryStream::size() const {
	return mSize;
}

void IBinaryStream::setPosition( int p ){
	mPosition = p;
}

bool IBinaryStream::canRead( int byteNumber, bool* succeeded ) const {
	const bool enough = ( mPosition + byteNumber <= mSize );	// ちょうど最後のバイトまで読むのも成功
	if ( succeeded ){
		*succeeded = enough;
	}
	return enough;
}

} //namespace GameLib

