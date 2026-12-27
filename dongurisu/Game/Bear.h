#pragma once
#include"Enemy.h"
class Player;
class Nest;
class Stage;
class Bear:public Enemy
{
public:
	Bear();
	bool Start() override;
	void Update() override;
	/** 最大の体力を取得する。画面上の体力ゲージに使う。 */
	int GetMaxHp() const;
	/** 登場してほえている途中か。カメラの切り替えに使う。 */
	bool IsAppearing() const;
	/** 向いている方向（横向き、長さ1）を取得する。 */
	const Vector3& GetForward() const;
	/** point から体の表面までの距離を返す。体の中なら0。体は、前後に長いカプセルの形と考える。 */
	float GetDistanceToBody(const Vector3& point) const override;
protected:
	const char* GetModelFilePath()override;
	const char* GetAnimationFilePath(EnState state)override;
	void Move()override;
	void Attack()override;
	void OnDead()override;
	bool CanAttack()override;
private:
	enum class EnBearState :int
	{
		Appear,		//登場。ほえている。
		Walk,		//巣へ歩いている。
		Chase,		//リスを追っている。
		Warning,	//攻撃の予告。
		Attack,		//リスへの攻撃。
		NestAttack,	//巣への攻撃。
		Stagger,	//ひるみ。
		Dead,		//倒れた。
	};
	/** 攻撃の種類。 */
	enum class EnAttackKind :int
	{
		SwipeRight,	//右ひっかき。
		SwipeLeft,	//左ひっかき。
		Area,		//回りたたき。
		Num,		//攻撃の種類。
	};
	/** アニメーションの種類。 */
	enum class EnBearAnimation :int
	{
		Idle,		//予告の待機。
		Walk,		//巣へ歩く。
		BattleWalk,	//リスを狙う。
		Roar,		//吠える。
		SwipeRight,	//右ひっかき。
		SwipeLeft,	//左ひっかき。
		Area,		//まわりたたき。
		Hit,		//ひるみ。
		Death,		//倒れる。
		Num,		//アニメーションの数。
	};

	/** 状態を変えて、状態のタイマーを0にもどす。 */
	void ChangeBearState(EnBearState state);
	/** ダメージをためて、たまったらひるむ。 */
	void UpdateStagger();
	/** 状態ごとの処理、 */
	void UpdateAppear();
	void UpdateWalk();
	void UpdateChase();
	void UpdateWarning();
	void UpdateAttack();
	void UpdateNestAttack();
	void UpdateStaggerState();
	/** 目標の方へ進む。向きも目標のほうへ変える。 */
	void MoveTo(const Vector3& target, float speed);
	/** 目標の方を向く。その場で回るだけで進まない。 */
	void TurnTo(const Vector3& target);
	/** 攻撃が当たる瞬間の判定。攻撃の種類で範囲を変える。 */
	void HitAttack();
	/** 攻撃の範囲を見せるエフェクトを出す。ひっかきは前の四角、回りたたきは円。 */
	void ShowWarningEffect();
	/** 今の状態で再生するアニメーションを返す。 */
	EnBearAnimation GetBearAnimation()const;
	/** リスまでの距離を返す。 */
	float GetDistanceToPlayer()const;
	/** 巣までの距離を返す。 */
	float GetDistanceToNest()const;

	AnimationClip m_bearClips[static_cast<int>(EnBearAnimation::Num)];	//クマのアニメーションクリップ。

	EnBearState m_bearState = EnBearState::Appear;			//クマの状態。
	float m_stateTimer = 0.0f;								//今の状態になってからの時間(秒)。
	EnAttackKind m_attackKind = EnAttackKind::SwipeRight;	//次に出す攻撃の種類。予告に入るときに決める。
	bool m_isAttackHit = false;								//今の攻撃で、もう当たり判定をしたか。1回の攻撃で1回だけにする。
	int m_lastHp = 0;										//前のフレームの体力。減った分をひるみにためる。
	int m_staggerDamage = 0;								//ひるみのためにためたダメージ。
	float m_staggerWaitTimer = 0.0f;						//次のひるみをためられるようになるまでの時間（秒）。
	int m_angerDamage = 0;									//怒るまでにためたダメージ。
	float m_angerTimer = 0.0f;								//怒ってリスを追う残り時間（秒）。
	Vector3 m_forward = Vector3::Front;						//クマの向き（横向き、長さ1）。前にいるかを調べるのに使う。
	Player* m_player = nullptr;								//狙うリス。
	Nest* m_nest = nullptr;									//向かう巣。
	Stage* m_stage = nullptr;								//道さがしに使う地図を持っているステージ。
};

