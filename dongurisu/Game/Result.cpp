#include "stdafx.h"
#include "Result.h"
#include "Title.h"
#include "SoundType.h"
namespace
{
	const Vector3 RESULT_TEXT_POSITION = Vector3(-300.0f, 100.0f, 0.0f);	//文字の左上の位置。
	const float RESULT_TEXT_SCALE = 3.0f;		//文字の大きさ。
}
Result::Result()
{
	//画像を読み込む。
	spriteRender.Init("Assets/sprite/Result.dds", 1920.0f, 1080.0f);
}
Result::~Result()
{

}
void Result::Render(RenderContext& rc)
{
	//画像を描画する。
	spriteRender.Draw(rc);
	m_fontRender.Draw(rc);
}
void Result::SetClear(bool isClear)
{
	m_isClear = isClear;
	//勝ち負けで出す文字を変える。
	m_fontRender.SetPosition(RESULT_TEXT_POSITION);
	m_fontRender.SetScale(RESULT_TEXT_SCALE);
	if (m_isClear)
	{
		m_fontRender.SetText(L"CLEAR!");
		PlayBGM(EnSoundType::JingleClear);
	}
	else
	{
		m_fontRender.SetText(L"GAME OVER");
		PlayBGM(EnSoundType::JingleGameOver);
	}
}
void Result::Update()
{



	if (g_pad[0]->IsTrigger(enButtonA))
	{
		NewGO<Title>(0, "title");
		DeleteGO(this);
	}



}
