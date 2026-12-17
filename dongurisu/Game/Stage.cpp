#include "stdafx.h"
#include "Stage.h"
#include "SoundType.h"
namespace
{
	/** 木の種類ごとのファイル。 */
	struct TreeKind
	{
		const char* filePath;			//見た目のモデル。
		const char* colliderFilePath;	//当たり判定の形（幹と枝だけのモデル）。
		float radius;					//幹の太さ（半径）。地図のマスに印をつけるのに使う。
	};
	//木の種類。TreeData の type は、この表の何番目かを表す。
	const TreeKind TREE_KINDS[] =
	{
		{ "Assets/modelData/stage_plane_tree.tkm", "Assets/modelData/stage_plane_tree_collider.tkm",80.0f },		//0: プラタナス（高さ2100）。
		{ "Assets/modelData/stage_tree_pack.tkm", "Assets/modelData/stage_tree_pack_collider.tkm",80.0f },		//1: 葉の大きい木（高さ1900）。
		{ "Assets/modelData/stage_lemon_tree1.tkm", "Assets/modelData/stage_lemon_tree1_collider.tkm" ,50.0f },	//2: レモンの木その1（高さ1300）。
		{ "Assets/modelData/stage_lemon_tree2.tkm", "Assets/modelData/stage_lemon_tree2_collider.tkm" ,50.0f },	//3: レモンの木その2（高さ1150）。
	};
	/** 木1本の置き方。 */
	struct TreeData
	{
		int type;			//種類（TREE_KINDS の番号）。
		Vector3 position;	//位置（根元）。
		float scale;		//大きさ（1でモデルのまま）。
		float angleY;		//向き（度）。
		bool hasCollider;	//当たり判定を作るか。壁の外の木は、リスが届かないので作らない。
	};
	/** 若木（小さな木）1本の置き方。 */
	struct SaplingData
	{
		Vector3 position;	//位置（根元）。
		float scale;		//大きさ（1で高さ450）。
		float angleY;		//向き（度）。
	};
	/** 岩1つの置き方。 */
	struct RockData
	{
		int type;			//形の種類（1〜3）。
		Vector3 position;	//位置。
		float scale;		//大きさ（岩のモデルは大きさ1くらい）。
		float angleY;		//向き（度）。
	};
	//木の置き場所。最初の5本は遊ぶ場所の中（隠れる場所）、残りは外の丘でぐるりと囲む。
	//丘の上の木の高さは、地面の高さに合わせてある（モデルを作ったツールで計算した値）。
	const TreeData TREE_TABLE[] =
	{
		{ 0, Vector3(-455.9f, 0.0f, -815.9f), 1.0f, 130.8f, true },
		{ 1, Vector3(-652.9f, 0.0f, 423.0f), 0.9f, 111.5f, true },
		{ 2, Vector3(-600.1f, 0.0f, -37.2f), 1.0f, 285.0f, true },
		{ 3, Vector3(952.1f, 0.0f, 75.6f), 0.9f, 290.7f, true },
		{ 0, Vector3(-49.4f, 0.0f, 825.3f), 1.1f, 4.8f, true },
		{ 1, Vector3(1748.9f, 233.4f, -96.8f), 0.9f, 41.6f, false },
		{ 0, Vector3(1752.4f, 231.9f, 285.9f), 0.8f, 203.7f, false },
		{ 3, Vector3(1250.2f, 72.1f, 597.6f), 0.9f, 117.5f, false },
		{ 2, Vector3(1180.9f, 168.9f, 1173.2f), 0.9f, 195.7f, false },
		{ 1, Vector3(1170.0f, 202.3f, 1476.2f), 1.1f, 70.7f, false },
		{ 0, Vector3(792.3f, 227.7f, 1724.7f), 1.2f, 301.6f, false },
		{ 3, Vector3(285.4f, 115.9f, 1438.0f), 1.2f, 93.5f, false },
		{ 2, Vector3(-253.2f, 64.6f, 1369.7f), 1.2f, 108.4f, false },
		{ 1, Vector3(-542.0f, 213.7f, 1615.1f), 1.2f, 319.7f, false },
		{ 0, Vector3(-946.0f, 227.9f, 1509.8f), 0.9f, 225.7f, false },
		{ 3, Vector3(-1221.5f, 201.9f, 1107.5f), 0.8f, 148.4f, false },
		{ 2, Vector3(-1308.3f, 82.6f, 604.8f), 1.3f, 153.2f, false },
		{ 1, Vector3(-1770.6f, 246.0f, 402.9f), 1.2f, 103.8f, false },
		{ 0, Vector3(-1679.1f, 200.7f, -131.8f), 1.3f, 56.8f, false },
		{ 3, Vector3(-1429.6f, 123.6f, -463.8f), 0.8f, 274.2f, false },
		{ 2, Vector3(-1531.1f, 211.0f, -940.3f), 1.1f, 56.1f, false },
		{ 1, Vector3(-1448.6f, 239.0f, -1228.0f), 0.8f, 72.6f, false },
		{ 0, Vector3(-804.1f, 158.4f, -1334.6f), 1.0f, 106.1f, false },
		{ 3, Vector3(-594.2f, 234.7f, -1803.9f), 1.2f, 185.4f, false },
		{ 2, Vector3(-74.7f, 130.4f, -1543.2f), 0.8f, 300.7f, false },
		{ 1, Vector3(141.0f, 146.7f, -1571.4f), 1.1f, 12.6f, false },
		{ 0, Vector3(535.6f, 151.8f, -1490.8f), 1.0f, 229.1f, false },
		{ 3, Vector3(977.4f, 173.8f, -1316.0f), 1.3f, 330.8f, false },
		{ 2, Vector3(1214.2f, 164.3f, -1005.8f), 1.2f, 219.3f, false },
		{ 1, Vector3(1674.7f, 222.0f, -752.6f), 0.8f, 293.8f, false },
		{ 0, Vector3(1669.0f, 228.7f, -518.8f), 1.1f, 76.3f, false },
	};
	//岩の置き場所。最初の12個は遊ぶ場所の中（巣・道・敵の出る場所をよけてある）、残りは外の丘。
	const RockData ROCK_TABLE[] =
	{
		{ 1, Vector3(202.2f, 0.0f, 696.8f), 31.2f, 164.7f },
		{ 2, Vector3(99.3f, 0.0f, -1006.9f), 44.7f, 174.6f },
		{ 1, Vector3(420.1f, 0.0f, 652.7f), 24.1f, 74.6f },
		{ 2, Vector3(-186.7f, 0.0f, -699.5f), 51.6f, 181.5f },
		{ 3, Vector3(1000.4f, 0.0f, -225.5f), 32.6f, 105.2f },
		{ 2, Vector3(-1022.4f, 0.0f, 277.9f), 29.2f, 85.5f },
		{ 3, Vector3(-154.9f, 0.0f, -428.6f), 28.4f, 46.1f },
		{ 3, Vector3(204.4f, 0.0f, -330.9f), 45.0f, 284.5f },
		{ 3, Vector3(-952.9f, 0.0f, -252.2f), 41.5f, 50.1f },
		{ 2, Vector3(335.4f, 0.0f, -1012.1f), 34.1f, 69.4f },
		{ 3, Vector3(381.7f, 0.0f, 404.3f), 24.5f, 142.7f },
		{ 3, Vector3(516.3f, 0.0f, 44.5f), 45.1f, 135.4f },
		{ 1, Vector3(1143.0f, 155.1f, 1167.0f), 103.6f, 180.8f },
		{ 3, Vector3(424.6f, 31.1f, 1239.5f), 99.6f, 32.0f },
		{ 1, Vector3(-1113.0f, 182.9f, -1151.4f), 66.9f, 53.1f },
		{ 1, Vector3(105.5f, 16.1f, -1268.6f), 63.9f, 234.6f },
		{ 2, Vector3(-1055.0f, 153.6f, 1208.5f), 115.9f, 350.4f },
		{ 3, Vector3(-1059.9f, 50.3f, 833.9f), 63.3f, 189.9f },
		{ 3, Vector3(-1563.2f, 196.4f, -655.5f), 63.4f, 242.7f },
		{ 3, Vector3(338.8f, 176.2f, 1585.6f), 99.2f, 291.3f },
		{ 1, Vector3(1335.0f, 44.5f, -193.2f), 74.9f, 160.9f },
		{ 1, Vector3(1389.9f, 65.0f, 158.7f), 103.5f, 113.4f },
		{ 1, Vector3(1355.6f, 57.6f, -278.8f), 95.9f, 4.3f },
		{ 1, Vector3(-1509.9f, 215.6f, 852.9f), 60.0f, 39.0f },
		{ 2, Vector3(1286.9f, 15.4f, 2.1f), 100.0f, 189.3f },
		{ 2, Vector3(-122.8f, 145.8f, -1572.2f), 83.5f, 335.1f },
	};
	const char* ROCK_FILE_PATHS[] =
	{
		"Assets/modelData/stage_rock1.tkm",
		"Assets/modelData/stage_rock2.tkm",
		"Assets/modelData/stage_rock3.tkm",
	};
	//若木の置き場所。遊ぶ場所の中（巣・道・敵の出る場所・ほかの木や岩をよけてある）。
	const SaplingData SAPLING_TABLE[] =
	{
		{ Vector3(455.0f, 0.0f, 909.0f), 0.8f, 207.2f },
		{ Vector3(3.4f, 0.0f, -492.1f), 0.9f, 267.3f },
		{ Vector3(21.3f, 0.0f, -831.7f), 0.9f, 346.4f },
		{ Vector3(856.0f, 0.0f, 454.1f), 1.1f, 83.0f },
		{ Vector3(-778.1f, 0.0f, -201.1f), 1.1f, 168.1f },
		{ Vector3(-375.3f, 0.0f, 303.9f), 1.1f, 326.0f },
		{ Vector3(-450.2f, 0.0f, 778.4f), 1.2f, 102.4f },
		{ Vector3(389.2f, 0.0f, -756.5f), 1.2f, 188.5f },
		{ Vector3(-862.7f, 0.0f, -36.2f), 1.1f, 41.8f },
		{ Vector3(806.1f, 0.0f, -69.2f), 0.8f, 318.1f },
	};
	const char* SAPLING_FILE_PATH = "Assets/modelData/stage_lemon_sapling.tkm";
	const char* SAPLING_COLLIDER_FILE_PATH = "Assets/modelData/stage_lemon_sapling_collider.tkm";
	//見えない壁（円筒）の半径と高さ。遊ぶ場所の平らな地面（半径1150）の少し外に置く。
	const float WALL_RADIUS = 1230.0f;
	const float WALL_HEIGHT = 600.0f;
	//空の大きさ。空のモデルは半径10なので、800倍で半径8000。
	//地面（2400四方）より大きく、カメラが描く一番遠い距離（10000）より小さくする。
	const float SKY_SCALE = 800.0f;
	const float SAPLING_RADIUS = 25.0f;		//草木の幹の太さ（大きさ１のとき）。
	const float ROCK_RADIUS_RATE = 0.6f;		//岩の半径は大きさ*このくらいの値になる。
	const float SKY_LUMINANCE = 0.3f;	//空の明るさ。
	const float TREE_HEIGHT_RATE = 1.8f;	//木を縦にだけ伸ばす倍率。葉の下をカラスが飛べるように高くする。
	const float ROCK_HEIGHT_RATE = 1.0f;	//岩の高さの倍率。
	const float FALL_TIME = 1.5f;			//木が倒れるまでの時間（秒）。
	const float FALL_ANGLE = 88.0f;			//倒れた時の角度。90だと地面に埋まるから少し前にする。
	const float FALL_DELAY_MAX = 1.0f;		//倒れ始めるまでの待ち時間の最大。木ごとにばらばらにする。
	const float SINK_TIME = 2.0f;			//倒れた木が地面に沈みきるまでの時間。
	const float SINK_DEPTH = 400.0f;		//倒れた木の沈めるときの深さ。
	const int TREE_NUM = sizeof(TREE_TABLE) / sizeof(TREE_TABLE[0]);
	const int SAPLING_NUM = sizeof(SAPLING_TABLE) / sizeof(SAPLING_TABLE[0]);
	const int ROCK_NUM = sizeof(ROCK_TABLE) / sizeof(ROCK_TABLE[0]);
	const int PROP_NUM = TREE_NUM + SAPLING_NUM + ROCK_NUM;
}
Stage::~Stage()
{
	DeleteGO(m_skyCube);
}
bool Stage::Start()
{
	//地面は最初の1回だけ読み込む。
	if (!m_isGroundLoaded)
	{
		LoadGround();
		m_isGroundLoaded = true;
	}
	while (m_loadNum < PROP_NUM)
	{
		LoadProp(m_loadNum);
		m_loadNum++;
		if (m_isLoadSlowly)
		{
			//続きは次のフレームで読み込む。
			return false;
		}
	}
	//空。
	m_skyCube = NewGO<SkyCube>(0, "skyCube");
	m_skyCube->SetType(enSkyCubeType_Day);
	m_skyCube->SetScale(SKY_SCALE);
	m_skyCube->SetLuminance(SKY_LUMINANCE);
	m_gridMap.PrintToOutput();
	return true;
}
void Stage::AddProp(const char* filePath, const char* colliderFilePath, const Vector3& position, float scale, float angleY,float heightRate,bool canFall,float radius)
{
	auto prop = std::make_unique<Prop>();
	Quaternion rotation;
	rotation.SetRotationDeg(Vector3::Up, angleY);
	prop->modelRender.Init(filePath, nullptr, 0, enModelUpAxisY);
	prop->modelRender.SetPosition(position);
	prop->modelRender.SetRotation(rotation);
	prop->modelRender.SetScale(Vector3(scale,scale*heightRate, scale));
	prop->modelRender.Update();
	if (colliderFilePath != nullptr)
	{
		//当たり判定の形を読む。描画はしないが、見た目と同じ位置・向き・大きさにする。
		prop->colliderRender.Init(colliderFilePath, nullptr, 0, enModelUpAxisY);
		prop->colliderRender.SetPosition(position);
		prop->colliderRender.SetRotation(rotation);
		prop->colliderRender.SetScale(Vector3(scale, scale*heightRate, scale));
		prop->colliderRender.Update();
		prop->physics.CreateFromModel(prop->colliderRender.GetModel(), prop->colliderRender.GetModel().GetWorldMatrix());
	}
	prop->canFall = canFall;
	prop->position = position;
	prop->baseRotation = rotation;
	prop->radius = radius;
	m_props.push_back(std::move(prop));
}
void Stage::LoadProp(int index)
{
	//木。当たり判定は幹と枝だけの形を使う（葉には当たらない）。
	if (index < TREE_NUM)
	{
		const TreeData& tree = TREE_TABLE[index];
		const TreeKind& kind = TREE_KINDS[tree.type];
		const char* collider = tree.hasCollider ? kind.colliderFilePath : nullptr;
		AddProp(kind.filePath, collider, tree.position, tree.scale, tree.angleY, TREE_HEIGHT_RATE, tree.hasCollider, kind.radius * tree.scale);
		if (tree.hasCollider)
		{
			m_gridMap.SetCircle(tree.position, kind.radius * tree.scale, EnCellType::Climbable);
		}
		return;
	}
	//若木。
	index -= TREE_NUM;
	if (index < SAPLING_NUM)
	{
		const SaplingData& sapling = SAPLING_TABLE[index];
		m_gridMap.SetCircle(sapling.position, SAPLING_RADIUS * sapling.scale, EnCellType::Climbable);
		AddProp(SAPLING_FILE_PATH, SAPLING_COLLIDER_FILE_PATH, sapling.position, sapling.scale, sapling.angleY, TREE_HEIGHT_RATE, true, SAPLING_RADIUS * sapling.scale);
		return;
	}
	//岩。見た目と同じ形の当たり判定を付ける（リスは岩にも登れる）。
	index -= SAPLING_NUM;
	const RockData& rock = ROCK_TABLE[index];
	m_gridMap.SetCircle(rock.position, rock.scale * ROCK_RADIUS_RATE, EnCellType::Climbable);
	const char* filePath = ROCK_FILE_PATHS[rock.type - 1];
	AddProp(filePath, filePath, rock.position, rock.scale, rock.angleY, ROCK_HEIGHT_RATE, false, rock.scale * ROCK_RADIUS_RATE);
}
void Stage::Render(RenderContext& rc)
{
	for (auto& prop : m_props)
	{
		//消えた木は描かない。
		if (prop->fallState == EnFallState::Gone)
		{
			continue;
		}
		prop->modelRender.Draw(rc);
	}
	m_groundRender.Draw(rc);
}
void Stage::FallTrees()
{
	for (auto& prop : m_props)
	{
		//倒れないもの（岩と壁の外の木）ともう倒れ始めた木は飛ばす。
		if (!prop->canFall || prop->fallState != EnFallState::Stand)
		{
			continue;
		}
		prop->fallState = EnFallState::Falling;
		//木ごとに少し待ってから倒れる。
		prop->fallTimer = -FALL_DELAY_MAX * static_cast<float>(rand() % 1000) / 1000.0f;
		//森のまん中から外に向かって倒す。
		prop->fallDirection = prop->position;
		prop->fallDirection.y = 0.0f;
		prop->fallDirection.Normalize();
		//倒れてくる木にリスが引っかからないように、当たり判定は先に消す。
		prop->physics.Release();
		//地図も、木があった所を通れるにもどす。
		m_gridMap.SetCircle(prop->position, prop->radius, EnCellType::Open);
	}
}
void Stage::Update()
{
	for (auto& prop : m_props)
	{
		switch (prop->fallState)
		{
		case EnFallState::Falling:
		{
			bool isWaiting = prop->fallTimer < 0.0f;
			prop->fallTimer += g_gameTime->GetFrameDeltaTime();
			//待ち時間が終わって倒れ始めた瞬間に、1回だけ鳴らす。
			if (isWaiting && prop->fallTimer >= 0.0f)
			{
				PlaySE(EnSoundType::TreeFall);
			}
			float rate = prop->fallTimer / FALL_TIME;
			//待っている間（時間がマイナス）は、まだ倒さない。
			if (rate < 0.0f)
			{
				rate = 0.0f;
			}
			if (rate > 1.0f)
			{
				rate = 1.0f;
			}
			//2乗すると、倒れ始めはゆっくりで、だんだん速くなる（本物の木の倒れ方に近い）。
			float angle = FALL_ANGLE * rate * rate;
			//倒れる向きと上向きに直角な、横の軸で回す。
			Vector3 axis;
			axis.Cross(Vector3::Up, prop->fallDirection);
			Quaternion fallRotation;
			fallRotation.SetRotationDeg(axis, angle);
			//もとの向きに、倒れる回転をかけ合わせる。
			Quaternion rotation;
			rotation.Multiply(prop->baseRotation, fallRotation);
			prop->modelRender.SetRotation(rotation);
			prop->modelRender.Update();
			if (rate >= 1.0f)
			{
				prop->fallState = EnFallState::Sinking;
				PlaySE(EnSoundType::Thud);
				prop->fallTimer = 0.0f;
			}
			break;
		}
		case EnFallState::Sinking:
		{
			prop->fallTimer += g_gameTime->GetFrameDeltaTime();
			float rate = prop->fallTimer / SINK_TIME;
			if (rate > 1.0f)
			{
				rate = 1.0f;
			}
			Vector3 position = prop->position;
			position.y -= SINK_DEPTH * rate;
			prop->modelRender.SetPosition(position);
			prop->modelRender.Update();
			if (rate >= 1.0f)
			{
				prop->fallState = EnFallState::Gone;
			}
			break;
		}
		default:
			//立っている木と、消えた木は何もしない。
			break;
		}
	}
}
void Stage::PushOutFromProps(Vector3& position, float bodyRadius) const
{
	for (const auto& prop : m_props)
	{
		//倒れ始めた木は、もうぶつからない。
		if (prop->fallState != EnFallState::Stand)
		{
			continue;
		}
		//2つの円の半径を足した距離より近ければ、重なっている。
		PushOutFromCircle(position, prop->position, prop->radius + bodyRadius);
	}
}
void Stage::PushOutFromCircle(Vector3& position, const Vector3& center, float minDistance)
{
	//円のまん中から見た向き。上下は無視する。
	Vector3 toPosition = position - center;
	toPosition.y = 0.0f;
	float distance = toPosition.Length();
	//重なっていないときと、まん中にぴったりいて向きが決まらないときは、何もしない。
	if (distance >= minDistance || distance < 0.001f)
	{
		return;
	}
	toPosition.Normalize();
	//足りない分だけ外へ動かす。
	position += toPosition * (minDistance - distance);
}
float Stage::GetLoadRate() const
{
	return static_cast<float>(m_loadNum) / PROP_NUM;
}
void Stage::LoadGround()
{
	//地面。まん中は平らで、外側が丘になっている。見た目と同じ形の当たり判定を付ける。
	m_groundRender.Init("Assets/modelData/stage_ground.tkm", nullptr, 0, enModelUpAxisY);
	m_groundRender.Update();
	m_groundPhysics.CreateFromModel(m_groundRender.GetModel(), m_groundRender.GetModel().GetWorldMatrix());

	//見えない壁。リスが遊ぶ場所の外へ出ないようにする。描画はしない。
	m_wallRender.Init("Assets/modelData/stage_wall.tkm", nullptr, 0, enModelUpAxisY);
	m_wallRender.SetPosition(Vector3(0.0f, -100.0f, 0.0f));
	m_wallRender.SetScale(Vector3(WALL_RADIUS, WALL_HEIGHT, WALL_RADIUS));
	m_wallRender.Update();
	m_wallPhysics.CreateFromModel(m_wallRender.GetModel(), m_wallRender.GetModel().GetWorldMatrix());
	//マス目の地図を作る。木や岩を置くときに、そのマスへ印をつけていく。
	m_gridMap.Init();
}
