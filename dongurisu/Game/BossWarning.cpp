#include "stdafx.h"
#include "BossWarning.h"

namespace
{
	const float SCREEN_WIDTH = 1920.0f;		//画面の幅。
	const float SCREEN_HEIGHT = 1080.0f;	//画面の高さ。
	const float SHOW_TIME = 3.0f;			//警告を出しておく時間（秒）。

	const float BAND_WIDTH = 1024.0f;		//テープの画像1枚の幅。
	const float BAND_HEIGHT = 192.0f;		//テープの画像1枚の高さ。

	/** テープ1本の置き方。 */
	struct TapeSetting
	{
		float angle;	//傾き（度）。0で水平、プラスで右上がり、マイナスで右下がり。
		Vector3 center;	//テープが通る点。
		float speed;	//流れる速さ（1秒に動く量）。プラスでテープの右の方へ、マイナスで左の方へ流れる。
	};
	/** テープの置き方の表。後の行ほど上に重なって描かれるので、まん中のテープは最後に書く。 */
	const TapeSetting TAPE_SETTINGS[] = {
		{   0.0f, Vector3(   0.0f,    0.0f, 0.0f), -600.0f },	//まん中のテープ。水平で、左へ流れる。
	};

	const float RED_ALPHA_CENTER = 0.375f;	//赤い画面の不透明度のまん中。
	const float RED_ALPHA_RANGE = 0.125f;	//不透明度をまん中から上下させる幅。0.25～0.5で点滅する。
	const float RED_BLINK_SPEED = 12.0f;	//点滅の速さ。大きいほど速く点滅する。
}

bool BossWarning::Start()
{
	//画面全体を半透明の赤にする。白い画像に赤を掛けて色を付ける。
	m_redRender.Init("Assets/sprite/white.DDS", SCREEN_WIDTH, SCREEN_HEIGHT);
	m_redRender.SetMulColor(Vector4(1.0f, 0.0f, 0.0f, RED_ALPHA_CENTER));
	m_redRender.Update();

	for (int tape = 0; tape < TAPE_NUM; tape++)
	{
		//テープの傾きを作る。2Dの画像を傾けるときは、画面の奥に向かう軸（Z）で回す。
		Quaternion rotation;
		rotation.SetRotationDegZ(TAPE_SETTINGS[tape].angle);
		//右向きを、画像と同じ回転で回すと、テープに沿った向きになる。
		m_tapeDirection[tape] = Vector3(1.0f, 0.0f, 0.0f);
		rotation.Apply(m_tapeDirection[tape]);

		//画像を、通る点をはさんで、画像の幅ずつずらして並べる（-1.5枚分、-0.5枚分、0.5枚分、1.5枚分）。
		for (int piece = 0; piece < PIECE_NUM; piece++)
		{
			m_bandOffset[tape][piece] = BAND_WIDTH * (piece - (PIECE_NUM - 1) * 0.5f);
			m_bandRender[tape][piece].Init("Assets/sprite/warning_band.DDS", BAND_WIDTH, BAND_HEIGHT);
			m_bandRender[tape][piece].SetRotation(rotation);
		}
	}
	return true;
}

void BossWarning::Update()
{
	float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_timer += deltaTime;

	//テープ全体の長さ。端まで行った画像は、この長さだけ反対側へ回す。
	const float tapeLength = BAND_WIDTH * PIECE_NUM;
	for (int tape = 0; tape < TAPE_NUM; tape++)
	{
		for (int piece = 0; piece < PIECE_NUM; piece++)
		{
			//表の速さで、テープに沿って流す。
			m_bandOffset[tape][piece] += TAPE_SETTINGS[tape].speed * deltaTime;
			//左の端を越えたら、右の端へ回す。
			if (m_bandOffset[tape][piece] < -tapeLength * 0.5f)
			{
				m_bandOffset[tape][piece] += tapeLength;
			}
			//右の端を越えたら、左の端へ回す。
			else if (m_bandOffset[tape][piece] > tapeLength * 0.5f)
			{
				m_bandOffset[tape][piece] -= tapeLength;
			}
			//テープが通る点から、テープの向きに距離だけ進んだ所に置く。
			Vector3 position = TAPE_SETTINGS[tape].center + m_tapeDirection[tape] * m_bandOffset[tape][piece];
			m_bandRender[tape][piece].SetPosition(position);
			m_bandRender[tape][piece].Update();
		}
	}

	//赤い画面を点滅させる。sinfは-1～1をなめらかに行き来するので、不透明度が上下する。
	float redAlpha = RED_ALPHA_CENTER + RED_ALPHA_RANGE * sinf(m_timer * RED_BLINK_SPEED);
	m_redRender.SetMulColor(Vector4(1.0f, 0.0f, 0.0f, redAlpha));
	m_redRender.Update();
}

void BossWarning::Render(RenderContext& rc)
{
	//後に描いたものが上に重なる。赤い画面を一番下にして、テープは表の順に重ねる。
	m_redRender.Draw(rc);
	for (int tape = 0; tape < TAPE_NUM; tape++)
	{
		for (int piece = 0; piece < PIECE_NUM; piece++)
		{
			m_bandRender[tape][piece].Draw(rc);
		}
	}
}

bool BossWarning::IsFinished() const
{
	return m_timer >= SHOW_TIME;
}
