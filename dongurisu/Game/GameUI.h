#pragma once
class Player;
/** 画面に重ねて出すUI（照準など）。 */
class GameUI : public IGameObject
{
public:
	/** 画像を読み込む。 */
	bool Start();
	/** 描画処理。 */
	void Render(RenderContext& rc);
	void Update();

private:
	SpriteRender m_crosshairRender;		//照準の画像。
	SpriteRender m_beltRender;			//弾薬数の下に敷く帯の画像。
	SpriteRender m_ammoRender;			//弾薬（どんぐり）のアイコン。
	FontRender m_fontRender;			//弾薬数の文字（「30 / 30」）。
	Player* m_player = nullptr;			//弾薬数を聞く相手。
};
