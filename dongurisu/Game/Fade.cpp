#include "stdafx.h"
#include "Fade.h"
namespace
{
	const float FADE_TIME = 0.8f;				//かくす・見せるのにかかる時間（秒）。
	const float MAX_DELTA_TIME = 1.0f / 30.0f;	//1フレームで進める時間の上限（秒）。読み込みで止まったフレームに、葉っぱが飛ばないようにする。
	const float SCREEN_HALF_WIDTH = 960.0f;		//画面の横の半分。
	const float SCREEN_HALF_HEIGHT = 540.0f;	//画面の縦の半分。
	const float LEAF_SIZE = 128.0f;				//落ち葉の画像の大きさ（縦横）。
	const float LEAF_SCALE_MIN = 0.6f;			//落ち葉の大きさの、いちばん小さいとき。
	const float LEAF_SCALE_MAX = 1.2f;			//落ち葉の大きさの、いちばん大きいとき。
	const float FALL_SPEED_MIN = 600.0f;		//落ちる速さの、いちばん遅いとき（1秒に何ピクセル）。
	const float FALL_SPEED_MAX = 1000.0f;		//落ちる速さの、いちばん速いとき。
	const float SWING_WIDTH = 60.0f;			//左右に揺れる幅（ピクセル）。
	const float SWING_SPEED_MIN = 2.0f;			//揺れる速さの、いちばん遅いとき。
	const float SWING_SPEED_MAX = 4.0f;			//揺れる速さの、いちばん速いとき。
	const float ROTATE_SPEED_MAX = 180.0f;		//回る速さの上限（1秒に何度）。右回りにも左回りにもなる。
	const float START_HEIGHT_RANGE = 800.0f;	//かくし始めるとき、葉っぱを置く高さのばらつき。
	const float ONE_TURN = 6.2832f;				//1周（ラジアン）。揺れの始まりをずらすのに使う。
	const Vector4 BACK_COLOR = Vector4(0.12f, 0.08f, 0.04f, 1.0f);	//画面をおおう色（こげ茶）。
	//落ち葉の色。画像は白っぽいので、この色をかけて色を付ける。
	//落ち葉の色。画像は白っぽいので、この色をかけている。
	const Vector4 LEAF_COLORS[] =
	{
		Vector4(0.85f, 0.30f, 0.10f, 1.0f),	//赤。
		Vector4(0.95f, 0.75f, 0.20f, 1.0f),	//黄。
		Vector4(0.90f, 0.50f, 0.15f, 1.0f),	//オレンジ。
		Vector4(0.50f, 0.65f, 0.20f, 1.0f),	//緑。
	};
	const int LEAF_COLOR_NUM = sizeof(LEAF_COLORS) / sizeof(LEAF_COLORS[0]);
	//minからmaxまでの、まばらな数を返す。
	float RandomRange(float min, float max)
	{
		float rate = rand() / static_cast<float>(RAND_MAX);
		return min + (max - min) * rate;
	}
}
bool Fade::Start()
{
	//画面全体をおおう板。白い画像に色をかけて使う。
	m_backRender.Init("Assets/sprite/white.DDS", SCREEN_HALF_WIDTH * 2.0f, SCREEN_HALF_HEIGHT * 2.0f);
	for (int i = 0; i < LEAF_NUM; i++)
	{
		m_leafRenders[i].Init("Assets/sprite/leaf_fall.DDS", LEAF_SIZE, LEAF_SIZE);
		//色は順番に使うので、となりの番号どうしが同じ色にならない。
		m_leaves[i].color = LEAF_COLORS[i % LEAF_COLOR_NUM];
	}
	return true;
}
void Fade::Update()
{
	//何もしていないときは、動かさない。
	if (m_state == EnState::Idle)
	{
		return;
	}
	float deltaTime = g_gameTime->GetFrameDeltaTime();
	if (deltaTime > MAX_DELTA_TIME)
	{
		deltaTime = MAX_DELTA_TIME;
	}
	if (m_state == EnState::Out)
	{
		//だんだんかくす。全部かくれたら、切り替えてよい合図にする。
		m_rate += deltaTime / FADE_TIME;
		if (m_rate >= 1.0f)
		{
			m_rate = 1.0f;
			m_state = EnState::Covered;
		}
	}
	else if (m_state == EnState::In)
	{
		//だんだん見せる。全部見えたら、おしまい。
		m_rate -= deltaTime / FADE_TIME;
		if (m_rate <= 0.0f)
		{
			m_rate = 0.0f;
			m_state = EnState::Idle;
		}
	}
	//色はそのままで、かくれ具合を透明度にする。
	m_backRender.SetMulColor(Vector4(BACK_COLOR.x, BACK_COLOR.y, BACK_COLOR.z, m_rate));
	m_backRender.Update();
	UpdateLeaves(deltaTime);
}
void Fade::Render(RenderContext& rc)
{
	if (m_state == EnState::Idle)
	{
		return;
	}
	//板を先に描いて、葉っぱを手前に重ねる。
	m_backRender.Draw(rc);
	for (SpriteRender& leafRender : m_leafRenders)
	{
		leafRender.Draw(rc);
	}
}
void Fade::StartFadeOut()
{
	//もうフェードしているときは、やり直さない。
	if (m_state != EnState::Idle)
	{
		return;
	}
	m_state = EnState::Out;
	for (Leaf& leaf : m_leaves)
	{
		//画面の上の外に、高さをばらばらにして並べる。順番に画面へ入ってくる。
		ResetLeaf(leaf, SCREEN_HALF_HEIGHT + LEAF_SIZE + RandomRange(0.0f, START_HEIGHT_RANGE));
	}
}
void Fade::StartFadeIn()
{
	if (m_state != EnState::Covered)
	{
		return;
	}
	m_state = EnState::In;
}
bool Fade::IsCovered() const
{
	return m_state == EnState::Covered;
}
bool Fade::IsIdle() const
{
	return m_state == EnState::Idle;
}
void Fade::ResetLeaf(Leaf& leaf, float startY)
{
	leaf.baseX = RandomRange(-SCREEN_HALF_WIDTH, SCREEN_HALF_WIDTH);
	leaf.y = startY;
	leaf.fallSpeed = RandomRange(FALL_SPEED_MIN, FALL_SPEED_MAX);
	//揺れの始まりをずらして、全部の葉っぱが同じ向きに揺れないようにする。
	leaf.swingTimer = RandomRange(0.0f, ONE_TURN);
	leaf.swingSpeed = RandomRange(SWING_SPEED_MIN, SWING_SPEED_MAX);
	leaf.angle = RandomRange(0.0f, 360.0f);
	leaf.rotateSpeed = RandomRange(-ROTATE_SPEED_MAX, ROTATE_SPEED_MAX);
	leaf.scale = RandomRange(LEAF_SCALE_MIN, LEAF_SCALE_MAX);
}
void Fade::UpdateLeaves(float deltaTime)
{
	//見せている途中は、画面といっしょに葉っぱもうすくしていく。
	float alpha = 1.0f;
	if (m_state == EnState::In)
	{
		alpha = m_rate;
	}
	for (int i = 0; i < LEAF_NUM; i++)
	{
		Leaf& leaf = m_leaves[i];
		leaf.y -= leaf.fallSpeed * deltaTime;
		leaf.swingTimer += leaf.swingSpeed * deltaTime;
		leaf.angle += leaf.rotateSpeed * deltaTime;
		//画面の下の外まで落ちたら、上へもどして、また降らせる。見せている途中は、もどさずに抜けさせる。
		if (leaf.y < -SCREEN_HALF_HEIGHT - LEAF_SIZE && m_state != EnState::In)
		{
			ResetLeaf(leaf, SCREEN_HALF_HEIGHT + LEAF_SIZE);
		}
		//左右には sin で行ったり来たりさせる。
		float x = leaf.baseX + sinf(leaf.swingTimer) * SWING_WIDTH;
		Quaternion rotation;
		rotation.SetRotationDegZ(leaf.angle);
		m_leafRenders[i].SetPosition(Vector3(x, leaf.y, 0.0f));
		m_leafRenders[i].SetRotation(rotation);
		m_leafRenders[i].SetScale(Vector3(leaf.scale, leaf.scale, 1.0f));
		m_leafRenders[i].SetMulColor(Vector4(leaf.color.x, leaf.color.y, leaf.color.z, alpha));
		m_leafRenders[i].Update();
	}
}
