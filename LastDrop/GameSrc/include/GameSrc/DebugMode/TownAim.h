#ifndef INCLUDED_TOWN_AIM_H
#define INCLUDED_TOWN_AIM_H

#include "GameSrc/DebugMode/TownEditObjects.h"
#include "GameLib/Math/Vector3.h"
#include <vector>

// 照準（画面の中央）の円に入っている町の物を求める計算。状態は持たない
// 円は視線から決まった角度の内側。細い物・遠い物を、線をぴったり当てなくても拾えるように広めに取る
// 円に入った物は全部返す。ただし次の物は入れない
// ・目から決まった距離より遠い物（通りの先の小さい物まで並べないため）
// ・建物の枠の向こうに隠れる物（建物の裏の物まで並べないため）
// ・目が枠の中にある物（自キャラの立つ所の印の中に立っていると、いつも出てしまうため）
// 数が多いと字が読めないので、近い順に kMaxNumber 個まで
// Debug・Profile ビルドだけ（Release では中身をビルドしない）
class TownAim{
public:
	struct Seen{
		TownEditObject object;
		TownPlacement at;					// 今の置き場所
		GameLib::Math::Vector3 namePoint;	// 名前を出す所（枠の縦の中心線のうち、視線に一番近い点）
		float distance;						// 目から、視線が円のぶん広げた枠に入るまでの距離（m）
	};
	static constexpr int kMaxNumber = 8;

	// objects のうち、eye から direction（長さ 1）への視線の円に入っている物を、近い順に out へ並べる（前の中身は捨てる）。out: nullptr 不可
	static void find( const std::vector< TownEditObjects::Placed >& objects, const GameLib::Math::Vector3& eye, const GameLib::Math::Vector3& direction, std::vector< Seen >* out );
};

#endif
