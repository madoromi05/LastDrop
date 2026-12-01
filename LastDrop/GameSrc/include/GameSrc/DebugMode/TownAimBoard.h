#ifndef INCLUDED_TOWN_AIM_BOARD_H
#define INCLUDED_TOWN_AIM_BOARD_H

#include "GameSrc/DebugMode/TownEditObjects.h"
#include <vector>

// 照準の円に今入っている町の物の、受け渡しの入れ物（Debug・Profile ビルドだけ）
// 書くのは本編の表示（TownAimLabels）、読むのは F6 の Town タブ（TownEditPanel。一覧の行と種類の見出しの色を変える）
// 書く側と読む側が互いを知らずに済むよう、間に置く（DebugSwitches と同じ考え方）
class TownAimBoard{
public:
	// 照準の円に入った物を示す色（0〜1）。町の中の枠と名前・Town タブの行が同じ色を使う
	// Town タブで選んでいる物の枠とまだ保存していない行（黄色）・保存した位置の枠（灰色）と見分けられる水色
	static constexpr float kRed = 0.4f;
	static constexpr float kGreen = 0.95f;
	static constexpr float kBlue = 1.f;

	void clear();									// 何も入っていないことにする（表示を切っている間・本編のシーンが無くなったとき）
	void add( const TownEditObject& object );		// 照準の円に入った物を 1 つ足す
	bool has( unsigned id ) const;					// TownLayout の番号が id の物が今、照準の円に入っているか
	bool hasKind( TownEditKind kind ) const;		// kind の物が 1 つでも入っているか

private:
	std::vector< TownEditObject > mObjects;
};

TownAimBoard& townAimBoard();	// 起動中ずっと 1 つ

#endif
