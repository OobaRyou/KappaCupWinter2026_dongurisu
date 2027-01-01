#include "stdafx.h"
#include "Result.h"
#include "Title.h"
#include "Stage.h"
#include "Fade.h"
#include "SoundType.h"
namespace
{
	const int CHAR_COLON = 10;		//「:」の番号。
	const int CHAR_HIKI = 11;		//「匹」の番号。
	const int CHAR_PERCENT = 12;	//「%」の番号。
	//どんぐりをもらうのに必要な、巣の体力（%）。1個目はクリアすればもらえる。
	const int ACORN_NEST_PERCENT[] = { 0, 50, 80 };

	const float LINE_Y[] = { 130.0f, 20.0f, -90.0f };		//成績の行ごとの y。
	const float LABEL_X = -115.0f;							//成績の名前の x。
	const float CHAR_X = 30.0f;								//1字目の数字の x。
	const float CHAR_WIDTH = 40.0f;							//数字の画像の幅。
	const float CHAR_HEIGHT = 72.0f;						//数字の画像の高さ。
	const float LINE_INTERVAL = 0.4f;						//次の行が出るまでの時間（秒）。
	const float BOARD_WIDTH = 560.0f;						//看板の画像の幅。
	const float BOARD_HEIGHT = 900.0f;						//看板の画像の高さ。
	const float BOARD_SHOW_Y = 540.0f;						//下りきったときの、看板の上のはしの y。
	const float BOARD_HIDE_Y = BOARD_SHOW_Y + BOARD_HEIGHT;	//かくれているときの y。
	const float BOARD_DOWN_TIME = 0.6f;						//下りるのにかかる時間（秒）。
	const float ACORN_X[] = { -100.0f, 0.0f, 100.0f };		//どんぐりの x。左から順。
	const float ACORN_Y = -180.0f;							//どんぐりの y。
	const float ACORN_SIZE = 84.0f;							//どんぐりの大きさ（たて・よこ同じ）。

	const Vector3 HEAD_POSITION = Vector3(0.0f, 280.0f, 0.0f);		//見出しの位置。
	const Vector3 GUIDE_POSITION = Vector3(0.0f, -260.0f, 0.0f);	//操作の説明の位置。
	//成績の名前の画像。上の行から順に並べる。
	const char* LABEL_FILE_PATHS[] = {
		"Assets/sprite/result_time.DDS",
		"Assets/sprite/result_defeat.DDS",
		"Assets/sprite/result_nest.DDS",
	};
	//字の画像。0番目が「0」、9番目が「9」。
	const char* CHAR_FILE_PATHS[] = {
		"Assets/sprite/num_0.DDS",
		"Assets/sprite/num_1.DDS",
		"Assets/sprite/num_2.DDS",
		"Assets/sprite/num_3.DDS",
		"Assets/sprite/num_4.DDS",
		"Assets/sprite/num_5.DDS",
		"Assets/sprite/num_6.DDS",
		"Assets/sprite/num_7.DDS",
		"Assets/sprite/num_8.DDS",
		"Assets/sprite/num_9.DDS",
		"Assets/sprite/num_colon.DDS",
		"Assets/sprite/num_hiki.DDS",
		"Assets/sprite/num_percent.DDS",
	};
	//後ろの森。タイトルと同じ場所から見る。
	const Vector3 NEST_POSITION = Vector3(0.0f, 0.0f, 400.0f);
	const Vector3 CAMERA_POSITION = Vector3(-120.0f, 15.0f, 80.0f);
	const Vector3 CAMERA_TARGET = Vector3(-160.0f, 60.0f, 400.0f);
	const Vector2 BOARD_PIVOT = Vector2(0.5f, 1.0f);					//基準点。上のまん中。
	const Vector4 ACORN_OFF_COLOR = Vector4(0.15f, 0.15f, 0.15f, 1.0f);	//まだ光っていないどんぐりの色。
}
bool Result::Start()
{
	m_boardRender.Init("Assets/sprite/title_menu_board.DDS", BOARD_WIDTH, BOARD_HEIGHT);
	m_boardRender.SetPivot(BOARD_PIVOT);
	m_boardRender.SetPosition(Vector3(0.0f, BOARD_HIDE_Y, 0.0f));
	m_boardRender.Update();
	//後ろの森と巣の木。
	m_stage = NewGO<Stage>(0, "resultStage");
	m_nestRender.Init("Assets/modelData/nestTree.tkm", nullptr, 0, enModelUpAxisY);
	m_nestRender.SetPosition(NEST_POSITION);
	m_nestRender.Update();
	//ゲームのカメラの位置が残っているので、置き直す。
	g_camera3D->SetPosition(CAMERA_POSITION);
	g_camera3D->SetTarget(CAMERA_TARGET);
	g_camera3D->Update();
	return true;
}
Result::~Result()
{
	DeleteGO(m_stage);
}
void Result::Update()
{
	//看板を下ろす。
	m_moveTimer += g_gameTime->GetFrameDeltaTime();
	m_boardRate = m_moveTimer / BOARD_DOWN_TIME;
	if (m_boardRate > 1.0f)
	{
		m_boardRate = 1.0f;
	}
	float y = BOARD_HIDE_Y + (BOARD_SHOW_Y - BOARD_HIDE_Y) * m_boardRate;
	m_boardRender.SetPosition(Vector3(0.0f, y, 0.0f));
	m_boardRender.Update();

	//成績を1行ずつ出す。
	if (m_showLineNum < LINE_NUM)
	{
		if (m_moveTimer >= BOARD_DOWN_TIME + LINE_INTERVAL * (m_showLineNum + 1))
		{
			m_showLineNum++;
			PlaySE(EnSoundType::Cursor);
		}
		return;
	}
	//取れたどんぐりを1つずつ光らせる。
	if (m_showAcornNum < m_acornNum)
	{
		if (m_moveTimer >= BOARD_DOWN_TIME + LINE_INTERVAL * (LINE_NUM + m_showAcornNum + 1))
		{
			m_acornRenders[m_showAcornNum].SetMulColor(g_vec4White);
			m_acornRenders[m_showAcornNum].Update();
			m_showAcornNum++;
			PlaySE(EnSoundType::Pickup);
		}
		return;
	}
	//ボタンを押したら、落ち葉で画面をかくし始める。かくしている途中は、もう一度押しても何もしない。
	Fade* fade = FindGO<Fade>("fade");
	if (g_pad[0]->IsTrigger(enButtonB) && fade->IsIdle())
	{
		PlaySE(EnSoundType::Decide);
		fade->StartFadeOut();
	}
	//全部かくれたら、タイトルへもどる。
	if (fade->IsCovered())
	{
		NewGO<Title>(0, "title");
		fade->StartFadeIn();
		DeleteGO(this);
	}
}
void Result::Render(RenderContext& rc)
{
	m_nestRender.Draw(rc);
	m_boardRender.Draw(rc);
	//看板が下りきってから、見出しを出す。
	if (m_boardRate >= 1.0f)
	{
		m_headRender.Draw(rc);
	}
	//もう出した行だけ描く。
	for (int i = 0; i < m_showLineNum; i++)
	{
		m_labelRenders[i].Draw(rc);
		for (int j = 0; j < m_charNum[i]; j++)
		{
			m_charRenders[i][j].Draw(rc);
		}
	}
	if (m_showLineNum >= LINE_NUM)
	{
		for (int i = 0; i < ACORN_NUM; i++)
		{
			m_acornRenders[i].Draw(rc);
		}
		//どんぐりを光らせ終わったら、操作の説明を出す。
		if (m_showAcornNum >= m_acornNum)
		{
			m_guideRender.Draw(rc);
		}
	}
}
void Result::SetClear(bool isClear, const ResultData& data)
{
	m_isClear = isClear;
	//勝ち負けで、見出しの画像と曲を変える。
	if (m_isClear)
	{
		m_headRender.Init("Assets/sprite/result_clear.DDS", 480.0f, 130.0f);
		PlayBGM(EnSoundType::JingleClear);
	}
	else
	{
		m_headRender.Init("Assets/sprite/result_over.DDS", 480.0f, 130.0f);
		PlayBGM(EnSoundType::JingleGameOver);
	}
	m_headRender.SetPosition(HEAD_POSITION);
	m_headRender.Update();
	//操作の説明。
	m_guideRender.Init("Assets/sprite/result_guide.DDS", 480.0f, 70.0f);
	m_guideRender.SetPosition(GUIDE_POSITION);
	m_guideRender.Update();
	//成績の名前。
	for (int i = 0; i < LINE_NUM; i++)
	{
		m_labelRenders[i].Init(LABEL_FILE_PATHS[i], 220.0f, 80.0f);
		m_labelRenders[i].SetPosition(Vector3(LABEL_X, LINE_Y[i], 0.0f));
		m_labelRenders[i].Update();
	}
	//1行目。時間を「分:秒」で出す。秒はいつも2けたにする。
	int totalSecond = static_cast<int>(data.playTime);
	int second = totalSecond % 60;
	AddNumber(0, totalSecond / 60);
	AddChar(0, CHAR_COLON);
	AddChar(0, second / 10);
	AddChar(0, second % 10);
	//2行目。倒した敵の数。
	AddNumber(1, data.defeatNum);
	AddChar(1, CHAR_HIKI);
	//3行目。巣の体力を百分率で出す。
	int nestPercent = data.nestHp * 100 / data.nestMaxHp;
	AddNumber(2, nestPercent);
	AddChar(2, CHAR_PERCENT);
	//評価のどんぐり。最初は全部暗くしておき、取れた数を数える。
	for (int i = 0; i < ACORN_NUM; i++)
	{
		m_acornRenders[i].Init("Assets/sprite/menu_cursor.DDS", ACORN_SIZE, ACORN_SIZE);
		m_acornRenders[i].SetPosition(Vector3(ACORN_X[i], ACORN_Y, 0.0f));
		m_acornRenders[i].SetMulColor(ACORN_OFF_COLOR);
		m_acornRenders[i].Update();
		if (m_isClear && nestPercent >= ACORN_NEST_PERCENT[i])
		{
			m_acornNum++;
		}
	}
}
void Result::AddChar(int lineNo, int charNo)
{
	//もう入らなければ何もしない。
	if (m_charNum[lineNo] >= LINE_CHAR_MAX)
	{
		return;
	}
	SpriteRender& render = m_charRenders[lineNo][m_charNum[lineNo]];
	render.Init(CHAR_FILE_PATHS[charNo], CHAR_WIDTH, CHAR_HEIGHT);
	render.SetPosition(Vector3(CHAR_X + CHAR_WIDTH * m_charNum[lineNo], LINE_Y[lineNo], 0.0f));
	render.Update();
	m_charNum[lineNo]++;
}
void Result::AddNumber(int lineNo, int number)
{
	std::string text = std::to_string(number);
	for (char c : text)
	{
		AddChar(lineNo, c - '0');
	}
}
