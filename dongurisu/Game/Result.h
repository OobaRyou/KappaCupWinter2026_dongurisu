#pragma once
class Result : public IGameObject

{

public:

	Result();
	~Result();

	//描画関数。
	void Update();

	void Render(RenderContext& rc);

	//スプライトレンダ―。

	SpriteRender spriteRender;

	/** 勝ったか（クリアか）を受け取る。NewGOのすぐ後に呼ぶ。 */
	void SetClear(bool isClear);

private:
	bool m_isClear = false;		//勝ったか。trueならクリア、falseならゲームオーバー。
	FontRender m_fontRender;	//「CLEAR!」か「GAME OVER」の文字。
};


