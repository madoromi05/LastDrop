#include "GameSrc/Map/TownEditFileState.h"

void TownEditFileState::loaded( const TownLayout& layout, const std::vector< std::string >& warnings ) {
	mSaved = layout;
	mWarnings = warnings;
}

void TownEditFileState::saved( const TownLayout& layout ) {
	mSaved = layout;
	mWarnings.clear();
}

const TownLayout& TownEditFileState::savedLayout() const {
	return mSaved;
}

const std::vector< std::string >& TownEditFileState::warnings() const {
	return mWarnings;
}

TownEditFileState::BakeSave TownEditFileState::bakeSave( const TownLayout& layout, bool fileExists ) const {
	if ( !mWarnings.empty() ) {	// 読めなかった行は並びに無いので、書くとファイルから消える。並びを変えていなくても、黙って書かずに止める
		return BakeSave::Refuse;
	}
	const bool unchanged = layout.revision() == mSaved.revision();	// 写した並びは、写したときの revision を持っている
	return ( unchanged && fileExists ) ? BakeSave::Keep : BakeSave::Save;
}
