#pragma once
class Player;
class Dropping :public IGameObject
{
public:
	bool Start()override;
	void Update()override;
	void Render(RenderContext& rc)override;
	void Init(const Vector3& position, const Vector3& direction);
private:
	ModelRender m_modelRender;

	Player* m_player = nullptr;
	Vector3 m_position;
	Vector3 m_direction;
	float m_timer = 0.0f;
};


