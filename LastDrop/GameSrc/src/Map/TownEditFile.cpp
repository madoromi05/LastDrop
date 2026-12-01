#include "GameSrc/Map/TownEditFile.h"

#include "GameLib/FileIO/Manager.h"
#include "GameLib/FileIO/ReadWhole.h"
#include "GameLib/PseudoXml/Document.h"
#include "GameLib/PseudoXml/Element.h"
#include "GameLib/PseudoXml/Attribute.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifdef ZF_EDITOR
#include <filesystem>
#include <fstream>
#endif

using namespace GameLib;

namespace{
	const char* const kRootName = "TownEdit";
	const char* const kObjectName = "Object";
	const char* const kVersionName = "version";
	const int kVersion = 2;
#ifdef ZF_EDITOR
	const char* const kTemporarySuffix = ".tmp";
	const char* const kLineEnd = "\r\n";
#endif

	bool findValue( PseudoXml::ConstElement element, const char* name, const char** out ) {	// 属性 name の値を探す。無ければ false
		for ( int i = 0; i < element.attributeNumber(); ++i ) {
			PseudoXml::ConstAttribute attribute = element.attribute( i );
			if ( std::strcmp( attribute.name(), name ) == 0 ) {
				*out = attribute.value();
				return true;
			}
		}
		return false;
	}

	bool readKind( PseudoXml::ConstElement element, TownEditKind* out, std::string* problem ) {
		const char* text = nullptr;
		if ( !findValue( element, "kind", &text ) ) {
			*problem = "missing kind";
			return false;
		}
		if ( !townEditKindFromName( text, out ) ) {
			*problem = std::string( "unknown kind (" ) + text + ")";
			return false;
		}
		return true;
	}

	bool readNumber( PseudoXml::ConstElement element, const char* name, float* out, std::string* problem ) {	// 数として丸ごと読めるときだけ入れる。getFloatValue は失敗しても 0 を返し、0 と見分けがつかないので使わない
		const char* text = nullptr;
		if ( !findValue( element, name, &text ) ) {
			*problem = std::string( "missing " ) + name;
			return false;
		}
		char* end = nullptr;
		const float value = std::strtof( text, &end );
		while ( end && *end == ' ' ) {
			++end;
		}
		if ( end == text || *end != '\0' || !std::isfinite( value ) ) {
			*problem = std::string( name ) + " is not a number (" + text + ")";
			return false;
		}
		*out = value;
		return true;
	}

	bool readPlacement( PseudoXml::ConstElement element, TownPlacement* out, std::string* problem ) {
		return readNumber( element, "x", &out->x, problem ) &&
			readNumber( element, "y", &out->y, problem ) &&
			readNumber( element, "z", &out->z, problem ) &&
			readNumber( element, "yaw", &out->yawDegree, problem );
	}

	bool readRow( PseudoXml::ConstElement row, TownLayout* layout, std::string* problem ) {	// 1 行を読んで layout へ足す。足せなければ false と、その理由を problem へ入れる
		if ( !row.name() || std::strcmp( row.name(), kObjectName ) != 0 ) {
			*problem = "unknown element";
			return false;
		}
		TownEditKind kind;
		TownPlacement at;
		if ( !readKind( row, &kind, problem ) || !readPlacement( row, &at, problem ) ) {
			return false;
		}
		layout->add( kind, at );
		return true;
	}

#ifdef ZF_EDITOR
	std::string numberText( float value ) {	// 小数を、元の値へ戻る一番短い桁で文字にする（-25.03 は -25.03 のまま。float は有効数字 9 桁で必ず戻る）
		const int kMinDigits = 6;
		const int kMaxDigits = 9;
		const int kBufferSize = 32;
		char buffer[ kBufferSize ];
		for ( int digits = kMinDigits; digits <= kMaxDigits; ++digits ) {
			std::snprintf( buffer, kBufferSize, "%.*g", digits, value );
			if ( std::strtof( buffer, nullptr ) == value ) {
				break;
			}
		}
		return buffer;
	}

	std::string attributeText( const char* name, const std::string& value ) {	// 例は  x="1.5"（前に空白 1 つ）
		return std::string( " " ) + name + "=\"" + value + "\"";
	}

	std::string rowText( const TownLayout::Object& object ) {
		return std::string( "\t<" ) + kObjectName +
			attributeText( "kind", townEditKindName( object.kind ) ) +
			attributeText( "x", numberText( object.at.x ) ) +
			attributeText( "y", numberText( object.at.y ) ) +
			attributeText( "z", numberText( object.at.z ) ) +
			attributeText( "yaw", numberText( object.at.yawDegree ) ) + "/>" + kLineEnd;
	}

	// PseudoXml は属性が 5 個あると 1 つずつ改行するので、1 行に 1 つの物を書くために自分で文字にする
	std::string fileText( const TownLayout& layout ) {
		std::string text = std::string( "<" ) + kRootName + attributeText( kVersionName, std::to_string( kVersion ) ) + ">" + kLineEnd;
		for ( const TownLayout::Object& object : layout.objects() ) {
			text += rowText( object );
		}
		return text + "</" + kRootName + ">" + kLineEnd;
	}

	bool writeText( const std::string& path, const std::string& text, std::string* error ) {	// path へ text をそのまま書く。開けない・書けなければ false と、その理由を error へ入れる
		std::ofstream ofs( path, std::ios::binary );
		if ( !ofs ) {
			*error = "Cannot open " + path;
			return false;
		}
		ofs.write( text.data(), static_cast< std::streamsize >( text.size() ) );
		if ( !ofs ) {
			*error = "Cannot write " + path;
			return false;
		}
		return true;
	}
#endif
}

namespace TownEditFile{

const char* const kPath = "Resource/Map/TownEdit.xml";

bool load( const char* path, TownLayout* out, std::vector< std::string >* warnings ) {
	out->clear();
	if ( !FileIO::Manager().exists( path ) ) {	// FileIO は無いファイルを読もうとすると止まるので、先にあるかを見る
		warnings->push_back( std::string( "Not found: " ) + path );
		return false;
	}
	std::vector< char > data;
	if ( !FileIO::readWhole( path, &data ) || data.empty() ) {
		warnings->push_back( std::string( "Cannot read " ) + path );
		return false;
	}
	PseudoXml::Document doc = PseudoXml::Document::create( data.data(), static_cast< int >( data.size() ) );
	PseudoXml::ConstElement root = doc.root();	// 書いた要素はルートの子になる（ルートそのものは名前を持たない入れ物）
	bool found = false;
	for ( int r = 0; r < root.childNumber(); ++r ) {
		PseudoXml::ConstElement town = root.child( r );
		if ( !town.name() || std::strcmp( town.name(), kRootName ) != 0 ) {
			continue;
		}
		found = true;
		const char* versionText = nullptr;
		const int version = findValue( town, kVersionName, &versionText ) ? std::atoi( versionText ) : 0;
		if ( version != kVersion ) {
			warnings->push_back( "Version " + std::to_string( version ) + " (expected " + std::to_string( kVersion ) + ")" );
		}
		for ( int e = 0; e < town.childNumber(); ++e ) {
			PseudoXml::ConstElement row = town.child( e );
			std::string problem;
			if ( !readRow( row, out, &problem ) ) {
				warnings->push_back( std::string( "<" ) + ( row.name() ? row.name() : "" ) + "> row " + std::to_string( e + 1 ) + " skipped: " + problem );
			}
		}
	}
	if ( !found ) {	// 文字列から作る PseudoXml は壊れていても失敗を返さないので、壊れたファイルもここで分かる
		warnings->push_back( std::string( "No <" ) + kRootName + "> in " + path );
		return false;
	}
	return true;
}

#ifdef ZF_EDITOR
bool save( const char* path, const TownLayout& layout, std::string* error ) {
	std::error_code code;
	std::filesystem::path target( path );
	if ( target.has_parent_path() ) {
		std::filesystem::create_directories( target.parent_path(), code );
	}
	const std::string temporary = std::string( path ) + kTemporarySuffix;
	if ( writeText( temporary, fileText( layout ), error ) ) {
		std::filesystem::rename( temporary, target, code );	// MSVC の rename は、置き換え先があっても上書きする
		if ( !code ) {
			return true;
		}
		*error = std::string( "Cannot replace " ) + path + " (" + code.message() + ")";
	}
	std::filesystem::remove( temporary, code );	// 書きかけの一時ファイルを残さない（make_pak が Resource/ の下を全部 .pak へ入れるため）。消せなくても、返すのは書けなかった理由
	return false;
}
#endif

} //namespace TownEditFile
