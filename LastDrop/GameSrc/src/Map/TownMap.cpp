#include "GameSrc/Map/TownMap.h"
#include "GameSrc/Map/TownLayout.h"

#include "GameLib/GameLib.h"

#include <cmath>

namespace{
	// ── 道路キットの部品の大きさ（m）
	const float kTileLength = 5.70f;							// 直線の道路・歩道の帯・床の部品1枚の長さ（キット全体の単位）
	const float kRoadWidth = 7.71f;								// 車道の幅（二車線）
	const float kCurbWidth = 1.43f;								// 縁石つきの歩道の帯の幅
	const float kSidewalkHeight = 0.15f;						// 歩道の面の高さ（車道の面から）
	const float kStreetWidth = kRoadWidth + 2.f * kCurbWidth;	// 歩道の帯まで含めた道の幅。交差点は1辺がこの長さの正方形

	// ── 町の形 ──
	const int kColumnNumber = 4; // 南北に走る道の本数（両端は町の外周）
	const int kRowNumber = 4;    // 東西に走る道の本数（同上）
	// ブロック（歩道の帯に囲まれた内側）の1辺が部品何枚ぶんか。交差点と交差点の間に並べる直線の枚数でもある
	// 建物 1 軒ぶんの区画（11.16m 四方。足元の板の無い形を置く）が部品2枚ぶん（11.40m）に収まるので、4枚で建物 2×2 軒
	const int kBlockTileNumber = 4;
	const float kBlockSize = kBlockTileNumber * kTileLength;
	const float kRoadPitch = kStreetWidth + kBlockSize; // 隣の道までの間隔

	// ── 高さ・大きさ ──
	const float kRoadHeight = 0.f;
	const float kActualSize = 1.f; // 部品を実寸のまま置く拡大率
	// 町の外の土。1m 四方の板を広げて、道路の下に少し沈めて敷く（同じ高さだと道路とちらつく）
	const float kEarthSize = 400.f;
	const float kEarthDrop = 0.05f;

	// ── 向き（度）。部品の +X がどちらを向くか（+X は 90 度で北を向く）──
	// 歩道の帯は歩道側が +X（車道側が -X）
	const float kFaceEast = 0.f;    // +X
	const float kFaceNorth = 90.f;  // -Z
	const float kFaceWest = 180.f;  // -X
	const float kFaceSouth = -90.f; // +Z
	// 直線の道路の部品は南北（z 方向）に走る向きで、横断歩道の部品は南北の道を横切る向き（x 方向に長い）で出来ている
	// どちらも 90 度回すと、東西の道用の向きになる
	const float kAsBuilt = 0.f;
	const float kQuarterTurn = 90.f;

	// ── 交差点。3×3 のますに分けて組み立てる（真ん中＝車道、辺の4ます、角の4ます）──
	// 辺のますは、道が続く辺なら横断歩道、続かない辺（町の外周）なら歩道の帯。これで十字・T字・角が同じ手順で出来る
	// 角のますは、両隣の辺とも道が続くなら丸い歩道、どちらかが続かないなら、続かない辺の歩道の帯をそのまま延ばす
	enum JunctionSide{
		SIDE_NORTH,
		SIDE_EAST,
		SIDE_SOUTH,
		SIDE_WEST,
		SIDE_NUM,
	};
	struct SideLayout{
		float directionX;   // 交差点の中心から見た辺の向き
		float directionZ;
		float curbYaw;      // 道が続かないときに置く歩道の帯の向き（歩道側が外を向く）
		float crosswalkYaw; // 道が続くときに置く横断歩道の向き
	};
	const SideLayout kSideLayouts[ SIDE_NUM ] = {
		{  0.f, -1.f, kFaceNorth, kAsBuilt     },
		{  1.f,  0.f, kFaceEast,  kQuarterTurn },
		{  0.f,  1.f, kFaceSouth, kAsBuilt     },
		{ -1.f,  0.f, kFaceWest,  kQuarterTurn },
	};
	// 角のます。はさむ2辺と、丸い歩道の向き（部品は、丸い側が北西の -X・-Z を向く形で出来ている＝南東の角の向き）
	struct CornerLayout{
		JunctionSide sideA;
		JunctionSide sideB;
		float roundYaw;
	};
	const CornerLayout kCornerLayouts[] = {
		{ SIDE_NORTH, SIDE_EAST,   90.f },
		{ SIDE_EAST,  SIDE_SOUTH,   0.f },
		{ SIDE_SOUTH, SIDE_WEST,  -90.f },
		{ SIDE_WEST,  SIDE_NORTH, 180.f },
	};
	const float kJunctionCellOffset = 0.5f * ( kRoadWidth + kCurbWidth ); // 交差点の中心から、辺のますの中心まで

	// ── 町を囲む建物の足元 ──
	// 囲む建物の足元に敷く床。足元の板が無いと、1階の引っ込んだ入口の奥に土が見えてしまうため
	// 床の部品を2倍に広げて使う（奥行きが入口の引っ込みより深ければ足り、広げた分だけ枚数が減る）
	const float kPerimeterFloorScale = 2.f;
	const float kPerimeterFloorSize = kPerimeterFloorScale * kTileLength;

	// 脱出の車の置き場所の名前（並びの順）。画面に出す（「脱出の車：北」）。北は -Z（TownMap の向きの決まり）
	const char* const kEscapeCarNames[ TownMap::kEscapeCarSpotNumber ] = { "北", "南" };

	// 道の番号から、その道の中心の座標。町の中心が原点になるように振る
	float roadX( float column ) {
		return ( column - 0.5f * ( kColumnNumber - 1 ) ) * kRoadPitch;
	}

	float roadZ( float row ) {
		return ( row - 0.5f * ( kRowNumber - 1 ) ) * kRoadPitch;
	}

	// 町の中心から、外周の道の外側の歩道の端まで
	float townHalfSizeX() {
		return roadX( static_cast< float >( kColumnNumber - 1 ) ) + 0.5f * kStreetWidth;
	}

	float townHalfSizeZ() {
		return roadZ( static_cast< float >( kRowNumber - 1 ) ) + 0.5f * kStreetWidth;
	}

	void addTile( std::vector< TownTile >* tiles, TownPiece piece, float x, float y, float z, float yawDegree, float scale ) {
		tiles->push_back( { piece, { x, y, z, yawDegree }, scale } );
	}

	// 交差点1つを、ますごとの部品で組み立てる。isOpen は、4辺それぞれの先に道が続くか（添え字は JunctionSide）
	void addJunction( std::vector< TownTile >* tiles, float centerX, float centerZ, const bool isOpen[ SIDE_NUM ] ) {
		addTile( tiles, TOWN_PIECE_JUNCTION_CENTER, centerX, kRoadHeight, centerZ, kAsBuilt, kActualSize );
		for ( int i = 0; i < SIDE_NUM; ++i ) {
			const SideLayout& side = kSideLayouts[ i ];
			float x = centerX + side.directionX * kJunctionCellOffset;
			float z = centerZ + side.directionZ * kJunctionCellOffset;
			if ( isOpen[ i ] ) {
				addTile( tiles, TOWN_PIECE_CROSSWALK, x, kRoadHeight, z, side.crosswalkYaw, kActualSize );
			} else {
				addTile( tiles, TOWN_PIECE_CURB_JUNCTION, x, kRoadHeight, z, side.curbYaw, kActualSize );
			}
		}
		for ( const CornerLayout& corner : kCornerLayouts ) {
			const SideLayout& sideA = kSideLayouts[ corner.sideA ];
			const SideLayout& sideB = kSideLayouts[ corner.sideB ];
			float x = centerX + ( sideA.directionX + sideB.directionX ) * kJunctionCellOffset;
			float z = centerZ + ( sideA.directionZ + sideB.directionZ ) * kJunctionCellOffset;
			if ( isOpen[ corner.sideA ] && isOpen[ corner.sideB ] ) {
				addTile( tiles, TOWN_PIECE_CORNER, x, kRoadHeight, z, corner.roundYaw, kActualSize );
				addTile( tiles, TOWN_PIECE_CORNER_FILL, x, kRoadHeight, z, kAsBuilt, kActualSize );
			} else {
				// 道が続かない辺の歩道の帯を、角のますまで延ばす（両方とも続かない町の四隅では、どちらの向きでも同じ）
				const SideLayout& closedSide = isOpen[ corner.sideA ] ? sideB : sideA;
				addTile( tiles, TOWN_PIECE_CURB_STUB, x, kRoadHeight, z, closedSide.curbYaw, kActualSize );
			}
		}
	}

	// 道と道が交わる所すべてに交差点を置く。町の外周では、外へ向かう辺を閉じる（T字・角になる）
	void addJunctions( std::vector< TownTile >* tiles ) {
		for ( int row = 0; row < kRowNumber; ++row ) {
			for ( int column = 0; column < kColumnNumber; ++column ) {
				bool isOpen[ SIDE_NUM ];
				isOpen[ SIDE_NORTH ] = row > 0;
				isOpen[ SIDE_EAST ] = column + 1 < kColumnNumber;
				isOpen[ SIDE_SOUTH ] = row + 1 < kRowNumber;
				isOpen[ SIDE_WEST ] = column > 0;
				addJunction( tiles, roadX( static_cast< float >( column ) ), roadZ( static_cast< float >( row ) ), isOpen );
			}
		}
	}

	// 交差点と交差点の間の直線と、その両側の歩道の帯
	void addStraights( std::vector< TownTile >* tiles ) {
		const float curbOffset = 0.5f * ( kRoadWidth + kCurbWidth ); // 道の中心から帯の中心まで
		// 東西に走る道
		for ( int row = 0; row < kRowNumber; ++row ) {
			float z = roadZ( static_cast< float >( row ) );
			for ( int column = 0; column + 1 < kColumnNumber; ++column ) {
				for ( int i = 0; i < kBlockTileNumber; ++i ) {
					float x = roadX( static_cast< float >( column ) ) + 0.5f * kStreetWidth + ( i + 0.5f ) * kTileLength;
					addTile( tiles, TOWN_PIECE_ROAD, x, kRoadHeight, z, kQuarterTurn, kActualSize );
					addTile( tiles, TOWN_PIECE_CURB, x, kRoadHeight, z - curbOffset, kFaceNorth, kActualSize );
					addTile( tiles, TOWN_PIECE_CURB, x, kRoadHeight, z + curbOffset, kFaceSouth, kActualSize );
				}
			}
		}
		// 南北に走る道
		for ( int column = 0; column < kColumnNumber; ++column ) {
			float x = roadX( static_cast< float >( column ) );
			for ( int row = 0; row + 1 < kRowNumber; ++row ) {
				for ( int i = 0; i < kBlockTileNumber; ++i ) {
					float z = roadZ( static_cast< float >( row ) ) + 0.5f * kStreetWidth + ( i + 0.5f ) * kTileLength;
					addTile( tiles, TOWN_PIECE_ROAD, x, kRoadHeight, z, kAsBuilt, kActualSize );
					addTile( tiles, TOWN_PIECE_CURB, x + curbOffset, kRoadHeight, z, kFaceEast, kActualSize );
					addTile( tiles, TOWN_PIECE_CURB, x - curbOffset, kRoadHeight, z, kFaceWest, kActualSize );
				}
			}
		}
	}

	// 道に囲まれたブロックごとに、歩道の高さの床1枚を敷く
	void addBlockFloors( std::vector< TownTile >* tiles ) {
		for ( int row = 0; row + 1 < kRowNumber; ++row ) {
			for ( int column = 0; column + 1 < kColumnNumber; ++column ) {
				// 部品1枚をブロックの大きさへ広げる（枚数を並べるより描く数を減らす）。建物は足元の板の無い形なので、
				// 建物の間・引っ込んだ入口の奥にはこの床が見える
				addTile( tiles, TOWN_PIECE_PAVEMENT, roadX( column + 0.5f ), kSidewalkHeight, roadZ( row + 0.5f ), kAsBuilt, static_cast< float >( kBlockTileNumber ) );
			}
		}
	}

	// 囲む建物の足元に、歩道の高さの床を帯の形に敷く（町の4辺の外側）
	// 辺の長さが床の大きさで割り切れないので、4本の帯を風車の形に組む: 各辺とも片方の角から敷き始め、
	// 隣の辺の帯の横腹に突き当てる。余った長さは反対の角から町の外へはみ出す（建物の裏で見えない）
	// 突き合わせて敷くので帯どうしが重ならず、同じ高さの面がちらつかない
	void addPerimeterFloor( std::vector< TownTile >* tiles ) {
		const float halfX = townHalfSizeX();
		const float halfZ = townHalfSizeZ();
		const float size = kPerimeterFloorSize;
		const float centerLineX = halfX + 0.5f * size; // 東西の辺に沿う帯の中心線（町の中心からの距離）
		const float centerLineZ = halfZ + 0.5f * size;
		// 帯の長さは、辺の長さに、敷き終わりの側の角のます1つぶんを足したもの
		const int numberAlongX = static_cast< int >( std::ceil( ( 2.f * halfX + size ) / size ) );
		for ( int i = 0; i < numberAlongX; ++i ) {
			float offset = ( i + 0.5f ) * size;
			addTile( tiles, TOWN_PIECE_PAVEMENT, halfX - offset, kSidewalkHeight, -centerLineZ, kAsBuilt, kPerimeterFloorScale ); // 北の辺。東の角から西へ
			addTile( tiles, TOWN_PIECE_PAVEMENT, -halfX + offset, kSidewalkHeight, centerLineZ, kAsBuilt, kPerimeterFloorScale ); // 南の辺。西の角から東へ
		}
		const int numberAlongZ = static_cast< int >( std::ceil( ( 2.f * halfZ + size ) / size ) );
		for ( int i = 0; i < numberAlongZ; ++i ) {
			float offset = ( i + 0.5f ) * size;
			addTile( tiles, TOWN_PIECE_PAVEMENT, -centerLineX, kSidewalkHeight, -halfZ + offset, kAsBuilt, kPerimeterFloorScale ); // 西の辺。北の角から南へ
			addTile( tiles, TOWN_PIECE_PAVEMENT, centerLineX, kSidewalkHeight, halfZ - offset, kAsBuilt, kPerimeterFloorScale ); // 東の辺。南の角から北へ
		}
	}
}

namespace{
	// 車と、その車の日の自キャラの始めの位置を、並びの順に組にする
	void addEscapeCarSpots( std::vector< TownEscapeCarSpot >* spots, const TownLayout& layout ) {
		const std::vector< TownPlacement > cars = layout.placements( TownEditKind::EscapeCar );
		const std::vector< TownPlacement > starts = layout.placements( TownEditKind::PlayerStart );
		ASSERT( cars.size() == TownMap::kEscapeCarSpotNumber && starts.size() == cars.size() && "TownMap : wrong number of escape cars or player starts." );
		for ( int i = 0; i < TownMap::kEscapeCarSpotNumber; ++i ) {
			spots->push_back( { kEscapeCarNames[ i ], cars[ i ], starts[ i ] } );
		}
	}
}

GameLib::Math::Vector3 TownPlacement::position() const {
	return GameLib::Math::Vector3( x, y, z );
}

TownMap::TownMap( const TownLayout& layout ) :
	mBuildings( layout.placements( TownEditKind::Building ) ),
	mPerimeterBuildings( layout.placements( TownEditKind::PerimeterBuilding ) ),
	mZombieSpawnPoints( layout.placements( TownEditKind::ZombieSpawn ) ),
	mDumpsters( layout.placements( TownEditKind::Dumpster ) ),
	mCrates( layout.placements( TownEditKind::Crate ) ),
	mFireHydrants( layout.placements( TownEditKind::FireHydrant ) ),
	mStreetLights( layout.placements( TownEditKind::StreetLight ) ) {
	addEscapeCarSpots( &mEscapeCarSpots, layout );
	addTile( &mGroundTiles, TOWN_PIECE_EARTH, 0.f, -kEarthDrop, 0.f, kAsBuilt, kEarthSize );
	addJunctions( &mGroundTiles );
	addStraights( &mGroundTiles );
	addBlockFloors( &mGroundTiles );
	addPerimeterFloor( &mGroundTiles );
}

const std::vector< TownTile >& TownMap::groundTiles() const {
	return mGroundTiles;
}

const std::vector< TownPlacement >& TownMap::buildings() const {
	return mBuildings;
}

const std::vector< TownPlacement >& TownMap::perimeterBuildings() const {
	return mPerimeterBuildings;
}

const std::vector< TownPlacement >& TownMap::zombieSpawnPoints() const {
	return mZombieSpawnPoints;
}

const std::vector< TownPlacement >& TownMap::dumpsters() const {
	return mDumpsters;
}

const std::vector< TownPlacement >& TownMap::crates() const {
	return mCrates;
}

const std::vector< TownEscapeCarSpot >& TownMap::escapeCarSpots() const {
	return mEscapeCarSpots;
}

const std::vector< TownPlacement >& TownMap::fireHydrants() const {
	return mFireHydrants;
}

const std::vector< TownPlacement >& TownMap::streetLights() const {
	return mStreetLights;
}
