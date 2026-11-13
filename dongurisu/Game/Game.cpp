#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "GameCamera.h"
#include "Nest.h"
#include"WaveManager.h"
#include "GameUI.h"
#include "Stage.h"

bool Game::Start()
{
	//レイトレーシング(映り込みの計算)は重いのでオフにする。
	g_renderingEngine->DisableRaytracing();
	//森のステージ（地面・木・岩・見えない壁・空）を作る。リスが落ちないように、リスより先に作る。
	NewGO<Stage>(0, "stage");
	//プレイヤーのオブジェクトを作る。
	player = NewGO<Player>(0, "player");
	//敵の出現を管理するオブジェクトを作る。
	NewGO<WaveManager>(0, "waveManager");
	//照準などのUIを作る。
	NewGO<GameUI>(0, "gameUI");
	
	//ゲームカメラのオブジェクトを作る。
	gameCamera = NewGO<GameCamera>(0, "gamecamera");


	m_modelRender.Init("Assets/modelData/Squirrel.tkm");

	//巣の木を作る。幹が太いので、リスと重ならないように離して置く。
	Nest* nest = NewGO<Nest>(0, "nest");
	nest->SetPosition(Vector3(0.0f, 0.0f, 400.0f));

	return true;
}

void Game::Update()
{
}

void Game::Render(RenderContext& rc)
{
}
