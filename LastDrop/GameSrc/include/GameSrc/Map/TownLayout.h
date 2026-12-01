#ifndef INCLUDED_TOWN_LAYOUT_H
#define INCLUDED_TOWN_LAYOUT_H

#include "GameSrc/Map/TownMap.h"
#include <vector>

// 町に置く物の種類（道路・歩道・床・土のほかの全部）。ファイルの kind の綴りは townEditKindName と同じ
enum class TownEditKind{
	Building,
	PerimeterBuilding,
	Dumpster,
	Crate,
	FireHydrant,
	StreetLight,
	ZombieSpawn,
	EscapeCar,
	PlayerStart,
	Count,
};

const char* townEditKindName( TownEditKind kind );					// ファイルの kind の綴り
bool townEditKindFromName( const char* name, TownEditKind* out );	// 綴りから種類を求める。知らない綴りなら false で out は変えない
bool townEditKindCanAddOrDelete( TownEditKind kind );				// 足す・消すができる種類か（脱出の車と自キャラの始めの位置は数を変えないので false）

// 町に置く物の置き場所の並び。TownMap がこの並びから町を組み立てる
// 物ごとに今の置き場所だけを持ち、動かす前の置き場所は持たない
// 物は番号（Object::id）で指す。番号は起動中だけの物でファイルには書かず、消した物の番号を別の物に使うことも無い
// 並びの順番は建物の番号と町の指紋に入るので、動かしても変えず、足した物は最後に置く
// ファイルの読み書きは TownEditFile、数の決まりは TownLayoutLimits、最後に保存した並びは TownEditFileState が持つ
class TownLayout{
public:
	static constexpr unsigned kNoId = 0;	// どの物も指していない番号
	struct Object{
		unsigned id;
		TownEditKind kind;
		TownPlacement at;
	};

	TownLayout();

	unsigned add( TownEditKind kind, const TownPlacement& at );	// 並びの最後に足し、その番号を返す
	void move( unsigned id, const TownPlacement& to );			// id: 並びにある番号
	void remove( unsigned id );									// id: 並びにある番号
	void clear();
	// id の物を、saved にある置き場所へ戻す。消した物は、saved と同じ順番になる所へ戻す。id: saved にある番号
	void restore( unsigned id, const TownLayout& saved );
	// 中身を loaded に入れ替える。saved（最後に読み書きした並び）と同じ物には saved の番号を付け、ほかの物には新しい番号を付ける
	// 番号をそろえるのは、読み込んだ町の物との対応（TownEditModelMover）をファイルの読み直しで切らないため
	void reload( const TownLayout& loaded, const TownLayout& saved );

	const std::vector< Object >& objects() const;
	const Object* find( unsigned id ) const;							// 無ければ nullptr。並びを変えると無効になる
	std::vector< TownPlacement > placements( TownEditKind kind ) const;	// kind の物の置き場所を、並びの順に写して返す
	int count( TownEditKind kind ) const;
	unsigned revision() const;											// 中身を変えるたびに増える数。F6 が、床と表の状態を求め直すかを見分ける

private:
	std::vector< Object >::iterator iteratorOf( unsigned id );	// 無ければ end

	std::vector< Object > mObjects;
	unsigned mRevision;
	unsigned mNextId;	// 次に足す物の番号。clear でも戻さない（消した物の番号を別の物に使わないため）
};

#endif
