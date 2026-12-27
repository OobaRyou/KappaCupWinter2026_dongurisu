#include "stdafx.h"
#include "SettingBoard.h"
#include "Setting.h"
#include "SoundType.h"
namespace
{
	//項目の一番小さい値。カメラは0だと回らなくなるので、1にする。
	const int VALUE_MIN[] = { 0, 0, 1 };

	const float BOARD_WIDTH = 1200.0f;							//看板の幅。
	const float BOARD_HEIGHT = 960.0f;							//看板の高さ。
	const float BOARD_X = 320.0f;								//看板の x。メニューの看板の右の、空いている所。
	const float BOARD_SHOW_Y = 540.0f;							//下りきったときの、看板の上のはしの y。
	const float BOARD_HIDE_Y = BOARD_SHOW_Y + BOARD_HEIGHT;		//かくれているときの、看板の上のはしの y。
	const float BOARD_MOVE_TIME = 0.4f;							//看板が下りる・上がるのにかかる時間（秒）。
	const float LABEL_WIDTH = 380.0f;							//名前の画像の幅。
	const float LABEL_HEIGHT = 80.0f;							//名前の画像の高さ。
	const float LABEL_X = 10.0f;								//名前の x。
	const float ITEM_OFFSET_Y[] = { 320.0f, 460.0f, 600.0f };	//看板の上のはしから、それぞれの項目までの下向きの長さ。
	const float ACORN_SIZE = 56.0f;								//どんぐりの大きさ（たて・よこ同じ）。
	const float ACORN_X = 280.0f;								//1つ目のどんぐりの x。
	const float ACORN_INTERVAL = 56.0f;							//となりのどんぐりまでの長さ。

	const Vector2 BOARD_PIVOT = Vector2(0.5f, 1.0f);	//看板の基準点。上のまん中。
	//項目の名前の画像。EnItem と同じ順に並べる。
	const char* LABEL_FILE_PATHS[] = {
		"Assets/sprite/setting_bgm.DDS",
		"Assets/sprite/setting_se.DDS",
		"Assets/sprite/setting_camera.DDS",
	};
	const Vector4 NOT_SELECT_COLOR = Vector4(0.55f, 0.55f, 0.55f, 1.0f);	//選んでいない名前にかける色。暗くする。
	const Vector4 ACORN_OFF_COLOR = Vector4(0.1f, 0.1f, 0.1f, 1.0f);		//光っていないどんぐりにかける色。
}
bool SettingBoard::Start()
{
	m_boardRender.Init("Assets/sprite/title_setting_board.DDS", BOARD_WIDTH, BOARD_HEIGHT);
	m_boardRender.SetPivot(BOARD_PIVOT);
	for (int i = 0; i < ITEM_NUM; i++)
	{
		m_labelRenders[i].Init(LABEL_FILE_PATHS[i], LABEL_WIDTH, LABEL_HEIGHT);
		for (int j = 0; j < ACORN_NUM; j++)
		{
			m_acornRenders[i][j].Init("Assets/sprite/menu_cursor.DDS", ACORN_SIZE, ACORN_SIZE);
		}
	}
	UpdateSprites();
	return true;
}
void SettingBoard::Update()
{
	float move = g_gameTime->GetFrameDeltaTime() / BOARD_MOVE_TIME;
	if (m_isClosing)
	{
		//上げる。上がりきったら、タイトルに消してもらう。
		m_boardRate -= move;
		if (m_boardRate <= 0.0f)
		{
			m_boardRate = 0.0f;
			m_isFinished = true;
		}
	}
	else
	{
		//下ろす。下りきったら、操作できるようにする。
		m_boardRate += move;
		if (m_boardRate >= 1.0f)
		{
			m_boardRate = 1.0f;
			UpdateInput();
		}
	}
	UpdateSprites();
}
void SettingBoard::UpdateInput()
{
	//上下で項目を選ぶ。端まで行ったら、反対の端にもどる。
	int select = static_cast<int>(m_selectItem);
	if (g_pad[0]->IsTrigger(enButtonUp))
	{
		select = (select - 1 + ITEM_NUM) % ITEM_NUM;
		PlaySE(EnSoundType::Cursor);
	}
	if (g_pad[0]->IsTrigger(enButtonDown))
	{
		select = (select + 1) % ITEM_NUM;
		PlaySE(EnSoundType::Cursor);
	}
	m_selectItem = static_cast<EnItem>(select);
	//左右で値を変える。
	if (g_pad[0]->IsTrigger(enButtonLeft))
	{
		ChangeValue(-1);
	}
	if (g_pad[0]->IsTrigger(enButtonRight))
	{
		ChangeValue(1);
	}
	//決定ボタンで閉じる。
	if (g_pad[0]->IsTrigger(enButtonB))
	{
		PlaySE(EnSoundType::Decide);
		m_isClosing = true;
	}
}
void SettingBoard::ChangeValue(int add)
{
	int newValue = GetValue(m_selectItem) + add;
	//範囲の外に出るなら、変えない。
	if (newValue < VALUE_MIN[static_cast<int>(m_selectItem)] || newValue > SETTING_MAX)
	{
		return;
	}
	GetValue(m_selectItem) = newValue;
	UpdateBGMVolume();
	//新しい大きさで鳴るので、効果音の音量を耳で確かめられる。
	PlaySE(EnSoundType::Cursor);
}
int& SettingBoard::GetValue(EnItem item)
{
	SettingData& setting = GetSetting();
	switch (item)
	{
	case EnItem::BgmVolume:
		return setting.bgmVolume;
	case EnItem::SeVolume:
		return setting.seVolume;
	default:
		return setting.cameraSpeed;
	}
}
void SettingBoard::UpdateSprites()
{
	//かくれている y から、見せる y まで、割合の分だけ進める。
	float boardY = BOARD_HIDE_Y + (BOARD_SHOW_Y - BOARD_HIDE_Y) * m_boardRate;
	m_boardRender.SetPosition(Vector3(BOARD_X, boardY, 0.0f));
	m_boardRender.Update();
	for (int i = 0; i < ITEM_NUM; i++)
	{
		EnItem item = static_cast<EnItem>(i);
		//看板といっしょに動くように、看板の y から決める。
		float itemY = boardY - ITEM_OFFSET_Y[i];
		m_labelRenders[i].SetPosition(Vector3(LABEL_X, itemY, 0.0f));
		m_labelRenders[i].SetMulColor(item == m_selectItem ? g_vec4White : NOT_SELECT_COLOR);
		m_labelRenders[i].Update();
		//値の数だけどんぐりを光らせ、残りは暗くする。
		int value = GetValue(item);
		for (int j = 0; j < ACORN_NUM; j++)
		{
			m_acornRenders[i][j].SetPosition(Vector3(ACORN_X + ACORN_INTERVAL * j, itemY, 0.0f));
			m_acornRenders[i][j].SetMulColor(j < value ? g_vec4White : ACORN_OFF_COLOR);
			m_acornRenders[i][j].Update();
		}
	}
}
void SettingBoard::Render(RenderContext& rc)
{
	//看板を先に描いて、名前とどんぐりを上に重ねる。
	m_boardRender.Draw(rc);
	for (int i = 0; i < ITEM_NUM; i++)
	{
		m_labelRenders[i].Draw(rc);
		for (int j = 0; j < ACORN_NUM; j++)
		{
			m_acornRenders[i][j].Draw(rc);
		}
	}
}
