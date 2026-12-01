#include "GameSrc/DebugMode/TownAim.h"

#ifdef ZF_EDITOR

#include "GameSrc/DebugMode/TownEditFrame.h"

#include <algorithm>

using namespace GameLib::Math;

namespace{
	const float kHalfAngleDegree = 6.f;	// 照準の円の大きさ（視線からの角度。度）
	const float kMaxDistance = 20.f;	// 目から見ている点までがこれより遠い物は出さない（m）。道（幅 約 10m）の向かいの物までは届く
	const float kHideMargin = 1.f;		// 隠れているとみなすのに、建物の枠が手前に要る距離（m）。隣り合う建物は枠が少し重なるので、重なりのぶんでは隠さない

	bool isBuilding( TownEditKind kind ) {
		return kind == TownEditKind::Building || kind == TownEditKind::PerimeterBuilding;
	}

	// objects[ self ] の見ている点 point が、ほかの建物の枠の向こうにあるか。目が枠の中にある建物は、何も隠さない
	bool isHidden( const std::vector< TownEditObjects::Placed >& objects, int self, const Vector3& eye, const Vector3& point ) {
		Vector3 toPoint;
		toPoint.setSub( point, eye );
		const float reach = toPoint.length();
		if ( reach <= kHideMargin ) {
			return false;
		}
		Vector3 direction;
		direction.setMul( toPoint, 1.f / reach );
		for ( int i = 0; i < static_cast< int >( objects.size() ); ++i ) {
			const TownEditObjects::Placed& blocker = objects[ i ];
			if ( i == self || !isBuilding( blocker.object.kind ) || TownEditFrame::contains( eye, blocker.object.kind, blocker.at ) ) {
				continue;
			}
			float distance = 0.f;
			if ( TownEditFrame::hit( eye, direction, blocker.object.kind, blocker.at, &distance ) && distance < reach - kHideMargin ) {
				return true;
			}
		}
		return false;
	}
}

void TownAim::find( const std::vector< TownEditObjects::Placed >& objects, const Vector3& eye, const Vector3& direction, std::vector< Seen >* out ) {
	out->clear();
	for ( int i = 0; i < static_cast< int >( objects.size() ); ++i ) {
		const TownEditKind kind = objects[ i ].object.kind;
		const TownPlacement& at = objects[ i ].at;
		float distance = 0.f;
		if ( TownEditFrame::contains( eye, kind, at ) || !TownEditFrame::hitWithin( eye, direction, kind, at, kHalfAngleDegree, &distance ) ) {
			continue;
		}
		const Vector3 namePoint = TownEditFrame::axisPointNear( eye, direction, kind, at );
		// 見ている点は、視線が枠にじかに当たるならその点、円の遊びで拾っただけなら名前を出す点。遠さと、隠れているかをここで確かめる
		// distance は円のぶん広げた枠までで、本当の遠さより短い。名前を出す点は建物では奥の真ん中で、手前の壁より遠い
		Vector3 seenPoint = namePoint;
		float directDistance = 0.f;
		if ( TownEditFrame::hit( eye, direction, kind, at, &directDistance ) ) {
			seenPoint.setMadd( eye, direction, directDistance );
		}
		Vector3 toSeen;
		toSeen.setSub( seenPoint, eye );
		if ( toSeen.squareLength() > kMaxDistance * kMaxDistance ) {
			continue;
		}
		if ( !isHidden( objects, i, eye, seenPoint ) ) {
			out->push_back( { objects[ i ].object, at, namePoint, distance } );
		}
	}
	std::sort( out->begin(), out->end(), []( const Seen& a, const Seen& b ) { return a.distance < b.distance; } );
	if ( static_cast< int >( out->size() ) > kMaxNumber ) {
		out->resize( kMaxNumber );
	}
}

#endif // ZF_EDITOR
