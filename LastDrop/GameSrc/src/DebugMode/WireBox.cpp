#include "GameSrc/DebugMode/WireBox.h"

#include "GameLib/Math/Vector3.h"

using namespace GameLib;
using namespace GameLib::Math;

namespace{
	// 隅の番号の 1・2・4 の位が、それぞれ X・Y・Z の -1/+1 にあたる（隅 i と i|位 を結ぶと辺になる）
	const int kCornerNumber = 8;
	const int kAxisBits[] = { 1, 2, 4 };
	const float kCubeHalf = 1.f;	// 立方体の幅の半分（-1〜1）
}

void WireBox::addEdges( Scene::PrimitiveRenderer& renderer, const Matrix34& box, unsigned color ) {
	Vector3 corners[ kCornerNumber ];
	for ( int i = 0; i < kCornerNumber; ++i ) {
		const Vector3 local(
			( i & kAxisBits[ 0 ] ) ? kCubeHalf : -kCubeHalf,
			( i & kAxisBits[ 1 ] ) ? kCubeHalf : -kCubeHalf,
			( i & kAxisBits[ 2 ] ) ? kCubeHalf : -kCubeHalf );
		box.mul( &corners[ i ], local );
	}
	for ( int i = 0; i < kCornerNumber; ++i ) {
		for ( int bit : kAxisBits ) {
			if ( !( i & bit ) ) {	// 1 つの位だけ違う隅どうしを結ぶ（同じ辺を 2 回積まないよう、位が立っていない側からだけ）
				renderer.addLine( corners[ i ], corners[ i | bit ], color, color );
			}
		}
	}
}
