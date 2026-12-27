#pragma once
#include"Bullet.h"
class Player;
class BulletSelectUI:public IGameObject
{
public:
	/** カードの画像を読み込む。 */
	bool Start();
	/** 弾の切り替えに応じてカードを回す。 */
	void Update();
	/** 奥のカードから順に描く。 */
	void Render(RenderContext& rc);
private:
	SpriteRender m_cardRenders[static_cast<int>(Bullet::EnBulletType::Num)];	//弾の種類ごとのカード。

	float m_cardDepths[static_cast<int>(Bullet::EnBulletType::Num)] = {};	//カードが前に出ている度合い（0が一番奥、１が一番手前）。
	Player* m_player = nullptr;												//弾の種類を聞く相手。
	Bullet::EnBulletType m_prevBulletType = Bullet::EnBulletType::Acorn;	//前のフレームの弾の種類。
	float m_angle = 0.0f;													//今の輪の角度。
	float m_targetAngle = 0.0f;												//目標の輪の角度。
};

