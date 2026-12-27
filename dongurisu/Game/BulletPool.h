#pragma once
#include"Bullet.h"
class BulletPool:public IGameObject
{
public:
	~BulletPool();
	bool Start()override;
	/** typeの弾のうち休んでいるものを１つ返す。全部使っていたらnullptr。 */
	Bullet* Get(Bullet::EnBulletType type);
	/** 読み込み具合を返す関数。 */
	float GetLoadRate()const;
private:
	/** 種類ごとの弾。添え字はEnBulletTypeの番号。 */
	std::vector<Bullet*>m_bullets[static_cast<int>(Bullet::EnBulletType::Num)];
	int m_loadType = 0;	//今作っている弾の種類番号。
};

