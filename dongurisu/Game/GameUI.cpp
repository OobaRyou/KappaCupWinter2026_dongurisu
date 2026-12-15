#include "stdafx.h"
#include "GameUI.h"
#include"player.h"
#include "Nest.h"
#include "Crow.h"
#include"Bear.h"
namespace
{
	
	
	const float CROSSHAIR_SIZE = 128.0f;	//照準の画像の大きさ（縦横）。
	//弾の種類ごとの照準の画像。
	const char* CROSSHAIR_FILE_PATHS[]=
	{
		"Assets/sprite/crosshair_acorn.DDS",		//どんぐり。
		"Assets/sprite/crosshair.DDS",				//ショットガン。
		"Assets/sprite/crosshair_pinecone.DDS",		//松ぼっくり。
	};
	static_assert(sizeof(CROSSHAIR_FILE_PATHS) / sizeof(CROSSHAIR_FILE_PATHS[0]) == static_cast<int>(Bullet::EnBulletType::Num), "照準の画像の表と EnBulletType の数が合っていない。");
	//画面は1920×1080で、まん中が(0,0)、上が＋。
	//左下にリスと巣のHP、右下に弾、上のまん中にカラスのHPを出す。左上の残りの敵の数は WaveManager が出す。

	//弾薬数のUI。画面の右下に出す。
	const float BELT_WIDTH = 400.0f;			//帯の画像の幅。
	const float BELT_HEIGHT = 100.0f;			//帯の画像の高さ。
	const Vector3 BELT_POSITION = Vector3(700.0f, -455.0f, 0.0f);	//帯の中心の位置。
	const float AMMO_ICON_SIZE = 120.0f;		//アイコンの大きさ（縦横）。
	const Vector3 AMMO_ICON_POSITION = Vector3(490.0f, -450.0f, 0.0f);	//アイコンの中心の位置（帯の左端に重ねる）。
	const Vector3 AMMO_TEXT_POSITION = Vector3(570.0f, -420.0f, 0.0f);	//文字の左上の位置（アイコンの右）。
	const float AMMO_TEXT_SCALE = 1.5f;			//文字の大きさ。
	const float AMMO_TEXT_SHADOW_OFFSET = 2.0f;	//文字の影をずらす量（ピクセル）。
	const int AMMO_DANGER_NUM = 10;				//弾薬がこれ以下なら、文字を赤くする。

	//リスのHPゲージ。左下の、巣のHPゲージの上に出す。
	const float PLAYER_GAUGE_WIDTH = 400.0f;	//ゲージの幅（画像は512×64なので、縦横の比を8:1にそろえる）。
	const float PLAYER_GAUGE_HEIGHT = 50.0f;	//ゲージの高さ。
	const Vector3 PLAYER_GAUGE_POSITION = Vector3(-630.0f, -370.0f, 0.0f);	//ゲージの中心の位置。
	const float PLAYER_ICON_SIZE = 100.0f;		//アイコンの大きさ（縦横）。
	const Vector3 PLAYER_ICON_POSITION = Vector3(-860.0f, -370.0f, 0.0f);	//アイコンの中心の位置（ゲージの左はしに重ねる）。

	//巣のHPゲージ。左下に、リスのものと同じ大きさで出す。
	const float NEST_GAUGE_WIDTH = 400.0f;		//ゲージの幅。
	const float NEST_GAUGE_HEIGHT = 50.0f;		//ゲージの高さ。
	const Vector3 NEST_GAUGE_POSITION = Vector3(-630.0f, -470.0f, 0.0f);	//ゲージの中心の位置。
	const float NEST_ICON_SIZE = 100.0f;		//アイコンの大きさ（縦横）。
	const Vector3 NEST_ICON_POSITION = Vector3(-860.0f, -470.0f, 0.0f);	//アイコンの中心の位置（ゲージの左はしに重ねる）。

	//ボス（クマ・カラス）のHPゲージ。ボスが出ている間だけ、画面の上のまん中に出す。
	const float BOSS_GAUGE_WIDTH = 640.0f;		//ゲージの幅。枠のとげまで入れた大きさ。
	const float BOSS_GAUGE_HEIGHT = 92.0f;		//ゲージの高さ。枠のとげまで入れた大きさ。
	const Vector3 BOSS_GAUGE_POSITION = Vector3(0.0f, 435.0f, 0.0f);	//ゲージの中心の位置。
	const float BOSS_ICON_SIZE = 110.0f;		//アイコンの大きさ（縦横）。
	const Vector3 BOSS_ICON_POSITION = Vector3(-300.0f, 435.0f, 0.0f);	//アイコンの中心の位置（ゲージの左はしに重ねる）。
	//ボスの名前の文字の左上の位置。アイコンの右で、ゲージの上に出す。
	const Vector3 BOSS_NAME_POSITION = Vector3(-230.0f, 520.0f, 0.0f);
	const float BOSS_NAME_SCALE = 1.0f;			//ボスの名前の文字の大きさ。

	//文字の影の色（黒）。明るい背景でも読めるようにする。 
	const Vector4 TEXT_SHADOW_COLOR = Vector4(0.0f, 0.0f, 0.0f, 1.0f);

	//中身の画像の基準点を左はしにするピボット（x=0が左はし、y=0.5が上下のまん中）。 
	const Vector2 GAUGE_FILL_PIVOT = Vector2(0.0f, 0.5f);
	//HPゲージの「残りわずか」を長く見せるための折れ曲がりの点。
	const float GAUGE_BEND_REAL = 0.2f;		//本当の割合がここまでを「残りわずか」とする。
	const float GAUGE_BEND_SHOW = 0.35f;	//そのとき、ゲージはここまで見せる。

	//ゲージの色（赤, 緑, 青, 不透明度）。
	const Vector4 GAUGE_COLOR_SAFE = Vector4(0.4f, 0.9f, 0.3f, 1.0f);		//たくさん残っている（緑）。
	const Vector4 GAUGE_COLOR_CAUTION = Vector4(1.0f, 0.85f, 0.2f, 1.0f);	//減ってきた（黄）。
	const Vector4 GAUGE_COLOR_DANGER = Vector4(1.0f, 0.25f, 0.2f, 1.0f);	//残りわずか（赤）。
	const float GAUGE_CAUTION_LINE = 0.5f;	//見せる割合がこれ以下なら黄。
	const float GAUGE_DANGER_LINE = 0.35f;	//見せる割合がこれ以下なら赤。

	//ボスの登場中に出す集中線。
	const float FOCUS_LINE_SIZE = 2300.0f;		//画像の大きさ（縦横）。回しても画面の角が欠けないように、画面の対角線（約2203）より大きくする。
	const float FOCUS_LINE_INTERVAL = 0.06f;	//向きを変える間隔（秒）。短いほど速くちらつく。
	// 本当の割合（0〜1）を、ゲージに見せる割合（0〜1）に直す。残りわずかの所を長く見せる。 
	float ToDisplayRatio(float realRatio)
	{
		if (realRatio < GAUGE_BEND_REAL)
		{
			//下の区間。急な坂で、少しでも長く見せる。
			return realRatio * (GAUGE_BEND_SHOW / GAUGE_BEND_REAL);
		}
		//上の区間。ゆるい坂で、折れ曲がりの点から満タンまでをつなぐ。
		float slope = (1.0f - GAUGE_BEND_SHOW) / (1.0f - GAUGE_BEND_REAL);
		return GAUGE_BEND_SHOW + (realRatio - GAUGE_BEND_REAL) * slope;
	}
}
bool GameUI::Start()
{
	for (int i = 0;i < static_cast<int>(Bullet::EnBulletType::Num);i++)
	{
		//弾の種類ごとの照準の画像を、全部読んでおく。
		m_crosshairRenders[i].Init(CROSSHAIR_FILE_PATHS[i], CROSSHAIR_SIZE, CROSSHAIR_SIZE);
		m_crosshairRenders[i].Update();
	}

	//弾薬数を聞くために、プレイヤーを探しておく。
	m_player = FindGO<Player>("player");

	//弾薬数の帯。
	m_beltRender.Init("Assets/sprite/ammo_plate.DDS", BELT_WIDTH, BELT_HEIGHT);
	m_beltRender.SetPosition(BELT_POSITION);
	m_beltRender.Update();

	//弾薬のアイコン。
	m_ammoRender.Init("Assets/sprite/ammo_icon.DDS", AMMO_ICON_SIZE, AMMO_ICON_SIZE);
	m_ammoRender.SetPosition(AMMO_ICON_POSITION);
	m_ammoRender.Update();

	//弾薬数の文字。中身（「30 / 30」）は Update で毎フレーム入れる。
	m_fontRender.SetPosition(AMMO_TEXT_POSITION);
	m_fontRender.SetScale(AMMO_TEXT_SCALE);
	m_fontRender.SetShadowParam(true, AMMO_TEXT_SHADOW_OFFSET, TEXT_SHADOW_COLOR);

	//リスのHPゲージの枠。
	m_playerHpFrameRender.Init("Assets/sprite/hp_frame.DDS", PLAYER_GAUGE_WIDTH, PLAYER_GAUGE_HEIGHT);
	m_playerHpFrameRender.SetPosition(PLAYER_GAUGE_POSITION);
	m_playerHpFrameRender.Update();

	//リスのHPゲージの中身。左はしを基準にして、ゲージの左はしに置く。
	Vector3 playerFillPosition = PLAYER_GAUGE_POSITION;
	playerFillPosition.x -= PLAYER_GAUGE_WIDTH * 0.5f;
	m_playerHpFillRender.Init("Assets/sprite/hp_fill.DDS", PLAYER_GAUGE_WIDTH, PLAYER_GAUGE_HEIGHT);
	m_playerHpFillRender.SetPivot(GAUGE_FILL_PIVOT);
	m_playerHpFillRender.SetPosition(playerFillPosition);
	m_playerHpFillRender.Update();

	//リスのHPゲージのアイコン。
	m_playerHpIconRender.Init("Assets/sprite/hp_icon_squirrel.DDS", PLAYER_ICON_SIZE, PLAYER_ICON_SIZE);
	m_playerHpIconRender.SetPosition(PLAYER_ICON_POSITION);
	m_playerHpIconRender.Update();

	//巣のHPを聞くために、巣を探しておく。
	m_nest = FindGO<Nest>("nest");

	//巣のHPゲージの枠。
	m_nestHpFrameRender.Init("Assets/sprite/hp_frame.DDS", NEST_GAUGE_WIDTH, NEST_GAUGE_HEIGHT);
	m_nestHpFrameRender.SetPosition(NEST_GAUGE_POSITION);
	m_nestHpFrameRender.Update();

	//巣のHPゲージの中身。リスのものと同じく、左はしを基準にする。
	Vector3 nestFillPosition = NEST_GAUGE_POSITION;
	nestFillPosition.x -= NEST_GAUGE_WIDTH * 0.5f;
	m_nestHpFillRender.Init("Assets/sprite/hp_fill.DDS", NEST_GAUGE_WIDTH, NEST_GAUGE_HEIGHT);
	m_nestHpFillRender.SetPivot(GAUGE_FILL_PIVOT);
	m_nestHpFillRender.SetPosition(nestFillPosition);
	m_nestHpFillRender.Update();

	//巣のHPゲージのアイコン。
	m_nestHpIconRender.Init("Assets/sprite/hp_icon_nest.DDS", NEST_ICON_SIZE, NEST_ICON_SIZE);
	m_nestHpIconRender.SetPosition(NEST_ICON_POSITION);
	m_nestHpIconRender.Update();

	//ボスのHPゲージの枠と中身。中身は、ほかのゲージと同じく左はしを基準にする。
	m_bossHpFrameRender.Init("Assets/sprite/boss_hp_frame.DDS", BOSS_GAUGE_WIDTH, BOSS_GAUGE_HEIGHT);
	m_bossHpFrameRender.SetPosition(BOSS_GAUGE_POSITION);
	m_bossHpFrameRender.Update();
	Vector3 bossFillPosition = BOSS_GAUGE_POSITION;
	bossFillPosition.x -= BOSS_GAUGE_WIDTH * 0.5f;
	m_bossHpFillRender.Init("Assets/sprite/boss_hp_fill.DDS", BOSS_GAUGE_WIDTH, BOSS_GAUGE_HEIGHT);
	m_bossHpFillRender.SetPivot(GAUGE_FILL_PIVOT);
	m_bossHpFillRender.SetPosition(bossFillPosition);
	m_bossHpFillRender.Update();

	//ボスのアイコン。クマとカラスの両方を読んでおき、出ているボスの方だけを描く。
	m_bearIconRender.Init("Assets/sprite/boss_icon_bear.DDS", BOSS_ICON_SIZE, BOSS_ICON_SIZE);
	m_bearIconRender.SetPosition(BOSS_ICON_POSITION);
	m_bearIconRender.Update();
	m_crowIconRender.Init("Assets/sprite/boss_icon_crow.DDS", BOSS_ICON_SIZE, BOSS_ICON_SIZE);
	m_crowIconRender.SetPosition(BOSS_ICON_POSITION);
	m_crowIconRender.Update();

	//ボスの名前の文字。中身は ShowBossGauge で入れる。
	m_bossNameRender.SetPosition(BOSS_NAME_POSITION);
	m_bossNameRender.SetScale(BOSS_NAME_SCALE);
	m_bossNameRender.SetShadowParam(true, AMMO_TEXT_SHADOW_OFFSET, TEXT_SHADOW_COLOR);

	//集中線。画面のまん中に置く。
	m_focusLineRender.Init("Assets/sprite/focus_lines.DDS", FOCUS_LINE_SIZE, FOCUS_LINE_SIZE);
	m_focusLineRender.Update();

	return true;
}
void GameUI::Render(RenderContext& rc)
{
	//勝ったあとのダンス中は、リスだけを見せたいので何も描かない。
	if (m_player != nullptr && m_player->IsDancing())
	{
		return;
	}
	//ボスの登場中は、ボスだけを見せたいので、集中線だけを描く。
	if (IsBossAppearing())
	{
		m_focusLineRender.Draw(rc);
		return;
	}
	//今の弾の種類の照準だけを描く。リスがいないときは、ショットガンの照準にする。
	int crosshairNo = static_cast<int>(Bullet::EnBulletType::Shotgun);
	if (m_player != nullptr)
	{
		crosshairNo = static_cast<int>(m_player->GetBulletType());
	}
	m_crosshairRenders[crosshairNo].Draw(rc);
	m_beltRender.Draw(rc);
	m_ammoRender.Draw(rc);
	m_fontRender.Draw(rc);
	//HPゲージ。枠→中身→アイコンの順に描いて、アイコンが一番上に重なるようにする。
	m_playerHpFrameRender.Draw(rc);
	m_playerHpFillRender.Draw(rc);
	m_playerHpIconRender.Draw(rc);
	m_nestHpFrameRender.Draw(rc);
	m_nestHpFillRender.Draw(rc);
	m_nestHpIconRender.Draw(rc);
	//ボスのHPゲージは、ボスがいる間だけ出す。
	if (m_isBossVisible)
	{
		m_bossHpFrameRender.Draw(rc);
		m_bossHpFillRender.Draw(rc);
		m_bossIconRender->Draw(rc);
		m_bossNameRender.Draw(rc);
	}
}
void GameUI::Update()
{
	if (m_player != nullptr)
	{
		int ammo = m_player->GetAmmo();
		int maxAmmo = m_player->GetMaxAmmo();
		wchar_t text[32];
		swprintf_s(text, L"%d/%d", ammo, maxAmmo);
		m_fontRender.SetText(text);
		if (ammo <= AMMO_DANGER_NUM)
		{
			m_fontRender.SetColor(1.0f, 0.2f, 0.2f, 1.0f);
		}
		else
		{
			m_fontRender.SetColor(1.0f, 1.0f, 1.0f, 1.0f);
		}

		//リスのHPゲージ。
		UpdateHpGauge(m_playerHpFillRender, m_player->GetHp(), m_player->GetMaxHp());
	}
	if (m_nest != nullptr)
	{
		//巣のHPゲージ。
		UpdateHpGauge(m_nestHpFillRender, m_nest->GetHp(), m_nest->GetMaxHp());
	}
	UpdateBossGauge();
	if (IsBossAppearing())
	{
		UpdateFocusLine();
	}
}
bool GameUI::IsBossAppearing() const
{
	//ボスの登場中だけ、Game がリスの操作を止めている。
	return m_player != nullptr && m_player->m_isStop;
}
void GameUI::UpdateFocusLine()
{
	m_focusLineTimer -= g_gameTime->GetFrameDeltaTime();
	//まだ変える時間でなければ、同じ向きのままにする。
	if (m_focusLineTimer > 0.0f)
	{
		return;
	}
	m_focusLineTimer = FOCUS_LINE_INTERVAL;
	//でたらめな角度に回す。画像は1枚でも、線が毎回ちがう場所に出て見える。
	Quaternion rotation;
	rotation.SetRotationDegZ(static_cast<float>(rand() % 360));
	m_focusLineRender.SetRotation(rotation);
	m_focusLineRender.Update();
}
void GameUI::UpdateBossGauge()
{
	//見つからなければ、出さないままにする。
	m_isBossVisible = false;
	//敵は全部 "enemy" という名前なので、dynamic_cast でクマかカラスかを見分ける。
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
		{
			//倒れた敵は飛ばして、次へ進む。
			if (enemy->IsDead())
			{
				return true;
			}
			Bear* bear = dynamic_cast<Bear*>(enemy);
			if (bear != nullptr)
			{
				ShowBossGauge(L"BEAR", bear->GetHp(), bear->GetMaxHp(), m_bearIconRender);
				//クマが一番大事なので、見つかったら探すのをやめる。
				return false;
			}
			Crow* crow = dynamic_cast<Crow*>(enemy);
			if (crow != nullptr)
			{
				ShowBossGauge(L"CROW", crow->GetHp(), crow->GetMaxHp(), m_crowIconRender);
			}
			return true;
		});
}
void GameUI::ShowBossGauge(const wchar_t* name, int hp, int maxHp, SpriteRender& iconRender)
{
	m_isBossVisible = true;
	m_bossIconRender = &iconRender;
	m_bossNameRender.SetText(name);
	UpdateHpGauge(m_bossHpFillRender, hp, maxHp);
}
void GameUI::UpdateHpGauge(SpriteRender& fillRender, int hp, int maxHp)
{
	//本当の割合。intどうしで割ると0か1になるので、floatに直してから割る。
	float realRatio = static_cast<float>(hp) / static_cast<float>(maxHp);
	//見せる割合。残りわずかの所を長く見せる。
	float displayRatio = ToDisplayRatio(realRatio);

	//横だけ縮める。左はしが基準なので、左に寄って縮む。
	fillRender.SetScale(Vector3(displayRatio, 1.0f, 1.0f));

	//減り具合で色を変える。elseまで書くので、どの場合も必ず色が入る。
	if (displayRatio > GAUGE_CAUTION_LINE)
	{
		fillRender.SetMulColor(GAUGE_COLOR_SAFE);
	}
	else if (displayRatio > GAUGE_DANGER_LINE)
	{
		fillRender.SetMulColor(GAUGE_COLOR_CAUTION);
	}
	else
	{
		fillRender.SetMulColor(GAUGE_COLOR_DANGER);
	}
	fillRender.Update();
}

