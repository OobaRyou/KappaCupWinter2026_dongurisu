#pragma once

#include "Level3DRender/LevelRender.h"

class Player;
class BulletPool;
class GameCamera;
class Nest;
class WaveManager;
class Stage;
class GameUI;
class BulletSelectUI;
class BossWarning;
class Crow;
class Bear;
class Loading;
class Game : public IGameObject
{
public:
	Game() {}
	~Game();
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	/** 数える場所を作る。 */
	void AddDefeatCount();

	Player* player = nullptr;
	Nest* nest = nullptr;
	WaveManager* waveManager = nullptr;
	Crow*crow=nullptr;
private:
	/** 勝ち負けを調べる。決まってから少し待って、結果画面へ進む。 */
	void CheckGameEnd();
	/** クマといっしょに戦うヘビを出す。 */
	void SpawnBossSnakes();
	/** クマに勝ったときに、残っているヘビもいっしょに倒す。 */
	void DefeatRemainingEnemies();

	ModelRender m_modelRender;

	Vector3 m_pos;
	GameCamera* gameCamera = nullptr;
	Stage* m_stage = nullptr;					//ステージ。消すときのために覚えておく。
	BulletPool* m_bulletPool = nullptr;			//弾。
	GameUI* m_gameUI = nullptr;					//UI。消すときのために覚えておく。
	BulletSelectUI* m_bulletSelectUI = nullptr;	//弾を選ぶカード消すときのために覚えておく。
	BossWarning* m_bossWarning = nullptr;		//勝ったときに出すボスの警告。終わったかを見るために覚えておく。
	Bear* m_bear = nullptr;
	Loading* m_loading = nullptr;	//ロード画面。
	bool m_isEnd = false;			//勝ち負けが決まったか。
	bool m_isClear = false;			//勝ったか（全部のウェーブを守りきったか）。
	float m_endTimer = 0.0f;		//勝ち負けが決まってからの時間（秒）。
	float m_playTime = 0.0f;		//勝ち負けが決まるまでの時間。
	int m_defeatNum = 0;			//倒した敵の数。
};

