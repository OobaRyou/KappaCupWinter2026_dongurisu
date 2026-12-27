#include "stdafx.h"
#include "Bear.h"
#include "player.h"
#include "Nest.h"
#include "Stage.h"
#include "EffectType.h"
#include "SoundType.h"
namespace
{
	//アニメーション1つ分のデータ。
	struct BearAnimationData
	{
		const char* filePath;	//ファイルの場所。
		bool isLoop;			//くり返すか。
	};

	const int BEAR_MAX_HP = 300;	//最大体力。
	const int SWIPE_DAMAGE = 20;	//ひっかきのダメージ。
	const int AREA_DAMAGE = 15;		//まわりたたきのダメージ。
	const int NEST_DAMAGE = 30;		//巣へのダメージ。
	const int STAGGER_DAMAGE = 30;	//これだけダメージがたまったら、ひるむ。
	const int ANGER_DAMAGE = 50;	//巣を攻撃中にこれだけダメージがたまったら、怒ってリスを追う。

	const float BEAR_SCALE = 1.0;					//大きさ。出してから目で合わせる。
	const float ANIMATION_INTERPOLATE_TIME = 0.2f;	//アニメーションを切り替えるときの補間時間。
	const float WALK_SPEED = 120.0f;				//巣へ歩く速さ。
	const float CHASE_SPEED = 180.0f;				//リスを追う速さ。
	const float NOTICE_DISTANCE = 400.0f;			//リスがこれより近いと、リスをおう。
	const float GIVE_UP_DISTANCE = 600.0f;			//リスがこれより遠くなると巣へ注意を向ける。
	const float ATTACK_RANGE = 200.0f;				//リスがこれより近いと攻撃の予告に入る。
	const float ATTACK_HEIGHT = 100.0f;				//攻撃の届く高さ。
	const float NEST_STOP_DISTANCE = 250.0f;		//巣からこの距離で立ち止まって、巣を攻撃する。
	const float WARNING_TIME = 0.8f;				//ひっかきの予告の時間。
	const float AREA_WARNING_TIME = 0.8f;			//回りたたきの予告の時間。広いので長めにする。
	const float HIT_TIME = 0.5f;					//攻撃を始めてから当たるまでの時間。
	const float SWIPE_RANGE = 220.0f;				//ひっかきが前へ届く長さ。
	const float SWIPE_WIDTH = 200.0f;				//ひっかきが届く横の幅。
	const float AREA_RADIUS = 250.0f;				//回りたたきの半径。
	const float STAGGER_INTERVAL = 6.0f;			//一度ひるんだら、この時間（秒）は次のひるみをためない。ひるみ続けて何もできなくなるのを防ぐ。
	const float ANGER_TIME = 8.0f;					//怒ってリスを追い続ける時間（秒）。
	const float MIN_DISTANCE = 1.0f;				//これより近い目標には向きを変えない。0で割らないため。
	const float BODY_RADIUS = 80.0f;				//体の半径。巣の木の幹にぶつかる大きさ。
	//岩にぶつかるときの体の半径。地図の道はマス（50）単位で岩のすぐ横を通るので、
	//これより大きいと、岩に押しもどされ続けて動けなくなる場所ができる。
	const float ROCK_BODY_RADIUS = 50.0f;
	const float NEST_TRUNK_RADIUS = 100.0f;			//巣の木の幹の半径。Nest.cpp の NEST_RADIUS と同じにする。
	const float MOVE_LIMIT_RADIUS = 1070.0f;		//ステージのまん中から離れてよい距離。遊ぶ場所の半径1150から、体の半径を引いた値。
	const float NEST_PRIORITY_DISTANCE = 450.0f;	//巣がこれより近いと、リスより巣をねらう。
	//弾が当たる体の形（カプセル）。モデルの大きさ（高さ約180、幅約120、前後約270）に合わせてある。
	const float HIT_BODY_HEIGHT = 90.0f * BEAR_SCALE;	//足元から、体のまん中の線までの高さ。
	const float HIT_BODY_FRONT = 95.0f * BEAR_SCALE;	//座標から、線の前のはしまでの長さ。
	const float HIT_BODY_BACK = 55.0f * BEAR_SCALE;		//座標から、線の後ろのはしまでの長さ。
	const float HIT_BODY_RADIUS = 60.0f * BEAR_SCALE;	//体の太さ（線から表面までの距離）。

	const char* WARNING_EFFECT_NAME = "bearWarning";	//予告のエフェクトの名前。FindGO で探すときに使う。
	//クマのアニメーション。EnBearAnimation と同じ順に並べる。
	const BearAnimationData BEAR_ANIMATIONS[] =
	{
		{ "Assets/modelData/bear_battleidle.tka", true },	//Idle。
		{ "Assets/modelData/bear_walk.tka", true },			//Walk。
		{ "Assets/modelData/bear_battlewalk.tka", true },	//BattleWalk。
		{ "Assets/modelData/bear_agr.tka", false },			//Roar。
		{ "Assets/modelData/bear_attackr.tka", false },		//SwipeRight。
		{ "Assets/modelData/bear_attackl.tka", false },		//SwipeLeft。
		{ "Assets/modelData/bear_attackaoe.tka", false },	//Area。
		{ "Assets/modelData/bear_hit.tka", false },			//Hit。
		{ "Assets/modelData/bear_death.tka", false },		//Death。
	};
}

Bear::Bear()
{
	m_scale = BEAR_SCALE;
	m_hp = BEAR_MAX_HP;
	m_lastHp = BEAR_MAX_HP;
}

bool Bear::Start()
{
	//Enemy::Start は5個のアニメしか読まないので、クマは自分で読む。
	for (int i = 0; i < static_cast<int>(EnBearAnimation::Num); i++)
	{
		m_bearClips[i].Load(BEAR_ANIMATIONS[i].filePath);
		m_bearClips[i].SetLoopFlag(BEAR_ANIMATIONS[i].isLoop);
	}
	m_modelRender.Init(GetModelFilePath(), m_bearClips, static_cast<int>(EnBearAnimation::Num), enModelUpAxisY);
	m_modelRender.SetScale(m_scale, m_scale, m_scale);

	m_player = FindGO<Player>("player");
	m_nest = FindGO<Nest>("nest");
	m_stage = FindGO<Stage>("stage");

	//巣の方を向いてほえる。
	TurnTo(m_nest->GetPosition());
	ChangeBearState(EnBearState::Appear);
	PlaySE(EnSoundType::BearRoar);

	m_modelRender.SetPosition(m_position);
	m_modelRender.SetRotation(m_rotation);
	return true;
}

void Bear::Update()
{
	//Enemy::Damage は当たるたびに Damage 状態にするが、クマは自分の状態で動くのでもどす。
	if (m_state == EnState::Damage)
	{
		m_state = EnState::Move;
	}
	//倒れたら、倒れる状態にする（1回だけ）。
	if (IsDead() && m_bearState != EnBearState::Dead)
	{
		ChangeBearState(EnBearState::Dead);
		PlaySE(EnSoundType::BearDown);
	}
	UpdateStagger();

	m_stateTimer += g_gameTime->GetFrameDeltaTime();
	switch (m_bearState)
	{
	case EnBearState::Appear:
		UpdateAppear();
		break;
	case EnBearState::Walk:
		UpdateWalk();
		break;
	case EnBearState::Chase:
		UpdateChase();
		break;
	case EnBearState::Warning:
		UpdateWarning();
		break;
	case EnBearState::Attack:
		UpdateAttack();
		break;
	case EnBearState::NestAttack:
		UpdateNestAttack();
		break;
	case EnBearState::Stagger:
		UpdateStaggerState();
		break;
	case EnBearState::Dead:
		//倒れても消さない。Game が IsDead を見てクリアにする。
		break;
	}

	m_modelRender.PlayAnimation(static_cast<int>(GetBearAnimation()), ANIMATION_INTERPOLATE_TIME);
	m_modelRender.SetPosition(m_position);
	m_modelRender.SetRotation(m_rotation);
	m_modelRender.Update();
}

int Bear::GetMaxHp() const
{
	return BEAR_MAX_HP;
}

float Bear::GetDistanceToBody(const Vector3& point) const
{
	//体のまん中を、おしりから頭へ通る線を考える。
	Vector3 center = m_position;
	center.y += HIT_BODY_HEIGHT;
	//線の上で、point に一番近い点を探す。線のはしより先へは行かない。
	float along = (point - center).Dot(m_forward);
	if (along > HIT_BODY_FRONT)
	{
		along = HIT_BODY_FRONT;
	}
	if (along < -HIT_BODY_BACK)
	{
		along = -HIT_BODY_BACK;
	}
	Vector3 nearest = center + m_forward * along;
	//線までの距離から体の太さを引くと、表面までの距離になる。
	float distance = (point - nearest).Length() - HIT_BODY_RADIUS;
	if (distance < 0.0f)
	{
		return 0.0f;
	}
	return distance;
}

void Bear::ChangeBearState(EnBearState state)
{
	//ひるんだり倒れたりしたら攻撃しないので、予告を消す。
	if (state == EnBearState::Stagger || state == EnBearState::Dead)
	{
		EffectEmitter* effect = FindGO<EffectEmitter>(WARNING_EFFECT_NAME);
		if (effect != nullptr)
		{
			effect->Stop();
		}
	}
	m_bearState = state;
	m_stateTimer = 0.0f;
	m_isAttackHit = false;
}

void Bear::UpdateStagger()
{
	if (m_staggerWaitTimer > 0.0f)
	{
		m_staggerWaitTimer -= g_gameTime->GetFrameDeltaTime();
	}
	if (m_angerTimer > 0.0f)
	{
		m_angerTimer -= g_gameTime->GetFrameDeltaTime();
	}
	//前のフレームから減った体力が、このフレームに受けたダメージ。
	int damage = m_lastHp - m_hp;
	m_lastHp = m_hp;
	if (damage <= 0)
	{
		return;
	}
	//撃たれたら、巣へ歩くのをやめてリスを追う。巣の近くでは、巣をねらい続ける。
	//遠すぎるリスや木の上のリスは追えないので、そのまま歩く。追おうとすると、撃たれるたびに足が止まる。
	float height = fabsf(m_player->GetPosition().y - m_position.y);
	bool canChase = GetDistanceToPlayer() <= GIVE_UP_DISTANCE && height <= ATTACK_HEIGHT;
	if (m_bearState == EnBearState::Walk && GetDistanceToNest() > NEST_PRIORITY_DISTANCE && canChase)
	{
		ChangeBearState(EnBearState::Chase);
	}
	//巣を攻撃中に撃たれ続けたら、怒ってしばらくリスを追う。
	if (m_bearState == EnBearState::NestAttack && canChase)
	{
		m_angerDamage += damage;
		if (m_angerDamage >= ANGER_DAMAGE)
		{
			m_angerDamage = 0;
			m_angerTimer = ANGER_TIME;
			ChangeBearState(EnBearState::Chase);
		}
	}
	//登場中・ひるみ中・倒れたあとは、ためない。
	if (m_bearState == EnBearState::Appear || m_bearState == EnBearState::Stagger || m_bearState == EnBearState::Dead)
	{
		return;
	}
	//ひるんだばかりのときは、ためない。
	if (m_staggerWaitTimer > 0.0f)
	{
		return;
	}
	//ボスなので1発ごとにはひるまず、たまったらひるむ。
	m_staggerDamage += damage;
	if (m_staggerDamage >= STAGGER_DAMAGE)
	{
		m_staggerDamage = 0;
		m_staggerWaitTimer = STAGGER_INTERVAL;
		ChangeBearState(EnBearState::Stagger);
	}
}

void Bear::UpdateAppear()
{
	//ほえ終わったら、巣へ歩き出す。
	if (!m_modelRender.IsPlayingAnimation())
	{
		ChangeBearState(EnBearState::Walk);
	}
}

void Bear::UpdateWalk()
{
	float nestDistance = GetDistanceToNest();
	//巣に着いたら、リスがいても巣をたたく。右手から始める。
	if (nestDistance <= NEST_STOP_DISTANCE)
	{
		m_attackKind = EnAttackKind::SwipeRight;
		ChangeBearState(EnBearState::NestAttack);
		return;
	}
	//近くて、攻撃が届く高さにいるリスを追う。
	//巣の近くでは追わない。UpdateChase が巣の近くで Walk にもどすので、追うと行ったり来たりして動けなくなる。
	float height = fabsf(m_player->GetPosition().y - m_position.y);
	if (nestDistance > NEST_PRIORITY_DISTANCE && GetDistanceToPlayer() <= NOTICE_DISTANCE && height <= ATTACK_HEIGHT)
	{
		ChangeBearState(EnBearState::Chase);
		return;
	}
	//地図を見て、木や岩をよけた次のマスを目指す。
	Vector3 nextPosition = m_stage->GetGridMap().GetNextPosition(EnDistanceMap::Nest, m_position);
	MoveTo(nextPosition, WALK_SPEED);
}

void Bear::UpdateChase()
{
	//追っているうちに巣の近くまで来たら、リスをやめて巣をねらう。怒っている間は、巣の近くでもリスを追う。
	if (m_angerTimer <= 0.0f && GetDistanceToNest() <= NEST_PRIORITY_DISTANCE)
	{
		ChangeBearState(EnBearState::Walk);
		return;
	}
	//リスが遠くなったか、木の上など届かない高さに逃げたら、巣へもどる。
	float height = fabsf(m_player->GetPosition().y - m_position.y);
	if (GetDistanceToPlayer() > GIVE_UP_DISTANCE || height > ATTACK_HEIGHT)
	{
		ChangeBearState(EnBearState::Walk);
		return;
	}
	//攻撃が届く距離まで来たら、どの攻撃をするかくじで決めて、予告に入る。
	if (GetDistanceToPlayer() <= ATTACK_RANGE)
	{
		m_attackKind = static_cast<EnAttackKind>(rand() % static_cast<int>(EnAttackKind::Num));
		ChangeBearState(EnBearState::Warning);
		ShowWarningEffect();
		return;
	}
	MoveTo(m_player->GetPosition(), CHASE_SPEED);
}

void Bear::UpdateWarning()
{
	//予告の間は、リスの方を向き続ける。
	TurnTo(m_player->GetPosition());
	//四角もクマの向きに合わせて回す。エフェクトは終わると自分で消えるので、毎回探して、あるときだけ回す。
	EffectEmitter* effect = FindGO<EffectEmitter>(WARNING_EFFECT_NAME);
	if (effect != nullptr)
	{
		effect->SetRotation(m_rotation);
	}
	float warningTime = WARNING_TIME;
	if (m_attackKind == EnAttackKind::Area)
	{
		warningTime = AREA_WARNING_TIME;
	}
	if (m_stateTimer >= warningTime)
	{
		ChangeBearState(EnBearState::Attack);
	}
}

void Bear::UpdateAttack()
{
	//攻撃中は向きを変えない。横や後ろに回ればよけられる。
	if (!m_isAttackHit && m_stateTimer >= HIT_TIME)
	{
		m_isAttackHit = true;
		//当たっても外れても、手を振る瞬間に音を鳴らす。
		if (m_attackKind == EnAttackKind::Area)
		{
			PlaySE(EnSoundType::BearSlam);
		}
		else
		{
			PlaySE(EnSoundType::BearSwipe);
		}
		HitAttack();
	}
	if (m_stateTimer >= HIT_TIME && !m_modelRender.IsPlayingAnimation())
	{
		ChangeBearState(EnBearState::Chase);
	}
}

void Bear::UpdateNestAttack()
{
	TurnTo(m_nest->GetPosition());
	if (!m_isAttackHit && m_stateTimer >= HIT_TIME)
	{
		m_isAttackHit = true;
		PlaySE(EnSoundType::BearSwipe);
		m_nest->Damage(NEST_DAMAGE);
	}
	if (m_stateTimer >= HIT_TIME && !m_modelRender.IsPlayingAnimation())
	{
		//左右の手を交互に使う。同じアニメだと、エンジンが最初から再生し直してくれないため。
		if (m_attackKind == EnAttackKind::SwipeRight)
		{
			m_attackKind = EnAttackKind::SwipeLeft;
		}
		else
		{
			m_attackKind = EnAttackKind::SwipeRight;
		}
		ChangeBearState(EnBearState::NestAttack);
	}
}

void Bear::UpdateStaggerState()
{
	//ひるみ終わったら、リスを追う。
	if (!m_modelRender.IsPlayingAnimation())
	{
		ChangeBearState(EnBearState::Chase);
	}
}

void Bear::TurnTo(const Vector3& target)
{
	Vector3 toTarget = target - m_position;
	toTarget.y = 0.0f;
	if (toTarget.Length() < MIN_DISTANCE)
	{
		return;
	}
	toTarget.Normalize();
	m_forward = toTarget;
	m_rotation.SetRotationYFromDirectionXZ(m_forward);
}

void Bear::MoveTo(const Vector3& target, float speed)
{
	TurnTo(target);
	Vector3 toTarget = target - m_position;
	toTarget.y = 0.0f;
	float distance = toTarget.Length();
	if (distance < MIN_DISTANCE)
	{
		return;
	}
	//目標を通りこさないようにする。
	float move = speed * g_gameTime->GetFrameDeltaTime();
	if (move > distance)
	{
		move = distance;
	}
	m_position += m_forward * move;

	//岩と巣の木に重なっていたら、外へ押し出す。
	m_stage->PushOutFromProps(m_position, ROCK_BODY_RADIUS);
	Stage::PushOutFromCircle(m_position, m_nest->GetPosition(), NEST_TRUNK_RADIUS + BODY_RADIUS);
	//外の壁から出ないように、まん中からの距離をおさえる。
	Vector3 fromCenter = m_position;
	fromCenter.y = 0.0f;
	if (fromCenter.Length() > MOVE_LIMIT_RADIUS)
	{
		fromCenter.Normalize();
		m_position.x = fromCenter.x * MOVE_LIMIT_RADIUS;
		m_position.z = fromCenter.z * MOVE_LIMIT_RADIUS;
	}
}

void Bear::HitAttack()
{
	//木の上など、高い所のリスには届かない。
	if (fabsf(m_player->GetPosition().y - m_position.y) > ATTACK_HEIGHT)
	{
		return;
	}
	//まわりたたきは、まわりの円の中なら当たる。
	if (m_attackKind == EnAttackKind::Area)
	{
		if (GetDistanceToPlayer() <= AREA_RADIUS)
		{
			m_player->Damage(AREA_DAMAGE);
		}
		return;
	}
	//ひっかきは、前の四角の中なら当たる。
	if (IsInFrontBox(m_player->GetPosition(), SWIPE_WIDTH, SWIPE_RANGE))
	{
		m_player->Damage(SWIPE_DAMAGE);
	}
}

void Bear::ShowWarningEffect()
{
	//回りたたきは、まわり全部に届くので円。
	if (m_attackKind == EnAttackKind::Area)
	{
		PlayEffect(EnEffectType::DangerCircle, m_position, AREA_RADIUS, WARNING_EFFECT_NAME);
		return;
	}
	//ひっかきは、前の四角。
	PlayBoxEffect(EnEffectType::DangerBox, m_position, m_rotation, SWIPE_WIDTH, SWIPE_RANGE, WARNING_EFFECT_NAME);
}

Bear::EnBearAnimation Bear::GetBearAnimation() const
{
	switch (m_bearState)
	{
	case EnBearState::Appear:
		return EnBearAnimation::Roar;
	case EnBearState::Walk:
		return EnBearAnimation::Walk;
	case EnBearState::Chase:
		return EnBearAnimation::BattleWalk;
	case EnBearState::Warning:
		return EnBearAnimation::Idle;
	case EnBearState::Attack:
		if (m_attackKind == EnAttackKind::SwipeLeft)
		{
			return EnBearAnimation::SwipeLeft;
		}
		if (m_attackKind == EnAttackKind::Area)
		{
			return EnBearAnimation::Area;
		}
		return EnBearAnimation::SwipeRight;
	case EnBearState::NestAttack:
		if (m_attackKind == EnAttackKind::SwipeLeft)
		{
			return EnBearAnimation::SwipeLeft;
		}
		return EnBearAnimation::SwipeRight;
	case EnBearState::Stagger:
		return EnBearAnimation::Hit;
	case EnBearState::Dead:
		return EnBearAnimation::Death;
	}
	return EnBearAnimation::Idle;
}

float Bear::GetDistanceToPlayer() const
{
	Vector3 toPlayer = m_player->GetPosition() - m_position;
	toPlayer.y = 0.0f;
	return toPlayer.Length();
}

float Bear::GetDistanceToNest() const
{
	Vector3 toNest = m_nest->GetPosition() - m_position;
	toNest.y = 0.0f;
	return toNest.Length();
}

const char* Bear::GetModelFilePath()
{
	return "Assets/modelData/bear.tkm";
}

const char* Bear::GetAnimationFilePath(EnState state)
{
	//クマは Start で自分のアニメを読むので使わない。Enemy で必ず書く関数なので残す。
	return nullptr;
}

void Bear::Move()
{
	//クマの移動は Update の中で状態ごとにするので、ここでは何もしない。
}

void Bear::Attack()
{
	//クマの攻撃は時間で当てる（tka に Hit イベントが無い）ので、ここでは何もしない。
}

void Bear::OnDead()
{
	//クリアにするのは Game が IsDead を見て決めるので、ここでは何もしない。
}

bool Bear::CanAttack()
{
	//Enemy の攻撃の仕組みは使わない。
	return false;
}
bool Bear::IsAppearing() const
{
	return m_bearState == EnBearState::Appear;
}

const Vector3& Bear::GetForward() const
{
	return m_forward;
}
