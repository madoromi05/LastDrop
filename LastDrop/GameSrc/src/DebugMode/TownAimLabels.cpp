#include "GameSrc/DebugMode/TownAimLabels.h"

#ifdef ZF_EDITOR

#include "GameSrc/DebugMode/TownAimBoard.h"
#include "GameSrc/DebugMode/TownEditFrame.h"
#include "GameSrc/DebugMode/WireBox.h"
#include "GameSrc/Player/Camera/FirstPersonCamera.h"
#include "GameSrc/Render/VertexColor.h"
#include "GameSrc/UI/UiRenderer.h"
#include "GameSrc/UI/ScreenProjection.h"

#include "GameLib/GameLib.h"
#include "GameLib/Graphics/Enum.h"
#include "GameLib/Math/Functions.h"
#include "GameLib/Math/Matrix44.h"
#include "GameLib/Math/Vector2.h"

#include <string>

using namespace GameLib;
using namespace GameLib::Math;

namespace{
	const unsigned kColor = VertexColor::pack( TownAimBoard::kRed, TownAimBoard::kGreen, TownAimBoard::kBlue );	// 枠と名前。Town タブの行と同じ色
	const int kVertexCapacity = TownAim::kMaxNumber * WireBox::kVertexNumber;
	const int kBatchCapacity = 2;	// 線のまとまり 1 つ＋余裕
	const float kHalf = 0.5f;

	// 画面に置いた名前 1 つの場所（字の真ん中と、幅の半分）
	struct NameBox{
		Vector2 center;
		float halfWidth;
	};

	// center に幅の半分 halfWidth の名前を置くとき、もう置いた名前（placed の先頭から number 個）と重ならなくなるまで下げた、字の真ん中の高さ
	float clearY( const NameBox* placed, int number, const Vector2& center, float halfWidth, float lineHeight ) {
		float y = center.y;
		bool moved = true;
		while ( moved ) {	// 下げた先で別の名前に重なることがあるので、動かなくなるまで見直す
			moved = false;
			for ( int i = 0; i < number; ++i ) {
				const bool overlapsX = GameLib::Math::abs( placed[ i ].center.x - center.x ) < placed[ i ].halfWidth + halfWidth;
				const bool overlapsY = GameLib::Math::abs( placed[ i ].center.y - y ) < lineHeight;
				const float below = placed[ i ].center.y + lineHeight;
				// 今より下へ動くときだけ動かす。1 行下げた直後は、足し算の丸めで「まだ重なっている」と出ることがあり、同じ高さへ動かし続けると終わらないため
				if ( overlapsX && overlapsY && below > y ) {
					y = below;
					moved = true;
				}
			}
		}
		return y;
	}
}

TownAimLabels::~TownAimLabels() {
	townAimBoard().clear();	// 本編のシーンと一緒に無くなるので、Town タブに前の出撃の物を残さない
}

void TownAimLabels::look( const TownLayout& layout, const FirstPersonCamera& camera ) {
	TownEditObjects::collect( layout, &mObjects );
	TownAim::find( mObjects, camera.eyePosition(), camera.viewDirection(), &mSeen );
	TownAimBoard& board = townAimBoard();
	board.clear();
	for ( const TownAim::Seen& seen : mSeen ) {
		board.add( seen.object );
	}
}

void TownAimLabels::clear() {
	mSeen.clear();
	townAimBoard().clear();
}

void TownAimLabels::drawFrames( const FirstPersonCamera& camera ) {
	if ( mSeen.empty() ) {
		return;
	}
	if ( !mRenderer ) {
		mRenderer = Scene::PrimitiveRenderer::create( kVertexCapacity, kBatchCapacity );
	}
	mRenderer.setTransform( camera.projectionViewMatrix() );
	mRenderer.enableDepthTest( false );	// 枠は物より少し大きいが、地面や隣の物に欠けないよう、手前の物に隠さない
	mRenderer.enableDepthWrite( false );
	mRenderer.setBlendMode( Graphics::BLEND_LINEAR );
	mRenderer.setCullMode( Graphics::CULL_NONE );
	for ( const TownAim::Seen& seen : mSeen ) {
		WireBox::addEdges( mRenderer, TownEditFrame::boxMatrix( seen.object.kind, seen.at ), kColor );
	}
	mRenderer.draw();
}

void TownAimLabels::addNames( const FirstPersonCamera& camera, UiRenderer* renderer ) const {
	ASSERT( renderer && "TownAimLabels : renderer is null." );
	const Matrix44 projectionView = camera.projectionViewMatrix();
	const float lineHeight = renderer->lineHeight( UI_TEXT_NORMAL );
	NameBox placed[ TownAim::kMaxNumber ];
	int placedNumber = 0;
	for ( const TownAim::Seen& seen : mSeen ) {	// 近い順なので、重なったときに動くのは遠い方
		Vector2 screen;
		if ( !ScreenProjection::worldToScreen( projectionView, seen.namePoint, &screen ) ) {
			continue;	// カメラの後ろ
		}
		const std::string name = TownEditObjects::nameOf( seen.object );
		const float halfWidth = kHalf * renderer->textWidth( name.c_str(), UI_TEXT_NORMAL );
		screen.y = clearY( placed, placedNumber, screen, halfWidth, lineHeight );
		renderer->addText( name.c_str(), screen, UI_TEXT_NORMAL, UI_ALIGN_CENTER, kColor );
		placed[ placedNumber ] = { screen, halfWidth };
		++placedNumber;
	}
}

#endif // ZF_EDITOR
