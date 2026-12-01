#include "GameSrc/DebugMode/TownEditObjects.h"

#ifdef ZF_EDITOR

#include "GameLib/GameLib.h"

#include <cstdio>

namespace{
	const int kKindNumber = static_cast< int >( TownEditKind::Count );
	const int kNameSize = 64;
}

void TownEditObjects::collect( const TownLayout& layout, std::vector< Placed >* out ) {
	ASSERT( out && "TownEditObjects::collect : out is null." );
	out->clear();
	int next[ kKindNumber ] = {};	// 種類ごとの、次の番号
	for ( const TownLayout::Object& object : layout.objects() ) {
		const int number = next[ static_cast< int >( object.kind ) ]++;
		out->push_back( { { object.id, object.kind, number }, object.at } );
	}
}

std::string TownEditObjects::nameOf( const TownEditObject& object ) {
	char text[ kNameSize ];
	std::snprintf( text, sizeof( text ), "%s #%d", townEditKindName( object.kind ), object.number );
	return text;
}

#endif // ZF_EDITOR
