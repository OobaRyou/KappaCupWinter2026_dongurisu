#include "stdafx.h"
#include "GameUI.h"
#include"player.h"
#include "Nest.h"
namespace
{
	const float CROSSHAIR_SIZE = 128.0f;	//照準の画像の大きさ（縦横）。
	//弾薬数のUI。画面の左下に出す（画面は1920×1080で、まん中が(0,0)、上が＋）。
	const float BELT_WIDTH = 400.0f;			//帯の画像の幅。
	const float BELT_HEIGHT = 100.0f;			//帯の画像の高さ。
	const Vector3 BELT_POSITION = Vector3(-650.0f, -455.0f, 0.0f);	//帯の中心の位置。
	const float AMMO_ICON_SIZE = 120.0f;		//アイコンの大きさ（縦横）。
	const Vector3 AMMO_ICON_POSITION = Vector3(-860.0f, -450.0f, 0.0f);	//アイコンの中心の位置（帯の左端に重ねる）。
	const Vector3 AMMO_TEXT_POSITION = Vector3(-780.0f, -420.0f, 0.0f);	//文字の左上の位置（アイコンの右）。
	const float AMMO_TEXT_SCALE = 1.5f;			//文字の大きさ。
	const float AMMO_TEXT_SHADOW_OFFSET = 2.0f;	//文字の影をずらす量（ピクセル）。

	//リスのHPゲージ。弾薬数の上に出す。
	const float PLAYER_GAUGE_WIDTH = 400.0f;	//ゲージの幅（画像は512×64なので、縦横の比を8:1にそろえる）。
	const float PLAYER_GAUGE_HEIGHT = 50.0f;	//ゲージの高さ。
	const Vector3 PLAYER_GAUGE_POSITION = Vector3(-630.0f, -350.0f, 0.0f);	//ゲージの中心の位置。
	const float PLAYER_ICON_SIZE = 100.0f;		//アイコンの大きさ（縦横）。
	const Vector3 PLAYER_ICON_POSITION = Vector3(-860.0f, -350.0f, 0.0f);	//アイコンの中心の位置（ゲージの左はしに重ねる）。

	//巣のHPゲージ。画面の上のまん中に、リスのものより大きく出す。
	const float NEST_GAUGE_WIDTH = 600.0f;		//ゲージの幅。
	const float NEST_GAUGE_HEIGHT = 75.0f;		//ゲージの高さ。
	const Vector3 NEST_GAUGE_POSITION = Vector3(0.0f, 460.0f, 0.0f);	//ゲージの中心の位置。
	const float NEST_ICON_SIZE = 120.0f;		//アイコンの大きさ（縦横）。
	const Vector3 NEST_ICON_POSITION = Vector3(-310.0f, 460.0f, 0.0f);	//アイコンの中心の位置（ゲージの左はしに重ねる）。

	/** 中身の画像の基準点を左はしにするピボット（x=0が左はし、y=0.5が上下のまん中）。 */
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
	/** 本当の割合（0〜1）を、ゲージに見せる割合（0〜1）に直す。残りわずかの所を長く見せる。 */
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
	//照準の画像を読む。位置は(0,0)のまま＝画面のまん中。
	m_crosshairRender.Init("Assets/sprite/crosshair.DDS", CROSSHAIR_SIZE, CROSSHAIR_SIZE);
	m_crosshairRender.Update();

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
	m_fontRender.SetShadowParam(true, AMMO_TEXT_SHADOW_OFFSET, Vector4(0.0f, 0.0f, 0.0f, 1.0f));	//黒い影で、明るい背景でも読めるようにする。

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
	
	return true;
}
void GameUI::Render(RenderContext& rc)
{
	m_crosshairRender.Draw(rc);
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
		if (ammo <= 10)
		{
			m_fontRender.SetColor(1.0f, 0.2f, 0.2f, 1.0f);
		}
		if (ammo >= 11)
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

