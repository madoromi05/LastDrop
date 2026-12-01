#ifndef INCLUDED_GAMELIB_WINDOWCREATOR_H
#define INCLUDED_GAMELIB_WINDOWCREATOR_H

namespace GameLib {

	class WindowCreator {
	public:
		class Configuration {
		public:
			void setWidth( int width );
			void setHeight( int height );
			void setTitle( const char* title );
			void setCursorResource( int id ); //窓の中のカーソル。exe に埋め込んだ CURSOR の番号を渡す。読めなければ Windows の標準の矢印
			void forbidFullScreen( bool = true ); //これを呼んでおくとalt-enterが無視される
			void enableFullScreen( bool = true );
			void enableDragAndDrop( bool = true );
		};
		WindowCreator();
		//ユーザ実装関数
		void configure( Configuration* );
		void start( void* windowHandle );
		void update();

		const char* title() const;
		int titleLength() const;
		int width() const;
		int height() const;
		bool isFullScreen() const;
		bool isMinimized() const;
		bool isActive() const;
		void enableFullScreen( bool );
		const char* commandLineString() const;		///コマンドライン文字列取得
		bool isDragAndDropEnabled() const;			///ドラッグアンドドロップは有効ですか？
		int droppedItemNumber() const;				///ドラッグアンドドロップ数取得
		const char* droppedItem( int index ) const;	///ドラッグアンドドロップ取得
		void clearDroppedItem();					///ドラッグアンドドロップクリア
		unsigned time() const;						///ミリ秒単位時刻を返す

		static bool isMainThread();
		static WindowCreator instance();
		void requestEnd(); //終わりを要求する
		void end(); //終わりを通知する
		bool isEndRequested() const; //終わりは要求されてますか
		int getAndResetMouseWheel();
		//前に読んでから押されたマウスのボタン（MOUSE_PRESS_* のビット）。読むと 0 に戻る
		//1 フレームの間に押して離した短いクリックも分かる（GetAsyncKeyState は読んだ瞬間の状態しか分からない）
		enum MousePressBit {
			MOUSE_PRESS_LEFT = 1 << 0,
			MOUSE_PRESS_RIGHT = 1 << 1,
			MOUSE_PRESS_MIDDLE = 1 << 2,
		};
		unsigned getAndResetMouseButtonPresses();
	};
}

#endif