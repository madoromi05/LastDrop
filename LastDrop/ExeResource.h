#ifndef INCLUDED_EXERESOURCE_H
#define INCLUDED_EXERESOURCE_H

// exe に埋め込む物の番号。中身は ExeResource.rc が決める
// .rc も読むので、定数ではなくマクロで書く（リソース コンパイラは C++ の定数を読めない）
#define IDC_GAME_CURSOR 201	// 窓の中のマウスカーソル

#endif
