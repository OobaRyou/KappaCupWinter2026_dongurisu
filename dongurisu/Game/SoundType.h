#pragma once
#include "sound/SoundEngine.h"
#include "sound/SoundSource.h"
#include "Setting.h"
/** 音の番号。SOUND_TABLE と同じ順に並べる。 */
enum class EnSoundType : int
{
	BgmTitle,		//タイトルの曲。
	BgmForest,		//タイトルの曲といっしょに流す、森の鳥の声。
	BgmBattle,		//ウェーブ中の曲。
	BgmBoss,		//クマと戦うときの曲。
	BgmDance,		//クマに勝って、リスがダンスするときの曲。
	JingleClear,	//結果画面。勝ったとき。
	JingleGameOver,	//結果画面。負けたとき。
	Cursor,			//メニューで選ぶ項目を変えた。
	Decide,			//メニューで決定した。
	WaveStart,		//ウェーブが始まった。
	WaveClear,		//ウェーブを守りきった。
	BossWarning,	//ボスが来る警告。
	ShotAcorn,		//どんぐりを撃った。
	ShotShotgun,	//ショットガンを撃った。
	ShotPinecone,	//松ぼっくりを撃った。
	BulletSwitch,	//弾の種類を変えた。
	Hit,			//敵に弾が当たった。
	Jump,			//リスがジャンプした。
	Pickup,			//どんぐりを拾った。
	Refill,			//巣でどんぐりが満タンになった。
	Heal,			//回復した。
	PlayerDamage,	//リスがダメージを受けた。
	NestDamage,		//巣がダメージを受けた。
	SnakeBite,		//ヘビがかみついた。
	CrowCry,		//カラスが鳴いた（急降下の予告）。
	CrowDive,		//カラスが急降下を始めた。
	BearRoar,		//クマが登場してほえた。
	BearSwipe,		//クマがひっかいた。
	BearSlam,		//クマがまわりをたたいた。
	BearDown,		//クマが倒れた。
	TreeFall,		//木が倒れ始めた。
	Thud,			//木やカラスが地面に落ちた。
	Num,			//音の数。
};
/** 音1つ分のデータ。 */
struct SoundData
{
	const char* filePath;	//wavファイルの場所。
	float volume;			//音の大きさ。0で無音、1で元の大きさ。
	bool isLoop;			//くり返すか。
	int minInterval;		//同じ音をもう一度鳴らせるまでの時間（ミリ秒）。いっぺんに重なって、うるさくなるのを防ぐ。
};
/** 音の表。音の大きさを変えたいときは、ここの数字を変える。 */
const SoundData SOUND_TABLE[] =
{
	//ファイル,								大きさ,	くり返し,	間隔
	{ "Assets/sound/bgm_title.wav",			0.6f,	true,		0 },	//BgmTitle。
	{ "Assets/sound/bgm_forest.wav",		0.6f,	true,		0 },	//BgmForest。
	{ "Assets/sound/bgm_battle.wav",		0.45f,	true,		0 },	//BgmBattle。
	{ "Assets/sound/bgm_boss.wav",			0.5f,	true,		0 },	//BgmBoss。
	{ "Assets/sound/bgm_dance.wav",			0.7f,	false,		0 },	//BgmDance。
	{ "Assets/sound/jingle_clear.wav",		0.7f,	false,		0 },	//JingleClear。
	{ "Assets/sound/jingle_gameover.wav",	0.7f,	false,		0 },	//JingleGameOver。
	{ "Assets/sound/se_cursor.wav",			0.7f,	false,		30 },	//Cursor。
	{ "Assets/sound/se_decide.wav",			0.8f,	false,		30 },	//Decide。
	{ "Assets/sound/se_wave_start.wav",		0.6f,	false,		500 },	//WaveStart。
	{ "Assets/sound/se_wave_clear.wav",		0.7f,	false,		500 },	//WaveClear。
	{ "Assets/sound/se_boss_warning.wav",	0.6f,	false,		500 },	//BossWarning。
	{ "Assets/sound/se_shot_acorn.wav",		0.4f,	false,		60 },	//ShotAcorn。
	{ "Assets/sound/se_shot_shotgun.wav",	0.35f,	false,		60 },	//ShotShotgun。
	{ "Assets/sound/se_shot_pinecone.wav",	0.7f,	false,		60 },	//ShotPinecone。
	{ "Assets/sound/se_bullet_switch.wav",	0.7f,	false,		30 },	//BulletSwitch。
	{ "Assets/sound/se_hit.wav",			0.55f,	false,		60 },	//Hit。
	{ "Assets/sound/se_jump.wav",			0.35f,	false,		60 },	//Jump。
	{ "Assets/sound/se_pickup.wav",			0.6f,	false,		60 },	//Pickup。
	{ "Assets/sound/se_refill.wav",			0.8f,	false,		60 },	//Refill。
	{ "Assets/sound/se_heal.wav",			0.8f,	false,		60 },	//Heal。
	{ "Assets/sound/se_player_damage.wav",	0.8f,	false,		60 },	//PlayerDamage。
	{ "Assets/sound/se_nest_damage.wav",	0.6f,	false,		100 },	//NestDamage。
	{ "Assets/sound/se_snake_bite.wav",		0.5f,	false,		100 },	//SnakeBite。
	{ "Assets/sound/se_crow_cry.wav",		0.7f,	false,		100 },	//CrowCry。
	{ "Assets/sound/se_crow_dive.wav",		0.8f,	false,		100 },	//CrowDive。
	{ "Assets/sound/se_bear_roar.wav",		1.0f,	false,		100 },	//BearRoar。
	{ "Assets/sound/se_bear_swipe.wav",		0.9f,	false,		100 },	//BearSwipe。
	{ "Assets/sound/se_bear_slam.wav",		0.9f,	false,		100 },	//BearSlam。
	{ "Assets/sound/se_bear_down.wav",		1.0f,	false,		100 },	//BearDown。
	{ "Assets/sound/se_tree_fall.wav",		0.5f,	false,		150 },	//TreeFall。
	{ "Assets/sound/se_thud.wav",			0.5f,	false,		150 },	//Thud。
};
static_assert(sizeof(SOUND_TABLE) / sizeof(SOUND_TABLE[0]) == static_cast<int>(EnSoundType::Num), "音の表と EnSoundType の数が合っていない。");
/** 流れている曲の名前。曲を止めるときに、この名前で探す。 */
const char* const BGM_OBJECT_NAME = "bgm";

/** 表の音を全部読み込んで、番号を付ける。2回目からは、もう読んであるので何もしない。 */
inline void RegisterSounds()
{
	static bool isRegistered = false;
	if (isRegistered)
	{
		return;
	}
	isRegistered = true;
	for (int i = 0; i < static_cast<int>(EnSoundType::Num); i++)
	{
		g_soundEngine->ResistWaveFileBank(i, SOUND_TABLE[i].filePath);
	}
}
/** 効果音を1つ作って鳴らす。PlaySE の中で使う。1回だけの音は、鳴り終わると自分で消える。 */
inline void StartSound(EnSoundType type, const char* name)
{
	const int number = static_cast<int>(type);
	//ファイルが無くて読めなかった音は、鳴らさずに飛ばす。そのまま使うと、ゲームが落ちてしまうため。
	if (g_soundEngine->GetWaveFileBank().FindWaveFile(number) == nullptr)
	{
		return;
	}
	SoundSource* sound = NewGO<SoundSource>(0, name);
	sound->Init(number);
	sound->SetVolume(SOUND_TABLE[number].volume * GetSEVolumeRate());
	sound->Play(SOUND_TABLE[number].isLoop);
}
/** 効果音を鳴らす。 */
inline void PlaySE(EnSoundType type)
{
	//音ごとに、最後に鳴らした時刻を覚えておく。まだ間隔がたっていなければ鳴らさない。
	//ショットガンの破片10個が同じフレームに当たっても、音は1つになる。
	static ULONGLONG lastPlayTime[static_cast<int>(EnSoundType::Num)] = {};
	const int number = static_cast<int>(type);
	const ULONGLONG now = GetTickCount64();
	if (now - lastPlayTime[number] < static_cast<ULONGLONG>(SOUND_TABLE[number].minInterval))
	{
		return;
	}
	lastPlayTime[number] = now;
	StartSound(type, nullptr);
}
/** 曲を鳴らすもの。元の音の大きさを覚えておき、設定が変わったときに計算し直す。 */
class BGMSource : public SoundSource
{
public:
	float m_baseVolume = 1.0f;	//表に書いてある音の大きさ。
};
/** 曲を1つ作って流す。PlayBGM と AddBGM の中で使う。 */
inline void StartBGM(EnSoundType type)
{
	const int number = static_cast<int>(type);
	//ファイルが無くて読めなかった曲は、流さずに飛ばす。
	if (g_soundEngine->GetWaveFileBank().FindWaveFile(number) == nullptr)
	{
		return;
	}
	BGMSource* bgm = NewGO<BGMSource>(0, BGM_OBJECT_NAME);
	bgm->Init(number);
	bgm->m_baseVolume = SOUND_TABLE[number].volume;
	bgm->SetVolume(bgm->m_baseVolume * GetBGMVolumeRate());
	bgm->Play(SOUND_TABLE[number].isLoop);
}
/** 流れている曲の大きさを、今の設定に合わせる。 */
inline void UpdateBGMVolume()
{
	QueryGOs<BGMSource>(BGM_OBJECT_NAME, [](BGMSource* bgm)
		{
			bgm->SetVolume(bgm->m_baseVolume * GetBGMVolumeRate());
			//全部の曲を変えたいので、いつも次へ進む。
			return true;
		});
}
/** 流れている曲を全部止める。 */
inline void StopBGM()
{
	QueryGOs<SoundSource>(BGM_OBJECT_NAME, [](SoundSource* sound)
		{
			//DeleteGOで消えるのは次のフレームなので、先に音だけ止める。
			sound->Stop();
			DeleteGO(sound);
			//全部止めたいので、いつも次へ進む。
			return true;
		});
}
/** 今の曲を止めて、新しい曲を流す。 */
inline void PlayBGM(EnSoundType type)
{
	StopBGM();
	StartBGM(type);
}
/** 今の曲を止めずに、重ねて流す。StopBGM でいっしょに止まる。 */
inline void AddBGM(EnSoundType type)
{
	StartBGM(type);
}
