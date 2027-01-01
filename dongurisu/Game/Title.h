#pragma once
#include "TitleAnimal.h"
class Stage;
class SettingBoard;
class Title : public IGameObject
{
public:
	enum class EnState:int
	{
		Logo,		//ロゴ
		LogoUp,		//ロゴ上昇
		MenuDown,	//メニューが下りる
		Menu,		//メニュー
		HowTo,		//あそびかたを見ている。
		Setting,	//設定を変えている。
		FadeOut,	//ゲームへ切り替える前に、画面をかくしている。
	};
	enum class EnMenu :int
	{
		Start,
		HowTo,
		Menu,
		Num,
	};

	Title();
	~Title();
	void Update();
	bool Start();
	void StartGame();
	void SetMenuPosition();
	/** あそびかたの看板を動かす。見ている間は下ろし、それ以外では上へもどす。 */
	void UpdateHowToBoard();
	void Render(RenderContext& rc);
private:
	ModelRender m_nestRender;
	SpriteRender m_logoRender;	//上からつるしたロゴの看板。
	SpriteRender m_menuRender[static_cast<int>(EnMenu::Num)];
	SpriteRender m_acornRender;
	SpriteRender m_menuBoardRender;		//メニューを書いた縦長の看板。
	SpriteRender m_howToBoardRender;	//あそびかたを書いた看板。字も画像に入っている。

	EnState m_state = EnState::Logo;
	EnMenu m_selectMenu = EnMenu::Start;	//今選んでいる項
	float m_moveTimer = 0.0f;
	Stage* m_stage = nullptr;
	TitleAnimal* m_animals[static_cast<int>(TitleAnimal::EnAnimalType::Num)] = {};	//画面の中をうろちょろする動物。ゲームを始めるときに消すために覚えておく。
	float m_menuBoardY = 0.0f;														//看板の上のはしの、今の y。上がる・下りる動きで変わる。
	float m_logoHeight = 0.0f;
	float m_howToRate = 0.0f;				//あそびかたの看板が下りている割合。0で画面の外、1で下りきっている。
	SettingBoard* m_settingBoard = nullptr;	//設定の看板。開いている間だけある。
	float m_swingTimer = 0.0f;				//看板を揺らすための時間（秒）。
};
