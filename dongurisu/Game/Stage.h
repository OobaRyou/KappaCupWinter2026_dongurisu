#pragma once
#include"GridMap.h"
/** 森のステージ。地面・木・岩・見えない壁・空を出す。 */
class Stage : public IGameObject
{
public:
	~Stage();
	/** モデルと当たり判定を作る。 */
	bool Start();
	/** 少しずつ読み込むかを決める */
	void SetLoadSlowly(bool isLoadSlowly) { m_isLoadSlowly = isLoadSlowly; }
	/** 描画処理。 */
	void Render(RenderContext& rc);
	/** マス目の地図を返す。蛇の道探しやリスの壁探しで使う。 */
	GridMap& GetGridMap() { return m_gridMap; }
	/** ボスが来るときに呼ぶ。遊ぶ場所の中の木と若木を倒し始める。 */
	void FallTrees();
	/** 倒れている木を動かす。 */
	void Update();
	/** 立っておる木や岩と重なったら、positionを外へ押し出す。bodyRadiusは動くものの体の半径。 */
	void PushOutFromProps(Vector3& position, float bodyRadius) const;
	/** centerからminDistanceより近ければ、その距離までpositionを押し出す。 */
	static void PushOutFromCircle(Vector3& position, const Vector3& center, float minDistance);
	/** 読み込み具合を返す関数。 */
	float GetLoadRate()const;
private:
	enum class EnFallState :int
	{
		Stand,		//立っている。
		Falling,	//倒れている。
		Sinking,	//倒れ切って地面に沈んでいる途中。
		Gone,		//消えた。描かない。
	};
	/** 置き物1つ分（木や岩）。 */
	struct Prop
	{
		ModelRender modelRender;					//見た目。
		ModelRender colliderRender;					//当たり判定の形を読むためのモデル。描画はしない。
		PhysicsStaticObject physics;				//当たり判定。
		bool canFall = false;						//ボスが来た時に倒れるか。
		Vector3 position;							//根元の位置。
		Quaternion baseRotation;					//元の向き。
		float radius = 0.0f;						//幹の太さ。倒れたあと、地図を通れるに戻す範囲。
		EnFallState fallState = EnFallState::Stand;	//倒れる状態。
		float fallTimer = 0.0f;						//倒れ始めてからの時間(秒)。マイナスのときは待っている。
		Vector3 fallDirection;						//倒れる向き（横向き、長さ１）。
	};

	/** 置き物を1つ作る。colliderFilePath が nullptr なら当たり判定は作らない。heightRate は縦にだけかける倍率。canFall はボスが来たときに倒れるか、radius は幹の太さ。 */
	void AddProp(const char* filePath, const char* colliderFilePath, const Vector3& position, float scale, float angleY,float heightRate,bool canFall,float radius);
	void LoadGround();			//地面と見えない壁を読み込む
	void LoadProp(int index);	//index番目の置物（木・若木・岩）を読み込む。

	ModelRender m_groundRender;	//地面の見た目。
	ModelRender m_wallRender;	//見えない壁の形を読むためのモデル。描画はしない。

	bool m_isLoadSlowly = false;				//1フレームに１個ずつ読み込むか。
	bool m_isGroundLoaded = false;				//地面を読み込んだか。
	int m_loadNum = 0;							//もう読み込んだものの数。
	PhysicsStaticObject m_groundPhysics;		//地面の当たり判定。
	PhysicsStaticObject m_wallPhysics;			//見えない壁の当たり判定。
	std::vector<std::unique_ptr<Prop>> m_props;	//木や岩。
	SkyCube* m_skyCube = nullptr;				//空。
	GridMap m_gridMap;							//マス目の地図（通れる・登れる・通れない）。
};
