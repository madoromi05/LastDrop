#include "GameSrc/Map/TownLayout.h"

#include "GameLib/GameLib.h"

#include <algorithm>
#include <cstring>

namespace{
	const int kKindNumber = static_cast< int >( TownEditKind::Count );
	const char* const kKindNames[ kKindNumber ] = {
		"Building", "PerimeterBuilding", "Dumpster", "Crate", "FireHydrant", "StreetLight", "ZombieSpawn", "EscapeCar", "PlayerStart",
	};

	// 番号を引き継ぐ相手の決め方
	enum class IdMatch{
		SamePlace,	// 種類と置き場所が同じ物
		SameKind,	// 種類が同じ物
	};

	// 番号の決まっていない objects の物に、saved の番号のうち、まだ使っていない物（used が false）を前から順に付ける
	void takeSavedIds( const std::vector< TownLayout::Object >& saved, IdMatch match, std::vector< bool >* used, std::vector< TownLayout::Object >* objects ) {
		for ( TownLayout::Object& object : *objects ) {
			for ( size_t i = 0; i < saved.size() && object.id == TownLayout::kNoId; ++i ) {
				const bool matches = saved[ i ].kind == object.kind && ( match == IdMatch::SameKind || saved[ i ].at == object.at );
				if ( matches && !( *used )[ i ] ) {
					object.id = saved[ i ].id;
					( *used )[ i ] = true;
				}
			}
		}
	}
}

const char* townEditKindName( TownEditKind kind ) {
	return kKindNames[ static_cast< int >( kind ) ];
}

bool townEditKindFromName( const char* name, TownEditKind* out ) {
	for ( int i = 0; i < kKindNumber; ++i ) {
		if ( std::strcmp( name, kKindNames[ i ] ) == 0 ) {
			*out = static_cast< TownEditKind >( i );
			return true;
		}
	}
	return false;
}

bool townEditKindCanAddOrDelete( TownEditKind kind ) {
	return kind != TownEditKind::EscapeCar && kind != TownEditKind::PlayerStart;
}

TownLayout::TownLayout() :
	mRevision( 0 ),
	mNextId( kNoId + 1 ) {
}

unsigned TownLayout::add( TownEditKind kind, const TownPlacement& at ) {
	const unsigned id = mNextId++;
	mObjects.push_back( { id, kind, at } );
	++mRevision;
	return id;
}

void TownLayout::move( unsigned id, const TownPlacement& to ) {
	const auto object = iteratorOf( id );
	ASSERT( object != mObjects.end() && "TownLayout::move : no such object." );
	object->at = to;
	++mRevision;
}

void TownLayout::remove( unsigned id ) {
	const auto object = iteratorOf( id );
	ASSERT( object != mObjects.end() && "TownLayout::remove : no such object." );
	mObjects.erase( object );
	++mRevision;
}

void TownLayout::clear() {
	mObjects.clear();
	++mRevision;
}

void TownLayout::restore( unsigned id, const TownLayout& saved ) {
	const Object* original = saved.find( id );
	ASSERT( original && "TownLayout::restore : not in the saved layout." );
	++mRevision;
	const auto current = iteratorOf( id );
	if ( current != mObjects.end() ) {
		current->at = original->at;
		return;
	}
	// 消した物は、saved で後ろに並ぶ物のうち、今もある最初の物の手前へ入れる
	auto position = mObjects.end();
	const size_t savedIndex = original - saved.mObjects.data();
	for ( size_t i = savedIndex + 1; i < saved.mObjects.size() && position == mObjects.end(); ++i ) {
		position = iteratorOf( saved.mObjects[ i ].id );
	}
	mObjects.insert( position, *original );
}

void TownLayout::reload( const TownLayout& loaded, const TownLayout& saved ) {
	std::vector< Object > objects = loaded.mObjects;
	for ( Object& object : objects ) {
		object.id = kNoId;	// loaded の番号は、この並びの番号とは無関係
	}
	std::vector< bool > used( saved.mObjects.size(), false );
	takeSavedIds( saved.mObjects, IdMatch::SamePlace, &used, &objects );
	takeSavedIds( saved.mObjects, IdMatch::SameKind, &used, &objects );	// ファイルを手で書いて動かした物は、残った物と順に結ぶ
	for ( Object& object : objects ) {
		if ( object.id == kNoId ) {
			object.id = mNextId++;
		}
	}
	mObjects = objects;
	++mRevision;
}

const std::vector< TownLayout::Object >& TownLayout::objects() const {
	return mObjects;
}

const TownLayout::Object* TownLayout::find( unsigned id ) const {
	const auto object = std::find_if( mObjects.begin(), mObjects.end(), [ id ]( const Object& o ) { return o.id == id; } );
	return ( object != mObjects.end() ) ? &*object : nullptr;
}

std::vector< TownPlacement > TownLayout::placements( TownEditKind kind ) const {
	std::vector< TownPlacement > result;
	for ( const Object& object : mObjects ) {
		if ( object.kind == kind ) {
			result.push_back( object.at );
		}
	}
	return result;
}

int TownLayout::count( TownEditKind kind ) const {
	return static_cast< int >( std::count_if( mObjects.begin(), mObjects.end(), [ kind ]( const Object& o ) { return o.kind == kind; } ) );
}

unsigned TownLayout::revision() const {
	return mRevision;
}

std::vector< TownLayout::Object >::iterator TownLayout::iteratorOf( unsigned id ) {
	return std::find_if( mObjects.begin(), mObjects.end(), [ id ]( const Object& o ) { return o.id == id; } );
}
