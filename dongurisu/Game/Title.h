#pragma once
class Title : public IGameObject

{

public:

	Title();
	~Title();

	//描画関数。
	void Update();

	void Render(RenderContext& rc);

	//スプライトレンダ―。

	SpriteRender spriteRender;

};
