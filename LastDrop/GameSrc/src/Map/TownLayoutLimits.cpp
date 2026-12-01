#include "GameSrc/Map/TownLayoutLimits.h"
#include "GameSrc/Raid/DayCondition.h"
#include "GameSrc/Raid/RaidParams.h"

#include <algorithm>

namespace{
	const char* const kAtLeast = "at least ";
	const char* const kExactly = "exactly ";

	int lootSpotCount( const TownLayout& layout ) {
		return layout.count( TownEditKind::Dumpster ) + layout.count( TownEditKind::Crate );
	}

	std::string shortageText( const char* name, int count, const char* rule, int needed ) {	// 例は Crate: 0 (needs at least 1)
		return std::string( name ) + ": " + std::to_string( count ) + " (needs " + rule + std::to_string( needed ) + ")";
	}
}

TownLayoutLimits TownLayoutLimits::current() {
	int mostZombies = 0;
	for ( int c = 0; c < static_cast< int >( DayCondition::Count ); ++c ) {
		mostZombies = std::max( mostZombies, dayConditionEffect( static_cast< DayCondition >( c ) ).zombieCount );
	}
	const RaidParams& raid = raidParams();
	return { raid.fuelCanCount, raid.rifleCount, mostZombies };	// ガソリンはゴミ箱か木箱のどれか・ライフルは木箱に入れるので、漁れる場所と木箱の下限になる
}

bool TownLayoutLimits::canRemove( const TownLayout& layout, TownEditKind kind ) const {
	switch ( kind ) {
		case TownEditKind::Dumpster:	return lootSpotCount( layout ) > minLootSpots;
		case TownEditKind::Crate:		return lootSpotCount( layout ) > minLootSpots && layout.count( kind ) > minCrates;
		case TownEditKind::ZombieSpawn:	return layout.count( kind ) > minZombieSpawns;
		default:						return townEditKindCanAddOrDelete( kind );
	}
}

std::string TownLayoutLimits::shortage( const TownLayout& layout ) const {
	const int lootSpots = lootSpotCount( layout );
	if ( lootSpots < minLootSpots ) {
		return shortageText( "Dumpster and Crate", lootSpots, kAtLeast, minLootSpots );
	}
	const int crates = layout.count( TownEditKind::Crate );
	if ( crates < minCrates ) {
		return shortageText( "Crate", crates, kAtLeast, minCrates );
	}
	const int zombieSpawns = layout.count( TownEditKind::ZombieSpawn );
	if ( zombieSpawns < minZombieSpawns ) {
		return shortageText( "ZombieSpawn", zombieSpawns, kAtLeast, minZombieSpawns );
	}
	for ( TownEditKind kind : { TownEditKind::EscapeCar, TownEditKind::PlayerStart } ) {	// 車と始めの位置は、並びの順に組にする
		const int count = layout.count( kind );
		if ( count != TownMap::kEscapeCarSpotNumber ) {
			return shortageText( townEditKindName( kind ), count, kExactly, TownMap::kEscapeCarSpotNumber );
		}
	}
	return std::string();
}
