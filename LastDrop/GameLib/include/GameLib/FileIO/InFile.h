#ifndef INCLUDED_GAMELIB_FILEIO_INFILE_H
#define INCLUDED_GAMELIB_FILEIO_INFILE_H

#include <cstdint>

namespace GameLib{
namespace FileIO{

///読み込みファイルハンドル
class InFile{
public:
	static InFile create( const char* filename );	///ファイルロードを開始する
	int size() const;								///ロード容量ゲット
	const char* data() const;						///ロード内容ゲット
	bool isFinished() const;						///ロード終わった？
	bool isError() const;							///エラー出てます？
	//値ゲット関数群。position バイト目からのリトルエンディアンの数を読む（ファイルの並びのバイト数なので固定幅）
	std::int32_t getInt( int position ) const;
	std::uint32_t getUnsigned( int position ) const;
	std::int16_t getShort( int position ) const;
	std::uint16_t getUnsignedShort( int position ) const;

	//以下ユーザは意識しない関数群
	InFile();
	InFile( const InFile& );
	~InFile();
	operator void*() const;
	InFile& operator=( const InFile& );
	void release();
	bool operator==( const InFile& ) const;
	bool operator!=( const InFile& ) const;

	class Impl;
private:
	Impl* mImpl;
};

} //namespace FileIO
} //namespace GameLib

#endif
