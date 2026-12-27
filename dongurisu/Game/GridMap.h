#pragma once
enum class EnCellType :int
{
	Open,		//通れる。地面
	Climbable,	//通れないが、リスは登れる。
	Blocked,	//通れないし、登れない（外周の壁や、罠など）。
};
enum class EnDistanceMap :int
{
	Nest,	//巣への距離。
	Player,	//リスへの距離。
	Num,	//地図の数。
};
/** ステージを上から見て区切り、マスごとに区切り、マスごとの種類を覚えておく地図。 */
class GridMap
{
public:
	static const int CELL_NUM = 50;												//一辺のマスの数。
	static const int DISTANCE_MAP_NUM = static_cast<int>(EnDistanceMap::Num);	//距離の地図の数。

	/** 遊ぶ場所以外の壁、内側を通れるマスにする。 */
	void Init();
	/** 円の中に入るマスをtypeにする。木や岩を地図に書き込むのに使う。 */
	void SetCircle(const Vector3& center, float radius, EnCellType type);
	/** 位置からマスの番号を求める。地図の外ならfalseを返す。 */
	bool ToCell(const Vector3& position, int& x, int& z)const;
	/** マスの真ん中の位置を返す。 */
	Vector3 GetCellCenter(int x, int z)const;
	/** その位置のマスの種類を返す。 */
	EnCellType GetCellType(const Vector3& position)const;
	/** 地図を文字にして出力ウィンドウに出す。 */
	void PrintToOutput()const;
	/** goalから半径goalRadiusの中のますを0にして、通れるマスに「ゴールまで何マスか」を書き込む・ */
	void BuildDistanceMap(EnDistanceMap map, const Vector3& goal, float goalRadius);
	/** positionからゴールへ1マス近づくには、どこへ行けばよいかを返す。 */
	Vector3 GetNextPosition(EnDistanceMap map, const Vector3& position)const;
	/** fromからtoまでの間が、全部通れるマスならtrue。toから半径ignoreRadiusのなかは調べない。 */
	bool IsLineOpen(const Vector3& from, const Vector3& to, float ignoreRadius)const;
private:
	bool IsInside(int x, int z)const;

	EnCellType m_cells[CELL_NUM][CELL_NUM] = {};	//マスの種類。
	int m_distances[DISTANCE_MAP_NUM][CELL_NUM][CELL_NUM] = {};
	Vector3 m_goalPosition[DISTANCE_MAP_NUM];
};

