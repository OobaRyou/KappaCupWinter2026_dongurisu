#pragma once
/** ウェーブ1回分の出現データ。 */
struct WaveData
{
	int enemyNum;			//このウェーブで出す敵の数（合計）。
	int maxAlive;			//場に出てよい数の上限。
	float spawnInterval;	//1匹ずつ出す間隔（秒）。
	int crowNum;			//このウェーブに出すカラスの数。
};

/** 敵をウェーブごとに出して、次のウェーブへ進める。 */
class WaveManager : public IGameObject
{
public:
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	bool Finished();
private:
	enum class EnWaveState :int
	{
		spawning,	//敵を出している。
		waiting,	//全部出し終わって、全滅を待っている。
		Resting,	//次のウェーブまで休んでいる。
		Finished,	//全部のウェーブが終わった。
	};
	/** 場にいる（死んでいない）敵の数を数える。 */
	int CountEnemies();
	/** 今のウェーブで、まだ倒していない敵の数（これから出す数＋場にいる数）。 */
	int CountRemaining();
	/** 次のウェーブへ進む。最後ならFinishedにする。 */
	void Nextwave();
	/** ウェーブの切り替わりを知らせる文字を、少しのあいだ画面に出す。 */
	void ShowWaveText(const wchar_t* text);
	EnWaveState m_state = EnWaveState::spawning;		//今の状態。
	int m_waveNo = 0;				//今のウェーブの番号（0から数える）。
	int m_spawnCount = 0;			//今のウェーブで出した数。
	float m_spawnTimer = 0.0f;		//次の1匹までの時間（秒）。
	float m_restTimer = 0.0f;		//次のウェーブまでの休み時間（秒）。
	FontRender m_waveTextRender;	//「WAVE 1」「WAVE CLEAR!」などの文字。
	float m_waveTextTimer = 0.0f;	//文字を出しておく残り時間（秒）。0以下なら出さない。
	FontRender m_enemyCount;		//残りの敵の数を出す（「ENEMY 7 / 20」のように）。
	int m_crowSpawnCount = 0;		//今のウェーブで出したカラスの数。
};

