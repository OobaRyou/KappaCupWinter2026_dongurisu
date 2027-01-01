#pragma once
/** 画面を切り替えるときに、落ち葉を降らせながら画面をかくし、切り替えたあとにまた見せる。main.cpp で1つだけ作り、ずっと残しておく。 */
class Fade : public IGameObject
{
public:
	bool Start() override;
	void Update() override;
	void Render(RenderContext& rc) override;
	/** 画面をかくし始める。何もしていないときだけ始まるので、毎フレーム呼んでもよい。 */
	void StartFadeOut();
	/** かくした画面を、また見せ始める。全部かくれているときだけ始まる。 */
	void StartFadeIn();
	/** 画面が全部かくれているか。かくれている間に、画面を切り替える。 */
	bool IsCovered() const;
	/** 何もしていないか。 */
	bool IsIdle() const;

private:
	/** フェードの状態。 */
	enum class EnState : int
	{
		Idle,		//何もしていない。
		Out,		//画面をかくしている途中。
		Covered,	//画面が全部かくれている。
		In,			//画面を見せている途中。
	};
	/** 1枚の落ち葉の動き。 */
	struct Leaf
	{
		Vector4 color;				//色。
		float baseX = 0.0f;			//左右に揺れるときの、まん中のx。
		float y = 0.0f;				//今のy。
		float fallSpeed = 0.0f;		//落ちる速さ（1秒に何ピクセル）。
		float swingTimer = 0.0f;	//左右の揺れに使う時間。
		float swingSpeed = 0.0f;	//揺れる速さ。
		float angle = 0.0f;			//今の回転（度）。
		float rotateSpeed = 0.0f;	//回る速さ（1秒に何度）。
		float scale = 1.0f;			//大きさ。
	};
	/** 落ち葉の数。 */
	static const int LEAF_NUM = 40;

	/** 落ち葉を、startY の高さから降り直させる。横の位置や速さは、毎回ばらばらにする。 */
	void ResetLeaf(Leaf& leaf, float startY);
	/** 落ち葉を動かす。 */
	void UpdateLeaves(float deltaTime);

	SpriteRender m_backRender;				//画面全体をおおう色。
	SpriteRender m_leafRenders[LEAF_NUM];	//落ち葉。
	Leaf m_leaves[LEAF_NUM];				//落ち葉の動き。m_leafRenders と同じ番号どうしが組になる。
	EnState m_state = EnState::Idle;		//今の状態。
	float m_rate = 0.0f;					//画面の隠れ具合。0で全部見えている、1で全部隠れている。
};
