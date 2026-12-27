#pragma once
class TitleAnimal:public IGameObject
{
public:
	enum class EnAnimalType :int
	{
		Squirrel,	//リス。
		Snake,		//ヘビ。
		Crow,		//カラス。
		Num,		//種類の数。
	};

	/** 動物の種類を決める。 */
	void SetType(EnAnimalType type);
	/** モデルとアニメを読み込んで、画面の中に置く。 */
	bool Start();
	/** 目的地へ歩き、ついたら少し止まって、次の目標値を決める。 */
	void Update();
	/** 描画処理。 */
	void Render(RenderContext& rc);
private:
	/** アニメの番号。 */
	enum class EnAnimation :int
	{
		Move,	//動いているとき。
		Stop,	//止まっているとき。
		Fly,	//画面の外から入ってくるときと、出ていくとき。カラスは飛ぶ。
		Num,	//アニメの数。
	};
	/** 今していること。 */
	enum class EnState : int
	{
		Wait,	//画面の外で待つ。
		Enter,	//画面の外から入ってくる。
		Wander,	//画面の中でうろちょろする。
		Exit,	//画面の外へ出ていく。
	};

	/** 画面の中のどこかを、次の目的地にする。 */
	void ChooseNextTarget();
	/** 画面の祖音（左右の橋の向こう）の、どこかの場所を返す。 */
	Vector3 ChooseOutsidePosition();
	/** 止まっている時間が残っていれば休み、なければ目的地へ動く。moveAnimation は動くときのアニメ、speed は速さ。着いたら true を返す。 */
	bool Walk(EnAnimation moveAnimation, float speed);
	/** 目的地へ向かって、speed の速さで動く。着いたら true を返す。 */
	bool MoveToTarget(float speed);

	ModelRender m_modelRender;											//見た目。
	AnimationClip m_animationClips[static_cast<int>(EnAnimation::Num)];	//動くときと止まる時のアニメ。

	EnAnimalType m_type = EnAnimalType::Squirrel;	//何の動物か。
	EnState m_state = EnState::Wait;				//今していること。
	Vector3 m_position;								//足元の位置。
	Vector3 m_target;								//今向かってる目的地。
	Quaternion m_rotation;							//体の向き。
	float m_stopTimer = 0.0f;						//止まっている残り時間。0より大きい間は動かない。
	float m_waitTimer = 0.0f;						//画面の外で待つ残り時間（秒）。
	int m_wanderCount = 0;							//うろちょろで、あと何回目的地に着いたら出ていくか。
};

