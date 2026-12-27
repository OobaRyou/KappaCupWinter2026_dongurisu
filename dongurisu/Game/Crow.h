#pragma once
#include"Enemy.h"
class Player;
class Crow:public Enemy
{
public:
	Crow();
	void Update() override;
	/** 最大の体力を取得する。画面上の体力ゲージに使う。 */
	int GetMaxHp() const;
protected:
	const char* GetModelFilePath()override;
	const char* GetAnimationFilePath(EnState state)override;
	void Move()override;
	void Attack()override;
	void OnDead()override;
	bool CanAttack()override;
	EnState GetAnimationState() override;
private:
	/** カラスだけの動きの種類。 */
	enum class EnCrowState :int
	{
		Circling,	//上空を旋回している。
		Warning,	//上がりながら助走をつけている(予告)。
		Diving,		//リスの所をU字に通り抜ける急降下。
		Rising,		//旋回の高さへ戻ってくる。
	};

	/** 旋回中の動き。 */
	void UpdateCircling();
	/** 予告中の動き。 */
	void UpdateWarning();
	/** 急降下中の動き。 */
	void UpdateDiving();
	/** 上昇中の動き。 */
	void UpdateRising();
	/** カラスの状態を変える。状態の時間も0に戻す。 */
	void ChangeCrowState(EnCrowState state);
	/** 急降下を始める。今のリスの位置を、通り抜ける目標に決める。 */
	void StartDive();
	/** 急降下の範囲の四角の、手前の辺のまん中を返す。四角のまん中が target になる。 */
	Vector3 GetDiveBoxStart(const Vector3& target, const Vector3& direction) const;
	/** 急降下の範囲を見せるエフェクトを止める。 */
	void StopDiveEffect();
	void DropAcorns();

	Player* m_player = nullptr;							//狙うリス。
	EnCrowState m_crowState = EnCrowState::Circling;	//今の状態。
	float m_circleAngle = 0.0f;							//旋回の角度。
	float m_stateTimer = 0.0f;							//今の状態になってからの時間。
	Vector3 m_diveDirection;							//急降下の横の向き（予告の終わりに向きを決める）。
	bool m_isDiveHit = false;							//今の急降下で、もう当たり判定をしたか。1回の急降下で1回だけにするため。
	Vector3 m_diveTarget;								//急降下で通り抜ける位置（始めたときのリスの位置）。
	float m_diveStartDistance = 0.0f;					//急降下を始めたときの、目標までの横の距離。
	float m_diveStartHeight = 0.0f;						//急降下を始めたときの高さ。
	float m_diveMoved = 0.0f;							//急降下を始めてから、横に進んだ距離。
	EffectEmitter* m_diveEffect = nullptr;				//急降下の範囲を見せるうすい四角。止めたら nullptr にもどす。
	EffectEmitter* m_diveFillEffect = nullptr;			//急降下の範囲の中でのびる濃い四角。止めたら nullptr にもどす。
	float m_dropTimer = 0.0f;							//前にフンを落としてからの時間(秒)。
	int m_dropCount = 0;								//今の連射で、何発落としたか。
	float m_fallSpeed = 0.0f;							//倒れて落ちる速さ。
	bool m_isLanded = false;							//倒れて地面についたか。どんぐりを1回出すため。
};

