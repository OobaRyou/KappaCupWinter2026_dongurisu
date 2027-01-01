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
	/** HPゲージの、減った分のバー（白）を遅れて縮めるための記録。ゲージ1本につき1つ持つ。 */
	struct DamageTrail
	{
		float ratio = 1.0f;		//減った分のバーの長さ（見せる割合、0〜1）。
		float lastRatio = 1.0f;	//前のフレームの、中身のバーの長さ。これより短くなったらダメージを受けたと分かる。
		float waitTimer = 0.0f;	//減った分のバーが縮み始めるまでの残り時間（秒）。
	};

	/** HPゲージの中身の長さと色を、今のHPに合わせる。減った分のバーは、少し待ってから少しずつ縮める。hiddenRatio は、ゲージの左はしがアイコンでかくれている割合。 */
	void UpdateHpGauge(SpriteRender& fillRender, SpriteRender& damageRender, DamageTrail& trail, int hp, int maxHp, float hiddenRatio);
	/** 生きているボス（クマ・カラス）を探して、いればHPゲージを合わせる。いなければゲージを隠す。 */
	void UpdateBossGauge();
	/** ボスのHPゲージを出す。名前と長さとアイコンを、渡されたものに合わせる。 */
	void ShowBossGauge(const wchar_t* name, int hp, int maxHp, SpriteRender& iconRender);
	/** ボスの登場を見せている途中か。この間は、ほかのUIを隠して集中線だけを出す。 */
	bool IsBossAppearing() const;
	/** 集中線の向きを短い間隔で変えて、ちらちら動いて見えるようにする。 */
	void UpdateFocusLine();

	SpriteRender m_crosshairRenders[static_cast<int>(Bullet::EnBulletType::Num)];	//弾の種類ごとの画像。
	SpriteRender m_beltRender;														//弾薬数の下に敷く帯の画像。
	SpriteRender m_ammoRender;														//弾薬（どんぐり）のアイコン。
	FontRender m_fontRender;														//弾薬数の文字（「30 / 30」）。
	SpriteRender m_playerHpFrameRender;												//リスのHPゲージの枠。
	SpriteRender m_playerHpFillRender;												//リスのHPゲージの中身（左はしを基準に横へ伸び縮みさせる）。
	SpriteRender m_playerHpDamageRender;											//リスのHPゲージの、減った分のバー（中身のうしろに描く）。
	SpriteRender m_playerHpIconRender;												//リスのHPゲージのアイコン。
	SpriteRender m_nestHpFrameRender;												//巣のHPゲージの枠。
	SpriteRender m_nestHpFillRender;												//巣のHPゲージの中身（左はしを基準に横へ伸び縮みさせる）。
	SpriteRender m_nestHpDamageRender;												//巣のHPゲージの、減った分のバー。
	SpriteRender m_nestHpIconRender;												//巣のHPゲージのアイコン。
	SpriteRender m_bossHpFrameRender;												//ボスのHPゲージの枠。
	SpriteRender m_bossHpFillRender;												//ボスのHPゲージの中身。
	SpriteRender m_bossHpDamageRender;												//ボスのHPゲージの、減った分のバー。
	SpriteRender m_bearIconRender;													//クマのアイコン。
	SpriteRender m_crowIconRender;													//カラスのアイコン。
	FontRender m_bossNameRender;													//ボスのHPゲージの上に出す名前。
	SpriteRender m_focusLineRender;													//ボスの登場中に出す集中線。

	Player* m_player = nullptr;							//弾薬数を聞く相手。
	Nest* m_nest = nullptr;								//巣のHPを聞く相手。
	SpriteRender* m_bossIconRender = &m_bearIconRender;	//今描くボスのアイコン（クマかカラスのどちらかを指す）。
	bool m_isBossVisible = false;						//ボスのHPゲージを出すか（生きているボスがいるか）。
	float m_focusLineTimer = 0.0f;						//集中線の向きを次に変えるまでの時間（秒）。
	DamageTrail m_playerTrail;							//リスのHPゲージの、減った分のバーの記録。
	DamageTrail m_nestTrail;							//巣のHPゲージの、減った分のバーの記録。
	DamageTrail m_bossTrail;							//ボスのHPゲージの、減った分のバーの記録。
};
