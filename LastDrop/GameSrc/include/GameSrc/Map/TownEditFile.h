#ifndef INCLUDED_TOWN_EDIT_FILE_H
#define INCLUDED_TOWN_EDIT_FILE_H

#include "GameSrc/Map/TownLayout.h"
#include <string>
#include <vector>

// 町に置く物の並び（TownLayout）を XML のファイルへ書く・ファイルから読む。町に置く物の置き場所は、このファイルだけが持つ
//   <TownEdit version="2">
//     <Object kind="Building" x="-39.07" y="0.15" z="-39.07" yaw="90"/>
//     <Object kind="Crate" x="8" y="0" z="15.5" yaw="180"/>
//   </TownEdit>
// 1 行に 1 つの物を、並びの順に書く（git の差分で、どの物を動かしたかを 1 行ずつ読めるように）
// 読むのは全部のビルド（.pak からも読める）。書くのは ZF_EDITOR だけ
// 値は自分で文字にする（PseudoXml の float の配列は 4 桁で丸めるので、元の値へ戻らない）
namespace TownEditFile{

extern const char* const kPath;	// ゲームが読むファイルの場所

// path から読んで out へ入れる（out は先に空にする）。1 行ごとに確かめ、読めない行（属性の欠け・数でない値・知らない kind）は
// 入れずに warnings へ理由を足す。版の違いも warnings へ足し、読めた行は入れる
// ファイルが無い・読めない・<TownEdit> が無い（壊れている）ときは false で out は空・warnings に理由の 1 行
// 町を組み立てるのに数が足りるかは見ない（TownLayoutLimits::shortage）
// warnings の文は英字で書く。F6 の Town タブにも出すが、F6 の字形には日本語が無いため
bool load( const char* path, TownLayout* out, std::vector< std::string >* warnings );

#ifdef ZF_EDITOR
// layout を path へ書く。一時ファイルに書いてから置き換える（途中で止まっても前のファイルが壊れない）
// 書けなかったら false と、その理由を error に入れる。一時ファイルは消す
bool save( const char* path, const TownLayout& layout, std::string* error );
#endif

} //namespace TownEditFile

#endif
