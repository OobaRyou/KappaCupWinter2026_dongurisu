#include "stdafx.h"
#include "Title.h"
#include "Game.h"
#include"Stage.h"
#include "SoundType.h"
#include "SettingBoard.h"
#include "Fade.h"
namespace {
	const float CAMERA_NEAR = 1.0f;			//これより近くは描かない。
	const float CAMERA_FAR = 10000.0f;		//これより遠くは描かない。
	const float LOGO_WIDTH = 1200.0f;		//ロゴの画像の幅。
	const float LOGO_HEIGHT = 720.0f;		//ロゴの画像の高さ。
	const float LOGO_SCALE = 0.5f;			//ロゴの大きさ。
	const float SWING_MAX_ANGLE = 3.0f;		//看板が揺れる一番大きい角度（度）。
	const float SWING_SPEED = 1.5f;			//看板が揺れる速さ。大きいほど速く揺れる。
	const float MENU_BOARD_WIDTH = 560.0f;	//メニューの看板の画像の幅。
	const float MENU_BOARD_HEIGHT = 900.0f;	//メニューの看板の画像の高さ。
	const float MENU_BOARD_X = -620.0f;		//メニューの看板の x。画面の左寄り。
	//下りきったときの、看板の上のはしの y。画面の上のはしにそろえる。
	const float MENU_BOARD_SHOW_Y = 540.0f;
	//かくれているときの、看板の上のはしの y。看板の高さぶん上にして、画面の上の外に出す。
	const float MENU_BOARD_HIDE_Y = MENU_BOARD_SHOW_Y + MENU_BOARD_HEIGHT;
	const float MENU_TEXT_WIDTH = 420.0f;	//項目の字の画像の幅。
	const float MENU_TEXT_HEIGHT = 120.0f;	//項目の字の画像の高さ。
	//看板の上のはしから、それぞれの項目の字のまん中までの下向きの長さ。
	const float MENU_TEXT_OFFSET_Y[] = { 360.0f, 530.0f, 700.0f };
	const float MENU_TEXT_OFFSET_X = 20.0f;										//看板のまん中から、字のまん中までの右向きの長さ。
	const float MENU_CURSOR_SIZE = 120.0f;										//どんぐりの印の画像の大きさ（たて・よこ同じ）。
	const float MENU_CURSOR_OFFSET_X = -210.0f;									//看板のまん中から、印のまん中までの横の長さ。左なのでマイナス。
	const float LOGO_UP_TIME = 0.4f;											//ロゴが上に引っ込むのにかかる時間。
	const float MENU_DOWN_TIME = 0.6f;											//メニューの看板が下りてくるのにかかる時間。
	const float HOWTO_BOARD_WIDTH = 1200.0f;									//あそびかたの看板の画像の幅。
	const float HOWTO_BOARD_HEIGHT = 960.0f;									//あそびかたの看板の画像の高さ。
	const float HOWTO_BOARD_X = 320.0f;											//あそびかたの看板の x。メニューの看板の右の、空いている所。
	const float HOWTO_BOARD_SHOW_Y = 540.0f;									//下りきったときの、看板の上のはしの y。画面の上のはしにそろえる。
	const float HOWTO_BOARD_HIDE_Y = HOWTO_BOARD_SHOW_Y + HOWTO_BOARD_HEIGHT;	//かくれているときの、看板の上のはしの y。
	const float HOWTO_MOVE_TIME = 0.4f;											//あそびかたの看板が下りる・上がるのにかかる時間（秒）。

	// 巣の木の位置。ゲームと同じ場所にする。
	const Vector3 NEST_POSITION = Vector3(0.0f, 0.0f, 400.0f);
	// カメラの位置。地面すれすれの、巣の木の左手前。 
	const Vector3 CAMERA_POSITION = Vector3(-120.0f, 15.0f, 80.0f);
	//カメラが見る所。巣の木の幹の少し上を、少し見上げる。
	const Vector3 CAMERA_TARGET = Vector3(-160.0f, 60.0f, 400.0f);
	//ロゴの基準点（上のまん中）を置く場所。画面の上のはしのまん中。画像のロープが上のはしから始まるので、上からつるして見える。
	const Vector3 LOGO_POSITION = Vector3(-560.0f, 540.0f, 0.0f);
	//ロゴの基準点を上のまん中にする（x=0.5がまん中、y=1が上のはし）。回すと、ここを中心に揺れる。
	const Vector2 LOGO_PIVOT = Vector2(0.5f, 1.0f);
	//項目の字の画像。EnMenu と同じ順に並べる。
	const char* MENU_TEXT_FILE_PATHS[] = {
		"Assets/sprite/menu_start.DDS",
		"Assets/sprite/menu_howto.DDS",
		"Assets/sprite/menu_setting.DDS",
	};
	//ロゴが上に引っ込んだ時の上の端のｙ。ロゴの高さ分上にして、画面の外に出す。
	const float LOGO_HIDE_Y = LOGO_POSITION.y + LOGO_HEIGHT * LOGO_SCALE;
	//選んでない項目の字にかける色。少し暗くして、選んでいる項目を目立たせる。
	const Vector4 MENU_NOT_SERECT_COLOR = Vector4(0.55f, 0.55f, 0.55f, 1.0f);

	static_assert(sizeof(MENU_TEXT_FILE_PATHS) / sizeof(MENU_TEXT_FILE_PATHS[0]) == static_cast<int>(Title::EnMenu::Num), "MENU_TEXT_FILE_PATHS の数が EnMenu と合っていない");
	static_assert(sizeof(MENU_TEXT_OFFSET_Y) / sizeof(MENU_TEXT_OFFSET_Y[0]) == static_cast<int>(Title::EnMenu::Num), "MENU_TEXT_OFFSET_Y の数が EnMenu と合っていない");
}
bool Title::Start()
{
	g_renderingEngine->DisableRaytracing();
	m_stage = NewGO<Stage>(0, "titlestage");
	m_nestRender.Init("Assets/modelData/nestTree.tkm", nullptr, 0, enModelUpAxisY);
	m_nestRender.SetPosition(NEST_POSITION);
	m_nestRender.Update();

	g_camera3D->SetNear(CAMERA_NEAR);
	g_camera3D->SetFar(CAMERA_FAR);
	g_camera3D->SetPosition(CAMERA_POSITION);
	g_camera3D->SetTarget(CAMERA_TARGET);
	g_camera3D->Update();
	//画面の中をうろちょろする動物を、種類ごとに1匹ずつ出す。
	for (int i = 0; i < static_cast<int>(TitleAnimal::EnAnimalType::Num); i++)
	{
		m_animals[i] = NewGO<TitleAnimal>(0, "titleAnimal");
		m_animals[i]->SetType(static_cast<TitleAnimal::EnAnimalType>(i));
	}
	//上からつるしたロゴ。
	m_logoRender.Init("Assets/sprite/title_logo.DDS", LOGO_WIDTH, LOGO_HEIGHT);
	m_logoHeight = LOGO_POSITION.y;
	m_logoRender.SetPivot(LOGO_PIVOT);
	m_logoRender.SetPosition(LOGO_POSITION);
	m_logoRender.SetScale(Vector3(LOGO_SCALE, LOGO_SCALE, 1.0f));
	m_logoRender.Update();
	//メニューの看板。最初は画面の上の外にかくしておき、ボタンを押したら下ろす。
	m_menuBoardY = MENU_BOARD_HIDE_Y;
	m_menuBoardRender.Init("Assets/sprite/title_menu_board.DDS", MENU_BOARD_WIDTH, MENU_BOARD_HEIGHT);
	m_menuBoardRender.SetPivot(LOGO_PIVOT);
	m_menuBoardRender.SetPosition(Vector3(MENU_BOARD_X, m_menuBoardY, 0.0f));
	m_menuBoardRender.Update();
	//項目の字。看板の上のはしから下へずらして置く。
	for (int i = 0; i < static_cast<int>(EnMenu::Num); i++)
	{
		m_menuRender[i].Init(MENU_TEXT_FILE_PATHS[i], MENU_TEXT_WIDTH, MENU_TEXT_HEIGHT);
		m_menuRender[i].SetPosition(Vector3(MENU_BOARD_X + MENU_TEXT_OFFSET_X, m_menuBoardY - MENU_TEXT_OFFSET_Y[i], 0.0f));
		m_menuRender[i].Update();
	}
	//どんぐりの印。最初はスタートの横に置く。
	m_acornRender.Init("Assets/sprite/menu_cursor.DDS", MENU_CURSOR_SIZE, MENU_CURSOR_SIZE);
	SetMenuPosition();
	//あそびかたの看板。最初は画面の上の外にかくしておく。
	m_howToBoardRender.Init("Assets/sprite/title_howto_board.DDS", HOWTO_BOARD_WIDTH, HOWTO_BOARD_HEIGHT);
	m_howToBoardRender.SetPivot(LOGO_PIVOT);
	UpdateHowToBoard();
	//音を読み込んで、タイトルの曲と森の鳥の声を流す。
	RegisterSounds();
	PlayBGM(EnSoundType::BgmTitle);
	AddBGM(EnSoundType::BgmForest);
	return true;
}
Title::Title()
{
	
}
Title::~Title()
{
	DeleteGO(m_stage);
	for (int i = 0; i < static_cast<int>(TitleAnimal::EnAnimalType::Num); i++)
	{
		DeleteGO(m_animals[i]);
	}

}
void Title::Render(RenderContext& rc)
{
	m_nestRender.Draw(rc);
	//あとから描いたものが上に重なるので、ロゴは最後に描いて一番手前に出す。
	m_logoRender.Draw(rc);
	//看板 → 字 → 印 の順に描いて、字と印が看板の上に重なるようにする。
	m_menuBoardRender.Draw(rc);
	for (int i = 0; i < static_cast<int>(EnMenu::Num); i++)
	{
		m_menuRender[i].Draw(rc);
	}
	m_acornRender.Draw(rc);
	m_howToBoardRender.Draw(rc);
}
void Title::Update()
{
	//看板をゆらゆら揺らす。sinは-1～1を行ったり来たりするので、左右に繰り返し揺れる。
	m_swingTimer += g_gameTime->GetFrameDeltaTime();
	float angle = SWING_MAX_ANGLE * sinf(m_swingTimer * SWING_SPEED);
	Quaternion rotation;
	rotation.SetRotationDegZ(angle);
	m_logoRender.SetRotation(rotation);

	switch (m_state)
	{
	case EnState::Logo:
	{	//ボタンを押したら。ロゴを引っ込める。
		if (g_pad[0]->IsTrigger(enButtonB))
		{
			PlaySE(EnSoundType::Decide);
			m_state = EnState::LogoUp;
			m_moveTimer = 0.0f;
		}
		break;
	}
	case EnState::LogoUp:
	{
		m_moveTimer += g_gameTime->GetFrameDeltaTime();
		float rate = m_moveTimer / LOGO_UP_TIME;
		if (rate > 1.0f)
		{
			rate = 1.0f;
		}
		//始まりのyからおわりのyまで、割合分進める。
		m_logoHeight = LOGO_POSITION.y + (LOGO_HIDE_Y - LOGO_POSITION.y) * rate;
		if (rate >= 1.0f)
		{
			//引っ込み切ったらメニューの看板を下ろす。
			m_state = EnState::MenuDown;
			m_moveTimer = 0.0f;
		}
		break;
	}
	case EnState::MenuDown:
	{
		m_moveTimer += g_gameTime->GetFrameDeltaTime();
		float rate = m_moveTimer / MENU_DOWN_TIME;
		if (rate > 1.0f)
		{
			rate = 1.0f;
		}
		m_menuBoardY = MENU_BOARD_HIDE_Y + (MENU_BOARD_SHOW_Y - MENU_BOARD_HIDE_Y) * rate;
		SetMenuPosition();
		if (rate >= 1.0f)
		{
			m_state = EnState::Menu;
		}
		break;
	}
	case EnState::Menu:
	{
		//上下で選ぶ項目を変える。端まで行ったら、反対の橋に戻る。
		int select = static_cast<int>(m_selectMenu);
		const int menuNum = static_cast<int>(EnMenu::Num);
		if (g_pad[0]->IsTrigger(enButtonUp))
		{
			select = (select - 1 + menuNum) % menuNum;
		}
		if (g_pad[0]->IsTrigger(enButtonDown))
		{
			select = (select + 1) % menuNum;
		}
		//選ぶ項目が変わったときだけ、音を鳴らす。
		if (select != static_cast<int>(m_selectMenu))
		{
			PlaySE(EnSoundType::Cursor);
		}
		m_selectMenu = static_cast<EnMenu>(select);
		SetMenuPosition();
		//決定。
		if (g_pad[0]->IsTrigger(enButtonB))
		{
			switch (m_selectMenu)
			{
			case EnMenu::Start:
				PlaySE(EnSoundType::Decide);
				//すぐには切り替えず、落ち葉で画面をかくし始める。
				FindGO<Fade>("fade")->StartFadeOut();
				m_state = EnState::FadeOut;
				break;
			case EnMenu::HowTo:
				PlaySE(EnSoundType::Decide);
				m_state = EnState::HowTo;
				break;
			case EnMenu::Menu:
				PlaySE(EnSoundType::Decide);
				m_settingBoard = NewGO<SettingBoard>(0, "settingBoard");
				m_state = EnState::Setting;
				break;
			}
		}
		break;
	}
	case EnState::HowTo:
	{
		//もう一度ボタンを押したら、メニューにもどる。
		if (g_pad[0]->IsTrigger(enButtonB))
		{
			PlaySE(EnSoundType::Decide);
			m_state = EnState::Menu;
		}
		break;
	}
	case EnState::Setting:
	{
		//看板が上がりきったら、消してメニューにもどる。
		if (m_settingBoard->IsFinished())
		{
			DeleteGO(m_settingBoard);
			m_settingBoard = nullptr;
			m_state = EnState::Menu;
		}
		break;
	}
	case EnState::FadeOut:
	{
		//画面が全部かくれたら、ゲームへ切り替える。
		if (FindGO<Fade>("fade")->IsCovered())
		{
			StartGame();
		}
		break;
	}
	}
	UpdateHowToBoard();
	m_logoRender.SetPosition(Vector3(LOGO_POSITION.x, m_logoHeight, 0.0f));
	m_logoRender.Update();
}

void Title::StartGame()
{
	
		//ゲームは自分で森を作るので、タイトルの森を先に消して、2つ重ならないようにする。
		DeleteGO(m_stage);
		//デストラクタでもう一度消さないように、消したことを覚えておく。
		m_stage = nullptr;
		for (int i = 0; i < static_cast<int>(TitleAnimal::EnAnimalType::Num); i++)
		{
			DeleteGO(m_animals[i]);
			m_animals[i] = nullptr;
		}
		NewGO<Game>(0, "game");
		//ゲームの画面ができたので、また見せる。
		FindGO<Fade>("fade")->StartFadeIn();
		DeleteGO(this);
	
}
void Title::UpdateHowToBoard()
{
	//見ている間は割合を1へ、それ以外では0へ近づける。途中でボタンを押しても、今の位置からなめらかに動く。
	float move = g_gameTime->GetFrameDeltaTime() / HOWTO_MOVE_TIME;
	if (m_state == EnState::HowTo)
	{
		m_howToRate += move;
	}
	else
	{
		m_howToRate -= move;
	}
	if (m_howToRate > 1.0f)
	{
		m_howToRate = 1.0f;
	}
	if (m_howToRate < 0.0f)
	{
		m_howToRate = 0.0f;
	}
	//かくれている y から、見せる y まで、割合の分だけ進める。
	float y = HOWTO_BOARD_HIDE_Y + (HOWTO_BOARD_SHOW_Y - HOWTO_BOARD_HIDE_Y) * m_howToRate;
	m_howToBoardRender.SetPosition(Vector3(HOWTO_BOARD_X, y, 0.0f));
	m_howToBoardRender.Update();
}
void Title::SetMenuPosition()
{
	m_menuBoardRender.SetPosition(Vector3(MENU_BOARD_X, m_menuBoardY, 0.0f));
	m_menuBoardRender.Update();
	//字は看板の上の橋から滑らして置く。選んでない項目は暗くする。
	for (int i = 0;i < static_cast<int>(EnMenu::Num);i++)
	{
		m_menuRender[i].SetPosition(Vector3(MENU_BOARD_X + MENU_TEXT_OFFSET_X, m_menuBoardY - MENU_TEXT_OFFSET_Y[i], 0.0f));
		if (i == static_cast<int>(m_selectMenu))
		{
			m_menuRender[i].SetMulColor(g_vec4White);
		}
		else
		{
			m_menuRender[i].SetMulColor(MENU_NOT_SERECT_COLOR);
		}
		m_menuRender[i].Update();
	}
	//印は、選んでいる項目と同じ高さに置く。
	m_acornRender.SetPosition(Vector3(MENU_BOARD_X + MENU_CURSOR_OFFSET_X, m_menuBoardY - MENU_TEXT_OFFSET_Y[static_cast<int>(m_selectMenu)], 0.0f));
	m_acornRender.Update();
}
