#pragma once
#include"Bullet.h"
class Player;
class Nest;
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
	SpriteRender m_crosshairRenders[static_cast<int>(Bullet::EnBulletType::Num)];		//弾の種類ごとの画像。
	SpriteRender m_beltRender;			//弾薬数の下に敷く帯の画像。
	SpriteRender m_ammoRender;			//弾薬（どんぐり）のアイコン。
	FontRender m_fontRender;			//弾薬数の文字（「30 / 30」）。
	Player* m_player = nullptr;			//弾薬数を聞く相手。

	SpriteRender m_playerHpFrameRender;	//リスのHPゲージの枠。
	SpriteRender m_playerHpFillRender;	//リスのHPゲージの中身（左はしを基準に横へ伸び縮みさせる）。
	SpriteRender m_playerHpIconRender;	//リスのHPゲージのアイコン。
	SpriteRender m_nestHpFrameRender;	//巣のHPゲージの枠。
	SpriteRender m_nestHpFillRender;	//巣のHPゲージの中身（左はしを基準に横へ伸び縮みさせる）。
	SpriteRender m_nestHpIconRender;	//巣のHPゲージのアイコン。
	Nest* m_nest = nullptr;				//巣のHPを聞く相手。
	SpriteRender m_bossHpFrameRender;	//カラスのHPゲージの枠。
	SpriteRender m_bossHpFillRender;	//カラスのHPゲージの中身。
	FontRender m_bossNameRender;		//カラスのHPゲージの上に出す名前。
	bool m_isBossVisible = false;		//カラスのHPゲージを出すか（生きているカラスがいるか）。
	/** HPゲージの中身の長さと色を、今のHPに合わせる。 */
	void UpdateHpGauge(SpriteRender& fillRender, int hp, int maxHp);
	/** 生きているカラスを探して、いればHPゲージを合わせる。いなければゲージを隠す。 */
	void UpdateBossGauge();
	SpriteRender m_focusLineRender;		//ボスの登場中に出す集中線。
	float m_focusLineTimer = 0.0f;		//集中線の向きを次に変えるまでの時間（秒）。
	/** ボスの登場を見せている途中か。この間は、ほかのUIを隠して集中線だけを出す。 */
	bool IsBossAppearing() const;
	/** 集中線の向きを短い間隔で変えて、ちらちら動いて見えるようにする。 */
	void UpdateFocusLine();

};
