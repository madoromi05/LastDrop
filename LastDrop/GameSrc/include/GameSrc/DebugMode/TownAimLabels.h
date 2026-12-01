#ifndef INCLUDED_TOWN_AIM_LABELS_H
#define INCLUDED_TOWN_AIM_LABELS_H

#include "GameSrc/DebugMode/TownAim.h"
#include "GameSrc/DebugMode/TownEditObjects.h"
#include "GameLib/Scene/PrimitiveRenderer.h"
#include <vector>

class TownLayout;
class FirstPersonCamera;
class UiRenderer;

// 照準の円に入った町の物を、枠と名前（種類と番号。F6 の Town タブの一覧と同じ）で示す（開発中の確認用）
// 町の中の物が Town タブのどの行かを、歩きながら・飛びながら見分けるため。円に入った物が複数あれば、全部に出す（TownAim）
// 枠は 3D の線、名前は UI の字で、描く所が分かれる。look で求めた物を覚えておき、drawFrames と addNames が同じ物を描く
// 覚えた物は TownAimBoard にも書く（F6 の Town タブが、同じ物の行の色を変える）
// 町も置き場所も読むだけで、変えない。Debug・Profile ビルドだけ（Release では中身をビルドしない）
class TownAimLabels{
public:
	~TownAimLabels();															// TownAimBoard を空にする
	void look( const TownLayout& layout, const FirstPersonCamera& camera );	// camera の照準の円に入った物を求めて覚える（前のぶんは捨てる）。カメラを置いた後、描く前に呼ぶ
	void clear();																// 覚えた物を捨てる（表示を切っている間）
	// 覚えた物の枠を描く。1 フレームに 1 回まで（PrimitiveRenderer の約束）。覚えた物が無ければ何もしない
	// 他のものを描いた後、同じ描画先（PostProcess の beginScene〜endScene の間）で呼ぶ
	void drawFrames( const FirstPersonCamera& camera );
	// 覚えた物の名前を renderer に積む。字が重なる物は、遠い方を 1 行ずつ下へずらす。PostProcess::endScene の後、HUD を描く前に呼ぶ
	// renderer: nullptr 不可
	void addNames( const FirstPersonCamera& camera, UiRenderer* renderer ) const;

private:
	GameLib::Scene::PrimitiveRenderer mRenderer;		// 最初に描くときに作る（それまでは空）
	std::vector< TownEditObjects::Placed > mObjects;	// 今の町の物を並べる作業領域（毎回の look で確保し直さないために持つ）
	std::vector< TownAim::Seen > mSeen;					// 最後の look で照準の円に入っていた物（近い順）
};

#endif
