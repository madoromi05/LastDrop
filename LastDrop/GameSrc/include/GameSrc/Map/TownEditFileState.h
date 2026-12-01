#ifndef INCLUDED_TOWN_EDIT_FILE_STATE_H
#define INCLUDED_TOWN_EDIT_FILE_STATE_H

#include "GameSrc/Map/TownLayout.h"
#include <string>
#include <vector>

// 起動中の町に置く物の並び（TownLayout）と、TownEdit.xml の中身の間の様子
// 最後にファイルを読んだ・書いたときの並びの写しと、そのとき読めなかった行の理由を覚える
//   写しは、F6 の Town タブが、まだ保存していない物を見分けて元へ戻す（Reset）のに使う。保存すると写しも今の並びになり、動かす前の位置は残らない
//   読めなかった行は並びに入っていない。今の並びをそのまま書くと、その行がファイルから消える
// F6 の Town タブの Bake は、これで先に TownEdit.xml を保存するかを決める（手で書いたファイルを黙って書き換えないため）
// 起動から終了まで 1 つ（GameResources が TownLayout の隣に持つ）。起動時の読み込みと、F6 の Save・Revert・Bake が更新する
class TownEditFileState{
public:
	// Bake が床と表を書く前に、TownEdit.xml をどうするか
	enum class BakeSave{
		Keep,	// 書き直さない（ファイルが今の並びのまま）
		Save,	// 先に保存する（次の起動が同じ町を組み立てて、指紋が合うように）
		Refuse,	// 読めなかった行があるので保存せず、Bake を止める。ファイルを直すか、Save で今の並びを書くかは使う人が決める
	};

	void loaded( const TownLayout& layout, const std::vector< std::string >& warnings );	// ファイルを読んだ後（起動時・Revert）に呼ぶ。layout を写す。warnings: TownEditFile::load が足した理由。空なら全部読めた
	void saved( const TownLayout& layout );													// ファイルへ書いた後に呼ぶ。layout を写す。ファイルが並びと同じになるので、読めなかった行の理由も消す
	const TownLayout& savedLayout() const;													// 最後に読んだ・書いたときの並びの写し
	const std::vector< std::string >& warnings() const;										// 最後に読んだときの、読めなかった行の理由（書いた後は空）。F6 の Town タブに黄色で出す
	BakeSave bakeSave( const TownLayout& layout, bool fileExists ) const;					// Bake が先に保存するか。fileExists: TownEdit.xml があるか

private:
	TownLayout mSaved;
	std::vector< std::string > mWarnings;
};

#endif
