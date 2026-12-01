#ifndef INCLUDED_FREE_FALL_H
#define INCLUDED_FREE_FALL_H

// 重力で真下へ落ちる動き。落ちる速さを持ち、1 ティックごとに足元の高さを下げて、地面に着いたら終える
// 高さは持たない（持ち主が持つ）。横の動きは扱わない
class FreeFall{
public:
	FreeFall();

	void begin();				// 止まった所（落ちる速さ 0）から落ち始める
	void cancel();				// 落ちるのをやめる（また飛び始めたとき）
	bool isFalling() const;
	// 1 ティック落とした後の足元の高さを返す。height: 今の足元の高さ（m）。ground: 真下の地面の高さ（m）
	// 地面に届いたら地面の高さを返して落ち終える。始めから地面より下にいたときも、地面の高さを返して落ち終える（地面の上へ戻す）
	// 落ちている間だけ呼ぶ
	float step( float height, float ground );

private:
	bool mFalling;
	float mSpeed;	// 落ちる速さ（m/ティック。下向きが正）
};

#endif
