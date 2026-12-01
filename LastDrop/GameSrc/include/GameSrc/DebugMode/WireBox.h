#ifndef INCLUDED_WIRE_BOX_H
#define INCLUDED_WIRE_BOX_H

#include "GameLib/Math/Matrix34.h"
#include "GameLib/Scene/PrimitiveRenderer.h"

// 確認用の表示が描く、箱の辺の線。箱は「-1〜1 の立方体を行列で置いたもの」（HitMath と同じ箱の持ち方）
// 部位の当たり判定の箱と、町の物の枠が同じ結び方をするので、ここ 1 か所にまとめる。状態は持たない
class WireBox{
public:
	static constexpr int kEdgeNumber = 12;
	static constexpr int kVerticesPerEdge = 2;
	static constexpr int kVertexNumber = kEdgeNumber * kVerticesPerEdge;	// 箱 1 つに要る頂点の数。描く側が PrimitiveRenderer の容量を決めるのに使う

	// box で置いた箱の 12 辺を renderer へ積む。color: 線の色（VertexColor::pack の並び）。renderer: 作ってある物
	static void addEdges( GameLib::Scene::PrimitiveRenderer& renderer, const GameLib::Math::Matrix34& box, unsigned color );
};

#endif
