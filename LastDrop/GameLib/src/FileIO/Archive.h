#ifndef INCLUDED_GAMELIB_FILEIO_ARCHIVE_H
#define INCLUDED_GAMELIB_FILEIO_ARCHIVE_H

#include "GameLib/Base/HashMap.h"
#include "GameLib/Base/LittleEndian.h"
#include "GameLib/base/Compressor.h"
#include "FileIO/ArchiveScramble.h"
#include <cstdint>
#include <fstream>
#include <algorithm>	//for std::min,max (later VS2013)

namespace GameLib{
namespace FileIO{

class Archive{
public:
	Archive( const char* name ) : 
	mFileNumber( 0 ),
	mBlockSize( 0 ),
	mStream( 0 ),
	mDummy( false ){
		if ( !name ){
			mDummy = true; //ダミーアーカイブ。直接ファイルから読み込みます
			return;
		}
		//ファイルを開けてメンバに持っておく
		setlocale( LC_ALL, "" ); //これがないと日本語ファイル名を受け付けない
		mStream = NEW std::ifstream( name, std::ifstream::binary );
		if ( !mStream->good() ){
			cout << "can't open archive: " << name << endl;
			SAFE_DELETE( mStream );
			return;
		}
		//末尾から4バイト前へ移動
		//ファイルサイズを一回測ろうか。エラーチェックのためにな
		mStream->seekg( 0, std::ifstream::end );
		std::streamsize fileSize = mStream->tellg();
		if ( fileSize < 8 ){ //まずありえん
			cout << "archive size is illegal ( too small ): " << name << endl;
			SAFE_DELETE( mStream );
			return;
		}
		mStream->seekg( -8, std::ifstream::end );
		mBlockSize = getUnsigned();
		std::streamsize tableBegin = static_cast< std::streamsize >( getUnsigned() ) * mBlockSize;	// 32 ビットのまま掛けると 4GB より後ろの位置があふれるので、先に 64 ビットにする
		//テーブル先頭へ移動
		if ( tableBegin + 12 >= fileSize ){ //ありえん
			cout << "archive size is illegal ( wrong table ): " << name << endl;
			SAFE_DELETE( mStream );
			return;
		}
		mStream->seekg( tableBegin, std::ifstream::beg );
		//4バイト読むとファイル数
		mFileNumber = getUnsigned();
		if ( fileSize < mFileNumber * 16 ){ //ありえん
			cout << "archive size is illegal ( wrong file number ): " << name << endl;
			SAFE_DELETE( mStream );
			return;
		}
		mEntries.setCapacity( mFileNumber );	//ハッシュマップサイズ確保
		//後はループで回しながら読んでいく
		for ( int i = 0; i < mFileNumber; ++i ){
			Entry e;
			e.mPosition = getUnsigned();
			e.mSize = getUnsigned();
			e.mOriginalSize = getUnsigned();
			e.mNecessaryBufferSize = getUnsigned();
			int nameLength = getUnsigned();
			//名前は一旦一時配列にいれる。すぐdeleteするが
			char* name = NEW char[ nameLength + 1 ];	//終端NULLで+1
			mStream->read( name, nameLength );
			name[ nameLength ] = '\0';					//終端NULL
			//mEntriesはmap< char*, Entry >
			mEntries.add( entryName( name ), e );		//mapに格納
			SAFE_DELETE_ARRAY( name );					//情報を吐き出してみよう。正しいか？
		}
	}
	~Archive(){
		SAFE_DELETE( mStream );
	}
	void open( 
	std::ifstream** streamOut,
	int* entryIndex,
	const char* name ){
		if ( mDummy ){
			*entryIndex = -1;
			setlocale( LC_ALL, "" ); //これがないと日本語ファイル名を受け付けない
			*streamOut = NEW std::ifstream( name, std::ifstream::binary );
			if ( !( ( *streamOut )->good() ) ){
				SAFE_DELETE( *streamOut ); //ない
			}
		}else{
			if ( mFileNumber == 0 ){ //ないアーカイブなら常に見つからない
				*entryIndex = -1;
				*streamOut = 0;
			}else{
				int it = mEntries.find( entryName( name ) );
				if ( !mEntries.isEnd( it ) ){
					*entryIndex = it;
					*streamOut = mStream;
					const Entry& e = *mEntries.value( *entryIndex );
					std::streamsize pos = static_cast< std::streamsize >( e.mPosition ) * mBlockSize;	// 目次の位置と同じく、先に 64 ビットにしてから掛ける
					mStream->seekg( pos, std::ifstream::beg );
				}else{
					*entryIndex = -1;
					*streamOut = 0;
				}
			}
		}
	}
	// 目次（ダミーならディスク）に name があるか。mStream は読み込みのスレッドが使うので触らない
	bool contains( const char* name ) const {
		if ( mDummy ){
			setlocale( LC_ALL, "" ); //これがないと日本語ファイル名を受け付けない
			std::ifstream f( name, std::ifstream::binary );
			return f.good();
		}
		return mFileNumber > 0 && !mEntries.isEnd( mEntries.find( entryName( name ) ) );
	}
	void getFileSize( std::streamsize* readSize, std::streamsize* originalSize, int entryIndex, std::ifstream* stream ) const {
		if ( mDummy ){
			stream->seekg( 0, std::ifstream::end );
			std::streamsize r = stream->tellg();
			stream->seekg( 0, std::ifstream::beg );
			*readSize = *originalSize = r;
		}else{
			STRONG_ASSERT( entryIndex >= 0 );
			STRONG_ASSERT( stream == mStream );
			const Entry& e = *mEntries.value( entryIndex );
			*readSize = e.mSize;
			*originalSize = e.mOriginalSize;
		}
	}
	void allocate( char** dataOut, int size, int entryIndex ){
		if ( mDummy ){
			STRONG_ASSERT( entryIndex == -1 );
			*dataOut = NEW char[ size + 1 ]; //親切設計NULL終端
		}else{
			STRONG_ASSERT( entryIndex >= 0 );
			const Entry& e = *mEntries.value( entryIndex );
			int allocSize = std::max( e.mNecessaryBufferSize, e.mOriginalSize + 1 ); //展開に必要なバッファサイズがあるならそれも書く
			*dataOut = NEW char[ allocSize ];
		}
	}
	void read(
	bool* errorOut,
	char* data,
	int size,
	int entryIndex, 
	std::ifstream* stream ){
		bool compressed = false;
		int originalSize = size;
		int necessaryBufferSize = size;
		if ( !mDummy ){
			STRONG_ASSERT( stream == mStream );
			STRONG_ASSERT( entryIndex >= 0 );
			const Entry& e = *mEntries.value( entryIndex );
			STRONG_ASSERT( e.mSize == size );
			if ( e.mOriginalSize != size ){
				compressed = true;
				originalSize = e.mOriginalSize;
				necessaryBufferSize = e.mNecessaryBufferSize;
			}
		}
		int readOffset = 0;
		if ( compressed ){
			readOffset = necessaryBufferSize - size; //後ろにロード。展開に余分に必要な場合があるのでoriginalSizeではない
		}
		stream->read( data + readOffset, size );
		if ( stream->gcount() != size ){ //エラーか
			*errorOut = true;
			return;
		}
		if ( !mDummy ){
			ArchiveScramble::apply( data + readOffset, size );	// tools/release/make_pak.ps1 が書くときにかき混ぜた物を戻す
		}
		if ( compressed ){
			int outSize;
			Compressor::decompress(
				data,
				&outSize,
				data + readOffset,
				size );
			if ( outSize != originalSize ){
				cout << "Decompression Failed!" << endl;
				*errorOut = true;
			}
		}
	}
	void close(	std::ifstream** stream ){
		if ( mDummy ){
			SAFE_DELETE( *stream );
		}else{
			*stream = 0;
		}
	}
private:
	class Entry{
	public:
		std::uint32_t mPosition;	// 先頭から何ブロック目か（バイトの位置は mBlockSize を掛ける）
		int mSize;
		int mOriginalSize;
		int mNecessaryBufferSize;
	};
	// 目次を引く名前にそろえる。/ と \ の両方を受け付けるため \ にし、続いた区切りは 1 つにする
	// ディスクから読むときは大文字と小文字を区別しないので、目次でも区別しない（コードの書き方とファイル名の大小が違っても .pak で読めるように）
	static std::string entryName( const char* name ){
		std::string r;
		for ( const char* p = name; *p; ++p ){
			char c = ( *p == '/' ) ? '\\' : *p;
			if ( c == '\\' && !r.empty() && r.back() == '\\' ){
				continue;
			}
			if ( c >= 'A' && c <= 'Z' ){
				c = static_cast< char >( c - 'A' + 'a' );
			}
			r += c;
		}
		return r;
	}
	std::uint32_t getUnsigned(){	// .pak の数は 4 バイトのリトルエンディアン
		char buffer[ sizeof( std::uint32_t ) ];
		mStream->read( buffer, sizeof( buffer ) );
		return LittleEndian::readUint32( buffer );
	}
	int mFileNumber;
	std::uint32_t mBlockSize;
	std::ifstream* mStream;
	HashMap< std::string, Entry > mEntries;
	bool mDummy;
};

} //namespace FileIO
} //namespace GameLib

#endif
