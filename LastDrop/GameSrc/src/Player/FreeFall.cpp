#include "GameSrc/Player/FreeFall.h"
#include "GameSrc/Core/Gravity.h"

#include "GameLib/GameLib.h"

FreeFall::FreeFall() :
	mFalling( false ),
	mSpeed( 0.f ) {
}

void FreeFall::begin() {
	mFalling = true;
	mSpeed = 0.f;
}

void FreeFall::cancel() {
	mFalling = false;
	mSpeed = 0.f;
}

bool FreeFall::isFalling() const {
	return mFalling;
}

float FreeFall::step( float height, float ground ) {
	ASSERT( mFalling && "FreeFall : not falling." );
	mSpeed += Gravity::kPerTick;
	const float next = height - mSpeed;
	if ( next > ground ) {
		return next;
	}
	cancel();
	return ground;	// 地面より下から始めたときも、地面の上へ戻す（地面の下に残すと、歩く移動は足元の近くの面しか探さないので上がって来られない）
}
