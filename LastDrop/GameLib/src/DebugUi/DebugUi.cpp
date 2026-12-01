#ifdef ZF_EDITOR

#include <d3d11.h>
#undef max
#undef min

#include "GameLib/GameLib.h"
#include "GameLib/DebugUi/DebugUi.h"
#include "GameLib/Input/Manager.h"
#include "GameLib/Profiling/Profiler.h"
#include "GameLib/WindowCreator/WindowCreator.h"
#include "Graphics/ManagerImpl.h"
#include "ThirdParty/imgui/imgui.h"
#include "ThirdParty/imgui/imgui_impl_win32.h"
#include "ThirdParty/imgui/imgui_impl_dx11.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam );	// imgui_impl_win32.h では、windows.h を持ち込まないよう宣言が #if 0 で外してあるので、使う側で宣言する（ImGui の決まり）

namespace GameLib{
namespace DebugUi{

namespace{
	const ImGuiKey kToggleKey = ImGuiKey_F6;	// エディタを開け閉めするキー（F1～F5・F9 は確認用の機能で使用中。F10 は Windows のメニューに入るキー）
	const ImGuiKey kEditKey = ImGuiMod_Alt;		// 開いている間、押すたびにマウスの渡し先（ゲーム ⇔ エディタ）を切り替えるキー（ゲームの操作に Alt は使っていない）

	bool gCreated = false;
	bool gOpen = false;
	bool gEditing = false;	// マウスをエディタに渡しているか（エディタの窓を触っている間）。それ以外はマウスもゲームのまま

	// マウスの渡し先を決め直す。1 フレームに 1 回
	void updateEditing(){
		if ( !gOpen || !WindowCreator().isActive() ){
			// 閉じたらゲームへ戻す（次に開いたときも、ゲームのまま遊べる所から始まる）
			// 窓が裏へ回ったときも戻す（Alt+Tab の Alt で切り替わったままだと、戻ったときにゲームをマウスで操作できない）
			gEditing = false;
		}else if ( ImGui::IsKeyPressed( kEditKey, false ) ){
			gEditing = !gEditing;
		}
	}

	// 触っていない間は、ImGui にマウスを使わせず、カーソルの形も変えさせない（カーソルロックとの取り合いを起こさない）
	void applyMouseFlags( ImGuiIO& io, bool editing ){
		const ImGuiConfigFlags kMouseFlags = ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoMouseCursorChange;
		if ( editing ){
			io.ConfigFlags &= ~kMouseFlags;
		}else{
			io.ConfigFlags |= kMouseFlags;
		}
	}
}

void create( void* windowHandle ){
	ASSERT( !gCreated && "DebugUi::create : already created." );
	Graphics::ManagerImpl* graphics = Graphics::gManagerImpl;
	ASSERT( graphics && "DebugUi::create : create Graphics::Manager first." );
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	// 窓の位置は Editor の窓が毎フレーム決めるので、imgui.ini は書かない（ファイルが増えず git にも混ざらない）
	io.IniFilename = nullptr;
	io.LogFilename = nullptr;
	ImGui::StyleColorsDark();
	ImGui_ImplWin32_Init( windowHandle );
	ImGui_ImplDX11_Init( graphics->dxDevice(), graphics->dxContext() );
	applyMouseFlags( io, false );
	gCreated = true;
}

void destroy(){
	if ( !gCreated ){
		return;
	}
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
	gCreated = false;
}

bool handleWindowMessage( void* window, unsigned message, std::uintptr_t wParam, std::intptr_t lParam ){
	if ( !gCreated ){
		return false; // 窓を作る途中にも呼ばれる（まだ ImGui が無い）
	}
	return ImGui_ImplWin32_WndProcHandler( static_cast< HWND >( window ), message,
		static_cast< WPARAM >( wParam ), static_cast< LPARAM >( lParam ) ) != 0;
}

void beginFrame(){
	if ( !gCreated ){
		return;
	}
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	ImGuiIO& io = ImGui::GetIO();
	if ( ImGui::IsKeyPressed( kToggleKey, false ) ){
		gOpen = !gOpen;
	}
	// 渡し先は Alt・F6・窓の表裏で変わるので、毎フレーム決め直す（ImGui に効くのは次の NewFrame から）
	updateEditing();
	const bool editing = gEditing;
	applyMouseFlags( io, editing );
	// どちらが入力を使うかは、ImGui の前のフレームの判定で決める（ImGui のふつうの使い方）
	// 反映されるのは次に入力を読むとき（1 フレーム遅れ）
	// キーボードは「文字を打っている間」だけ止める（WantTextInput）。WantCaptureKeyboard はボタンを押している間なども
	// 真になり、キーを押している途中で止まったり戻ったりして、1 回の F7 が 2 回に数えられた
	Input::Manager().setUiCapture( editing, gOpen && io.WantTextInput );
}

void render(){
	if ( !gCreated ){
		return;
	}
	PROFILE_SCOPE( "ImGui" );
	Profiling::gpuMark( "UI" ); // ここまでが HUD・デバッグ文字の GPU の時間
	ImGui::Render();
	// ImGui はバックバッファへ描く（ステートは ImGui が保存して元に戻す）
	Graphics::gManagerImpl->bindBackBuffer();
	ImGui_ImplDX11_RenderDrawData( ImGui::GetDrawData() );
	Profiling::gpuMark( "ImGui" );
}

bool isOpen(){
	return gOpen;
}

bool isEditing(){
	return gEditing;
}

} //namespace DebugUi
} //namespace GameLib

#endif // ZF_EDITOR
