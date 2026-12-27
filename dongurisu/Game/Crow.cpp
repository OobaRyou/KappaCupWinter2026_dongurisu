#include "stdafx.h"
#include "Crow.h"
#include "player.h"
#include"Dropping.h"
#include "AcornItem.h"
#include "EffectType.h"
#include "SoundType.h"
namespace
{
	const int DIVE_DAMAGE = 15;		//急降下のダメージ。
	const int DROP_BURST_NUM = 3;	//1回の連射で落とす数。
	const int ACORN_DROP_NUM = 3;	//倒したときに落とすどんぐりの数。
	const int CROW_MAX_HP = 10;		//最大の体力。

	const float CIRCLE_RADIUS = 400.0f;			//旋回の半径。
	const float CIRCLE_HEIGHT = 300.0f;			//旋回の高さ。
	const float CIRCLE_SPEED = 0.8f;			//旋回の速さ。
	const float CIRCLE_TIME = 5.0f;				//旋回する時間(秒)。これがたつと予告に入る。
	const float WARNING_TIME = 1.0f;			//予告の時間(秒)。上がりながら助走をつける。
	const float WARNING_RISE_SPEED = 150.0f;	//予告中に上がる速さ。
	const float WARNING_BACK_SPEED = 100.0f;	//予告中に、リスから離れる速さ（助走）。
	const float DIVE_SPEED = 700.0f;			//急降下の横の速さ。
	const float DIVE_HIT_WIDTH = 100.0f;		//急降下が当たる四角の、横の幅。
	const float DIVE_HIT_LENGTH = 200.0f;		//急降下が当たる四角の、飛ぶ向きの長さ。
	const float DIVE_HIT_HEIGHT = 50.0f;		//急降下が当たる、カラスとの高さの差。これより高さが離れていれば当たらない。
	const float DIVE_LOW_HEIGHT = 20.0f;		//一番低い所の、リスの足元からの高さ。
	const float DIVE_MIN_DISTANCE = 1.0f;		//目標までの距離の最小。真上にいても0で割らないため。
	const float RISE_SPEED = 300.0f;			//上昇の速さ。
	const float RISE_END_DISTANCE = 10.0f;		//戻り先までこの距離になったら旋回に戻る。
	const float DROP_BURST_INTERVAL = 0.2f;		//連射の中の、1発ごとの間かく(秒)。
	const float DROP_REST_TIME = 2.0f;			//連射が終わってから、次の連射までの休み(秒)。
	const float FALL_GRAVITY = 1500.0f;			//倒れて落ちるときの重力。
	const float DEAD_GROUND_HEIGHT = 0.0f;		//倒れて落ちる地面の高さ。
	const float ACORN_SPREAD = 30.0f;			//どんぐりを散らす距離。

	const Vector3 CIRCLE_CENTER = Vector3(0.0f, 0.0f, 400.0f);	//旋回の中心。
}
Crow::Crow()
{
	m_scale = 10.0f;
	m_hp = CROW_MAX_HP;
}
int Crow::GetMaxHp() const
{
	return CROW_MAX_HP;
}
void Crow::Update()
{
	//撃たれてもひるまずに飛び続ける。Enemy はダメージ中に Move を呼ばないので、
	//連射で当て続けると空中で止まったままになってしまうため。
	if (m_state == EnState::Damage)
	{
		m_state = EnState::Move;
	}
	//倒れたら、地面まで落とす。Enemy は倒れている間 Move を呼ばないので、ここで動かす。
	if (IsDead() && !m_isLanded)
	{
		float deltaTime = g_gameTime->GetFrameDeltaTime();
		m_fallSpeed += FALL_GRAVITY * deltaTime;
		m_position.y -= m_fallSpeed * deltaTime;
		//地面に着いたら止めて、どんぐりを落とす。
		if (m_position.y <= DEAD_GROUND_HEIGHT)
		{
			m_position.y = DEAD_GROUND_HEIGHT;
			m_isLanded = true;
			PlaySE(EnSoundType::Thud);
			DropAcorns();
		}
	}
	//アニメーションや、倒れたあとに消す処理は Enemy にまかせる。
	Enemy::Update();
}
const char* Crow::GetModelFilePath()
{
	return"Assets/modelData/crow.tkm";
}
const char* Crow::GetAnimationFilePath(EnState state)
{
	switch (state)
	{
	case EnState::Idle:   return "Assets/modelData/crow_glide.tka";	//予告で止まったときに鳴く。
	case EnState::Move:   return "Assets/modelData/crow_flyStraight.tka";
	case EnState::Attack: return "Assets/modelData/crow_peck.tka";			//今は使わない。
	case EnState::Damage: return "Assets/modelData/crow_flyStraight.tka";	//空中で長く止まらないように、飛ぶアニメのままにする。
	case EnState::Dead:   return "Assets/modelData/crow_die.tka";
	}
	return nullptr;
}
void Crow::Move()
{
	//リスを最初の一回だけ探す。
	if (m_player == nullptr)
	{
		m_player = FindGO<Player>("player");
	}
	m_stateTimer += g_gameTime->GetFrameDeltaTime();
	switch(m_crowState)
	{
	case EnCrowState::Circling:
		UpdateCircling();
		break;
	case EnCrowState::Warning:
		UpdateWarning();
		break;
	case EnCrowState::Diving:
		UpdateDiving();
		break;
	case EnCrowState::Rising:
		UpdateRising();
		break;
	}
}
void Crow::UpdateCircling()
{
	//角度を少しずつ増やして、巣の上を円をかいて回る。
	m_circleAngle += CIRCLE_SPEED * g_gameTime->GetFrameDeltaTime();
	m_position.x = CIRCLE_CENTER.x + cosf(m_circleAngle) * CIRCLE_RADIUS;
	m_position.y = CIRCLE_HEIGHT;
	m_position.z = CIRCLE_CENTER.z + sinf(m_circleAngle) * CIRCLE_RADIUS;
	//円にそって進む向き（角度で微分した向き）を向く。
	Vector3 forward(-sinf(m_circleAngle), 0.0f, cosf(m_circleAngle));
	m_rotation.SetRotationYFromDirectionXZ(forward);

	// フンをプレイヤーに向けて連射する。
	m_dropTimer += g_gameTime->GetFrameDeltaTime();

	float waitTime = DROP_BURST_INTERVAL;

	if (m_dropCount == 0)
	{
		waitTime = DROP_REST_TIME;
	}

	if (m_dropTimer >= waitTime)
	{
		m_dropTimer = 0.0f;

		// 発射する瞬間のプレイヤーの位置を取得。
		Vector3 targetPosition = m_player->GetPosition() + Vector3::Up * 10.0f;

		// カラスから目標位置への方向を計算。
		Vector3 dropDirection = targetPosition - m_position;
		dropDirection.Normalize();

		// フンを発射。
		Dropping* dropping = NewGO<Dropping>(0, "dropping");
		dropping->Init(m_position, dropDirection);

		m_dropCount++;

		// 3発撃ったら連射数をリセット。
		if (m_dropCount >= DROP_BURST_NUM)
		{
			m_dropCount = 0;
		}
	}
	//一定時間たったら予告へ。
	if (m_stateTimer >= CIRCLE_TIME)
	{
		ChangeCrowState(EnCrowState::Warning);
	}
}
void Crow::UpdateWarning()
{
	//リスへの横の向き。
	Vector3 toPlayer = m_player->GetPosition() - m_position;
	toPlayer.y = 0.0f;
	if (toPlayer.Length() > 0.0f)
	{
		toPlayer.Normalize();
		m_rotation.SetRotationYFromDirectionXZ(toPlayer);
	}
	//リスの方を向いたまま、上へ上がりながら後ろへ下がる（助走）。
	float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_position.y += WARNING_RISE_SPEED * deltaTime;
	m_position -= toPlayer * WARNING_BACK_SPEED * deltaTime;

	//予告の間は、うすい四角がリスについていく。急降下を始めたら、四角はそこで止まる。
	if (m_diveEffect == nullptr)
	{
		//予告が始まったときに1回だけ鳴いて、急降下が来ることを音でも知らせる。
		PlaySE(EnSoundType::CrowCry);
		m_diveEffect = PlayBoxEffect(EnEffectType::DangerDive, m_player->GetPosition(), m_rotation, DIVE_HIT_WIDTH, DIVE_HIT_LENGTH);
	}
	m_diveEffect->SetPosition(GetDiveBoxStart(m_player->GetPosition(), toPlayer) + Vector3::Up * EFFECT_HEIGHT);
	m_diveEffect->SetRotation(m_rotation);

	if (m_stateTimer >= WARNING_TIME)
	{
		StartDive();
	}
}
void Crow::UpdateDiving()
{
	m_diveMoved += DIVE_SPEED * g_gameTime->GetFrameDeltaTime();
	//目標からの横の位置。マイナスはリスの手前、プラスは通り過ぎた後。
	float fromTarget = m_diveMoved - m_diveStartDistance;
	//手前の端が-1、目標の真上が0、反対側の端が+1。
	float rate = fromTarget / m_diveStartDistance;
	//横は目標を通る直線の上。高さは rate の2乗で U 字にする。
	float lowestHeight = m_diveTarget.y + DIVE_LOW_HEIGHT;
	m_position = m_diveTarget + m_diveDirection * fromTarget;
	m_position.y = lowestHeight + (m_diveStartHeight - lowestHeight) * rate * rate;
	m_rotation.SetRotationYFromDirectionXZ(m_diveDirection);

	//濃い四角を、カラスが目標へ近づいた分だけのばす。目標の真上に来たときに、いっぱいになる。
	if (m_diveFillEffect != nullptr)
	{
		float fillRate = m_diveMoved / m_diveStartDistance;
		if (fillRate > 1.0f)
		{
			fillRate = 1.0f;
		}
		m_diveFillEffect->SetScale(GetBoxEffectScale(DIVE_HIT_WIDTH, DIVE_HIT_LENGTH * fillRate));
	}
	//目標の真上に来た瞬間に、四角の中にリスがいればダメージ。1回の急降下で1回だけ。
	if (!m_isDiveHit && fromTarget >= 0.0f)
	{
		m_isDiveHit = true;
		StopDiveEffect();
		float height = fabsf(m_player->GetPosition().y - m_position.y);
		if (IsInBox(GetDiveBoxStart(m_diveTarget, m_diveDirection), m_player->GetPosition(), DIVE_HIT_WIDTH, DIVE_HIT_LENGTH) && height <= DIVE_HIT_HEIGHT)
		{
			m_player->Damage(DIVE_DAMAGE);
		}
	}

	//反対側の、始めたときと同じ高さまで抜けたら、旋回の円へ戻る。
	if (fromTarget >= m_diveStartDistance)
	{
		m_circleAngle = atan2f(m_position.z - CIRCLE_CENTER.z, m_position.x - CIRCLE_CENTER.x);
		ChangeCrowState(EnCrowState::Rising);
	}
}
void Crow::UpdateRising()
{
	//戻り先は、円の上の、今の角度の位置。
	Vector3 returnPosition(
		CIRCLE_CENTER.x + cosf(m_circleAngle) * CIRCLE_RADIUS,
		CIRCLE_HEIGHT,
		CIRCLE_CENTER.z + sinf(m_circleAngle) * CIRCLE_RADIUS
	);
	Vector3 toReturn = returnPosition - m_position;
	float distance = toReturn.Length();

	//着いたら旋回へ。
	if (distance <= RISE_END_DISTANCE)
	{
		m_position = returnPosition;
		ChangeCrowState(EnCrowState::Circling);
		return;
	}
	//戻り先へ進む。ヘビと違って、上下も含めて向かう。
	toReturn.Normalize();
	m_position += toReturn * RISE_SPEED * g_gameTime->GetFrameDeltaTime();
	Vector3 forward = toReturn;
	forward.y = 0.0f;
	m_rotation.SetRotationYFromDirectionXZ(forward);
}
void Crow::DropAcorns()
{
	//まわりに少しずつ散らして置く。全部同じ所だと重なって1個に見えるため。
	for (int i = 0; i < ACORN_DROP_NUM; i++)
	{
		float angle = Math::PI2 * i / ACORN_DROP_NUM;
		Vector3 offset(cosf(angle) * ACORN_SPREAD, 0.0f, sinf(angle) * ACORN_SPREAD);
		AcornItem* acornItem = NewGO<AcornItem>(0, "acornItem");
		acornItem->SetPosition(m_position + offset);
	}
}
void Crow::Attack()
{
	//カラスの攻撃は Move の中で自分で管理するので、何もしない。
}
void Crow::OnDead()
{
	//予告や急降下の途中で倒されたら、四角だけ残らないように消す。
	StopDiveEffect();
}
void Crow::StopDiveEffect()
{
	if (m_diveEffect != nullptr)
	{
		m_diveEffect->Stop();
		m_diveEffect = nullptr;
	}
	if (m_diveFillEffect != nullptr)
	{
		m_diveFillEffect->Stop();
		m_diveFillEffect = nullptr;
	}
}
Vector3 Crow::GetDiveBoxStart(const Vector3& target, const Vector3& direction) const
{
	return target - direction * (DIVE_HIT_LENGTH * 0.5f);
}
bool Crow::CanAttack()
{
	//Enemy の攻撃の仕組みは使わない。
	return false;
}
void Crow::ChangeCrowState(EnCrowState state)
{
	m_crowState = state;
	m_stateTimer = 0.0f;
}
void Crow::StartDive()
{
	//今のリスの位置を、通り抜ける目標にする。このあとリスが動いても追いかけない。
	m_diveTarget = m_player->GetPosition();
	Vector3 toTarget = m_diveTarget - m_position;
	toTarget.y = 0.0f;
	m_diveStartDistance = toTarget.Length();
	if (m_diveStartDistance < DIVE_MIN_DISTANCE)
	{
		m_diveStartDistance = DIVE_MIN_DISTANCE;
	}
	toTarget.Normalize();
	m_diveDirection = toTarget;
	m_diveStartHeight = m_position.y;
	m_diveMoved = 0.0f;
	m_isDiveHit = false;
	//濃い四角を、長さ0から始める。のばすのは UpdateDiving。
	//四角のエフェクトは6秒続く。予告1秒と急降下（長くても約3秒）を足しても短いので、使っている間に消えることはない。
	m_diveFillEffect = PlayBoxEffect(EnEffectType::DangerDiveFill, GetDiveBoxStart(m_diveTarget, m_diveDirection), m_rotation, DIVE_HIT_WIDTH, 0.0f);
	PlaySE(EnSoundType::CrowDive);
	ChangeCrowState(EnCrowState::Diving);
}
Enemy::EnState Crow::GetAnimationState()
{
	if (m_state == EnState::Move && m_crowState == EnCrowState::Diving)
	{
		return EnState::Idle;
	}
	return m_state;
}
