#include "stdafx.h"
#include "Game.h"
#include"BulletPool.h"
#include "Player.h"
#include "GameCamera.h"
#include "Nest.h"
#include"WaveManager.h"
#include "GameUI.h"
#include"BulletSelectUI.h"
#include "Stage.h"
#include"Result.h"
#include "BossWarning.h"
#include"Bear.h"
#include"Snake.h"
#include"Fade.h"
#include"EffectType.h"
#include "SoundType.h"
#include"Loading.h"
namespace
{
	const int LOADING_PRIORITY = 10;	//ロード画面の優先度。ほかのものより後に描いて、一番手前に出す。

	//勝ち負けが決まってから結果画面へ進むまでの時間（秒）。倒れるところや壊れた巣を見せるため。
	const float END_WAIT_TIME = 2.0f;
	//クマを倒してからリスがダンスを始めるまでの時間（秒）。クマの倒れるアニメ（5秒）を見せてから始める。
	const float DANCE_START_TIME = 5.0f;
	//ダンスを見せる時間（秒）。ダンスは1回3.8秒なので、2回分。
	const float DANCE_TIME = 7.6f;
	//クマを倒してから結果画面へ進むまでの時間（秒）。
	const float CLEAR_WAIT_TIME = DANCE_START_TIME + DANCE_TIME;

	//クマが出てくる場所。巣の反対側の、森の手前の端。
	const Vector3 BEAR_SPAWN_POSITION = Vector3(800.0f, 0.0f, -570.0f);
	//クマといっしょに出てくるヘビの場所。1か所に1匹ずつ出すので、行を足すとヘビが増える。
	const Vector3 BOSS_SNAKE_POSITIONS[] =
	{
		Vector3(-700.0f, 0.0f, -500.0f),	//左手前。
		Vector3(0.0f, 0.0f, -600.0f),		//手前。
		Vector3(400.0f, 0.0f, -900.0f),		//右手前。クマの出る場所とは重ならないようにする。
		Vector3(-800.0f, 0.0f, 700.0f),		//左奥。
		Vector3(800.0f, 0.0f, 700.0f),		//右奥。
	};
	//ゲーム中に後から出てくるものの名前。NewGOで付けた名前と同じにする。
	const char* SPAWNED_OBJECT_NAMES[] = { "enemy","acornItem", "damageNumber", "dropping"};
}
Game::~Game()
{
	//Startで作ったものを消す。消し忘れると、もう一度遊んだときに2つずつになる。
	DeleteGO(m_stage);
	DeleteGO(player);
	DeleteGO(m_bulletPool);
	DeleteGO(waveManager);
	DeleteGO(m_gameUI);
	DeleteGO(m_bulletSelectUI);
	DeleteGO(gameCamera);
	DeleteGO(nest);
	DeleteGO(m_bossWarning);	//負けたときは作っていないのでnullptrのまま。DeleteGOはnullptrでも大丈夫。
	//ゲーム中に出てきたもの（ヘビ・弾・どんぐり・ダメージの数字）を、名前で探して全部消す。
	for (const char* name : SPAWNED_OBJECT_NAMES)
	{
		QueryGOs<IGameObject>(name, [](IGameObject* go)
			{
				DeleteGO(go);
				//全部消したいので、いつも次へ進む。
				return true;
			});
	}
}
bool Game::Start()
{
	//最初にロード画面だけを出す。
	if (m_loading == nullptr)
	{
		//レイトレーシング(映り込みの計算)は重いのでオフにする。
		g_renderingEngine->DisableRaytracing();
		m_loading = NewGO<Loading>(LOADING_PRIORITY, "loading");
		return false;
	}
	//次のフレームから、森と弾の読み込みを始める。
	if (m_stage == nullptr)
	{
		m_stage = NewGO<Stage>(0, "stage");
		m_stage->SetLoadSlowly(true);
		m_bulletPool = NewGO<BulletPool>(0, "bulletPool");
		return false;
	}
	//森と弾の進み具合の平均を、ロード画面に伝える。
	m_loading->SetLoadRate((m_stage->GetLoadRate() + m_bulletPool->GetLoadRate()) * 0.5f);
	if (!m_stage->IsStart() || !m_bulletPool->IsStart())
	{
		return false;
	}
	//スタートのボタンが押されるまで待つ。
	if (!m_loading->IsFinished())
	{
		return false;
	}
	DeleteGO(m_loading);
	//プレイヤーのオブジェクトを作る。
	player = NewGO<Player>(0, "player");
	//敵の出現を管理するオブジェクトを作る。
	waveManager=NewGO<WaveManager>(0, "waveManager");
	//照準などのUIを作る。
	m_gameUI = NewGO<GameUI>(0, "gameUI");

	m_bulletSelectUI = NewGO<BulletSelectUI>(0, "bulletSelectUI");
	//エフェクトを読み込んで、番号を付ける。
	EffectEngine::GetInstance()->ResistEffect(static_cast<int>(EnEffectType::DangerCircle), u"Assets/effect/danger_circle.efkefc");
	EffectEngine::GetInstance()->ResistEffect(static_cast<int>(EnEffectType::DangerBox), u"Assets/effect/danger_box.efkefc");
	EffectEngine::GetInstance()->ResistEffect(static_cast<int>(EnEffectType::DangerBite), u"Assets/effect/danger_bite.efkefc");
	EffectEngine::GetInstance()->ResistEffect(static_cast<int>(EnEffectType::DangerDive), u"Assets/effect/danger_dive.efkefc");
	EffectEngine::GetInstance()->ResistEffect(static_cast<int>(EnEffectType::DangerDiveFill), u"Assets/effect/danger_dive_fill.efkefc");
	EffectEngine::GetInstance()->ResistEffect(static_cast<int>(EnEffectType::HitSpark), u"Assets/effect/hit_spark.efkefc");
	EffectEngine::GetInstance()->ResistEffect(static_cast<int>(EnEffectType::Dust), u"Assets/effect/dust.efkefc");
	//音を読み込んで、ウェーブ中の曲を流す。タイトルでもう読んであれば、読み込みは飛ばされる。
	RegisterSounds();
	PlayBGM(EnSoundType::BgmBattle);
	//ゲームカメラのオブジェクトを作る。
	gameCamera = NewGO<GameCamera>(0, "gamecamera");

	//巣の木を作る。幹が太いので、リスと重ならないように離して置く。
	nest = NewGO<Nest>(0, "nest");
	nest->SetPosition(Vector3(0.0f, 0.0f, 400.0f));

	return true;
}

void Game::Update()
{
	CheckGameEnd();
}

void Game::CheckGameEnd()
{
	//まだ決まっていなければ、勝ち負けを調べる。
	if (!m_isEnd)
	{
		m_playTime += g_gameTime->GetFrameDeltaTime();
		if (player->IsDead() || nest->IsBroken())
		{
			//リスが倒れたか、巣が壊れたら負け。負けを先に調べるので、同じフレームなら負けになる。
			m_isEnd = true;
			m_isClear = false;
			StopBGM();
		}
		else if (m_bear != nullptr)
		{
			//ほえ終わったら、リスを動けるようにして、ヘビも出す。
			//リスが止まっているのは登場中だけなので、ここを通るのは1回だけ。
			if (player->IsStop() && !m_bear->IsAppearing())
			{
				player->SetStop(false);
				SpawnBossSnakes();
			}
			//ボス戦中。クマを倒したら勝ち。
			if (m_bear->IsDead())
			{
				m_isEnd = true;
				m_isClear = true;
				StopBGM();
				DefeatRemainingEnemies();
			}
		}
		else if (m_bossWarning != nullptr)
		{
			//警告が終わったら、警告を消してクマを出す。
			if (m_bossWarning->IsFinished())
			{
				DeleteGO(m_bossWarning);
				m_bossWarning = nullptr;
				//名前を "enemy" にすると、弾が当たるようになる。
				m_bear = NewGO<Bear>(0, "enemy");
				m_bear->SetPosition(BEAR_SPAWN_POSITION);
				PlayBGM(EnSoundType::BgmBoss);
				//登場を映す間は、リスを止める。
				gameCamera->StartBossCamera(m_bear);
				player->SetStop(true);
			}
		}
		else if (waveManager->Finished())
		{
			//全部のウェーブを守りきったら、ボスが来る警告を出す。
			m_bossWarning = NewGO<BossWarning>(0, "bossWarning");
			//警告を目立たせるために、曲を止めてから警告の音を鳴らす。
			StopBGM();
			PlaySE(EnSoundType::BossWarning);
			//遊ぶ場所の中の木を倒して広くする。地図が変わるので、敵の道も作り直す。
			m_stage->FallTrees();
			nest->UpdateDistanceMap();
		}
		return;
	}
	//倒れるところを見せるために、少し待つ。
	m_endTimer += g_gameTime->GetFrameDeltaTime();
	float waitTime = END_WAIT_TIME;
	if (m_isClear)
	{
		waitTime = CLEAR_WAIT_TIME;
		//クマが倒れ終わったら、リスがダンスを始める。始めるのは1回だけ。
		if (m_endTimer >= DANCE_START_TIME && !player->IsDancing())
		{
			player->StartDance();
			gameCamera->StartDanceCamera();
			PlayBGM(EnSoundType::BgmDance);
		}
	}
	if (m_endTimer < waitTime)
	{
		return;
	}
	//落ち葉で画面をかくしてから、結果画面へ切り替える。StartFadeOut は何もしていないときだけ始まるので、毎フレーム呼んでよい。
	Fade* fade = FindGO<Fade>("fade");
	fade->StartFadeOut();
	if (!fade->IsCovered())
	{
		return;
	}
	//結果画面を作って、勝ったかどうかを伝える。
	Result* result = NewGO<Result>(0, "result");
	ResultData data;
	data.playTime = m_playTime;
	data.defeatNum = m_defeatNum;
	data.nestHp = nest->GetHp();
	data.nestMaxHp = nest->GetMaxHp();
	result->SetClear(m_isClear, data);
	fade->StartFadeIn();
	DeleteGO(this);
}
void Game::AddDefeatCount()
{
	//勝ったあとにまとめて倒すヘビは、数えない。
	if (m_isEnd)
	{
		return;
	}
	m_defeatNum++;
}
void Game::SpawnBossSnakes()
{
	for (const Vector3& position : BOSS_SNAKE_POSITIONS)
	{
		//名前を "enemy" にすると、弾が当たり、ゲームが終わるときにまとめて消える。
		Snake* snake = NewGO<Snake>(0, "enemy");
		snake->SetPosition(position);
	}
}
void Game::DefeatRemainingEnemies()
{
	QueryGOs<Enemy>("enemy", [](Enemy* enemy)
		{
			//クマはもう倒れているので飛ばす。ほかは、残りの体力と同じだけダメージを与えて倒す。
			if (!enemy->IsDead())
			{
				enemy->Damage(enemy->GetHp(), enemy->GetPosition());
			}
			//全部倒したいので、いつも次へ進む。
			return true;
		});
}
void Game::Render(RenderContext& rc)
{
}
