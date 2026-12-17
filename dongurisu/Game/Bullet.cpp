#include "stdafx.h"
#include "Bullet.h"
#include"Enemy.h"
namespace
{
	//球が消えるまでの時間
	const float LIFE_TIME = 2.0f;
	//1フレームの時間
	const float DELTA_TIME = 1.0f / 60.0f;
	//当たりの半径
	const float HIT_RADIUS = 30.0f;

	//ショットガンの広がる角度は、照準の枠の内側に収まる角度にしている。
	//枠の半分の幅は画面で48ピクセル、画面の高さの半分は540ピクセル、縦の画角は60度なので、
	//atan(48 / 540 × tan(30度)) ≒ 2.9度。照準の画像の大きさを変えたら、ここも合わせて変える。
	//速さは、消えるまでの時間（LIFE_TIME）と合わせて、Player の照準を探す距離（600×2秒＝1200）になるようにしている。
	//松ぼっくりのモデルはまだ無いので、どんぐりを大きくして代わりにしている。
	/** 弾の種類ごとの性能の表。並びは EnBulletType と同じにする。 */
	const Bullet::TypeData BULLET_TYPE_TABLE[] =
	{
		//名前,			間隔,	数,	角度,	弾薬,	威力,	貫通,	速さ,		モデル,									大きさ,	撃つ音
		{ L"ACORN",		0.12f,	1,	0.0f,	1,		3,		false,	600.0f,		"Assets/modelData/acorn.tkm",			1.0f,	EnSoundType::ShotAcorn },	//どんぐり。
		{ L"SHOTGUN",	0.5f,	10,	2.9f,	1,		1,		false,	600.0f,		"Assets/modelData/acorn_fragment.tkm",	2.0f,	EnSoundType::ShotShotgun },	//ショットガン。
		{ L"PINECONE",	0.8f,	1,	0.0f,	3,		10,		true,	600.0f,		"Assets/modelData/acorn.tkm",			2.5f,	EnSoundType::ShotPinecone },	//松ぼっくり。
	};
	static_assert(sizeof(BULLET_TYPE_TABLE) / sizeof(BULLET_TYPE_TABLE[0]) == static_cast<int>(Bullet::EnBulletType::Num), "弾の種類の表と EnBulletType の数が合っていない。");
}
const Bullet::TypeData& Bullet::GetTypeData(EnBulletType type)
{
	return BULLET_TYPE_TABLE[static_cast<int>(type)];
}
void Bullet::Init(EnBulletType type)
{
	m_type = type;
	const TypeData& typeData = GetTypeData(m_type);
	m_modelRender.Init(typeData.modelFilePath, nullptr, 0, enModelUpAxisY);
	m_modelRender.SetShadowCasterFlag(false);
	m_modelRender.SetScale(typeData.modelScale, typeData.modelScale, typeData.modelScale);
}
void Bullet::Fire(const Vector3& position, const Vector3& direction)
{
	m_position = position;
	m_direction = direction;
	//向きと、種類の速さから、速度を決める。
	m_velocity = m_direction * GetTypeData(m_type).speed;
	//前に撃った時の残りを消す。
	m_timer = 0.0f;
	m_hitEnemies.clear();
	//破片ごとに最初の向きをバラバラにする。
	float angleY = rand() / (float)RAND_MAX * 360.0f;
	float angleX = rand() / (float)RAND_MAX * 360.0f;
	Quaternion rotY;
	rotY.SetRotationDeg(Vector3::AxisY, angleY);
	Quaternion rotX;
	rotX.SetRotationDeg(Vector3::AxisX, angleX);
	rotY.Multiply(rotX);
	m_rotation = rotY;
	m_modelRender.SetPosition(m_position);
	m_modelRender.SetRotation(m_rotation);
	m_modelRender.Update();
	//休んでいた球を起こす。
	Activate();
}
void Bullet::Update()
{
	Vector3 oldPosition = m_position;
	Vector3 hitPos;
	//速度の分だけ進む
	m_position += m_velocity * DELTA_TIME;
	m_modelRender.SetPosition(m_position);
	Rotation();
	m_modelRender.Update();
	

	if (PhysicsWorld::GetInstance()->RayTest(oldPosition, m_position, hitPos))
	{
		//何かに当たったら消える
		Deactivate();
		return;
	}
	//一定時間たったら自分を消す
	m_timer += DELTA_TIME;
	if (m_timer >= LIFE_TIME)
	{
		Deactivate();
		return;
	}
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
		{
			if (enemy->IsDead())
			{
				return true;
			}
			//体の大きさは敵ごとに違うので、体までの距離は敵に聞く。
			if (enemy->GetDistanceToBody(m_position) < HIT_RADIUS)
			{
				const TypeData& typeData = GetTypeData(m_type);
				if (typeData.isPierce)
				{
					//通り抜ける弾は、まだ当たっていない敵にだけダメージを与えて、そのまま進む。
					if (std::find(m_hitEnemies.begin(), m_hitEnemies.end(), enemy) == m_hitEnemies.end())
					{
						enemy->Damage(typeData.damage, m_position);
						m_hitEnemies.push_back(enemy);
					}
					return true;
				}
				enemy->Damage(typeData.damage,m_position);
				Deactivate();
				//一つの破片が２体に当たらないようにここで探すのをやめる
				return false;
			}
			//当たらなかったら次の敵
			return true;
		});
}
void Bullet::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}
void Bullet::Rotation()
{
	//回転を加算する。
	m_rotation.AddRotationDegY(2.0f);

	//絵描きさんに回転を教える。
	m_modelRender.SetRotation(m_rotation);
}
