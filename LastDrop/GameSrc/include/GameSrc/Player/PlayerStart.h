#ifndef INCLUDED_PLAYER_START_H
#define INCLUDED_PLAYER_START_H

#include "GameLib/Math/Vector3.h"

// 出撃の始めの自キャラの置き方
// ふつうの出撃は町の始めの位置から作る。F6 の Town タブの読み直しは、読み直す前の自キャラから作る
struct PlayerStart{
	GameLib::Math::Vector3 position;	// 足元の位置
	float yawDegree;					// 体と視点の水平の向き（度。0 は +Z）
	float pitchDegree;					// 視点の上下の向き（度。正で見下ろす）
	bool flying;						// 確認用の飛ぶ動き（PlayerFlightComponent）で始めるか
};

#endif
