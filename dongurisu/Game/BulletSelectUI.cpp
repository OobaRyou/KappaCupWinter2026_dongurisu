#include "stdafx.h"
#include "BulletSelectUI.h"
#include "player.h"
namespace {
	// 弾の種類の数。 
	const int BULLET_TYPE_NUM = static_cast<int>(Bullet::EnBulletType::Num);

	const float CARD_WIDTH = 256.0f;	//カードの画像の幅。
	const float CARD_HEIGHT = 160.0f;	//カードの画像の高さ。
	//輪の半径。奥のカードが左右にどれだけはみ出すか。 
	const float CARD_RADIUS = 140.0f;
	// となりのカードとの角度（度）。3枚なら120度。 
	const float ANGLE_STEP = 360.0f / BULLET_TYPE_NUM;
	// 1フレームで、目標の角度までの残りの何割を回るか。大きいほど速い。 
	const float ROTATE_RATE = 0.2f;
	const float BACK_SCALE = 0.6f;			//一番奥のカードの大きさ。
	const float FRONT_SCALE = 1.0f;			//一番前のカードの大きさ。
	const float BACK_BRIGHTNESS = 0.4f;		//一番奥のカードの明るさ。
	const float FRONT_BRIGHTNESS = 1.0f;	//一番前のカードの明るさ。
	const float LOCKED_BRIGHTNESS = 0.15f;	//まだ使えない弾のカードの明るさ（影だけ見せる）。

	//カードの画像。並びは Bullet::EnBulletType と同じにする。 
	const char* CARD_FILE_PATHS[] = {
		"Assets/sprite/card_acorn.DDS",
		"Assets/sprite/card_shotgun.DDS",
		"Assets/sprite/card_pinecone.DDS",
	};
	// 輪の中心の位置（弾薬の帯の上）。 
	const Vector3 CARD_CENTER_POSITION = Vector3(700.0f, -300.0f, 0.0f);

	static_assert(sizeof(CARD_FILE_PATHS) / sizeof(CARD_FILE_PATHS[0]) == static_cast<int>(Bullet::EnBulletType::Num),
		"カードの画像の数を、弾の種類の数と同じにする。");
}
bool BulletSelectUI::Start()
{
	m_player = FindGO<Player>("player");
	for (int i = 0;i < BULLET_TYPE_NUM;i++)
	{
		m_cardRenders[i].Init(CARD_FILE_PATHS[i], CARD_WIDTH, CARD_HEIGHT);
	}
	if (m_player != nullptr)
	{
		m_prevBulletType = m_player->GetBulletType();
	}
	//選んでいるカードが一番前（角度0）に来るように、輪の向きを合わせておく。
	m_angle = -ANGLE_STEP * static_cast<int>(m_prevBulletType);
	m_targetAngle = m_angle;
	return true;
}
void BulletSelectUI::Update()
{
	if (m_player != nullptr)
	{
		Bullet::EnBulletType bulletType = m_player->GetBulletType();
		//何個進んだかを求める。マイナスにならないように種類の数を足してから余りをとる。
		int diff = (static_cast<int>(bulletType) - static_cast<int>(m_prevBulletType) + BULLET_TYPE_NUM) % BULLET_TYPE_NUM;
		if (diff == 1)
		{
			//次へ。右のカードが前に来るように回す。
			m_targetAngle -= ANGLE_STEP;
		}
		else if (diff == BULLET_TYPE_NUM - 1)
		{
			//前へ。左のカードが前に来るように。
			m_targetAngle += ANGLE_STEP;
		}
		m_prevBulletType = bulletType;
	}
	//使える種類の数。リスがいないときは全部使えることにする。
	int unlockedNum = BULLET_TYPE_NUM;
	if (m_player != nullptr)
	{
		unlockedNum = m_player->GetUnlockedBulletNum();
	}
	//目標の角度に少しずつ近づける。
	m_angle += (m_targetAngle - m_angle) * ROTATE_RATE;
	for (int i = 0;i < BULLET_TYPE_NUM;i++)
	{
		//輪の上でこのカードの角度。0度が一番前。
		float angle = Math::DegToRad(m_angle + ANGLE_STEP * i);
		//前に出ている度合い（0が一番奥、1が一番手前)。
		float depth = (cosf(angle) + 1.0f) * 0.5f;
		m_cardDepths[i] = depth;

		Vector3 position = CARD_CENTER_POSITION;
		position.x += sinf(angle) * CARD_RADIUS;
		float scale = BACK_SCALE + (FRONT_SCALE - BACK_SCALE) * depth;
		float brightness = BACK_BRIGHTNESS + (FRONT_BRIGHTNESS - BACK_BRIGHTNESS) * depth;
		//まだ使えない弾は、暗くして影だけ見せる。
		if (i >= unlockedNum)
		{
			brightness = LOCKED_BRIGHTNESS;
		}
		m_cardRenders[i].SetPosition(position);
		m_cardRenders[i].SetScale(Vector3(scale, scale, 1.0f));
		m_cardRenders[i].SetMulColor(Vector4(brightness, brightness, brightness, 1.0f));
		m_cardRenders[i].Update();
	}
}
void BulletSelectUI::Render(RenderContext& rc)
{
	//ボスの登場中（リスの操作が止まっている間）は、ボスだけを見せたいので描かない。勝ったあとのダンス中も描かない。
	if (m_player != nullptr && (m_player->IsStop() || m_player->IsDancing()))
	{
		return;
	}
	//一番前に出ているカードを探す。
	int frontNo = 0;
	for (int i = 1;i < BULLET_TYPE_NUM;i++)
	{
		if (m_cardDepths[i] > m_cardDepths[frontNo])
		{
			frontNo = i;
		}
	}
	//あとから描いたものが上に重なるので、一番前のカードを最後に書く。
	for (int i = 0;i < BULLET_TYPE_NUM;i++)
	{
		if (i != frontNo)
		{
			m_cardRenders[i].Draw(rc);
		}
	}
	m_cardRenders[frontNo].Draw(rc);
}
