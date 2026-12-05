#pragma once
#include "TitleAnimal.h"
class Stage;
class Title : public IGameObject
{

public:
	enum class EnState:int
	{
		Logo,		//ロゴ
		LogoUp,		//ロゴ上昇
		MenuDown,	//メニューが下りる
		Menu,		//メニュー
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
	void Render(RenderContext& rc);
private:
	EnState m_state = EnState::Logo;
	EnMenu m_selectMenu = EnMenu::Start;	//今選んでいる項
	float m_moveTimer = 0.0f;
	Stage* m_stage = nullptr;
	ModelRender m_nestRender;
	TitleAnimal* m_animals[static_cast<int>(TitleAnimal::EnAnimalType::Num)] = {};	//画面の中をうろちょろする動物。ゲームを始めるときに消すために覚えておく。
	SpriteRender m_logoRender;		//上からつるしたロゴの看板。
	SpriteRender m_menuRender[static_cast<int>(EnMenu::Num)];
	SpriteRender m_acornRender;
	SpriteRender m_menuBoardRender;		//メニューを書いた縦長の看板。
	float m_menuBoardY = 0.0f;			//看板の上のはしの、今の y。上がる・下りる動きで変わる。
	float m_logoHeight = 0.0f;
	float m_swingTimer = 0.0f;		//看板を揺らすための時間（秒）。

};
