#include "GameSrc/DebugMode/TownEditModelMover.h"
#include "GameSrc/Scene/Game/World/GameWorld.h"
#include "GameSrc/Scene/Game/World/TownEnvironment.h"
#include "GameSrc/Map/Building.h"
#include "GameSrc/World/GameObject.h"
#include "GameSrc/World/GameObjectWorld.h"
#include "GameSrc/Component/TransformComponent.h"
#include "GameSrc/Component/StaticModelComponent.h"
#include "GameSrc/Component/LightComponent.h"
#include "GameSrc/Math/AngleMath.h"

#include "GameLib/GameLib.h"
#include "GameLib/Math/Vector3.h"

using namespace GameLib::Math;

namespace{
	const int kNoIndex = -1;
	const float kSameSpot = 0.05f;	// 置き場所と町の物を同じ物とみなす距離（m）

	// 読み込んだ町の、見た目を動かせる物 1 つ
	struct Candidate{
		TownEditKind group;		// groupOf でまとめた種類
		int buildingIndex;		// 建物なら TownEnvironment::buildings の添字。置物なら kNoIndex
		GameObject* prop;		// 置物なら物。建物なら nullptr
		Vector3 position;
		bool taken;				// もう置き場所と結んだか
	};

	TownEditKind groupOf( TownEditKind kind ) {	// 町の物から見分けられる種類。建物と囲いの建物、ゴミ箱と木箱は、物の種類（タグ）では分けられないので同じ組にする
		switch ( kind ) {
			case TownEditKind::PerimeterBuilding:	return TownEditKind::Building;
			case TownEditKind::Crate:				return TownEditKind::Dumpster;
			default:								return kind;
		}
	}

	bool groupOfTag( GameObjectTag tag, TownEditKind* group ) {	// 置物の組を group へ書く。手直しできない物（自キャラ・ゾンビ・落ちている物など）なら false
		switch ( tag ) {
			case GameObjectTag::LootContainer:	*group = TownEditKind::Dumpster;	return true;
			case GameObjectTag::FireHydrant:	*group = TownEditKind::FireHydrant;	return true;
			case GameObjectTag::StreetLamp:		*group = TownEditKind::StreetLight;	return true;
			case GameObjectTag::EscapeCar:		*group = TownEditKind::EscapeCar;	return true;
			default:							return false;
		}
	}

	bool hasModel( TownEditKind kind ) {	// 町に見た目がある種類か（湧く候補と自キャラの始めの位置は、置き場所だけで見た目が無い）
		return kind != TownEditKind::ZombieSpawn && kind != TownEditKind::PlayerStart;
	}

	std::vector< Candidate > collectCandidates( GameWorld* world ) {
		std::vector< Candidate > candidates;
		const std::vector< Building >& buildings = world->town().buildings();
		for ( int i = 0; i < static_cast< int >( buildings.size() ); ++i ) {
			candidates.push_back( { TownEditKind::Building, i, nullptr, buildings[ i ].position(), false } );
		}
		world->objects().forEach< StaticModelComponent >( [ &candidates ]( StaticModelComponent& model ) {
			GameObject* object = model.gameObject();
			TownEditKind group;
			if ( groupOfTag( object->tag(), &group ) ) {
				candidates.push_back( { group, kNoIndex, object, model.mesh().position(), false } );
			}
		} );
		return candidates;
	}

	bool isNear( float x, float z, const TownPlacement& at ) {
		const float dx = x - at.x;
		const float dz = z - at.z;
		return dx * dx + dz * dz <= kSameSpot * kSameSpot;
	}

	const Candidate* takeNear( std::vector< Candidate >* candidates, TownEditKind kind, const TownPlacement& at ) {	// at に置かれた kind の物のうち、まだ結んでいない物を結んだ印にして返す。無ければ nullptr
		const TownEditKind group = groupOf( kind );
		for ( Candidate& candidate : *candidates ) {
			if ( !candidate.taken && candidate.group == group && isNear( candidate.position.x, candidate.position.z, at ) ) {
				candidate.taken = true;
				return &candidate;
			}
		}
		return nullptr;
	}

	void moveProp( GameObject* prop, const TownPlacement& to ) {	// 置物の置き場所を書き換えて、見た目を写し直す
		TransformComponent* transform = prop->getComponent< TransformComponent >();
		StaticModelComponent* model = prop->getComponent< StaticModelComponent >();
		if ( !transform || !model ) {
			return;
		}
		transform->position() = to.position();	// 街灯の光（LightComponent）も、この置き場所から出る
		transform->angleY() = AngleMath::wrapSigned( to.yawDegree );
		model->followTransform();
	}
}

TownEditModelMover::TownEditModelMover() :
	mBound( false ),
	mRevision( 0 ) {
}

void TownEditModelMover::follow( const TownLayout& layout, GameWorld* world ) {
	ASSERT( world && "TownEditModelMover::follow : world is null." );
	if ( !mBound ) {
		bind( layout, world );
		mBound = true;
		mRevision = layout.revision();
		return;
	}
	if ( layout.revision() == mRevision ) {
		return;
	}
	mRevision = layout.revision();
	for ( Binding& binding : mBindings ) {
		const TownLayout::Object* object = layout.find( binding.id );
		showBinding( &binding, object ? &object->at : nullptr, world );
	}
	syncPreviews( layout, world );
}

void TownEditModelMover::bind( const TownLayout& layout, GameWorld* world ) {
	const bool kNotHidden = false;
	const bool kLightUnread = false;	// lightWasOn は見えなくするときに読む
	std::vector< Candidate > candidates = collectCandidates( world );
	for ( const TownLayout::Object& object : layout.objects() ) {
		if ( !hasModel( object.kind ) ) {
			continue;
		}
		const Candidate* candidate = takeNear( &candidates, object.kind, object.at );
		const int buildingIndex = candidate ? candidate->buildingIndex : kNoIndex;
		GameObject* prop = candidate ? candidate->prop : nullptr;
		mBindings.push_back( { object.id, buildingIndex, GameObjectHandle( prop ), object.at, kNotHidden, kLightUnread } );
	}
}

void TownEditModelMover::showBinding( Binding* binding, const TownPlacement* to, GameWorld* world ) const {
	setHidden( binding, to == nullptr, world );
	if ( !to || *to == binding->shown ) {
		return;	// 消した物は、見えなくする前の位置のまま残す（Reset で戻したときに、そこから動かす）
	}
	if ( binding->buildingIndex != kNoIndex ) {
		world->town().moveBuilding( binding->buildingIndex, to->position(), AngleMath::wrapSigned( to->yawDegree ) );
	} else if ( GameObject* prop = binding->prop.get() ) {
		moveProp( prop, *to );
	}
	binding->shown = *to;
}

void TownEditModelMover::setHidden( Binding* binding, bool hidden, GameWorld* world ) const {
	if ( binding->hidden == hidden ) {
		return;
	}
	binding->hidden = hidden;
	if ( binding->buildingIndex != kNoIndex ) {
		world->town().setBuildingHidden( binding->buildingIndex, hidden );
		return;
	}
	GameObject* prop = binding->prop.get();
	if ( !prop ) {
		return;
	}
	if ( StaticModelComponent* model = prop->getComponent< StaticModelComponent >() ) {
		model->setHidden( hidden );
	}
	if ( LightComponent* light = prop->getComponent< LightComponent >() ) {	// 外せる部品（街灯だけが持つ）
		if ( hidden ) {
			binding->lightWasOn = light->isOn();
			light->setOn( false );
		} else {
			light->setOn( binding->lightWasOn );
		}
	}
}

void TownEditModelMover::syncPreviews( const TownLayout& layout, GameWorld* world ) {
	// 無くなった物の見せる物を消し、残っている物は今の位置へ動かす
	for ( size_t i = mPreviews.size(); i > 0; --i ) {
		Preview& preview = mPreviews[ i - 1 ];
		const TownLayout::Object* added = layout.find( preview.id );
		GameObject* object = preview.object.get();
		if ( !added ) {
			if ( object ) {
				world->removeTownEditPreview( object );
			}
			mPreviews.erase( mPreviews.begin() + ( i - 1 ) );
			continue;
		}
		if ( object && added->at != preview.shown ) {
			moveProp( object, added->at );
		}
		preview.shown = added->at;
	}
	// 新しく足した物を置く。置けなかった物も並びに残す（置き場所が変わるたびに置き直そうとしないため）
	for ( const TownLayout::Object& added : layout.objects() ) {
		if ( !hasModel( added.kind ) || isBound( added.id ) || isPreviewed( added.id ) ) {
			continue;
		}
		GameObject* object = world->spawnTownEditPreview( added.kind, added.at );
		mPreviews.push_back( { added.id, GameObjectHandle( object ), added.at } );
	}
}

bool TownEditModelMover::isBound( unsigned id ) const {
	for ( const Binding& binding : mBindings ) {
		if ( binding.id == id ) {
			return true;
		}
	}
	return false;
}

bool TownEditModelMover::isPreviewed( unsigned id ) const {
	for ( const Preview& preview : mPreviews ) {
		if ( preview.id == id ) {
			return true;
		}
	}
	return false;
}
