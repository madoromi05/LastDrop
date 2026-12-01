#ifndef INCLUDED_GAMELIB_FILEIO_INFILEIMPL_H
#define INCLUDED_GAMELIB_FILEIO_INFILEIMPL_H

#include "GameLib/GameLib.h"
#include "GameLib/FileIO/InFile.h"
#include "GameLib/Base/LittleEndian.h"
#include "GameLib/Base/Impl/ReferenceType.h"
#include <fstream>
#include <map>
#include <string>

namespace GameLib{
namespace FileIO{

class InFile::Impl : public ReferenceType{
public:
	typedef std::map< std::string, Impl* >::iterator It;
	Impl() : 
	mData( 0 ),
	mSize( 0 ),
	mIsError( false ),
	mIsFinished( false ){
	}
	~Impl(){
		SAFE_DELETE_ARRAY( mData );
		mSize = 0;
	}
	int size() const {
		return mSize;
	}
	const char* data() const {
		return mData;
	}
	bool isFinished() const {
		return mIsFinished;
	}
	bool isError() const {
		return mIsError;
	}
	void setError(){ //エラーなら終わりである
		mIsError = mIsFinished = true;
	}
	void setIterator( It it ){
		mIterator = it;
	}
	It iterator() const {
		return mIterator;
	}
	void set( char* data, int size ){
		ASSERT( !mIsFinished );
		mData = data;
		mSize = size;
		if ( !mData ){
			mIsError = true;
		}
		mIsFinished = true;
	}
	std::uint32_t getUnsigned( int p ) const {
		ASSERT( mIsFinished && !mIsError );
		return LittleEndian::readUint32( mData + p );
	}
	std::uint16_t getUnsignedShort( int p ) const {
		ASSERT( mIsFinished && !mIsError );
		return LittleEndian::readUint16( mData + p );
	}
private:
	char* mData;
	int mSize;
	bool mIsError;
	bool mIsFinished;
	It mIterator;
};

} //namespace FileIO
} //namespace GameLib

#endif
