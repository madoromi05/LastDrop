#ifndef INCLUDED_TOWN_EDIT_PANEL_H
#define INCLUDED_TOWN_EDIT_PANEL_H

#include "GameSrc/Map/TownLayout.h"
#include "GameSrc/Raid/DayCondition.h"
#include "GameSrc/Player/PlayerStart.h"
#include <optional>

class TownEnvironment;
class TownEditFileState;
class RaidRecord;
class FirstPersonCamera;
class TownCache;
class CollisionWorld;
class ZombieDirector;

// F6 のエディタの「Town」タブの中身。町の物を world 座標で手直しする（Debug・Profile ビルドだけ）
//   上の段：Save（TownEdit.xml へ）・Revert（ファイルから読み直す）・Apply（今の置き場所で、同じ日の条件・同じ脱出の車・同じ居場所のまま出撃を読み直す）
//           最後の操作の結果（灰色）と警告（黄色。起動時か Revert でファイルの読めなかった行）
//   Bake の段：事前に作る床と表のファイルの状態と、書き出し（TownBakePanel）
//   選んだ物の欄：x・y・z・yaw・Reset・Delete。まだ保存していない物には、保存した座標も出す。Pick で飛んでいる自キャラの正面の物を選ぶ
//   種類ごとの一覧：物を「番号・今の x, z」で並べる（まだ保存していない物は黄色）。消してまだ保存していない物は最後に並べる。見出しの Add で飛んでいる自キャラの正面の地面に足す
//                   照準の円に入っている物の行と、その種類の見出しは水色（TownAimBoard。Debug タブの Object names を入れている間だけ）
// 置き場所は起動中ずっとある 1 つ（GameResources）を直接書き換える。保存していなくても Apply・Retry・次の出撃で使う
// 戻せる先（Reset・Revert）は、最後に保存した位置だけ。Save・Bake で保存すると、動かす前の位置・消した物・足した物の区別は残らない
// 数字を動かす・Delete・Add は、枠（TownEditPreview）と町の物の見た目（TownEditModelMover）にすぐ出る
// 移動の当たり判定・歩ける床・隠れの表と、足した箱の中身は、Apply で出撃を読み直したときに合う
// 出撃の読み直し（Apply・Bake）を待つ係（TownEditReload）はここが 1 つ持ち、Bake の段にも貸す
namespace TownEditPanel{

// 欄が読む・触る物。どれも借りるだけ（所有権は受け取らない）。無い物は nullptr
struct Context{
	TownLayout* layout;						// 起動中ずっとある、町に置く物の置き場所（GameResources）。nullptr なら欄に何も出さない
	TownEditFileState* file;				// layout と TownEdit.xml の間の様子（GameResources）。最後に保存した並びと読めなかった行を読み、Save・Revert・Bake が書き換える
	const TownEnvironment* town;			// 今の出撃の町。出撃を読み終えている間だけ
	int escapeCarSpot;						// 今の出撃の脱出の車の置き場所（town があるときだけ読む）
	DayCondition today;						// 今の出撃の日の条件（town があるときだけ読む）
	RaidRecord* record;						// Apply・Bake が、読み直す出撃の日の条件・車・自キャラの始め方を決める所
	std::optional< PlayerStart > playerNow;	// 今の自キャラの居場所（写し）。Apply・Bake が読み直した出撃を同じ所から始める。自キャラが居なければ無し
	const FirstPersonCamera* flightCamera;	// 飛んでいる自キャラの視点（飛んでいる間だけ）。Pick と Add がこの正面の線を使う
	TownCache* cache;						// Bake が床と表を作って書き出す所（起動中ずっとある 1 つ）
	const CollisionWorld* collisionWorld;	// 今の出撃の移動の当たり判定の名簿。Bake が床を作る材料（town があるときだけ）
	const ZombieDirector* zombies;			// 今の出撃のゾンビの係。Release が床を作る長さを求める（town があるときだけ）
};

void update( const Context& context );	// F6 が開いている間、Town タブを出していなくても 1 回の描画につき 1 回呼ぶ（読み直しの待ちと Bake を進める）。Release では何もしない
void draw( const Context& context );	// Town タブを出しているときに、1 回の描画につき 1 回呼ぶ（update の後）。Release では何もしない

// 選んでいる物の、保存した位置と今の位置（TownEditPreview が枠を描く）
struct Highlight{
	TownEditKind kind;
	bool hasSaved;			// 今と違う、保存した位置があるか（動かしていない物と、足してまだ保存していない物には無い）
	TownPlacement saved;
	bool hasCurrent;		// 今の位置があるか（消してまだ保存していない物には無い）
	TownPlacement current;
};
const Highlight* highlight();	// F6 が開いていて何か選んでいるなら、その物（最後に欄を描いたときの値）。それ以外は nullptr。Release では常に nullptr

} //namespace TownEditPanel

#endif
