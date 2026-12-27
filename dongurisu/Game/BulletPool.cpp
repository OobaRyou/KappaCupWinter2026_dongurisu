#include "stdafx.h"
#include "BulletPool.h"
namespace
{
	const int POOL_NUM[] = { 20,100,5 };

	static_assert(sizeof(POOL_NUM)/sizeof(POOL_NUM[0]) == static_cast<int>(Bullet::EnBulletType::Num), "POOL_NUMとEnBulletTypeの数があっていません");
}
BulletPool::~BulletPool()
{
	for (auto& bullets : m_bullets)
	{
		for (Bullet* bullet : bullets)
		{
			DeleteGO(bullet);
		}
	}
}
bool BulletPool::Start()
{
	//全部の種類を作り終わったら、準備完了。
	if (m_loadType >= static_cast<int>(Bullet::EnBulletType::Num))
	{
		return true;
	}
	//1フレームに1個だけ作る。
	Bullet* bullet = NewGO<Bullet>(0, "bullet");
	bullet->Init(static_cast<Bullet::EnBulletType>(m_loadType));
	bullet->Deactivate();
	m_bullets[m_loadType].push_back(bullet);
	//この種類が決まった数になったら、次の種類へ進む。
	if (m_bullets[m_loadType].size() >= POOL_NUM[m_loadType])
	{
		m_loadType++;
	}
	return false;
}
Bullet* BulletPool::Get(Bullet::EnBulletType type)
{
	for (Bullet* bullet : m_bullets[static_cast<int>(type)])
	{
		if (!bullet->IsActive())
		{
			return bullet;
		}
	}
	return nullptr;
}
float BulletPool::GetLoadRate() const
{
	int loadNum = 0;
	int totalNum = 0;
	for (int i = 0; i < static_cast<int>(Bullet::EnBulletType::Num); i++)
	{
		loadNum += static_cast<int>(m_bullets[i].size());
		totalNum += POOL_NUM[i];
	}
	return static_cast<float>(loadNum) / totalNum;
}
