#include "GameSrc/DebugMode/TownEditPreview.h"

#ifdef ZF_EDITOR

#include "GameSrc/DebugMode/TownEditPanel.h"
#include "GameSrc/DebugMode/TownEditFrame.h"
#include "GameSrc/DebugMode/WireBox.h"
#include "GameSrc/Player/Camera/FirstPersonCamera.h"
#include "GameSrc/Render/VertexColor.h"

#include "GameLib/Graphics/Enum.h"
#include "GameLib/Math/Vector3.h"
#include "GameLib/Math/Matrix34.h"

using namespace GameLib;
using namespace GameLib::Math;

namespace{
	const unsigned kSavedColor = VertexColor::pack( 0.6f, 0.6f, 0.6f, 1.f );	// 保存した位置
	const unsigned kCurrentColor = VertexColor::pack( 1.f, 0.85f, 0.2f, 1.f );	// 今の位置（Town タブの、まだ保存していない物の字と同じ黄色）
	const int kFrameNumber = 2;			// 保存した位置と今の位置
	const int kVertexCapacity = kFrameNumber * WireBox::kVertexNumber;
	const int kBatchCapacity = 2;		// 線のまとまり 1 つ＋余裕
}

void TownEditPreview::draw( const FirstPersonCamera& camera ) {
	const TownEditPanel::Highlight* highlight = TownEditPanel::highlight();
	if ( !highlight ) {
		return;
	}
	if ( !mRenderer ) {
		mRenderer = Scene::PrimitiveRenderer::create( kVertexCapacity, kBatchCapacity );
	}
	mRenderer.setTransform( camera.projectionViewMatrix() );
	mRenderer.enableDepthTest( false );	// 建物の向こうの物も見せる
	mRenderer.enableDepthWrite( false );
	mRenderer.setBlendMode( Graphics::BLEND_LINEAR );
	mRenderer.setCullMode( Graphics::CULL_NONE );
	if ( highlight->hasSaved ) {
		WireBox::addEdges( mRenderer, TownEditFrame::boxMatrix( highlight->kind, highlight->saved ), kSavedColor );
	}
	if ( highlight->hasCurrent ) {
		WireBox::addEdges( mRenderer, TownEditFrame::boxMatrix( highlight->kind, highlight->current ), kCurrentColor );	// 回しただけなら保存した枠に重なるので、後から描いて黄色を見せる
	}
	mRenderer.draw();
}

#endif // ZF_EDITOR
