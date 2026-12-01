#include "GameSrc/DebugMode/TownEditPanel.h"

#ifdef ZF_EDITOR

#include "GameSrc/DebugMode/TownBakePanel.h"
#include "GameSrc/DebugMode/EditorColors.h"
#include "GameSrc/DebugMode/TownAimBoard.h"
#include "GameSrc/DebugMode/TownEditFrame.h"
#include "GameSrc/DebugMode/TownEditObjects.h"
#include "GameSrc/DebugMode/TownEditReload.h"
#include "GameSrc/Map/TownEditFile.h"
#include "GameSrc/Map/TownEditFileState.h"
#include "GameSrc/Map/TownLayoutLimits.h"
#include "GameSrc/Scene/Game/World/TownEnvironment.h"
#include "GameSrc/Scene/SceneManager.h"
#include "GameSrc/Player/Camera/FirstPersonCamera.h"
#include "GameSrc/Math/AngleMath.h"

#include "GameLib/DebugUi/DebugUi.h"
#include "GameLib/Math/Vector3.h"
#include "ThirdParty/imgui/imgui.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace GameLib::Math;

namespace{
	const int kKindNumber = static_cast< int >( TownEditKind::Count );
	const ImVec4 kEditedColor( 1.f, 0.85f, 0.2f, 1.f );		// 一覧の、まだ保存していない物（枠の今の位置と同じ黄色）
	const ImVec4 kAimedColor( TownAimBoard::kRed, TownAimBoard::kGreen, TownAimBoard::kBlue, 1.f );	// 一覧の、照準の円に入っている物（町の中の枠と名前と同じ色）
	const float kPositionDragSpeed = 0.05f;					// 位置の欄をドラッグしたときの 1 画素ぶん（m）
	const float kYawDragSpeed = 0.5f;						// 向きの欄の 1 画素ぶん（度）
	const float kNoDragLimit = 0.f;							// ドラッグの下限・上限を付けない（ImGui は下限と上限が同じなら付けない）
	const char* const kPositionFormat = "%.2f";				// cm まで
	const char* const kYawFormat = "%.1f";
	const int kPositionAxes = 3;							// x・y・z
	const float kAddedYaw = 0.f;							// 足した物の向き（置いた後に欄で回す）
	const int kTextSize = 128;

	unsigned gSelectedId = TownLayout::kNoId;		// 選んでいる物の番号。選んでいなければ kNoId
	TownEditPanel::Highlight gHighlight = {};		// 最後に欄を描いたときの、選んでいる物の位置
	bool gHasHighlight = false;
	std::string gStatus;							// 最後の操作の結果（灰色の字）
	bool gStatusIsError = false;					// gStatus が、できなかった理由か（黄色にする）
	TownEditReload gReload;							// Apply・Bake の出撃の読み直しを待つ係（1 度に 1 つだけ読み直す）

	bool isUnsaved( const TownLayout::Object* current, const TownLayout::Object* saved ) {	// 今の物と保存した物が違うか。足した物には saved が、消した物には current が無い（nullptr）
		return !current || !saved || current->at != saved->at;
	}

	void dropMissingSelection( const TownLayout& layout, const TownLayout& saved ) {	// 選んでいた物が今にも保存した並びにも無くなったら（消して保存した・足した物を消した）、選ぶのをやめる
		if ( !layout.find( gSelectedId ) && !saved.find( gSelectedId ) ) {
			gSelectedId = TownLayout::kNoId;
		}
	}

	std::string nameOf( const TownLayout& layout, unsigned id ) {	// 今の町にある物の名前。id: layout にある番号
		std::vector< TownEditObjects::Placed > objects;
		TownEditObjects::collect( layout, &objects );
		for ( const TownEditObjects::Placed& placed : objects ) {
			if ( placed.object.id == id ) {
				return TownEditObjects::nameOf( placed.object );
			}
		}
		return std::string();
	}

	void setStatus( const std::string& text, bool isError ) {
		gStatus = text;
		gStatusIsError = isError;
	}

	// ── 上の段（Save・Revert・Apply）──
	void save( const TownLayout& layout, TownEditFileState* file ) {
		std::string error;
		if ( TownEditFile::save( TownEditFile::kPath, layout, &error ) ) {
			file->saved( layout );	// ファイルが今の置き場所になったので、読めなかった行の警告も消える
			setStatus( std::string( "Saved " ) + TownEditFile::kPath, false );
		} else {
			setStatus( error, true );
		}
	}

	void revert( TownLayout* layout, TownEditFileState* file ) {	// ファイルから読み直す。町を組み立てられないファイルなら、今の置き場所のままにする
		TownLayout loaded;
		std::vector< std::string > warnings;
		const bool readable = TownEditFile::load( TownEditFile::kPath, &loaded, &warnings );
		const std::string problem = readable ? TownLayoutLimits::current().shortage( loaded ) : warnings.back();
		if ( !problem.empty() ) {
			setStatus( "Not reverted: " + problem, true );
			return;
		}
		layout->reload( loaded, file->savedLayout() );
		file->loaded( *layout, warnings );
		setStatus( std::string( "Reverted to " ) + TownEditFile::kPath + " (Apply rebuilds the town)", false );
	}

	void apply( const TownEditPanel::Context& context ) {	// 今の置き場所で、今と同じ種類の出撃（ふつう・ゾンビの確認用）を作り直す。日の条件・車・自キャラの居場所は、次の 1 回だけ今のままにする
		gReload.begin( context.record, context.today, context.escapeCarSpot, context.playerNow );
		SceneManager::instance().requestRetryRaid();
		setStatus( "Reloading the raid with the edits...", false );
	}

	void finishApply( TownEditReload::Result reloaded ) {	// Apply の読み直しが済んだら、結果を知らせる
		if ( reloaded == TownEditReload::Result::Loaded ) {
			setStatus( "Reloaded the raid (same car spot, condition and position).", false );
		} else if ( reloaded == TownEditReload::Result::Replaced ) {
			setStatus( "The reload was replaced by another scene change.", true );
		}
	}

	void drawFileRow( const TownEditPanel::Context& context ) {
		if ( ImGui::Button( "Save" ) ) {
			save( *context.layout, context.file );
		}
		ImGui::SameLine();
		if ( ImGui::Button( "Revert" ) ) {
			revert( context.layout, context.file );
		}
		ImGui::SameLine();
		ImGui::BeginDisabled( gReload.isPending() || TownBakePanel::isRunning() || !context.record );
		if ( ImGui::Button( "Apply" ) ) {
			apply( context );
		}
		ImGui::EndDisabled();
		ImGui::SameLine();
		ImGui::TextDisabled( "(%s)", TownEditFile::kPath );
	}

	void drawMessages( const TownEditPanel::Context& context ) {
		if ( !gStatus.empty() ) {
			if ( gStatusIsError ) {
				ImGui::TextColored( EditorColors::kWarning, "%s", gStatus.c_str() );
			} else {
				ImGui::TextDisabled( "%s", gStatus.c_str() );
			}
		}
		for ( const std::string& warning : context.file->warnings() ) {	// 起動時か Revert で、ファイルの読めなかった行
			ImGui::TextColored( EditorColors::kWarning, "%s", warning.c_str() );
		}
	}

	// ── Pick ──
	void pick( const TownLayout& layout, const FirstPersonCamera& camera ) {	// 飛んでいる自キャラの視点の正面の線の先の物を選ぶ。消した物は町に無いので選ばない
		std::vector< TownEditObjects::Placed > objects;
		TownEditObjects::collect( layout, &objects );
		std::vector< TownEditFrame::Target > targets;	// objects と同じ並び
		for ( const TownEditObjects::Placed& placed : objects ) {
			targets.push_back( { placed.object.kind, placed.at } );
		}
		const int chosen = TownEditFrame::pick( camera.eyePosition(), camera.viewDirection(), targets );
		if ( chosen == TownEditFrame::kNoTarget ) {
			setStatus( "Nothing to pick.", false );
			return;
		}
		const TownEditObject& object = objects[ chosen ].object;
		gSelectedId = object.id;
		setStatus( "Picked " + TownEditObjects::nameOf( object ), false );
	}

	void drawPickRow( const TownEditPanel::Context& context ) {
		ImGui::BeginDisabled( !context.flightCamera );
		if ( ImGui::Button( "Pick" ) ) {
			pick( *context.layout, *context.flightCamera );
		}
		ImGui::EndDisabled();
		ImGui::SameLine();
		ImGui::TextDisabled( context.flightCamera ? "(object in front of you)" : "(Pick / Add need Debug > Fly)" );
	}

	// ── 選んだ物の欄 ──
	void drawPlacementFields( TownLayout* layout, const TownLayout::Object& current ) {	// 位置と向きの欄。動かしたら layout へ書く
		TownPlacement to = current.at;
		float position[ kPositionAxes ] = { to.x, to.y, to.z };
		const bool moved = ImGui::DragFloat3( "Position", position, kPositionDragSpeed, kNoDragLimit, kNoDragLimit, kPositionFormat );
		const bool usesYaw = ( current.kind != TownEditKind::ZombieSpawn );	// 湧く候補は向きを使わない
		ImGui::BeginDisabled( !usesYaw );
		const bool turned = ImGui::DragFloat( "Yaw", &to.yawDegree, kYawDragSpeed, kNoDragLimit, kNoDragLimit, kYawFormat );
		ImGui::EndDisabled();
		if ( !usesYaw ) {
			ImGui::SameLine();
			ImGui::TextDisabled( "(not used)" );
		}
		if ( !moved && !turned ) {
			return;
		}
		to.x = position[ 0 ];
		to.y = position[ 1 ];
		to.z = position[ 2 ];
		to.yawDegree = AngleMath::wrapSigned( to.yawDegree );
		layout->move( current.id, to );
	}

	std::string limitReason( TownEditKind kind ) {	// Delete を押せない理由（消すと割る下限）
		const TownLayoutLimits limits = TownLayoutLimits::current();
		char text[ kTextSize ];
		text[ 0 ] = '\0';
		switch ( kind ) {
			case TownEditKind::Dumpster:
				std::snprintf( text, sizeof( text ), "(keeps %d+ dumpsters and crates for fuel)", limits.minLootSpots );
				break;
			case TownEditKind::Crate:
				std::snprintf( text, sizeof( text ), "(keeps %d+ dumpsters and crates, %d+ crates for rifles)", limits.minLootSpots, limits.minCrates );
				break;
			case TownEditKind::ZombieSpawn:
				std::snprintf( text, sizeof( text ), "(keeps %d+ spawn points)", limits.minZombieSpawns );
				break;
			default:
				break;
		}
		return text;
	}

	void drawSelectedButtons( TownLayout* layout, const TownLayout& saved, unsigned id ) {	// Reset（最後に保存した位置へ戻す）・Delete。id: layout か saved にある番号
		const TownLayout::Object* current = layout->find( id );
		const TownLayout::Object* savedObject = saved.find( id );
		const TownEditKind kind = current ? current->kind : savedObject->kind;
		const bool exists = ( current != nullptr );
		ImGui::BeginDisabled( !savedObject || !isUnsaved( current, savedObject ) );
		const bool reset = ImGui::Button( "Reset" );
		ImGui::EndDisabled();
		ImGui::SameLine();
		if ( !townEditKindCanAddOrDelete( kind ) ) {
			ImGui::TextDisabled( "(no Delete: the car spots keep their number)" );
		} else {
			const bool allowed = TownLayoutLimits::current().canRemove( *layout, kind );
			ImGui::BeginDisabled( !exists || !allowed );
			if ( ImGui::Button( "Delete" ) ) {
				setStatus( "Deleted " + nameOf( *layout, id ), false );
				layout->remove( id );
			}
			ImGui::EndDisabled();
			if ( exists && !allowed ) {
				ImGui::SameLine();
				ImGui::TextDisabled( "%s", limitReason( kind ).c_str() );
			}
		}
		if ( reset ) {
			layout->restore( id, saved );
		}
	}

	void drawSelected( TownLayout* layout, const TownLayout& saved ) {
		if ( gSelectedId == TownLayout::kNoId ) {
			ImGui::TextDisabled( "None (choose from the list below, or Pick)." );
			return;
		}
		const TownLayout::Object* current = layout->find( gSelectedId );
		const TownLayout::Object* savedObject = saved.find( gSelectedId );
		ImGui::TextUnformatted( current ? nameOf( *layout, gSelectedId ).c_str() : townEditKindName( savedObject->kind ) );
		if ( savedObject && isUnsaved( current, savedObject ) ) {
			const TownPlacement& at = savedObject->at;
			ImGui::SameLine();
			ImGui::TextDisabled( "saved %.2f, %.2f, %.2f  yaw %.1f", at.x, at.y, at.z, at.yawDegree );
		}
		if ( current ) {
			drawPlacementFields( layout, *current );
		} else {
			ImGui::TextColored( kEditedColor, "Deleted (hidden now, Apply removes its collision. Reset brings it back until Save or Bake)" );
		}
		drawSelectedButtons( layout, saved, gSelectedId );
	}

	// ── 種類ごとの一覧 ──
	void addAhead( TownLayout* layout, TownEditKind kind, const FirstPersonCamera& camera ) {
		const Vector3 at = TownEditFrame::addPoint( camera.eyePosition(), camera.viewDirection() );
		gSelectedId = layout->add( kind, { at.x, at.y, at.z, kAddedYaw } );
		setStatus( "Added " + nameOf( *layout, gSelectedId ) + " (Apply adds its collision and loot)", false );
	}

	void drawRow( const char* label, bool edited, unsigned id ) {	// 一覧の 1 行。照準の円に入っている物は水色、まだ保存していない物は黄色。押したら選ぶ
		const bool aimed = townAimBoard().has( id );
		const ImVec4* color = aimed ? &kAimedColor : ( edited ? &kEditedColor : nullptr );	// 両方なら水色（照準を外せば黄色に戻る）
		if ( color ) {
			ImGui::PushStyleColor( ImGuiCol_Text, *color );
		}
		ImGui::PushID( static_cast< int >( id ) );	// 字は動かしている間に変わるので、番号で同じ行と分からせる
		if ( ImGui::Selectable( label, gSelectedId == id ) ) {
			gSelectedId = id;
		}
		ImGui::PopID();
		if ( color ) {
			ImGui::PopStyleColor();
		}
	}

	void drawKindRows( const TownLayout& layout, const TownLayout& saved, TownEditKind kind ) {
		char label[ kTextSize ];
		std::vector< TownEditObjects::Placed > objects;
		TownEditObjects::collect( layout, &objects );
		for ( const TownEditObjects::Placed& placed : objects ) {
			if ( placed.object.kind == kind ) {
				const unsigned id = placed.object.id;
				std::snprintf( label, sizeof( label ), "#%d  %.2f, %.2f", placed.object.number, placed.at.x, placed.at.z );
				drawRow( label, isUnsaved( layout.find( id ), saved.find( id ) ), id );
			}
		}
		for ( const TownLayout::Object& object : saved.objects() ) {
			if ( object.kind == kind && !layout.find( object.id ) ) {
				std::snprintf( label, sizeof( label ), "%.2f, %.2f  (deleted)", object.at.x, object.at.z );
				drawRow( label, true, object.id );
			}
		}
	}

	void drawKindList( TownLayout* layout, const TownLayout& saved, TownEditKind kind, const FirstPersonCamera* flightCamera ) {
		ImGui::PushID( static_cast< int >( kind ) );
		const bool aimed = townAimBoard().hasKind( kind );	// 見出しを閉じていても、照準の円に入った物がどの種類かが分かるように
		if ( aimed ) {
			ImGui::PushStyleColor( ImGuiCol_Text, kAimedColor );
		}
		const bool open = ImGui::TreeNode( "kind", "%s (%d)", townEditKindName( kind ), layout->count( kind ) );
		if ( aimed ) {
			ImGui::PopStyleColor();
		}
		if ( townEditKindCanAddOrDelete( kind ) ) {
			ImGui::SameLine();
			ImGui::BeginDisabled( !flightCamera );
			if ( ImGui::SmallButton( "Add" ) ) {
				addAhead( layout, kind, *flightCamera );
			}
			ImGui::EndDisabled();
		}
		if ( open ) {
			drawKindRows( *layout, saved, kind );
			ImGui::TreePop();
		}
		ImGui::PopID();
	}

	void updateHighlight( const TownLayout& layout, const TownLayout& saved ) {	// 選んでいる物の保存した位置と今の位置を、枠を描く係のために写しておく
		dropMissingSelection( layout, saved );
		gHasHighlight = ( gSelectedId != TownLayout::kNoId );
		if ( !gHasHighlight ) {
			return;
		}
		const TownLayout::Object* current = layout.find( gSelectedId );
		const TownLayout::Object* savedObject = saved.find( gSelectedId );
		gHighlight.kind = current ? current->kind : savedObject->kind;
		gHighlight.hasSaved = savedObject && isUnsaved( current, savedObject );
		if ( gHighlight.hasSaved ) {
			gHighlight.saved = savedObject->at;
		}
		gHighlight.hasCurrent = ( current != nullptr );
		if ( current ) {
			gHighlight.current = current->at;
		}
	}
}

namespace TownEditPanel{

void update( const Context& context ) {
	if ( !context.record ) {
		return;
	}
	const bool baking = TownBakePanel::isRunning();	// 読み直しを頼んだのが Bake か Apply か（Bake の途中は Apply を押せない）
	const TownEditReload::Result reloaded = gReload.poll( *context.record, context.town != nullptr, context.escapeCarSpot );
	TownBakePanel::update( context, &gReload, reloaded );
	if ( !baking ) {
		finishApply( reloaded );
	}
}

void draw( const Context& context ) {
	if ( !context.layout || !context.file || !context.town ) {
		ImGui::TextDisabled( gReload.isPending() ? "Reloading the raid..." : "No raid: start a raid to edit the town." );
		return;
	}
	TownLayout* layout = context.layout;
	const TownLayout& saved = context.file->savedLayout();
	drawFileRow( context );
	drawMessages( context );
	TownBakePanel::draw( context, gReload );
	ImGui::SeparatorText( "Selected" );
	drawPickRow( context );
	dropMissingSelection( *layout, saved );	// Save・Bake・Revert で無くなった物を読まないように
	drawSelected( layout, saved );
	ImGui::SeparatorText( "Objects" );
	for ( int k = 0; k < kKindNumber; ++k ) {
		drawKindList( layout, saved, static_cast< TownEditKind >( k ), context.flightCamera );
	}
	updateHighlight( *layout, saved );
}

const Highlight* highlight() {
	return ( gHasHighlight && GameLib::DebugUi::isOpen() ) ? &gHighlight : nullptr;
}

} //namespace TownEditPanel

#else // ZF_EDITOR

namespace TownEditPanel{

void update( const Context& ) {
}

void draw( const Context& ) {
}

const Highlight* highlight() {
	return nullptr;
}

} //namespace TownEditPanel

#endif // ZF_EDITOR
