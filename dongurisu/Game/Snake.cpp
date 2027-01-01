#include "stdafx.h"
#include "Snake.h"
#include"player.h"
#include"Nest.h"
#include "Stage.h"
#include"AcornItem.h"
#include "EffectType.h"
#include "SoundType.h"
namespace
{
	const int SNAKE_ATTACK_DAMAGE = 7;

	const float SNAKE_SPEED = 40.0f;
	const float STOP_DISTANCE = 40.0f;
	const float ATTACK_RANGE = 50.0f;	//かみつきが前へ届く長さ。
	const float ATTACK_WIDTH = 40.0f;	//かみつきが届く横の幅。
	const float CHASE_DISTANCE = 200.0f;
	const float NEST_STOP_DISTANCE = 150.0f;
	const float NEST_ATTACK_RANGE = 160.0f;
	const float PLAYER_DIRECT_DISTANCE = 80.0f;	//リスがこれより近ければ地図を使わずまっすぐ行く。
	const float HIT_BODY_HEIGHT = 40.0f;		//弾の当たりの縦の線の長さ（足元から）。起こした頭の高さ（約45）に合わせる。
	const float ATTACK_HEIGHT = 20.0f;			//攻撃の高さ。
	const float CHACE_HEIGHT = 60.0f;			//リスとの差がこれより大きければ木を攻撃する。
	const float PLAYER_IGNORE_RADIUS = 40.0f;	//まっすぐ行けるか調べるとき、リスの周りのこの中は調べない。
	const float DUST_INTERVAL = 0.3f;			//進んでいるときに砂ぼこりを出す間（秒）。
	const float DUST_RADIUS = 14.0f;			//砂ぼこりの広がる半径。ヘビはリスより大きいので、少し大きくする。
	const float DUST_BACK_DISTANCE = 30.0f;		//砂ぼこりを出す位置を、体の位置からこれだけ後ろへずらす。地面をはっている胴のあたりから出す。
}
Snake::Snake()
{
	m_scale = 2.0f;
	m_hp = 10;
	m_attackInterval = 2.0f;
}
const char* Snake::GetModelFilePath()
{
	return"Assets/modelData/snake.tkm";
}
const char* Snake::GetAnimationFilePath(EnState state)
{
	switch (state)
	{
	case EnState::Idle:
		return"Assets/modelData/snake_idle.tka";
	case EnState::Move:
		return"Assets/modelData/snake_move.tka";
	case EnState::Attack:
		return"Assets/modelData/snake_attack.tka";
	case EnState::Damage:
		return"Assets/modelData/snake_damage.tka";
	case EnState::Dead:
		return"Assets/modelData/snake_death.tka";
	}
	return nullptr;
}
void Snake:: Attack()
{
	if (m_player == nullptr)		
	{
		return;
	}
	//口を閉じる瞬間なので、当たっても外れてもかみつく音を鳴らす。
	PlaySE(EnSoundType::SnakeBite);
	//巣を狙っているときは、巣に届けば巣を噛む。
	if (!m_isTargetPlayer)			
	{
		if (GetDistanceToNest() <= NEST_ATTACK_RANGE)	
		{
			m_nest->Damage(SNAKE_ATTACK_DAMAGE);		
		}
		return;						
	}
	//前の四角の中にリスがいれば、噛む。横や後ろへ逃げればよけられる。
	if (IsInFrontBox(m_player->GetPosition(), ATTACK_WIDTH, ATTACK_RANGE) && IsPlayerInReachHeight())
	{
		m_player->Damage(SNAKE_ATTACK_DAMAGE);
	}
}
void Snake::Move()
{
	//リスをまだ見つけていなければ探す。毎フレーム探すと重いので、最初の1回だけ。
	if (m_player == nullptr)
	{
		m_player = FindGO<Player>("player");
	}
	if (m_nest == nullptr)
	{
		m_nest = FindGO<Nest>("nest");
	}
	if (m_stage == nullptr)
	{
		m_stage = FindGO<Stage>("stage");
	}
	UpdateTarget();
	Vector3 targetPosition;	//目指す位置。
	float stopDistance;		//止まる距離。
	if (m_isTargetPlayer)
	{
		//遠いときか、間に木や岩があるときは、地図を見て進む。
		if (GetDistanceToPlayer() > PLAYER_DIRECT_DISTANCE|| !m_stage->GetGridMap().IsLineOpen(m_position, m_player->GetPosition(), PLAYER_IGNORE_RADIUS))
		{
			//リスから遠いうちは、地図を見て、木や岩をよけた次のマスを目指す。
			targetPosition = m_stage->GetGridMap().GetNextPosition(EnDistanceMap::Player, m_position);
			stopDistance = 0.0f;
		}
		else
		{
			//近くまで来たら、リスそのものを目指して噛む。
			targetPosition = m_player->GetPosition();
			stopDistance = STOP_DISTANCE;
		}
	}
	else
	{
		if (GetDistanceToNest() > NEST_STOP_DISTANCE|| !m_stage->GetGridMap().IsLineOpen(m_position, m_nest->GetPosition(), NEST_STOP_DISTANCE))
		{
			//巣から遠いうちは、地図を見て、木や岩をよけた次のマスを目指す。止まらずに進み続ける。
			targetPosition = m_stage->GetGridMap().GetNextPosition(EnDistanceMap::Nest, m_position);
			stopDistance = 0.0f;
		}
		else
		{
			//巣の近くまで来たら、巣そのものを目指す。ここで止まって噛む。
			targetPosition = m_nest->GetPosition();
			stopDistance = NEST_STOP_DISTANCE;
		}
	}

	//ヘビから目標への向きと距離を求める。上下は無視する。
//Move は距離だけでなく向きも使うので、ここで計算する。
	Vector3 toTarget = targetPosition - m_position;
	toTarget.y = 0.0f;
	float distance = toTarget.Length();
	toTarget.Normalize();
	//近づきすぎていなければ、目標の方へ進む。
	if (distance > stopDistance)
	{
		m_position += toTarget * SNAKE_SPEED * g_gameTime->GetFrameDeltaTime();
		//進んでいる間だけ、地面から砂ぼこりを出す。toTarget は進む向きなので、引くと後ろになる。
		Vector3 dustPosition = m_position - toTarget * DUST_BACK_DISTANCE;
		PlayDustByTimer(m_dustTimer, DUST_INTERVAL, dustPosition, DUST_RADIUS);
	}
	//止まっていても、頭を目標の方へ向ける。
	m_rotation.SetRotationYFromDirectionXZ(toTarget);
	
	
}
void Snake::OnDead()
{
	AcornItem* acornItem = NewGO<AcornItem>(0,"acornItem");
	acornItem->SetPosition(m_position);

}
bool Snake::CanAttack()
{
	if (m_player == nullptr)
	{
		return false;
	}
	if (!m_isTargetPlayer)
	{
		return GetDistanceToNest() <= NEST_ATTACK_RANGE;
	}
	//前の四角の中にリスがいれば、攻撃を始めてよい。
	return IsInFrontBox(m_player->GetPosition(), ATTACK_WIDTH, ATTACK_RANGE) && IsPlayerInReachHeight();
}
void Snake::OnAttackStart()
{
	//リスを狙っているときだけ、噛む範囲を前の四角で見せる。巣を噛むときは出さない。
	if (m_isTargetPlayer)
	{
		PlayBoxEffect(EnEffectType::DangerBite, m_position, m_rotation, ATTACK_WIDTH, ATTACK_RANGE);
	}
}
float Snake::GetDistanceToPlayer()
{
	Vector3 toPlayer = m_player->GetPosition() - m_position;
	toPlayer.y = 0.0f;
	return toPlayer.Length();
}
float Snake::GetDistanceToNest()
{
	Vector3 toNest = m_nest->GetPosition() - m_position;
	toNest.y = 0.0f;
	return toNest.Length();
}
void Snake::UpdateTarget()
{
	//リスまでの距離を高さを含めて求める
	Vector3 toPlayer = m_player->GetPosition() - m_position;
	float distance = toPlayer.Length();
	//リスとの高さの差。上でも下でも同じに扱うので、fabsfでマイナスをとる。
	float height = fabsf(toPlayer.y);
	//巣が壊れているか。リスが近ければ、リスを狙う
	if (m_nest->IsBroken() || (distance <= CHASE_DISTANCE&&height<=CHACE_HEIGHT))
	{
		m_isTargetPlayer = true;
	}
	//それ以外は巣を狙う
	else
	{
		m_isTargetPlayer = false;
	}
}
bool Snake::IsPlayerInReachHeight()
{
	//ヘビとリスの高さの差。リスが上でも下でも同じに扱うので、fabsfでマイナスをとる。
	float height = fabsf(m_player->GetPosition().y - m_position.y);
	return height <= ATTACK_HEIGHT;
}
float Snake::GetDistanceToBody(const Vector3& point) const
{
	//体は、足元から頭まで縦に立っている。その縦の線の上で、point に一番近い点を探す。
	//縦の線なので、一番近いのは point と同じ高さの点。ただし線のはしより先へは行かない。
	float height = point.y - m_position.y;
	if (height > HIT_BODY_HEIGHT)
	{
		height = HIT_BODY_HEIGHT;
	}
	if (height < 0.0f)
	{
		height = 0.0f;
	}
	Vector3 nearest = m_position;
	nearest.y += height;
	return (point - nearest).Length();
}
