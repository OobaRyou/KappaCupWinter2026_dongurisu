#include "stdafx.h"
#include "WaveManager.h"
#include "Snake.h"
#include "Crow.h"
#include "Enemy.h"
#include "player.h"
#include "SoundType.h"
namespace
{
	//α版用
	const int CLERE_WAVE = 3;

	//次のウェーブまでの休み時間（秒）。
	const float REST_TIME = 10.0f;
	const float WAVE_TEXT_TIME = 2.0f;		//ウェーブの文字を出しておく時間（秒）。
	const float WAVE_TEXT_FADE_TIME = 0.5f;	//最後のこの時間で、文字をだんだん透明にする（秒）。
	const float WAVE_TEXT_SCALE = 2.5f;		//ウェーブの文字の大きさ。
	const float REMAIN_TEXT_SCALE = 1.2f;	//残りの敵の数の文字の大きさ。
	const float START_GUIDE_TIME = 6.0f;	//ゲームが始まったときの説明を出しておく時間（秒）。
	//説明の文字の高さと大きさ。照準にかからないように、画面の上の方に出す。横はまん中にそろえる。
	const float COUNT_TEXT_Y = 440.0f;	//残り時間。
	const float COUNT_TEXT_SCALE = 1.3f;
	const float NEXT_TEXT_Y = 375.0f;	//次に来るもの。
	const float NEXT_TEXT_SCALE = 1.2f;
	const float TIP_TEXT_Y = 310.0f;	//やるとよいこと。
	const float TIP_TEXT_SCALE = 1.0f;
	const float UNLOCK_TEXT_Y = 120.0f;	//新しい弾の文字の高さ。「WAVE CLEAR!」と重ならないように、その下に出す。
	const float UNLOCK_TEXT_SCALE = 1.3f;
	//フォントの字1つの幅（大きさ1のとき）。半角の英数字は、ひらがなや漢字の半分になる。
	const float FULL_CHAR_WIDTH = 44.0f;
	const float HALF_CHAR_WIDTH = 22.0f;

	//ウェーブごとの出現データ。{ 出す数（合計）, 場に出てよい数, 出す間隔, カラスの数, 次に来るもの, やるとよいこと }。上から1回目、2回目、3回目。
	//文字は、そのウェーブが始まる前に出す。フォントに無い字（「…」など）は使えない。
	const WaveData WAVE_TABLE[] =
	{
		{ 20, 12, 2.0f ,0, L"ヘビから巣の木を守れ！", L"幹に向かって進むと、木に登れる" },		//1回目。合計20匹、同時に12匹まで。
		{ 30, 15, 2.0f ,1, L"カラスが来る！ 急降下に気をつけて", L"巣の木のそばにいると、どんぐりがたまる" },	//2回目。合計30匹、同時に15匹まで。
		{ 40, 20, 2.0f ,1, L"ヘビがもっとふえる！", L"L（X）で、どんぐり10個を使って回復" },	//3回目。合計40匹、同時に20匹まで。
	};
	//ウェーブの数。
	const int WAVE_NUM = sizeof(WAVE_TABLE) / sizeof(WAVE_TABLE[0]);
	//敵が出てくる場所。
	const Vector3 SPAWN_POSITIONS[] =
	{
		Vector3(-700.0f, 0.0f, -500.0f),	//左手前。
		Vector3(700.0f, 0.0f, -500.0f),		//右手前。
		Vector3(-800.0f, 0.0f,  700.0f),	//左奥。
		Vector3(800.0f, 0.0f,  700.0f),		//右奥。
	};
	//出てくる場所の数。
	const int SPAWN_POSITION_NUM = sizeof(SPAWN_POSITIONS) / sizeof(SPAWN_POSITIONS[0]);
	//ウェーブの文字の位置。FontRenderの位置は文字の左上なので、まん中に見えるように左へずらしている。
	const Vector3 WAVE_TEXT_POSITION = Vector3(-250.0f, 250.0f, 0.0f);
	//残りの敵の数の文字の位置（文字の左上）。画面の左上の、エンジンが出すFPSの文字の下。
	const Vector3 REMAIN_TEXT_POSITION = Vector3(-920.0f, 460.0f, 0.0f);
	//ボスが来る前の説明。何が来るかは、警告と登場で見せたいので、ここではぼかす。
	const wchar_t* BOSS_NEXT_TEXT = L"森の奥から、何かが近づいてくる";
	const wchar_t* BOSS_TIP_TEXT = L"今のうちに、どんぐりを満タンにしよう";
	const Vector4 TIP_TEXT_COLOR = Vector4(1.0f, 0.9f, 0.4f, 1.0f);		//やるとよいことの色（黄色）。
	const Vector4 UNLOCK_TEXT_COLOR = Vector4(1.0f, 0.6f, 0.2f, 1.0f);	//新しい弾の文字の色（オレンジ）。
	const wchar_t HALF_CHAR_END = 0x80;									//文字の番号がこれより小さければ、半角の英数字や記号。

	//文字を入れて、画面の横のまん中に置く。FontRenderの位置は文字の左上なので、幅の半分だけ左へずらす。
	void SetCenterText(FontRender& fontRender, const wchar_t* text, float y, float scale)
	{
		float width = 0.0f;
		for (int i = 0; text[i] != L'\0'; i++)
		{
			if (text[i] < HALF_CHAR_END)
			{
				width += HALF_CHAR_WIDTH;
			}
			else
			{
				width += FULL_CHAR_WIDTH;
			}
		}
		fontRender.SetText(text);
		fontRender.SetScale(scale);
		fontRender.SetPosition(Vector3(-width * scale * 0.5f, y, 0.0f));
	}
}
bool WaveManager::Start()
{
	//文字の見た目を決める。黒い影を付けて、明るい背景でも読めるようにする。
	m_waveTextRender.SetPosition(WAVE_TEXT_POSITION);
	m_waveTextRender.SetScale(WAVE_TEXT_SCALE);
	m_waveTextRender.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_enemyCount.SetPosition(REMAIN_TEXT_POSITION);
	m_enemyCount.SetScale(REMAIN_TEXT_SCALE);
	m_enemyCount.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	//説明の文字にも影を付ける。
	m_countTextRender.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_nextTextRender.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_tipTextRender.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_unlockTextRender.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_unlockTextRender.SetColor(UNLOCK_TEXT_COLOR);
	m_tipTextRender.SetColor(TIP_TEXT_COLOR);
	//始まったときは、最初のウェーブの説明を少しの間だけ出す。
	SetGuideText(0);
	m_startGuideTimer = START_GUIDE_TIME;
	ShowWaveText(L"WAVE 1");
	PlaySE(EnSoundType::WaveStart);
	return true;
}
void WaveManager::Update()
{
	//ウェーブの文字を出している残り時間を減らす。最後の少しの間は、だんだん透明にする。
	if (m_waveTextTimer > 0.0f)
	{
		m_waveTextTimer -= g_gameTime->GetFrameDeltaTime();
		float alpha = 1.0f;
		if (m_waveTextTimer < WAVE_TEXT_FADE_TIME)
		{
			//残り時間が0.5秒→0秒になるあいだに、不透明度を1→0にする。
			alpha = m_waveTextTimer / WAVE_TEXT_FADE_TIME;
		}
		m_waveTextRender.SetColor(1.0f, 1.0f, 1.0f, alpha);
	}
	//始まったときの説明の残り時間を減らす。
	if (m_startGuideTimer > 0.0f)
	{
		m_startGuideTimer -= g_gameTime->GetFrameDeltaTime();
	}

	switch (m_state)
	{
	case EnWaveState::spawning:
	{
		const WaveData& wave = WAVE_TABLE[m_waveNo];
		//決まった数を全部出し終わったら、全滅を待つ。
		if (m_spawnCount >= wave.enemyNum)
		{
			m_state = EnWaveState::waiting;
			break;
		}
		if (m_crowSpawnCount < wave.crowNum && m_spawnCount >= wave.enemyNum / 2)
		{
			NewGO<Crow>(0, "enemy");
			m_crowSpawnCount += 1;
		}
		//場の数が上限なら、今は出さない。
		if (CountEnemies()>=wave.maxAlive)
		{
			break;
		}
		//間隔ごとに1匹出す。出す場所は順番に変える。
		m_spawnTimer -= g_gameTime->GetFrameDeltaTime();
		if (m_spawnTimer <= 0.0f)
		{
			Snake* snake = NewGO<Snake>(0, "enemy");
			snake->SetPosition(SPAWN_POSITIONS[m_spawnCount % SPAWN_POSITION_NUM]);
			m_spawnTimer = wave.spawnInterval;
			m_spawnCount += 1;
		}
		break;
	}
	case EnWaveState::waiting:
	{
		//場の敵がいなくなったら、休みに入る。
		if (CountEnemies() == 0)
		{
			m_restTimer = REST_TIME;
			m_state = EnWaveState::Resting;
			ShowWaveText(L"WAVE CLEAR!");
			PlaySE(EnSoundType::WaveClear);
			//休みの間に、次のウェーブの説明を出す。
			SetGuideText(m_waveNo + 1);
			UpdateCountText();
			//クリアしたごほうびに、新しい弾を使えるようにする。
			m_isUnlockTextShown = false;
			Player* player = FindGO<Player>("player");
			if (player != nullptr && player->UnlockNextBullet())
			{
				//増えた弾は、使える中で一番うしろの種類。
				Bullet::EnBulletType newType = static_cast<Bullet::EnBulletType>(player->GetUnlockedBulletNum() - 1);
				wchar_t text[64];
				swprintf_s(text, L"新しい弾 %ls が使えるようになった", Bullet::GetTypeData(newType).name);
				SetCenterText(m_unlockTextRender, text, UNLOCK_TEXT_Y, UNLOCK_TEXT_SCALE);
				m_isUnlockTextShown = true;
			}
		}
		break;
	}
	case EnWaveState::Resting:
	{
		//休みが終わったら、次のウェーブへ。
		m_restTimer -= g_gameTime->GetFrameDeltaTime();
		if (m_restTimer <= 0.0f)
		{
			Nextwave();
			break;
		}
		UpdateCountText();
		break;
	}
	case EnWaveState::Finished:
		//全部終わったので、何もしない。
		break;
	}

	//残りの敵の数の文字を、今の数に合わせる。
	const WaveData& wave = WAVE_TABLE[m_waveNo < WAVE_NUM ? m_waveNo : WAVE_NUM - 1];
	int totalNum = wave.enemyNum + wave.crowNum;	//このウェーブの敵の合計（ヘビ＋カラス）。
	//今が何回目のウェーブかも、左上にいっしょに出す。
	int showWaveNo = (m_waveNo < WAVE_NUM ? m_waveNo : WAVE_NUM - 1) + 1;
	wchar_t remainText[64];
	swprintf_s(remainText, L"WAVE %d  ENEMY %d / %d", showWaveNo, CountRemaining(), totalNum);
	m_enemyCount.SetText(remainText);
}
int WaveManager::CountRemaining()
{
	if (m_waveNo >= WAVE_NUM)
	{
		return 0;
	}
	const WaveData& wave = WAVE_TABLE[m_waveNo];
	//まだ出していない数（ヘビとカラス）と、場にいる数を足すと、まだ倒していない数になる。
	return (wave.enemyNum - m_spawnCount) + (wave.crowNum - m_crowSpawnCount) + CountEnemies();
}
int WaveManager::CountEnemies()
{
	int count = 0;
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
		{
			//死んでいない敵だけ数える。
			if (!enemy->IsDead())
			{
				count++;
			}
			//全部の敵を見たいので、いつも次へ進む。
			return true;
		});
	return count;
	
}
void WaveManager::Nextwave()
{
	//休みが終わったので、新しい弾の文字を消す。最後のウェーブのあと（ボスの前）もここを通る。
	m_isUnlockTextShown = false;
	m_waveNo++;
	//最後のウェーブが終わったら、Finishedにする。
	if (m_waveNo >= CLERE_WAVE)
	{
		m_state = EnWaveState::Finished;
		return;
	}
	//次のウェーブの準備をする。
	m_spawnCount = 0;
	m_crowSpawnCount = 0;
	m_spawnTimer = 0.0f;
	m_state = EnWaveState::spawning;
	//「WAVE 2」のように、人に見せる番号（1から数える）で出す。
	wchar_t text[32];
	swprintf_s(text, L"WAVE %d", m_waveNo + 1);
	ShowWaveText(text);
	PlaySE(EnSoundType::WaveStart);
}
void WaveManager::ShowWaveText(const wchar_t* text)
{
	m_waveTextRender.SetText(text);
	m_waveTextRender.SetColor(1.0f, 1.0f, 1.0f, 1.0f);
	m_waveTextTimer = WAVE_TEXT_TIME;
}
void WaveManager::SetGuideText(int nextWaveNo)
{
	const wchar_t* nextText = BOSS_NEXT_TEXT;
	const wchar_t* tipText = BOSS_TIP_TEXT;
	//まだウェーブが残っていれば、表に書いた説明にする。
	if (nextWaveNo < CLERE_WAVE)
	{
		nextText = WAVE_TABLE[nextWaveNo].nextText;
		tipText = WAVE_TABLE[nextWaveNo].tipText;
	}
	SetCenterText(m_nextTextRender, nextText, NEXT_TEXT_Y, NEXT_TEXT_SCALE);
	SetCenterText(m_tipTextRender, tipText, TIP_TEXT_Y, TIP_TEXT_SCALE);
}
void WaveManager::UpdateCountText()
{
	//切り上げて、10、9、…、1と数える。切り捨てだと、最後の1秒が0になってしまう。
	wchar_t text[32];
	swprintf_s(text, L"あと %d", static_cast<int>(ceilf(m_restTimer)));
	SetCenterText(m_countTextRender, text, COUNT_TEXT_Y, COUNT_TEXT_SCALE);
}
void WaveManager::Render(RenderContext& rc)
{
	//休みの間だけ、残り時間を出す。
	bool isResting = m_state == EnWaveState::Resting;
	if (isResting)
	{
		m_countTextRender.Draw(rc);
	}
	//休みの間と、始まってすぐの間は、説明を出す。
	if (isResting || m_startGuideTimer > 0.0f)
	{
		m_nextTextRender.Draw(rc);
		m_tipTextRender.Draw(rc);
	}
	//残り時間があるあいだだけ、文字を出す。
	if (m_waveTextTimer > 0.0f)
	{
		m_waveTextRender.Draw(rc);
	}
	//敵が出ているあいだだけ、残りの数を出す。
	if (m_state == EnWaveState::spawning || m_state == EnWaveState::waiting)
	{
		m_enemyCount.Draw(rc);
	}
	if (m_isUnlockTextShown)
	{
		m_unlockTextRender.Draw(rc);
	}
}
bool WaveManager::Finished()
{

	return m_state == EnWaveState::Finished;
}
