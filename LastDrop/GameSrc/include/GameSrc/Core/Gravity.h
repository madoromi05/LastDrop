#ifndef INCLUDED_GRAVITY_H
#define INCLUDED_GRAVITY_H

#include "GameSrc/Core/GameTime.h"

// 物が落ちる加速度の、ただ 1 か所。本当の重力で落とす物（血の滴・千切れた部位・飛ぶのをやめた自キャラ）が同じ値を使う
// 粉のように空気でゆっくり落ちる物は、それぞれが弱い値を持つ（ここの値は使わない）
namespace Gravity{
	const float kMetersPerSecondSquared = 9.8f;
	const float kPerTick = kMetersPerSecondSquared / ( GameTime::kTicksPerSecond * GameTime::kTicksPerSecond );	// 1 ティックごとに、落ちる速さ（m/ティック）へ足す量
}

#endif
