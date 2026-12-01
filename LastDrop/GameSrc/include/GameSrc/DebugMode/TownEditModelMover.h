#ifndef INCLUDED_TOWN_EDIT_MODEL_MOVER_H
#define INCLUDED_TOWN_EDIT_MODEL_MOVER_H

#include "GameSrc/Map/TownLayout.h"
#include "GameSrc/World/GameObjectHandle.h"
#include <vector>

class GameWorld;

// F6 の Town タブの手直し（動かす・消す・足す）を、読み込んだ出撃の町の見た目へその場で写す係（確かめ用）
// 動かす：建物・町を囲む建物・ゴミ箱・木箱・消火栓・街灯（光は柱の置き場所から出るので一緒に動く）・脱出の車
// 消す：物は残して見えなくする（描かない・弾と視線が通る・見て使えない・街灯の光も消える）。Reset で戻すと中身もそのまま
// 足す：建物・ゴミ箱・木箱・消火栓・街灯を、足した位置に見せる物として置く（GameWorld::spawnTownEditPreview。箱は漁れない）
//   建物も建物の並びには入れず、置物と同じ物として置く（並びを増やすと、弾の名簿と隠れの表の番号が古い場所を指すため）
// 写さない物：移動の当たり判定・ゾンビの歩ける床・隠れの表。どれも Apply で出撃を読み直したときに合う
//   消した物の場所には見えない壁が残り、動かした物・足した物はすり抜ける
// 町の物と置き場所の対応は、最初の follow で 1 回だけ決め、その後は TownLayout の番号で指す
//   その時の置き場所は、町を組み立てた置き場所と同じ（変えられるのは F6 の Town タブだけで、出撃を読み終えるまでは欄を出さない）
// GameEditorBridge が持ち、出撃の世界と同じだけ生きる（読み直した別の世界の物を指さないため）。置き場所は変えない
class TownEditModelMover{
public:
	TownEditModelMover();

	// 置き場所が前の呼び出しから変わっていれば、町の物の見た目を今の置き場所に合わせる（変わっていなければ何もしない）
	// world: 読み終えた出撃の世界。いつも同じ世界であること。借りるだけ。update の外で呼ぶ（見せる物を置く・消すため）
	void follow( const TownLayout& layout, GameWorld* world );

private:
	// 読み込んだ町を組み立てた物 1 つと、その見た目
	// 今日の出撃に置かない車と、形を作れず置けなかった物は、見た目を持たない（枠だけ動く）
	struct Binding{
		unsigned id;				// TownLayout の番号
		int buildingIndex;			// 建物なら TownEnvironment::buildings の添字。ほかは kNoIndex
		GameObjectHandle prop;		// 置物の物。建物と、見た目を持たない物では何も指さない
		TownPlacement shown;		// 今見えている位置
		bool hidden;				// 消したので見えなくしているか
		bool lightWasOn;			// 見えなくする前に光が付いていたか（光を持つ物だけ。hidden の間だけ読む）
	};
	// 読み込んだ後に足した物を見せるために置いた物 1 つ
	struct Preview{
		unsigned id;				// 見せている物の TownLayout の番号
		GameObjectHandle object;	// 置いた物。形の構築に失敗して置けなかったなら何も指さない
		TownPlacement shown;
	};

	void bind( const TownLayout& layout, GameWorld* world );								// 町の物と置き場所の対応を決める
	void showBinding( Binding* binding, const TownPlacement* to, GameWorld* world ) const;	// binding の物を to へ動かす。to が nullptr なら見えなくする
	void setHidden( Binding* binding, bool hidden, GameWorld* world ) const;
	void syncPreviews( const TownLayout& layout, GameWorld* world );						// 見せる物を、今の足した物に合わせて置く・動かす・消す
	bool isBound( unsigned id ) const;														// 読み込んだ町を組み立てた物か
	bool isPreviewed( unsigned id ) const;													// 見せる物を置いた物か

	std::vector< Binding > mBindings;
	std::vector< Preview > mPreviews;
	bool mBound;			// bind を済ませたか
	unsigned mRevision;		// 最後に写した置き場所の TownLayout::revision（mBound の後だけ読む）
};

#endif
