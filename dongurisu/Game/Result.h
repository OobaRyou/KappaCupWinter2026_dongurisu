#pragma once
struct ResultData
{
	float playTime = 0.0f;	//勝ち負けが決まるまでの時間（秒）。
	int defeatNum = 0;		//倒した敵の数。
	int nestHp = 0;			//巣の残り体力。
	int nestMaxHp = 1;		//巣の最大体力。
};
class Stage;
class Result : public IGameObject
{
public:
	~Result();
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	/** 勝ったかと成績を受け取る。NewGOのあとすぐ呼ぶ。 */
	void SetClear(bool isClear, const ResultData& data);
private:
	static const int LINE_NUM = 3;		//成績の行の数。
	static const int LINE_CHAR_MAX = 6;	//1行に出せる字の数。
	static const int ACORN_NUM = 3;		//評価のどんぐりの数。

	/** 行の最後に、字の画像を1つ足す。 */
	void AddChar(int lineNo, int charNo);
	/** 行の最後に、数字を足す。 */
	void AddNumber(int lineNo, int number);

	SpriteRender m_boardRender;								//上から下りてくる看板。
	SpriteRender m_headRender;								//「クリア！」か「ゲームオーバー」の字。
	SpriteRender m_labelRenders[LINE_NUM];					//成績の名前。
	SpriteRender m_charRenders[LINE_NUM][LINE_CHAR_MAX];	//成績の数字。1字に1つ。
	SpriteRender m_guideRender;								//操作の説明。
	ModelRender m_nestRender;								//後ろの巣の木。
	SpriteRender m_acornRenders[ACORN_NUM];					//評価のどんぐり。

	bool m_isClear = false;			//勝ったかどうか。
	int m_charNum[LINE_NUM] = {};	//行ごとの、今ある字の数。
	int m_showLineNum = 0;			//もう出した行の数。
	float m_moveTimer = 0.0f;		//看板が動き始めてからの時間（秒）。
	float m_boardRate = 0.0f;		//看板が下りている割合。0で画面の外、1で下りきっている。
	Stage* m_stage = nullptr;		//後ろの森。
	int m_acornNum = 0;				//取れたどんぐりの数。
	int m_showAcornNum = 0;			//もう光らせたどんぐりの数。
};


