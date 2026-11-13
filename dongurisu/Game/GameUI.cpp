#include "stdafx.h"
#include "GameUI.h"
#include"player.h"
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

	return true;
}
void GameUI::Render(RenderContext& rc)
{
	m_crosshairRender.Draw(rc);
	m_beltRender.Draw(rc);
	m_ammoRender.Draw(rc);
	m_fontRender.Draw(rc);
}
void GameUI::Update()
{
	if (m_player == nullptr)
	{
		return;
	}
	int ammo=m_player->GetAmmo();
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
}
