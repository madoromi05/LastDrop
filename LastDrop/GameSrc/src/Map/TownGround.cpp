#include "GameSrc/Map/TownGround.h"
#include "GameSrc/Render/MeshCache.h"
#include "GameSrc/Render/StaticMesh/StaticMeshData.h"
#include "GameSrc/Render/StaticMesh/StaticMeshMerger.h"
#include "GameSrc/Collision/MoveHeight.h"

#include "GameLib/GameLib.h"
#include "GameLib/Math/Vector3.h"
#include "GameLib/Profiling/Profiler.h"

using namespace GameLib::Math;

namespace{
	// 部品のファイル。並びは TownPiece と同じ
	// 道路キットの部品は tools/configs/road_*.json で変換（原点は真上から見た中心・一番下）。earth.txt は 1m 四方の無地の板（手書き）
	// 土の色はアスファルトの平均に合わせてある。部品のつなぎ目には数 mm のすき間があり、そこから見える土が明るいと路面に光る線が出るため
	const char* const kPieceFiles[ TOWN_PIECE_NUM ] = {
		"Resource/Model/Map/road_straight.txt",
		"Resource/Model/Map/road_center.txt",
		"Resource/Model/Map/road_crosswalk.txt",
		"Resource/Model/Map/road_curb.txt",
		"Resource/Model/Map/road_curb_junction.txt",
		"Resource/Model/Map/road_curb_stub.txt",
		"Resource/Model/Map/road_corner.txt",
		"Resource/Model/Map/road_corner_fill.txt",
		"Resource/Model/Map/road_pavement.txt",
		"Resource/Model/Map/earth.txt",
	};

	// 部品の種類ごとの足元の材質（足音の音色）。並びは TownPiece と同じ。車道は砂利、歩道はコンクリート
	const GroundMaterial kPieceMaterials[] = {
		GROUND_GRAVEL,   // 直線の道路
		GROUND_GRAVEL,   // 交差点の真ん中
		GROUND_GRAVEL,   // 横断歩道
		GROUND_CONCRETE, // 歩道の帯
		GROUND_CONCRETE, // 歩道の帯（交差点の辺）
		GROUND_CONCRETE, // 歩道の帯（交差点の角）
		GROUND_CONCRETE, // 角の丸い歩道
		GROUND_GRAVEL,   // 丸い歩道の下に敷く車道
		GROUND_CONCRETE, // ブロックの内側の床
		GROUND_GRAVEL,   // 町の外の土（歩けない場所。部品のすき間から下の土に届いたときのために、車道に合わせる）
	};
	static_assert( sizeof( kPieceMaterials ) / sizeof( kPieceMaterials[ 0 ] ) == TOWN_PIECE_NUM, "kPieceMaterials must list every TownPiece" );

	// 足元の材質を調べる縦の線分の両端（足元からの高さ、m）
	// キャラの足元は面の高さへ少しずつ近づく（CharacterMover::followGround）ので、段差を上る途中は面の方が足元より高い
	// 面を上から探せるよう、足元より上から下ろす。下の端は、車道より少し低く敷いてある町の外の土まで届かせる
	const float kProbeTop = 1.f;
	const float kProbeBottom = -1.f;
	const float kHeightProbeTop = MoveHeight::kStepOver;	// 乗る面の高さを調べる縦の線分の上の端。歩いて越えられる段差の高さまで（それより高い面には乗らない）。下の端は材質と同じ

	// キャラの高さに関係なく一番上の面を探す縦の線分の両端（世界の高さ、m）
	// 地面の部品はどれも車道の面（高さ 0）の近くにある（歩道の面で +15cm ほど・町の外の土は少し下）ので、それを十分に挟む範囲
	const float kSurfaceProbeTop = 10.f;
	const float kSurfaceProbeBottom = -10.f;

	const float kGridCellSize = 4.f;	// 当たり判定のますの 1 辺（m）。体の数倍・道の部品と同じくらい
}

TownGround::TownGround( MeshCache* cache ) {
	ASSERT( cache && "TownGround : cache is null." );
	for ( int i = 0; i < TOWN_PIECE_NUM; ++i ) {
		mPieceData[ i ] = cache->staticMeshForMerging( kPieceFiles[ i ] );	// 置いた後に1つへまとめるので、頂点を CPU に残す形で借りる（どれも数個〜数十個の頂点しか無い小さい部品）
	}
}

void TownGround::place( const TownMap& map ) {
	std::vector< Matrix34 > worlds[ TOWN_PIECE_NUM ]; // 種類ごとの、置いた部品の置き場所（まとめる材料）
	for ( const TownTile& tile : map.groundTiles() ) {
		const StaticMeshData* data = mPieceData[ tile.piece ];
		if ( !data->isReady() ) {
			continue;
		}
		StaticMeshInstance instance( data, Vector3( tile.placement.x, tile.placement.y, tile.placement.z ), tile.placement.yawDegree );
		instance.setScale( tile.scale );
		mTiles.push_back( { instance, tile.piece } );
		worlds[ tile.piece ].push_back( instance.worldMatrix() );
	}
	// 当たり判定のます。範囲は置いた部品の箱を全部囲む大きさ（町の外の土も入る）
	if ( !mTiles.empty() ) {
		Vector3 boundsMin = mTiles.front().mesh.boundsMin();
		Vector3 boundsMax = mTiles.front().mesh.boundsMax();
		for ( const Tile& tile : mTiles ) {
			boundsMin.min( tile.mesh.boundsMin() );
			boundsMax.max( tile.mesh.boundsMax() );
		}
		mGrid.reset( boundsMin, boundsMax, kGridCellSize );
		for ( size_t i = 0; i < mTiles.size(); ++i ) {
			mGrid.add( static_cast< int >( i ), mTiles[ i ].mesh.boundsMin(), mTiles[ i ].mesh.boundsMax() );
		}
	}
	// 種類ごとに、置いた全部を1つのメッシュへまとめる（描くのはこちら）。1枚も置けなかった種類は作らない
	for ( int piece = 0; piece < TOWN_PIECE_NUM; ++piece ) {
		auto merged = std::make_unique< StaticMeshData >();
		if ( !StaticMeshMerger::merge( *mPieceData[ piece ], worlds[ piece ], merged.get() ) ) {
			continue;
		}
		mMergedMeshes.push_back( StaticMeshInstance( merged.get() ) );
		mMergedData.push_back( std::move( merged ) );
	}
}

void TownGround::draw( const ViewFrustum& frustum ) const {
	for ( const StaticMeshInstance& merged : mMergedMeshes ) {
		merged.draw( frustum );
	}
}

bool TownGround::raycast( const Vector3& origin, const Vector3& delta, float* time, Vector3* normal ) const {
	return nearestTile( origin, delta, time, normal ) != nullptr;
}

GroundMaterial TownGround::surfaceMaterial( const Vector3& point ) const {
	GroundMaterial material = kPieceMaterials[ TOWN_PIECE_EARTH ];
	materialBelow( point, &material ); // 当たった所の真上から下ろすので、当たった部品が見つかる（見つからなければ土のまま）
	return material;
}

bool TownGround::materialBelow( const Vector3& position, GroundMaterial* material ) const {
	Vector3 top( position.x, position.y + kProbeTop, position.z );
	Vector3 down( 0.f, kProbeBottom - kProbeTop, 0.f );
	float time;
	Vector3 normal;
	const Tile* tile = nearestTile( top, down, &time, &normal );
	if ( !tile ) {
		return false;
	}
	*material = kPieceMaterials[ tile->piece ];
	return true;
}

bool TownGround::heightBelow( const Vector3& position, float* height ) const {
	Vector3 top( position.x, position.y + kHeightProbeTop, position.z );
	Vector3 down( 0.f, kProbeBottom - kHeightProbeTop, 0.f );
	float time;
	Vector3 normal;
	if ( !nearestTile( top, down, &time, &normal ) ) {
		return false;
	}
	*height = top.y + down.y * time;
	return true;
}

bool TownGround::surfaceHeight( const Vector3& position, float* height ) const {
	Vector3 top( position.x, kSurfaceProbeTop, position.z );
	Vector3 down( 0.f, kSurfaceProbeBottom - kSurfaceProbeTop, 0.f );
	float time;
	Vector3 normal;
	if ( !nearestTile( top, down, &time, &normal ) ) {
		return false;
	}
	*height = top.y + down.y * time;
	return true;
}

const TownGround::Tile* TownGround::nearestTile( const Vector3& origin, const Vector3& delta, float* time, Vector3* normal ) const {
	// 1 フレームに何十回も呼ばれるので、区間ではなく合計の時間と回数で測る
	PROFILE_TOTAL( "Ground.ms" );
	PROFILE_COUNT( "Ground.query", 1 );
	// 線分が上から見て通るますにかかる部品だけを調べる（足元の縦の線分なら 1 ますぶん）
	mGrid.collect( origin, delta, &mCandidates );
	PROFILE_COUNT( "Ground.tiles", static_cast< double >( mCandidates.size() ) );
	const Tile* nearest = nullptr;
	for ( int index : mCandidates ) {
		keepNearer( mTiles[ static_cast< size_t >( index ) ], origin, delta, &nearest, time, normal );
	}
	return nearest;
}

void TownGround::keepNearer( const Tile& tile, const Vector3& origin, const Vector3& delta,
	const Tile** nearest, float* time, Vector3* normal ) const {
	float t;
	Vector3 n;
	if ( !tile.mesh.raycast( origin, delta, &t, &n ) ) {
		return;
	}
	if ( *nearest && t >= *time ) {
		return;
	}
	*time = t;
	*normal = n;
	*nearest = &tile;
}
