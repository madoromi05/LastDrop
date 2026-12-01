#ifndef INCLUDED_TOWN_EDIT_OBJECTS_H
#define INCLUDED_TOWN_EDIT_OBJECTS_H

#include "GameSrc/Map/TownLayout.h"
#include <string>
#include <vector>

// F6 の Town タブが扱う町の物 1 つを指す名前
struct TownEditObject{
	unsigned id;		// TownLayout の番号。同じ物かはこれで見分ける
	TownEditKind kind;
	int number;			// 種類の中で前から何番目か（0 から）。画面に出す番号で、前の物を消すと 1 つ詰まる
};

// 今の町にある物を並べ、Town タブの一覧と同じ名前を付ける
// Town タブの一覧と Pick（TownEditPanel）・照準の円の名前（TownAimLabels）が、同じ物を同じ名前で指せるように 1 か所にまとめる
// 状態は持たない。置き場所は変えない。Debug・Profile ビルドだけ（Release では中身をビルドしない）
class TownEditObjects{
public:
	struct Placed{
		TownEditObject object;
		TownPlacement at;	// 今の置き場所
	};

	static void collect( const TownLayout& layout, std::vector< Placed >* out );	// 今の町にある物を out に並べる（前の中身は捨てる）。out: nullptr 不可
	static std::string nameOf( const TownEditObject& object );						// 種類と番号（「Crate #12」）
};

#endif
