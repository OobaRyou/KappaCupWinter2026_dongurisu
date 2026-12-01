#pragma once
#include"GridMap.h"
/** 森のステージ。地面・木・岩・見えない壁・空を出す。 */
class Stage : public IGameObject
{
public:
	~Stage();
	/** モデルと当たり判定を作る。 */
	bool Start();
	/** 描画処理。 */
	void Render(RenderContext& rc);
	//マス目の地図を返す。蛇の道探しやリスの壁探しで使う。
	GridMap& GetGridMap() { return m_gridMap; }
private:
	/** 置き物1つ分（木や岩）。 */
	struct Prop
	{
		ModelRender modelRender;		//見た目。
		ModelRender colliderRender;		//当たり判定の形を読むためのモデル。描画はしない。
		PhysicsStaticObject physics;	//当たり判定。
	};
	/** 置き物を1つ作る。colliderFilePath が nullptr なら当たり判定は作らない。 */
	void AddProp(const char* filePath, const char* colliderFilePath, const Vector3& position, float scale, float angleY);

	ModelRender m_groundRender;				//地面の見た目。
	PhysicsStaticObject m_groundPhysics;	//地面の当たり判定。
	ModelRender m_wallRender;				//見えない壁の形を読むためのモデル。描画はしない。
	PhysicsStaticObject m_wallPhysics;		//見えない壁の当たり判定。
	std::vector<std::unique_ptr<Prop>> m_props;	//木や岩。
	SkyCube* m_skyCube = nullptr;			//空。
	GridMap m_gridMap;						//マス目の地図（通れる・登れる・通れない）。
};
