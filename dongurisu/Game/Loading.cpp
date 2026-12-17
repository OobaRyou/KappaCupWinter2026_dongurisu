#include "stdafx.h"
#include "Loading.h"
#include "SoundType.h"
namespace
{
	//図鑑のページの画像。出す順に並べる。
	const char* PAGE_FILE_PATHS[] = {
		"Assets/sprite/zukan_0.DDS",
		"Assets/sprite/zukan_1.DDS",
		"Assets/sprite/zukan_2.DDS",
		"Assets/sprite/zukan_3.DDS",
		"Assets/sprite/zukan_4.DDS",
	};
	const float PAGE_WIDTH = 1400.0f;			//ページの幅。
	const float PAGE_HEIGHT = 760.0f;			//ページの高さ。
	const float PAGE_Y = 10.0f;					//ページの y。
	const float PAGE_SHOW_TIME = 4.0f;			//1ページを止めて見せる時間（秒）。
	const float PAGE_SLIDE_TIME = 0.5f;			//次のページへ動く時間（秒）。
	const float PAGE_SLIDE_LENGTH = 1920.0f;	//動く長さ。画面の幅と同じ。
	const float BAR_WIDTH = 900.0f;				//バーの幅。
	const float BAR_HEIGHT = 20.0f;				//バーの高さ。
	const Vector3 BAR_POSITION = Vector3(-450.0f, -410.0f, 0.0f);	//バーの左はしの位置。
	const Vector2 BAR_PIVOT = Vector2(0.0f, 0.5f);					//バーの基準点。左のまん中。
	const Vector4 BAR_BACK_COLOR = Vector4(0.05f, 0.02f, 0.01f, 1.0f);
	const Vector4 BAR_COLOR = Vector4(1.0f, 0.6f, 0.1f, 1.0f);
	const Vector3 TEXT_POSITION = Vector3(0.0f, -470.0f, 0.0f);		//下の字の位置。
}
bool Loading::Start()
{
	m_backRender.Init("Assets/sprite/loading_back.DDS", 1920.0f, 1080.0f);
	for (int i = 0; i < PAGE_NUM; i++)
	{
		m_pageRenders[i].Init(PAGE_FILE_PATHS[i], PAGE_WIDTH, PAGE_HEIGHT);
	}
	SetPagePosition();
	//バー。白い画像に色を付けて使う。
	m_barBackRender.Init("Assets/sprite/white.DDS", BAR_WIDTH, BAR_HEIGHT);
	m_barBackRender.SetPivot(BAR_PIVOT);
	m_barBackRender.SetPosition(BAR_POSITION);
	m_barBackRender.SetMulColor(BAR_BACK_COLOR);
	m_barBackRender.Update();
	m_barRender.Init("Assets/sprite/white.DDS", BAR_WIDTH, BAR_HEIGHT);
	m_barRender.SetPivot(BAR_PIVOT);
	m_barRender.SetPosition(BAR_POSITION);
	m_barRender.SetMulColor(BAR_COLOR);
	m_barRender.SetScale(Vector3(0.0f, 1.0f, 1.0f));
	m_barRender.Update();
	//下の字。
	m_nowRender.Init("Assets/sprite/loading_now.DDS", 560.0f, 70.0f);
	m_nowRender.SetPosition(TEXT_POSITION);
	m_nowRender.Update();
	m_readyRender.Init("Assets/sprite/loading_ready.DDS", 560.0f, 70.0f);
	m_readyRender.SetPosition(TEXT_POSITION);
	m_readyRender.Update();
	return true;
}
void Loading::Update()
{
	//時間が来たら、次のページを今のページにする。
	m_pageTimer += g_gameTime->GetFrameDeltaTime();
	if (m_pageTimer >= PAGE_SHOW_TIME + PAGE_SLIDE_TIME)
	{
		m_pageTimer = 0.0f;
		m_pageNo = (m_pageNo + 1) % PAGE_NUM;
	}
	SetPagePosition();
	//バーを、進み具合の分だけのばす。
	m_barRender.SetScale(Vector3(m_loadRate, 1.0f, 1.0f));
	m_barRender.Update();
	//読み込みが終わっていたら、ボタンで始める。
	if (m_loadRate >= 1.0f && g_pad[0]->IsTrigger(enButtonB))
	{
		PlaySE(EnSoundType::Decide);
		m_isFinished = true;
	}
}
void Loading::SetPagePosition()
{
	//止まっている間は0、動いている間に0から1へ増える。
	float rate = (m_pageTimer - PAGE_SHOW_TIME) / PAGE_SLIDE_TIME;
	if (rate < 0.0f)
	{
		rate = 0.0f;
	}
	int nextNo = (m_pageNo + 1) % PAGE_NUM;
	//今のページは、まん中から左の外へ。
	m_pageRenders[m_pageNo].SetPosition(Vector3(-PAGE_SLIDE_LENGTH * rate, PAGE_Y, 0.0f));
	m_pageRenders[m_pageNo].Update();
	//次のページは、右の外からまん中へ。
	m_pageRenders[nextNo].SetPosition(Vector3(PAGE_SLIDE_LENGTH * (1.0f - rate), PAGE_Y, 0.0f));
	m_pageRenders[nextNo].Update();
}
void Loading::Render(RenderContext& rc)
{
	m_backRender.Draw(rc);
	m_pageRenders[m_pageNo].Draw(rc);
	m_pageRenders[(m_pageNo + 1) % PAGE_NUM].Draw(rc);
	m_barBackRender.Draw(rc);
	m_barRender.Draw(rc);
	if (m_loadRate >= 1.0f)
	{
		m_readyRender.Draw(rc);
	}
	else
	{
		m_nowRender.Draw(rc);
	}
}
