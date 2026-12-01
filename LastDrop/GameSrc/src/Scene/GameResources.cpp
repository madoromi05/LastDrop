#include "GameSrc/Scene/GameResources.h"
#include "GameSrc/Map/TownEditFile.h"
#include "GameSrc/Map/TownLayoutLimits.h"
#include "GameLib/GameLib.h"
#include "Framework.h"

#include <string>
#include <vector>

using namespace GameLib;

GameResources::GameResources() :
	mMusic( &mAudio ) {
	// 前に保存した設定があれば使う（無ければ既定値）。音量はここで一度流しておく（設定画面を開かなくても効くように）
	mSettings.load();
	mSettings.applyAudio( mAudio );
	loadTown();
}

void GameResources::loadTown() {
	// 読めなかった行の理由は F6 の Town タブにも出すので残す（その行は並びに無いので、Bake が黙ってファイルを書き直さないように）
	std::vector< std::string > warnings;
	const bool loaded = TownEditFile::load( TownEditFile::kPath, &mTownLayout, &warnings );
	const std::string shortage = TownLayoutLimits::current().shortage( mTownLayout );
	if ( !shortage.empty() ) {
		warnings.push_back( shortage );
	}
	for ( const std::string& warning : warnings ) {
		cout << "TownEdit: " << warning.c_str() << endl;
	}
	if ( !loaded || !shortage.empty() ) {
		Framework::exitWithError( L"町のデータ（Resource/Map/TownEdit.xml）が読めないか、物が足りません。LastDrop.exe と LastDrop.pak を同じ版にそろえてください。" );
	}
	mTownEditFile.loaded( mTownLayout, warnings );
}

MeshCache& GameResources::meshes() {
	return mMeshes;
}

AudioEngine& GameResources::audio() {
	return mAudio;
}

MusicPlayer& GameResources::music() {
	return mMusic;
}

UiRenderer& GameResources::uiRenderer() {
	return mUiRenderer;
}

GameSettings& GameResources::settings() {
	return mSettings;
}

RaidRecord& GameResources::raidRecord() {
	return mRaidRecord;
}

TownCache& GameResources::town() {
	return mTown;
}

TownLayout& GameResources::townLayout() {
	return mTownLayout;
}

TownEditFileState& GameResources::townEditFile() {
	return mTownEditFile;
}
