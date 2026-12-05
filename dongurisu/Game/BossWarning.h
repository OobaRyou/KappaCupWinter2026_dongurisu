#pragma once

/** ボスが来る前の警告。画面を赤く点滅させて、まん中にWARNINGのテープを流す。 */
class BossWarning : public IGameObject
{
public:
	BossWarning() {}
	~BossWarning() {}
	bool Start();
	void Update();
	void Render(RenderContext& rc);

	/** 警告を出し終わったか。trueになったら、次の画面へ進んでよい。 */
	bool IsFinished() const;

private:
	static const int TAPE_NUM = 1;			//テープの本数。cppのTAPE_SETTINGSの行の数と同じにする。
	static const int PIECE_NUM = 4;			//1本のテープに並べる画像の枚数。斜めでも画面の端から端まで届くように4枚。

	SpriteRender m_redRender;							//画面全体を赤くする板。
	SpriteRender m_bandRender[TAPE_NUM][PIECE_NUM];		//WARNINGのテープの画像。
	float m_bandOffset[TAPE_NUM][PIECE_NUM] = {};			//テープが通る点から、それぞれの画像までの距離。Updateで動かす。
	Vector3 m_tapeDirection[TAPE_NUM];					//テープの向き（流れる向き）。長さは1。
	float m_timer = 0.0f;								//出してからの時間（秒）。
};
