#include "stdafx.h"
#include <queue>
#include "GridMap.h"
namespace
{
	//順番待ちの列に入れるマスの番号。
	struct Cell
	{
		int x;
		int z;
	};

	const int NO_DISTANCE = -1;	//まだ距離が入っていない、またはたどりつけないマス。
	//隣のマスへの向き。右・左・奥・手前の４つ。
	const int DIRECTION_NUM = 4;
	const int DIRECTION_X[] = { 1,-1,0,0 };
	const int DIRECTION_Z[] = { 0,0,1,-1 };

	const float CELL_SIZE = 50.0f;					//１マスの大きさ。
	const float MAP_ORIGIN = -1250.0f;				//地図の端（ｘ・ｚの一番小さいところ）。50*50マスの-1250～1250を覆う。
	const float PLAY_RADIUS = 1150.0f;				//遊ぶ場所の半径。これより外は登れない壁にする。
	const float LINE_CHECK_STEP = CELL_SIZE * 0.5;	//線の上を調べる間隔。半マスずつ見れば、マスを飛ばさない。
}
void GridMap::Init()
{
	for (int x = 0;x < CELL_NUM;x++)
	{
		for (int z = 0;z < CELL_NUM;z++)
		{
			//ステージの真ん中からマスのまでの距離で決める。
			Vector3 center = GetCellCenter(x, z);
			if (center.Length() > PLAY_RADIUS)
			{
				m_cells[x][z] = EnCellType::Blocked;
			}
			else
			{
				m_cells[x][z] = EnCellType::Open;
			}
		}
	}
}
void GridMap::SetCircle(const Vector3& center, float radius, EnCellType type)
{
	//円の真ん中があるマス。小さいのものでもマスには必ずこの印をつける。
	int centerx = -1;
	int centerz = -1;
	ToCell(center, centerx, centerz);
	for (int x = 0;x < CELL_NUM;x++)
	{
		for (int z = 0;z < CELL_NUM;z++)
		{
			//外周の壁は上書きしない。外の丘の岩が、壁を登れるに変えてしまうのを防ぐために。
			if (m_cells[x][z] == EnCellType::Blocked)
			{
				continue;
			}
			//マスのまん中が円の中にあれば、印をつける。高さは無視する。
			Vector3 toCell = GetCellCenter(x, z) - center;
			toCell.y = 0.0f;
			bool isCenterCell = (x == centerx && z == centerz);
			if (toCell.Length() <= radius||isCenterCell)
			{
				m_cells[x][z] = type;
			}
		}
	}
}
bool GridMap::ToCell(const Vector3& position, int& x, int& z)const
{
	//地図の端からの距離を、１マスの大きさで割ると、何マス目かがわかる。
	x = static_cast<int>(floorf((position.x - MAP_ORIGIN) / CELL_SIZE));
	z = static_cast<int>(floorf((position.z - MAP_ORIGIN) / CELL_SIZE));
	return x >= 0 && x < CELL_NUM && z >= 0 && z < CELL_NUM;
}
Vector3 GridMap::GetCellCenter(int x, int z) const
{
	//マスの端に半マ足すとまん中になる。
	return Vector3(
		MAP_ORIGIN + (x + 0.5f) * CELL_SIZE,
		0.0f,
		MAP_ORIGIN + (z + 0.5f) * CELL_SIZE
	);
}
EnCellType GridMap::GetCellType(const Vector3& position)const
{
	int x, z;
	if (!ToCell(position, x, z))
	{
		return EnCellType::Blocked;
	}
	return m_cells[x][z];
}
void GridMap::PrintToOutput()const
{
	//上の行が奥（ｚがきい）ほうになるように、ｚの大きいほうからだす。
	for (int z = CELL_NUM - 1;z >= 0;z--)
	{
		char Line[CELL_NUM + 2];
		for (int x = 0;x < CELL_NUM;x++)
		{
			switch (m_cells[x][z])
			{
			case EnCellType::Open:
				Line[x] = '.';
				break;
			case EnCellType::Climbable:
				Line[x] = 'C';
				break;
			case EnCellType::Blocked:
				Line[x] = '#';
				break;
			}
		}
		Line[CELL_NUM] = '\n';
		Line[CELL_NUM + 1] = '\0';
		OutputDebugStringA(Line);
	}
}
bool GridMap::IsInside(int x, int z)const
{
	return x >= 0 && x < CELL_NUM && z >= 0 && z < CELL_NUM;
}
void GridMap::BuildDistanceMap(EnDistanceMap map, const Vector3& goal, float goalRadius)
{
	const int mapNo = static_cast<int>(map);
	m_goalPosition[mapNo] = goal;
	//順番待ちの列。先に入れたマスから順に取り出す。
	std::queue<Cell> waitQueue;
	//ゴールの円の中のマスを0にして、列に入れる。それ以外は「まだ」にする。
	for (int x = 0; x < CELL_NUM; x++)
	{
		for (int z = 0; z < CELL_NUM; z++)
		{
			Vector3 toCell = GetCellCenter(x, z) - goal;
			toCell.y = 0.0f;
			if (toCell.Length() <= goalRadius)
			{
				m_distances[mapNo][x][z] = 0;
				waitQueue.push({ x, z });
			}
			else
			{
				m_distances[mapNo][x][z] = NO_DISTANCE;
			}
		}
	}
	//列が空になるまで、取り出したマスの隣へ数字を広げていく。
	while (!waitQueue.empty())
	{
		Cell cell = waitQueue.front();
		waitQueue.pop();
		for (int i = 0; i < DIRECTION_NUM; i++)
		{
			int nextX = cell.x + DIRECTION_X[i];
			int nextZ = cell.z + DIRECTION_Z[i];
			//地図の外は見ない。
			if (!IsInside(nextX, nextZ))
			{
				continue;
			}
			//木や岩や壁のマスは通れないので、数字を入れない。
			if (m_cells[nextX][nextZ] != EnCellType::Open)
			{
				continue;
			}
			//もう数字が入っているマスは、もっと近い道が先に見つかっているので、そのままにする。
			if (m_distances[mapNo][nextX][nextZ] != NO_DISTANCE)
			{
				continue;
			}
			m_distances[mapNo][nextX][nextZ] = m_distances[mapNo][cell.x][cell.z] + 1;
			waitQueue.push({ nextX, nextZ });
		}
	}
}
Vector3 GridMap::GetNextPosition(EnDistanceMap map, const Vector3& position) const
{
	const int mapNo= static_cast<int>(map);
	int x, z;
	if (!ToCell(position, x, z))
	{
		return m_goalPosition[mapNo];
	}
	//周りの9マス（今のマスも入れる）の中で、ゴールまでの数字が一番小さいマスを探す。
	int bestX = x;
	int bestZ = z;
	int bestDistance = m_distances[mapNo][x][z];
	for (int dx = -1; dx <= 1; dx++)
	{
		for (int dz = -1; dz <= 1; dz++)
		{
			int nextX = x + dx;
			int nextZ = z + dz;
			if (!IsInside(nextX, nextZ))
			{
				continue;
			}
			int distance = m_distances[mapNo][nextX][nextZ];
			if (distance == NO_DISTANCE)
			{
				continue;
			}
			if (bestDistance == NO_DISTANCE || distance < bestDistance)
			{
				bestX = nextX;
				bestZ = nextZ;
				bestDistance = distance;
			}
		}
	}
	//周りに道が1つもないときは、ゴールへまっすぐ向かう。
	if (bestDistance == NO_DISTANCE)
	{
		return m_goalPosition[mapNo];
	}
	return GetCellCenter(bestX, bestZ);
}
bool GridMap::IsLineOpen(const Vector3& from, const Vector3& to, float ignoreRadius)const
{
	//fromからtoへの向きと長さ。上下は無視する。
	Vector3 toTarget = to - from;
	toTarget.y = 0.0f;
	float length = toTarget.Length();
	toTarget.Normalize();
	//半マスずつ進みながら、通れないマスがないか調べる。toの近く(ignoreRadiusの中)は調べない。
	for (float distance = 0.0f;distance < length - ignoreRadius;distance += LINE_CHECK_STEP)
	{
		Vector3 point = from + toTarget * distance;
		if (GetCellType(point) != EnCellType::Open)
		{
			return false;
		}
	}
	return true;
}
