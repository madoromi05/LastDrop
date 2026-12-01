#ifndef INCLUDED_TOWN_LAYOUT_LIMITS_H
#define INCLUDED_TOWN_LAYOUT_LIMITS_H

#include "GameSrc/Map/TownLayout.h"
#include <string>

// 町に置く物の数の決まり。漁れる場所とゾンビの湧く候補が、使う側の必要な数を下回らないようにする
// 数を比べるだけで、並びは変えない
// F6 の Town タブの Delete と、ファイルを読んだ後の確かめ（起動時・Revert）が、同じ決まりを使う
struct TownLayoutLimits{
	int minLootSpots;		// ゴミ箱と木箱の数の合計の下限
	int minCrates;			// 木箱の数の下限
	int minZombieSpawns;	// ゾンビの湧く候補の数の下限

	static TownLayoutLimits current();										// 今の調整値（ガソリン・ライフルの数）と日の条件（一番多いゾンビの数）から求める
	bool canRemove( const TownLayout& layout, TownEditKind kind ) const;	// layout から kind をもう 1 つ消しても、下限を割らないか
	std::string shortage( const TownLayout& layout ) const;					// layout で町を組み立てられない理由。足りていれば空。F6 の字形に日本語が無いので英字で書く
};

#endif
