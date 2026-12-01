
#include "stdafx.h"
#include "Dropping.h"
#include "player.h"

namespace
{
	const float SPEED = 300.0f;       // フンの移動速度。
	const float HIT_RANGE = 25.0f;    // リスに当たる距離。
	const int DAMAGE = 5;             // ダメージ。
	const float GROUND_HEIGHT = 0.0f; // 地面の高さ。
	const float LIFE_TIME = 5.0f;     // 消えるまでの時間。
	const float SCALE = 3.0f;          // 大きさ。
}

void Dropping::Init(const Vector3& position, const Vector3& direction)
{
	m_position = position;
	m_direction = direction;
	m_direction.Normalize();
}

bool Dropping::Start()
{
	m_player = FindGO<Player>("player");

	m_modelRender.Init("Assets/modelData/dropping.tkm", nullptr, 0, enModelUpAxisY);
	m_modelRender.SetScale(SCALE, SCALE, SCALE);
	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();

	return true;
}

void Dropping::Update()
{
	float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_timer += deltaTime;

	// 発射時に決めた方向へまっすぐ進む。
	m_position += m_direction * SPEED * deltaTime;

	// リスに当たったらダメージを与える。
	if (m_player != nullptr)
	{
		Vector3 toPlayer = (m_player->position + Vector3::Up * 10.0f) - m_position;

		if (toPlayer.Length() <= HIT_RANGE)
		{
			m_player->Damage(DAMAGE);
			DeleteGO(this);
			return;
		}
	}

	// 地面に着いたら消える。
	if (m_position.y <= GROUND_HEIGHT || m_timer >= LIFE_TIME)
	{
		DeleteGO(this);
		return;
	}

	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();
}

void Dropping::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}
