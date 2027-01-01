#pragma once
#include"Enemy.h"
class Stage;
class Player;
class Nest;
class Snake:public Enemy
{
public:
	Snake();
	/** 弾が当たったかを調べるための、体までの距離。体は足元から頭まで縦に立っているので、その縦の線までの距離を返す。 */
	float GetDistanceToBody(const Vector3& point) const override;
protected:
	const char* GetModelFilePath()override;
	const char* GetAnimationFilePath(EnState state)override;
	void Move()override;
	void Attack()override;
	void OnDead()override;
	bool CanAttack()override;
	void OnAttackStart()override;
private:
	/** リスまでの距離を返す。上下の差は無視する。 */
	float GetDistanceToPlayer();
	/** 巣までの距離を返す */
	float GetDistanceToNest();
	/** 狙う相手を決める */
	void UpdateTarget();
	/** リスまでの高さを攻撃できる高さかを調べる。 */
	bool IsPlayerInReachHeight();

	Player* m_player = nullptr;		//追いかけるリス。
	Nest* m_nest = nullptr;			//攻撃する巣。
	Stage* m_stage = nullptr;		//道さがしに使う地図を持っているステージ。
	bool m_isTargetPlayer = false;	//座標を取得する
	float m_dustTimer = 0.0f;		//次に砂ぼこりを出すまでの時間（秒）。
};

