#ifndef INCLUDED_PLAYER_FLIGHT_COMPONENT_H
#define INCLUDED_PLAYER_FLIGHT_COMPONENT_H

#include "GameSrc/World/Component.h"
#include "GameSrc/Player/PlayerCommand.h"
#include "GameSrc/Player/FreeFall.h"
#include "GameLib/Math/Vector3.h"

// 自キャラを飛ばす確認用の部品（町やゾンビを好きな所から見て回る。Debug・Profile ビルドだけ PlayerFactory が付ける）
// 飛んでいる間は、歩く代わりに次の動きで体ごと進む（目もそのまま付いて来る）：
//   W/S は視線の向きそのまま（見下ろして W なら降りていく）、A/D は水平、Space で上がり Ctrl で下がる。Shift を押している間はさらに速い
//   壁・地面はすり抜ける。撃つ・覗く・E で使う・カバンは歩いているときと同じ
// 飛ぶ・やめるは F6 の Debug タブの Fly（DebugSwitches::toggleFlight を GameEditorBridge が読んで toggle を呼ぶ）
// やめるとその場から重力で地面まで落ちる（FreeFall）。落ちている間は、歩くときと同じに横へ動ける。落ちてもダメージは無い
// 動かすのは PlayerComponent（この部品は自分では動かず、進む量と落ちた後の高さを返すだけ）
class PlayerFlightComponent : public Component{
public:
	PlayerFlightComponent();

	void toggle();				// 飛ぶ・やめるを切り替える。やめたら落ち始める
	bool isFlying() const;
	bool isFalling() const;		// 飛ぶのをやめて、地面まで落ちている途中か
	// このティックに進む量（m）。command の前後・横・上下と、カメラの向き（度。FirstPersonCamera::yaw / pitch）から
	GameLib::Math::Vector3 step( const PlayerCommand& command, float cameraYaw, float cameraPitch ) const;
	float fall( float height, float ground );	// 落ちている間の、1 ティック落とした後の足元の高さ（FreeFall::step）。height: 今の足元の高さ。ground: 真下の地面の高さ

private:
	bool mFlying;
	FreeFall mFall;	// 飛ぶのをやめた後の落ちる動き
};

#endif
