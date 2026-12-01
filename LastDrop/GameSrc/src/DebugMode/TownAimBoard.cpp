#include "GameSrc/DebugMode/TownAimBoard.h"

#ifdef ZF_EDITOR

void TownAimBoard::clear() {
	mObjects.clear();
}

void TownAimBoard::add( const TownEditObject& object ) {
	mObjects.push_back( object );
}

bool TownAimBoard::has( unsigned id ) const {
	for ( const TownEditObject& posted : mObjects ) {
		if ( posted.id == id ) {
			return true;
		}
	}
	return false;
}

bool TownAimBoard::hasKind( TownEditKind kind ) const {
	for ( const TownEditObject& posted : mObjects ) {
		if ( posted.kind == kind ) {
			return true;
		}
	}
	return false;
}

TownAimBoard& townAimBoard() {
	static TownAimBoard board;
	return board;
}

#endif // ZF_EDITOR
