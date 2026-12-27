#include "stdafx.h"
#include "Nest.h"
#include"player.h"
#include"Stage.h"
#include "SoundType.h"
namespace
{
	const int NEST_MAX_HP = 500;

	const float REFILL_RANGE = 180.0f;	//補充できる、木の中心からの横の距離。
	const float REFILL_TIME = 2.0f;		//補充までにかかる時間。
	const float NEST_RADIUS = 100.0f;	//巣の木の幹の太さ（半径）。地図に書きこむのに使う。
}
bool Nest::Start()
{
	//穴は木の+Z側にある。リスの方へ向けるため、180度回す。
	m_rotation.SetRotationDeg(Vector3::Up, 180.0f);
	m_modelRender.Init("Assets/modelData/nestTree.tkm", nullptr, 0, enModelUpAxisY);
	m_brokenRender.Init("Assets/modelData/nestTree_broken.tkm", nullptr, 0, enModelUpAxisY);
	m_modelRender.SetPosition(m_position);
	m_modelRender.SetRotation(m_rotation);
	m_modelRender.Update();
	m_brokenRender.SetPosition(m_position);
	m_brokenRender.SetRotation(m_rotation);
	m_brokenRender.Update();
	//当たり判定の形を読む。描画はしないが、見た目と同じ位置と向きにする。
	m_colliderRender.Init("Assets/modelData/nestTree_collider.tkm", nullptr, 0, enModelUpAxisY);
	m_colliderRender.SetPosition(m_position);
	m_colliderRender.SetRotation(m_rotation);
	m_colliderRender.Update();
	//読んだ形から当たり判定を作る。
	m_physics.CreateFromModel(m_colliderRender.GetModel(), m_colliderRender.GetModel().GetWorldMatrix());
	//地図に巣の幹を書きこんで、巣までの距離の地図を作る。Stageは巣より先に作っているので、もうある。
	GridMap& gridMap = FindGO<Stage>("stage")->GetGridMap();
	gridMap.SetCircle(m_position, NEST_RADIUS, EnCellType::Climbable);
	gridMap.BuildDistanceMap(EnDistanceMap::Nest, m_position, NEST_RADIUS);
	m_player = FindGO<Player>("player");
	m_hp = NEST_MAX_HP;
	return true;
}
void Nest::Update()
{
	Vector3 toPlayer = m_player->GetPosition() - m_position;	//\木からリスへの向き。
	toPlayer.y = 0;
	float distance = toPlayer.Length();
	if (distance <= REFILL_RANGE)
	{
		m_refillTimer += g_gameTime->GetFrameDeltaTime();
		if (m_refillTimer >= REFILL_TIME)
		{
			//もう満タンのときは、音を鳴らさない。巣のそばにいるだけで鳴り続けるのを防ぐ。
			if (m_player->GetAmmo() < m_player->GetMaxAmmo())
			{
				PlaySE(EnSoundType::Refill);
			}
			m_player->RefillAmmo();
			m_refillTimer = 0.0f;
		}
	}
	else
	{
		m_refillTimer = 0.0f;
	}
	m_modelRender.Update();
	m_brokenRender.Update();
}
void Nest::Render(RenderContext& rc)
{
	if (!IsBroken())
	{
		m_modelRender.Draw(rc);
	}
	else
	{
		m_brokenRender.Draw(rc);
	}
}
void Nest::SetPosition(const Vector3& position)
{
	m_position = position;
}
void Nest::Damage(int damage)
{
	if (IsBroken())
	{
		
		return;
	}
	
	m_hp -= damage;
	PlaySE(EnSoundType::NestDamage);
	if (m_hp < 0)
	{
		m_hp = 0;
	}
}
bool Nest::IsBroken()const
{
	return m_hp <= 0;
}
const Vector3& Nest::GetPosition() const
{
	return m_position;
}
int Nest::GetHp()
{
	return m_hp;
}
int Nest::GetMaxHp()
{
	return NEST_MAX_HP;
}
void Nest::UpdateDistanceMap()
{
	GridMap& gridMap = FindGO<Stage>("stage")->GetGridMap();
	gridMap.BuildDistanceMap(EnDistanceMap::Nest, m_position, NEST_RADIUS);
}
