#pragma once
/** ロード画面。図鑑をスライドさせながら読み込み具合を見せる。 */
class Loading:public IGameObject
{
public:
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	/** 読み込みの進み具合を受け取る。0で始まったところ、1で終わり。 */
	void SetLoadRate(float rate) { m_loadRate = rate; }
	/** 読み込みが終わって、スタートのボタンが押されたか。 */
	bool IsFinished() const { return m_isFinished; }
private:
	static const int PAGE_NUM = 5;	//図鑑のページの数。

	/** 今のページと次のページを、時間に合わせた場所に置く */
	void SetPagePosition();

	SpriteRender m_backRender;				//後ろの板。
	SpriteRender m_pageRenders[PAGE_NUM];	//図鑑のページ。
	SpriteRender m_barBackRender;			//バーの後ろの黒いところ。
	SpriteRender m_barRender;				//進み具合のバー。
	SpriteRender m_nowRender;				//「よみこみ中」の字。
	SpriteRender m_readyRender;				//「スタート」の字。

	int m_pageNo = 0;			//今のページの番号。
	float m_pageTimer = 0.0f;	//今のページを出してからの時間（秒）。
	float m_loadRate = 0.0f;	//読み込みの進み具合。
	bool m_isFinished = false;	//スタートのボタンが押されたか。
};

