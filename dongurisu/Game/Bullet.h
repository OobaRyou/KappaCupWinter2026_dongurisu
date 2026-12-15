#pragma once
#include "SoundType.h"
class Enemy;
/** リスが撃つ弾。種類ごとの性能（威力・貫通・見た目・速さ、撃ち方）もここで持つ。 */
class Bullet:public IGameObject
{
public:
	/** 弾の種類。 */
	enum class EnBulletType : int
	{
		Acorn,		//どんぐり。1発ずつまっすぐ飛ぶ。連射できる。
		Shotgun,	//どんぐりの破片を、広げて何発も飛ばす。
		Pinecone,	//松ぼっくり。敵を通り抜ける。威力は高いが連射できない。
		Num,		//種類の数。
	};
	/** 弾の種類ごとの性能。 */
	struct TypeData
	{
		const wchar_t* name;		//画面に出す名前。
		float fireInterval;			//次に撃てるまでの時間（秒）。
		int bulletNum;				//1回撃つと出る弾の数。
		float spreadAngle;			//弾が広がる角度（片側、度）。0ならまっすぐ。
		int ammoCost;				//1回撃つと減る弾薬の数。
		int damage;					//弾1発のダメージ。
		bool isPierce;				//敵を通り抜けるか。
		float speed;				//飛ぶ速さ。
		const char* modelFilePath;	//見た目のモデル。
		float modelScale;			//モデルの大きさ。
		EnSoundType fireSound;		//撃ったときの音。
	};
	/** 種類ごとの性能を取得する。撃つ側（リス）は、撃つ間隔や数をここから読む。 */
	static const TypeData& GetTypeData(EnBulletType type);

	bool Start();
	void Update();
	void Render(RenderContext& rc);

	/** 発射位置を設定する。 */
	void SetPosition(const Vector3& position) { m_position = position; }
	/** 飛ぶ向きを設定する。速さは種類で決まる。NewGO後、Startより前に呼ぶ。 */
	void SetDirection(const Vector3& direction) { m_direction = direction; }
	/** 弾の種類を設定する。NewGO後、Startより前に呼ぶ。 */
	void SetType(EnBulletType type) { m_type = type; }
private:
	ModelRender m_modelRender;
	Vector3 m_position;
	Vector3 m_direction;				//飛ぶ向き。
	Vector3 m_velocity;					//速度（向き×種類の速さ）。Startで決める。
	Quaternion m_rotation;
	float m_timer = 0.0f;
	EnBulletType m_type = EnBulletType::Shotgun;	//弾の種類。
	std::vector<Enemy*> m_hitEnemies;	//通り抜ける弾が、もう当たった敵。同じ敵に毎フレーム当たらないように覚えておく。
	void Rotation();
};
