#include "stdafx.h"
#include "TitleAnimal.h"
namespace
{
	//種類ごとの設定。
	struct AnimalData
	{
		const char* modelFilePath;		//モデル。
		const char* moveAnimFilePath;	//動いてる時のアニメ。
		const char* stopAnimFilePath;	//止まっているときのアニメ。
		float speed;					//動く速さ。（１秒あたり）。
		float footOffset;				//モデルの原点が足元より上にある分。この分だけ上げて表示する。
		float scale;					//モデルの大きさ（1が元の大きさ）。
		const char* flyAnimFilePath;	//画面の外から入ってくるときと、出ていくときのアニメ。
		float flySpeed;					//入ってくるときと、出ていくときの速さ（1秒あたり）。
		float outsideHeight;			//画面の外の場所の高さ。空から来る動物は高くする。
	};

	//よい所が見つかるまで、選び直す回数の上限。見つからなくても止まらないようにする。
	const int CHOOSE_TARGET_TRY_NUM = 30;
	const int WANDER_COUNT_MIN = 3;	//うろちょろで目的地に着く回数の、一番少ないとき。
	const int WANDER_COUNT_MAX = 5;	//うろちょろで目的地に着く回数の、一番多いとき。

	//動物がウロチョロする範囲。カメラの映るところに合わせる。
	//巣の木は(0,0,400)にあって幹の半径が100なので、幹の手前の面はz=300。体の大きさの分も空けて、それより手前だけにする。
	//四角の範囲が幹の円にかからないので、範囲の中の2点をまっすぐ結んでも、幹を通りぬけることはない。
	//カメラは遠くほど広く映るので、四角のうち画面に映らない所もある。目的地を選ぶときに、画面の中に映るかも調べる。
	const float AREA_MIN_X = -250.0f;
	const float AREA_MAX_X = 250.0f;
	const float AREA_MIN_Z = 150.0f;	//これより手前だと、カメラに近すぎて大きく映りすぎる。
	const float AREA_MAX_Z = 240.0f;	//幹の根元は少し広がっているので、z=300より多めに空ける。
	//画面の外の場所を選ぶときの x の範囲。z はうろちょろと同じ範囲にして、幹を通りぬけないようにする。
	const float OUTSIDE_MIN_X = -500.0f;
	const float OUTSIDE_MAX_X = 500.0f;
	//画面のはしから、この分（ピクセル）は内側にする。体がはみ出さないようにする。
	const float SCREEN_MARGIN = 150.0f;
	//画面の外の場所は、はしからさらにこの分（ピクセル）外にする。体が全部かくれるようにする。
	const float OUTSIDE_MARGIN = 150.0f;
	const float SCREEN_HALF_WIDTH = 960.0f;		//画面の幅の半分（1920の半分）。
	const float SCREEN_HALF_HEIGHT = 540.0f;	//画面の高さの半分（1080の半分）。
	//次の目的地は、今の場所からこれ以上はなれた所にする。近すぎると、ちょっと動いてすぐ止まって見える。
	const float MIN_MOVE_DISTANCE = 90.0f;
	const float STOP_TIME_MIN = 0.5f;				//着いたあと止まっている時間の、一番短いとき（秒）。
	const float STOP_TIME_MAX = 2.0f;				//着いたあと止まっている時間の、一番長いとき（秒）。
	const float FIRST_WAIT_TIME_MIN = 0.5f;			//タイトルが出てから入ってくるまでの時間の、一番短いとき（秒）。
	const float FIRST_WAIT_TIME_MAX = 1.5f;			//タイトルが出てから入ってくるまでの時間の、一番長いとき（秒）。
	const float WAIT_TIME_MIN = 2.0f;				//出ていってから、また入ってくるまでの時間の、一番短いとき（秒）。
	const float WAIT_TIME_MAX = 5.0f;				//出ていってから、また入ってくるまでの時間の、一番長いとき（秒）。
	const float ANIMATION_INTERPOLATE_TIME = 0.2f;	//アニメを切り替えるときに、なめらかにつなぐ時間（秒）

	//動物の表。並びはEnAnimalTypeと同じにする。
	const AnimalData ANIMAL_TABLE[] =
	{
		//リス。足元はPlayerと同じ。出入りも走る。
		{"Assets/modelData/Squirrel.tkm","Assets/modelData/run.tka","Assets/modelData/idle.tka", 120.0f, 9.4f, 1.0f,
			"Assets/modelData/run.tka", 120.0f, 0.0f },
		//ヘビ。速さと大きさはゲームのヘビと同じ。原点が地面なので、足元はずらさない。出入りもはう。
		{"Assets/modelData/snake.tkm","Assets/modelData/snake_move.tka","Assets/modelData/snake_idle.tka", 40.0f, 0.0f, 1.5f,
			"Assets/modelData/snake_move.tka", 40.0f, 0.0f },
		//カラス。地面ではぴょんぴょん歩いてつつき、空から飛んできて、飛んで出ていく。
		//跳ねるアニメは、元のアニメ（crow_hopForward）から前に進む分を取りのぞいて、その場で跳ねるようにしたもの。
		//元のアニメは1秒に11.6進むので、大きさ（6）を掛けた約70で動かすと、足が地面をすべらない。大きさを変えたら速さも変える。
		{ "Assets/modelData/crow.tkm","Assets/modelData/crow_hopInPlace.tka","Assets/modelData/crow_peck.tka", 70.0f, 0.0f, 6.0f,"Assets/modelData/crow_flyStraight.tka", 200.0f, 150.0f },
	};

	static_assert(sizeof(ANIMAL_TABLE) / sizeof(ANIMAL_TABLE[0]) == static_cast<int>(TitleAnimal::EnAnimalType::Num),
		"動物の表の数を、EnAnimalType の数と同じにする。");
	//その場所が、画面のはしから少し内側に映るか。
	bool IsOnScreen(const Vector3& position)
	{
		//画面のまん中が(0,0)の座標で、どこに映るかを計算してもらう。
		Vector2 screenPosition;
		g_camera3D->CalcScreenPositionFromWorldPosition(screenPosition, position);
		return fabsf(screenPosition.x) < SCREEN_HALF_WIDTH - SCREEN_MARGIN
			&& fabsf(screenPosition.y) < SCREEN_HALF_HEIGHT - SCREEN_MARGIN;
	}
	//その場所が、画面の左右の橋より、さらに外にあるか。
	bool IsOutOfScreen(const Vector3& position)
	{
		//カメラのうしろの場所は、画面の位置の計算がおかしくなるので使わない。
		Vector3 toPosition = position - g_camera3D->GetPosition();
		if (toPosition.Dot(g_camera3D->GetForward()) <= 0.0f)
		{
			return false;
		}
		Vector2 screenPosition;
		g_camera3D->CalcScreenPositionFromWorldPosition(screenPosition, position);
		return fabsf(screenPosition.x) > SCREEN_HALF_WIDTH + OUTSIDE_MARGIN;
	}
	// min から max までの、ランダムな数を返す。 
	float RandomRange(float min, float max)
	{
		return min + (max - min) * (rand() / static_cast<float>(RAND_MAX));
	}
	//minからmaxまでの、ランダムな整数を返す（maxも入る）。
	int RandomInt(int min, int max)
	{
		return min + rand() % (max - min + 1);
	}
}
void TitleAnimal::SetType(EnAnimalType type)
{
	m_type = type;
}
bool TitleAnimal::Start()
{
	const AnimalData& data = ANIMAL_TABLE[static_cast<int>(m_type)];
	//アニメは全部、ずっとくり返す。Initがここまでに読み込んだアニメを使うので、Initより前に読み込む。
	m_animationClips[static_cast<int>(EnAnimation::Move)].Load(data.moveAnimFilePath);
	m_animationClips[static_cast<int>(EnAnimation::Move)].SetLoopFlag(true);
	m_animationClips[static_cast<int>(EnAnimation::Stop)].Load(data.stopAnimFilePath);
	m_animationClips[static_cast<int>(EnAnimation::Stop)].SetLoopFlag(true);
	m_animationClips[static_cast<int>(EnAnimation::Fly)].Load(data.flyAnimFilePath);
	m_animationClips[static_cast<int>(EnAnimation::Fly)].SetLoopFlag(true);
	m_modelRender.Init(data.modelFilePath, m_animationClips, static_cast<int>(EnAnimation::Num), enModelUpAxisY);
	m_modelRender.SetScale(data.scale, data.scale, data.scale);
	//最初は画面の外で少しだけ待って、タイトルが出てすぐに入ってくるようにする。
	m_state = EnState::Wait;
	m_waitTimer = RandomRange(FIRST_WAIT_TIME_MIN, FIRST_WAIT_TIME_MAX);
	return true;
}
void TitleAnimal::Update()
{
	const AnimalData& data = ANIMAL_TABLE[static_cast<int>(m_type)];
	switch (m_state)
	{
	case EnState::Wait:
		m_waitTimer -= g_gameTime->GetFrameDeltaTime();
		if (m_waitTimer <= 0.0f)
		{
			//画面の外に置いて、画面の中の目的地へ歩いて入ってくる。
			m_position = ChooseOutsidePosition();
			ChooseNextTarget();
			m_state = EnState::Enter;
		}
		break;
	case EnState::Enter:
		if (Walk(EnAnimation::Fly, data.flySpeed))
		{
			//入ってきたら少し休んで、何回かうろちょろする。
			m_wanderCount = RandomInt(WANDER_COUNT_MIN, WANDER_COUNT_MAX);
			m_stopTimer = RandomRange(STOP_TIME_MIN, STOP_TIME_MAX);
			ChooseNextTarget();
			m_state = EnState::Wander;
		}
		break;
	case EnState::Wander:
		if (Walk(EnAnimation::Move, data.speed))
		{
			//着いたら少し休む。
			m_stopTimer = RandomRange(STOP_TIME_MIN, STOP_TIME_MAX);
			m_wanderCount--;
			if (m_wanderCount > 0)
			{
				ChooseNextTarget();
			}
			else
			{
				//決めた回数うろちょろしたら、休んだあと画面の外へ出ていく。
				m_target = ChooseOutsidePosition();
				m_state = EnState::Exit;
			}
		}
		break;
	case EnState::Exit:
		if (Walk(EnAnimation::Fly, data.flySpeed))
		{
			//外に出たら、しばらく待ってから、また入ってくる。
			m_waitTimer = RandomRange(WAIT_TIME_MIN, WAIT_TIME_MAX);
			m_state = EnState::Wait;
		}
		break;
	}
	m_modelRender.SetPosition(m_position + Vector3::Up * data.footOffset);
	m_modelRender.SetRotation(m_rotation);
	m_modelRender.Update();
}
void TitleAnimal::Render(RenderContext& rc)
{
	//画面の外で待っている間は描かない。
	if (m_state == EnState::Wait)
	{
		return;
	}
	m_modelRender.Draw(rc);
}
void TitleAnimal::ChooseNextTarget()
{
	for (int i = 0; i < CHOOSE_TARGET_TRY_NUM; i++)
	{
		Vector3 target = Vector3(RandomRange(AREA_MIN_X, AREA_MAX_X), 0.0f, RandomRange(AREA_MIN_Z, AREA_MAX_Z));
		//画面の中に映って、今の場所から十分はなれていれば、ここに決める。そうでなければ選び直す。
		if (IsOnScreen(target) && (target - m_position).Length() >= MIN_MOVE_DISTANCE)
		{
			m_target = target;
			return;
		}
	}
	//見つからなかったときは、今の場所にとどまる（すぐ「着いた」になって、少し休んでからまた選ぶ）。
	m_target = m_position;
}
Vector3 TitleAnimal::ChooseOutsidePosition()
{
	//空から来る動物は、高い所から入ってきて、高い所へ出ていく。
	float height = ANIMAL_TABLE[static_cast<int>(m_type)].outsideHeight;
	for (int i = 0; i < CHOOSE_TARGET_TRY_NUM; i++)
	{
		Vector3 position = Vector3(RandomRange(OUTSIDE_MIN_X, OUTSIDE_MAX_X), height, RandomRange(AREA_MIN_Z, AREA_MAX_Z));
		//画面の左右のはしより外なら、ここに決める。画面に映る所なら選び直す。
		if (IsOutOfScreen(position))
		{
			return position;
		}
	}
	//見つからなかったときは、右のはしの外にする（カメラから見て右は、前にあって画面の外になる）。
	return Vector3(OUTSIDE_MAX_X, height, AREA_MAX_Z);
}
bool TitleAnimal::Walk(EnAnimation moveAnimation, float speed)
{
	if (m_stopTimer > 0.0f)
	{
		//止まって休んでいる。
		m_stopTimer -= g_gameTime->GetFrameDeltaTime();
		m_modelRender.PlayAnimation(static_cast<int>(EnAnimation::Stop), ANIMATION_INTERPOLATE_TIME);
		return false;
	}
	m_modelRender.PlayAnimation(static_cast<int>(moveAnimation), ANIMATION_INTERPOLATE_TIME);
	return MoveToTarget(speed);
}
bool TitleAnimal::MoveToTarget(float speed)
{
	Vector3 toTarget = m_target - m_position;
	float distance = toTarget.Length();
	float step = speed * g_gameTime->GetFrameDeltaTime();
	if (distance <= step)
	{
		//このフレームで着く。行きすぎないように、ぴったり目的地に置く。
		m_position = m_target;
		return true;
	}
	toTarget.Normalize();
	m_position += toTarget * step;
	//進む向きに体を向ける。
	m_rotation.SetRotationYFromDirectionXZ(toTarget);
	return false;
}
