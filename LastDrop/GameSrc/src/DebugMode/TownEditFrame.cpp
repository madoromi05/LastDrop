#include "GameSrc/DebugMode/TownEditFrame.h"

#ifdef ZF_EDITOR

#include "GameSrc/Math/PlacementMatrix.h"
#include "GameSrc/Hit/HitMath.h"
#include "GameSrc/Math/ScalarMath.h"

#include "GameLib/Math/Functions.h"

using namespace GameLib::Math;

namespace{
	const int kKindNumber = static_cast< int >( TownEditKind::Count );
	const float kHalf = 0.5f;

	// 枠の箱の大きさ（m）。物の向きで見た左右（X）の半分・足元からの高さ・前後（Z）の半分。物のモデルの頂点を囲む箱を少し丸めた値
	struct FrameSize{
		float halfWidth;
		float height;
		float halfDepth;
	};
	const FrameSize kPersonFrame = { 0.4f, 1.8f, 0.4f };	// 人 1 人ぶん（立つ所の印。モデルが無い）
	const FrameSize kBuildingFrame = { 4.2f, 14.f, 4.f };	// 建物。ブロックの中も町を囲むのも、足元の板の無い同じ形（building_noground.txt。WorldBuilder）
	const FrameSize kFrameSizes[ kKindNumber ] = {
		kBuildingFrame,				// Building
		kBuildingFrame,				// PerimeterBuilding
		{ 0.9f, 1.25f, 0.55f },		// Dumpster
		{ 0.55f, 0.65f, 0.35f },	// Crate
		{ 0.15f, 0.8f, 0.17f },		// FireHydrant
		{ 0.26f, 3.9f, 0.26f },		// StreetLight：柱とランタン
		kPersonFrame,				// ZombieSpawn
		{ 1.25f, 3.f, 2.25f },		// EscapeCar：UAZ
		kPersonFrame,				// PlayerStart
	};

	const float kPickRange = 1000.f;			// 線の長さ（m）。町の端から端より長くして、見えている物はどれも届くようにする
	const float kGroundHeight = 0.f;			// 足す物を置く地面（車道の面。TownPlacement の y の基準）
	const float kAddFallbackDistance = 5.f;		// 線が地面に当たらないときに、目から前へ置く距離（m）
	const float kCubeHalf = 1.f;				// 枠の箱にする立方体の幅の半分（-1〜1）
	const float kNoMargin = 0.f;				// 枠を広げない
	const float kVerticalLimit = 0.0001f;		// 線がほぼ真上・真下を向いているとみなす、水平の成分の 2 乗の下限

	const FrameSize& sizeOf( TownEditKind kind ) {
		return kFrameSizes[ static_cast< int >( kind ) ];
	}

	Matrix34 makeBox( TownEditKind kind, const TownPlacement& at, float margin ) {	// kind の枠を、どの向きにも margin（m）だけ外へ広げて at に置いた行列
		const FrameSize& size = sizeOf( kind );
		Matrix34 box = PlacementMatrix::make( at.position(), at.yawDegree );
		box.translate( 0.f, kHalf * size.height, 0.f );	// 足元から上へ立てる（-1〜1 の立方体の底を足元に合わせる）
		box.scale( size.halfWidth + margin, kHalf * size.height + margin, size.halfDepth + margin );
		return box;
	}

	bool rayEntersBox( const Matrix34& box, const Vector3& eye, const Vector3& direction, float* distance ) {	// eye から direction（長さ 1）へ伸ばした線が box に入るまでの距離（m）を distance に書いて true。目が中なら 0
		Matrix34 toLocal;
		toLocal.setInverse( box );
		Vector3 delta;
		delta.setMul( direction, kPickRange );
		Vector3 localOrigin;
		Vector3 localDelta;
		toLocal.mul( &localOrigin, eye );
		toLocal.mul33( &localDelta, delta );
		float time = 0.f;
		Vector3 localNormal;	// 向きは使わない
		if ( !HitMath::segmentUnitCube( localOrigin, localDelta, &time, &localNormal ) ) {
			return false;
		}
		*distance = time * kPickRange;
		return true;
	}

	float squareDistanceToRay( const Vector3& eye, const Vector3& direction, const Vector3& p ) {	// p から線までの距離の 2 乗。線は eye から direction へだけ伸び、後ろへは伸びない
		Vector3 toPoint;
		toPoint.setSub( p, eye );
		const float along = toPoint.dot( direction );
		if ( along <= 0.f ) {
			return toPoint.squareLength();
		}
		Vector3 closest;
		closest.setMadd( eye, direction, along );
		Vector3 gap;
		gap.setSub( p, closest );
		return gap.squareLength();
	}
}

Matrix34 TownEditFrame::boxMatrix( TownEditKind kind, const TownPlacement& at ) {
	return makeBox( kind, at, kNoMargin );
}

Vector3 TownEditFrame::center( TownEditKind kind, const TownPlacement& at ) {
	return PlacementMatrix::translationOf( boxMatrix( kind, at ) );
}

bool TownEditFrame::hit( const Vector3& eye, const Vector3& direction, TownEditKind kind, const TownPlacement& at, float* distance ) {
	return rayEntersBox( boxMatrix( kind, at ), eye, direction, distance );
}

int TownEditFrame::pick( const Vector3& eye, const Vector3& direction, const std::vector< Target >& targets ) {
	int nearestHit = kNoTarget;
	float nearestHitDistance = 0.f;
	int nearestCenter = kNoTarget;
	float nearestCenterSquare = 0.f;
	for ( int i = 0; i < static_cast< int >( targets.size() ); ++i ) {
		const Target& target = targets[ i ];
		float distance = 0.f;
		if ( hit( eye, direction, target.kind, target.at, &distance ) && ( nearestHit == kNoTarget || distance < nearestHitDistance ) ) {
			nearestHit = i;
			nearestHitDistance = distance;
		}
		const float square = squareDistanceToRay( eye, direction, center( target.kind, target.at ) );
		if ( nearestCenter == kNoTarget || square < nearestCenterSquare ) {
			nearestCenter = i;
			nearestCenterSquare = square;
		}
	}
	return ( nearestHit != kNoTarget ) ? nearestHit : nearestCenter;
}

bool TownEditFrame::contains( const Vector3& point, TownEditKind kind, const TownPlacement& at ) {
	Matrix34 toLocal;
	toLocal.setInverse( boxMatrix( kind, at ) );
	Vector3 local;
	toLocal.mul( &local, point );
	return GameLib::Math::abs( local.x ) <= kCubeHalf && GameLib::Math::abs( local.y ) <= kCubeHalf && GameLib::Math::abs( local.z ) <= kCubeHalf;
}

bool TownEditFrame::hitWithin( const Vector3& eye, const Vector3& direction, TownEditKind kind, const TownPlacement& at, float slackDegree, float* distance ) {
	Vector3 toCenter;
	toCenter.setSub( center( kind, at ), eye );
	const float margin = toCenter.length() * GameLib::Math::tan( slackDegree );
	return rayEntersBox( makeBox( kind, at, margin ), eye, direction, distance );
}

Vector3 TownEditFrame::axisPointNear( const Vector3& eye, const Vector3& direction, TownEditKind kind, const TownPlacement& at ) {
	// 視線「eye + s × direction」と縦の線「足元 + t × 上向き」が一番近づく所の t を求める
	const Vector3 foot = at.position();
	Vector3 fromFoot;
	fromFoot.setSub( eye, foot );
	const float along = direction.dot( fromFoot );
	const float flatSquare = 1.f - direction.y * direction.y;	// 視線の水平の成分の 2 乗
	float up = fromFoot.y;										// 真上・真下を向いているときは、目の高さ
	if ( flatSquare > kVerticalLimit ) {
		up = ( fromFoot.y - direction.y * along ) / flatSquare;
	}
	up = ScalarMath::clamp( up, 0.f, sizeOf( kind ).height );
	return Vector3( foot.x, foot.y + up, foot.z );
}

Vector3 TownEditFrame::addPoint( const Vector3& eye, const Vector3& direction ) {
	if ( direction.y != 0.f ) {
		const float along = ( kGroundHeight - eye.y ) / direction.y;
		if ( along > 0.f ) {
			Vector3 ground;
			ground.setMadd( eye, direction, along );
			ground.y = kGroundHeight;	// 割り算の誤差で地面から浮かせない
			return ground;
		}
	}
	Vector3 ahead;
	ahead.setMadd( eye, direction, kAddFallbackDistance );
	ahead.y = kGroundHeight;
	return ahead;
}

#endif // ZF_EDITOR
