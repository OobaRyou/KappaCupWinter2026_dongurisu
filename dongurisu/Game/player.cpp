#include "stdafx.h"
#include "EffectType.h"
#include "player.h"
#include"BulletPool.h"
#include "Enemy.h"
#include "Nest.h"
#include "Stage.h"
#include "SoundType.h"
namespace {
	//木や地面を探す光線を、近い当たりへ縮めながら何回やり直すか（エンジンの光線は一番近い当たりを返さないことがあるため）。
	const int AIM_RAY_RETRY = 4;
	//弾の最大保有数
	const int MAX_AMMO = 50;
	//最大HP
	const int MAX_HP = 50;
	//一回の回復で使うどんぐりの数。、
	const int HEAL_AMMO_COST = 10;
	//一回の恢復で増えるHP
	const int HEAL_AMOUNT = 15;
	//押し出しで調べる向きの数。
	const int PUSH_OUT_DIRECTIONS = 8;

	//モデルの原点は足元より上にあるので、表示するときにこの分だけ上げて足を地面に合わせる。
	const float MODEL_FOOT_OFFSET = 9.4f;
	//歩きの速さ。
	const float WALK_SPEED = 60.0f;
	//ダッシュの速さ。
	const float DASH_SPEED = 240.0f;
	//ジャンプの初速(1秒あたり)。重力と合わせて、滞空が約0.45秒・高さが約30になる。
	const float JUMP_SPEED = 270.0f;
	//重力加速度(1秒あたり)。ジャンプアニメの空中の長さ(約0.45秒)に合わせた値。
	const float GRAVITY = 1200.0f;
	//1フレームの時間(秒)。
	const float DELTA_TIME =1.0f / 60.0f;
	//発射位置高さ
	const float MOUTH_HEIGHT = 12.0f;
	//発射位置中心からの距離
	const float MOUTH_FORWARD = 10.0f;
	//照準の先を探す一番遠い距離。弾が消えるまでに飛ぶ距離（Bullet の速さ600×2秒＝1200）に合わせる。
	const float AIM_MAX_DISTANCE = 1200.0f;
	//撃ったあと、照準の方を向き続ける時間（秒）。
	const float AIM_FACE_TIME = 0.4f;
	//照準の線からこれより近い敵は、照準がさしていることにする。
	const float AIM_ENEMY_RADIUS = 30.0f;
	//照準の先が口より手前すぎると横に撃ってしまうので、口よりこれだけ奥を最低にする。
	const float AIM_MIN_DISTANCE_FROM_MOUTH = 30.0f;
	//無敵時間
	const float INVINCIBLE_TIME = 1.0f;
	const float HIT_SPARK_HEIGHT = 20.0f;	//当たったときの火花を出す高さ。
	const float HIT_SPARK_RADIUS = 40.0f;	//当たったときの火花の大きさ。
	//登る速さ。
	const float CLIMB_SPEED = 80.0f;
	//壁を探す距離。レイの始点(リスの中心)からこの長さだけ前を調べる。
	const float WALL_CHECK_DISTANCE = 15.0f;
	//レイを飛ばす高さ。足元からだと地面に当たるので体の真ん中くらいにする。
	const float WALL_RAY_HEIGHT = 10.0f;
	//左右のレイの間隔。
	const float WALL_RAYS_SIDE = 3.0f;
	//登っている間に保つ、壁までの距離。
	const float WALL_KEEP_DISTANCE = 7.0f;
	//距離のずれを直す強さ。
	const float WALL_KEEP_POWER = 10.0f;
	//登っている間、モデルを壁から離す量。
	const float MODEL_WALL_OFFSET = 2.4f;
	//壁の上で頭の向きを変える速さ(1秒あたりの角度)。
	const float CLIMB_TURN_SPEED = 540.0f;
	//登っている間、足元のこの距離に地面があったら下り終わる。
	const float CLIMB_GROUND_CHECK = 2.0f;
	//登っている間にキャラコンへ渡す、ごく小さい上向きの速さ。上向きの間は「空中」の扱いになり、段差に乗らない。
	const float CLIMB_AIR_SPEED = 0.001f;
	//壁までの距離がこれより近かったら、外へ押し出す。リスの当たり判定の半径(6)より少し小さくする。
	const float PUSH_OUT_DISTANCE = 5.5f;
	//地上にいるとき、足元のこの距離に地面がなければ、段差から降りたと判断する。
	const float GROUND_SNAP_CHECK = 5.0f;
	//撃っている間足を遅くする
	const float GUN_SPEED = 0.7f;
	//リスまでの距離の地図で、ゴールを0にする半径。1マスの対角線の半分（35）より大きくして、必ず１マスは入るようにする。
	const float PLAYER_GOAL_RADIUS = 40.0f;
	const float CLIMB_CHECK_DISTANCE = 35.0f;		//登れるかを地図で調べる位置の、前への距離。
	const float DANCE_TURN_RATE = 0.1f;				//ダンスでカメラの方を向くとき、1フレームで残りの角度の何割を回るか。
	const float ANIMATION_INTERPOLATE_TIME = 0.2f;	//アニメーションを切り替えるときの補間時間（秒）。
	const float DUST_MIN_SPEED = 10.0f;				//地面の上をこれより速く動いていたら、砂ぼこりを出す。
	const float DUST_WALK_INTERVAL = 0.25f;			//歩いているときに砂ぼこりを出す間（秒）。
	const float DUST_DASH_INTERVAL = 0.1f;			//走っているときに砂ぼこりを出す間（秒）。速いほど、こまかく出す。
	const float DUST_RADIUS = 10.0f;				//砂ぼこりの広がる半径。
}
bool Player::Start()
{
	//巣が壊れたら止まるので、巣を探して覚えておく。巣はリスより後に作られるので、コンストラクタではなくここで探す。
	m_nest = FindGO<Nest>("nest");
	m_stage = FindGO<Stage>("stage");
	m_bulletPool = FindGO<BulletPool>("bulletPool");
	return true;

}
Player::Player()
{
	//アニメーションクリップをロードする。
	animationClips[enAnimationClip_idle].Load("Assets/modelData/idle.tka");
	animationClips[enAnimationClip_idle].SetLoopFlag(true);
	animationClips[enAnimationClip_idle2].Load("Assets/modelData/idle2.tka");
	animationClips[enAnimationClip_idle2].SetLoopFlag(true);
	animationClips[enAnimationClip_run].Load("Assets/modelData/run.tka");
	animationClips[enAnimationClip_run].SetLoopFlag(true);
	animationClips[enAnimationClip_dying].Load("Assets/modelData/dying.tka");
	animationClips[enAnimationClip_dying].SetLoopFlag(false);
	animationClips[enAnimationClip_walk].Load("Assets/modelData/walk.tka");
	animationClips[enAnimationClip_walk].SetLoopFlag(true);
	//ジャンプは1回だけ再生する。
	animationClips[enAnimationClip_jump].Load("Assets/modelData/jump.tka");
	animationClips[enAnimationClip_jump].SetLoopFlag(false);
	//登っている途中で止まったときの姿勢。走るアニメの、手足が壁に一番近い瞬間を取り出したもの。
	animationClips[enAnimationClip_climbStop].Load("Assets/modelData/climb_stop.tka");
	animationClips[enAnimationClip_climbStop].SetLoopFlag(true);
	//クマに勝ったときのダンス。結果画面に進むまでくり返す。
	animationClips[enAnimationClip_dance].Load("Assets/modelData/dance.tka");
	animationClips[enAnimationClip_dance].SetLoopFlag(true);
	//ユニティちゃんのモデルを読み込む。
	modelRender.Init("Assets/modelData/Squirrel.tkm", animationClips, enAnimationClip_Num, enModelUpAxisY);
	
	//キャラコンを初期化する。
	characterController.Init(6.0f,8.0f, m_position);
	m_ammo = MAX_AMMO;
	m_hp = MAX_HP;
}
Player::~Player()
{

}
void Player::Update()
{
	//倒れたら倒れる状態に、巣が壊れたら負けの状態にする。勝ってダンスしているときは変えない。
	if (m_state != EnPlayerState::Dance && m_state != EnPlayerState::Dead)
	{
		if (IsDead())
		{
			ChangeState(EnPlayerState::Dead);
		}
		else if (m_nest->IsBroken() && m_state != EnPlayerState::Lose)
		{
			ChangeState(EnPlayerState::Lose);
		}
	}

	//状態ごとの処理。
	switch (m_state)
	{
	case EnPlayerState::Normal:
		UpdateNormal();
		break;
	case EnPlayerState::Climb:
		UpdateClimb();
		break;
	case EnPlayerState::Dance:
		UpdateDance();
		break;
	case EnPlayerState::Stop:
	case EnPlayerState::Dead:
	case EnPlayerState::Lose:
		//操作を受け付けず、その場で止まっている。
		break;
	}

	//アニメーションの再生。
	PlayAnimation();
	//絵描きさんの更新処理。
	modelRender.Update();
}
void Player::ChangeState(EnPlayerState state)
{
	m_state = state;
}
void Player::UpdateNormal()
{
	UpdateBeforeMove();
	//ジャンプ処理。上下の速さを決めてから移動させるので、Move より先に呼ぶ。
	Jump();
	//移動処理。
	Move();
	//動いていたら、足元から砂ぼこりを出す。
	UpdateDust();
	//落ちている間に壁へ入りこまないように押し出す。
	PushOutFromWall();
	//スティックを倒した向きに壁があったら張りつく。
	Vector3 moveDir = moveSpeed;
	moveDir.y = 0.0f;
	if (moveDir.Length() > 0.001f)
	{
		moveDir.Normalize();
		if (FindWall(moveDir, m_wallNormal) && IsClimbableAhead(moveDir))
		{
			ChangeState(EnPlayerState::Climb);
			//張りついたときは頭を上にする。
			m_climbHeadAngle = 0.0f;
		}
	}
	//回転処理。
	Rotation();
	UpdateAfterMove();
}
void Player::UpdateClimb()
{
	UpdateBeforeMove();
	//登り中の移動。登り終わったら、中で地上の状態にもどす。
	Climb();
	UpdateAfterMove();
}
void Player::UpdateBeforeMove()
{
	//入力を読む。移動やジャンプより先に呼ぶ。
	m_input.Update();
	//回復。
	Heal();
	//無敵時間を減らす。0より下は「無敵ではない」と同じ扱いなので、そのままでよい。
	m_invincibleTimer -= DELTA_TIME;
	//点滅用に、フレームを数える。
	m_blinkCount += 1;
}
void Player::UpdateAfterMove()
{
	//ヘビが追いかけるための、リスまでの距離の地図を作り直す。
	UpdateDistanceMap();
	//弾発射。
	Fire();
}
void Player::Move()
{
	// 横方向の速度をリセットする
	moveSpeed.x = 0.0f;
	moveSpeed.z = 0.0f;

	// 左スティックの入力を取得する
	Vector3 stickL;
	stickL.x = g_pad[0]->GetLStickXF();
	stickL.y = g_pad[0]->GetLStickYF();

	// カメラの方向を取得する
	Vector3 forward = g_camera3D->GetForward();
	Vector3 right = g_camera3D->GetRight();

	// 高さ方向の移動を無効にする
	forward.y = 0.0f;
	right.y = 0.0f;

	//ダッシュか歩きかで速さを変える。
	float speed = WALK_SPEED;
	if (m_input.IsDash()) {
		speed = DASH_SPEED;
	}
	if (m_aimTimer > 0)
	{
		speed *= GUN_SPEED;
	}
	// スティックの入力に応じて移動速度を設定する
	right *= stickL.x * speed;
	forward *= stickL.y * speed;

	moveSpeed += right + forward;

	//足元のすぐ下に地面がなければ、段差から降りたので空中の扱いにする。
	//地面の上のままだと、キャラコンが下の地面まで一瞬で移動させて、太い幹の中へ入ることがある。
	if (characterController.IsOnGround())
	{
		Vector3 groundHit;
		if (!PhysicsWorld::GetInstance()->RayTest(m_position + Vector3::Up, m_position - Vector3::Up * GROUND_SNAP_CHECK, groundHit))
		{
			moveSpeed.y = CLIMB_AIR_SPEED;
		}
	}
	

	// キャラクターを移動させる
	m_position = characterController.Execute(moveSpeed, DELTA_TIME);

	// モデルの表示位置を更新する
	modelRender.SetPosition(
		m_position + Vector3(0.0f, MODEL_FOOT_OFFSET, 0.0f)
	);
}
void Player::UpdateDust()
{
	//上下の速さは入れずに、地面にそった速さだけを見る。
	Vector3 groundSpeed = moveSpeed;
	groundSpeed.y = 0.0f;
	float speed = groundSpeed.Length();
	//空中にいるときと、止まっているときは出さない。
	if (!characterController.IsOnGround() || speed < DUST_MIN_SPEED)
	{
		return;
	}
	//歩きより速ければ走っているので、こまかく出す。
	float interval = DUST_WALK_INTERVAL;
	if (speed > WALK_SPEED)
	{
		interval = DUST_DASH_INTERVAL;
	}
	PlayDustByTimer(m_dustTimer, interval, m_position, DUST_RADIUS);
}
void Player::Jump()
{
	// 地面にいるか確認する
	if (characterController.IsOnGround())
	{
		// 落下速度をリセットする
		moveSpeed.y = 0.0f;

		// Bボタンを押した瞬間にジャンプする
		if (m_input.IsJumpTrigger())
		{
			moveSpeed.y = JUMP_SPEED;
			PlaySE(EnSoundType::Jump);
		}
	}
	else
	{
		// 空中では重力を加える。1フレームの時間を掛けて、FPS が変わっても同じ落ち方にする。
		moveSpeed.y -= GRAVITY * DELTA_TIME;
	}
}
void Player::Rotation()
{
	m_aimTimer -= DELTA_TIME;
	//撃ったばかりなら、照準の方（カメラの前向き）を向く。移動はそのままなので横歩きになる。
	if (m_aimTimer > 0.0f)
	{
		Vector3 aimDirection = g_camera3D->GetForward();
		aimDirection.y = 0.0f;
		rotation.SetRotationYFromDirectionXZ(aimDirection);
		modelRender.SetRotation(rotation);
		return;
	}
	//xかzの移動速度があったら(スティックの入力があったら)。
	if (fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f)
	{
		//キャラクターの方向を変える。
		rotation.SetRotationYFromDirectionXZ(moveSpeed);
		//絵描きさんに回転を教える。
		modelRender.SetRotation(rotation);
	}
}
void Player::PlayAnimation()
{
	int animNo = previewAnimation;
	if (animNo == -1)
	{
		animNo = GetAnimationClip();
	}
	modelRender.PlayAnimation(animNo, ANIMATION_INTERPOLATE_TIME);
}
Player::EnAnimationClip Player::GetAnimationClip()
{
	switch (m_state)
	{
	case EnPlayerState::Dead:
		return enAnimationClip_dying;
	case EnPlayerState::Lose:
		return enAnimationClip_idle;
	case EnPlayerState::Dance:
		//まだ地面に着いていなければ、落ちている間はジャンプのアニメにする。
		if (characterController.IsOnGround())
		{
			return enAnimationClip_dance;
		}
		return enAnimationClip_jump;
	case EnPlayerState::Climb:
		return GetClimbAnimationClip();
	case EnPlayerState::Stop:
		//止まる前に木に登っていたら、登っているときの姿勢のままにする。
		if (m_stateBeforeStop == EnPlayerState::Climb)
		{
			return GetClimbAnimationClip();
		}
		return GetNormalAnimationClip();
	case EnPlayerState::Normal:
	default:
		return GetNormalAnimationClip();
	}
}
Player::EnAnimationClip Player::GetNormalAnimationClip()
{
	//空中ならjump。
	if (!characterController.IsOnGround())
	{
		return enAnimationClip_jump;
	}
	//移動中：ダッシュならrun、歩きならwalk。
	if (fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f)
	{
		if (m_input.IsDash())
		{
			return enAnimationClip_run;
		}
		return enAnimationClip_walk;
	}
	//止まっていたらidle。
	return enAnimationClip_idle;
}
Player::EnAnimationClip Player::GetClimbAnimationClip()
{
	//登り専用のアニメは作らず、走るアニメで代用する。止まったら手足を壁に付けた姿勢にする。
	if (fabsf(g_pad[0]->GetLStickXF()) >= 0.001f || fabsf(g_pad[0]->GetLStickYF()) >= 0.001f)
	{
		return enAnimationClip_run;
	}
	return enAnimationClip_climbStop;
}

//描画処理。
void Player::Render(RenderContext& rc)
{
	bool isBlinkHidden = m_invincibleTimer > 0.0f && !IsDead() && m_blinkCount % 6 < 3;
	
	
	if (!isBlinkHidden)
	{
	//リス描画処理
	modelRender.Draw(rc);
	}
}
void Player::AddAmmo(int amount)
{
	m_ammo += amount;
	if (m_ammo >= MAX_AMMO)
	{
		m_ammo = MAX_AMMO;
	}
}
void Player::RefillAmmo()
{
	m_ammo = MAX_AMMO;
}
int Player::GetAmmo()
{
	return m_ammo;
}
int Player::GetMaxAmmo()
{
	return MAX_AMMO;
}
int Player::GetMaxHp()
{
	return MAX_HP;
}
int Player::GetHp()
{
	return m_hp;
}
Bullet::EnBulletType Player::GetBulletType() const
{
	return m_bulletType;
}
void Player::SwitchBulletType(int direction)
{
	//1種類しか使えないときは、切り替える先が無いので何もしない（音も鳴らさない）。
	if (m_unlockedBulletNum <= 1)
	{
		return;
	}
	//使える種類の中だけで回す。弾は並びの順に増えるので、前から m_unlockedBulletNum 個が使える弾になる。
	//-1 のとき 0 から戻ると -1 になって配列の外を指すので、種類の数を足してから余りをとる。
	int next = (static_cast<int>(m_bulletType) + direction + m_unlockedBulletNum) % m_unlockedBulletNum;
	m_bulletType = static_cast<Bullet::EnBulletType>(next);
	PlaySE(EnSoundType::BulletSwitch);
}
bool Player::UnlockNextBullet()
{
	const int typeNum = static_cast<int>(Bullet::EnBulletType::Num);
	//もう全部使えるなら、増やさない。
	if (m_unlockedBulletNum >= typeNum)
	{
		return false;
	}
	m_unlockedBulletNum++;
	return true;
}
int Player::GetUnlockedBulletNum() const
{
	return m_unlockedBulletNum;
}
void Player::Fire()
{
	m_fireTimer -= DELTA_TIME;
	//弾の種類の切り替え。
	if (m_input.IsPrevBulletTrigger())
	{
		SwitchBulletType(-1);
	}
	if (m_input.IsNextBulletTrigger())
	{
		SwitchBulletType(1);
	}
	//撃つ間隔や数は、弾の種類ごとに Bullet が持っている。
	const Bullet::TypeData& bulletType = Bullet::GetTypeData(m_bulletType);
	//今の弾に必要な弾薬が足りなければ撃てない。
	if (m_ammo < bulletType.ammoCost)
	{
		return;
	}
	//まだ撃てる時間でなかったら何もしない
	if (m_fireTimer > 0.0f)
	{
		return;
	}
	if (!m_input.IsFirePress()) {
		return;
	}
	//カメラの向き。
	Vector3 cameraForward = g_camera3D->GetForward();

	//発射位置はリスの口のあたり。足元から上へ、カメラの向きへ少し前に出す。
	Vector3 front = cameraForward;
	front.y = 0.0f;
	front.Normalize();
	Vector3 firePosition = m_position + Vector3(0.0f, MOUTH_HEIGHT, 0.0f) + front * MOUTH_FORWARD;
	//照準が指している点を探して、口からそこへ向けて撃つ。
	//カメラは肩越しで横にずれているので、カメラの向きのまま撃つと照準から外れる。
	Vector3 cameraPosition = g_camera3D->GetPosition();
	float mouthDepth = (firePosition - cameraPosition).Dot(cameraForward);
	Vector3 aimPosition = FindAimPosition(cameraPosition, cameraForward, mouthDepth + AIM_MIN_DISTANCE_FROM_MOUTH);
	Vector3 direction = aimPosition - firePosition;
	direction.Normalize();

	for (int i=0;i < bulletType.bulletNum;i++)
	{
		float yawt = rand() / (float)RAND_MAX;
		float yawAngle = (yawt * 2.0f - 1.0f) * bulletType.spreadAngle;
		float pitcht = rand() / (float)RAND_MAX;
		float pitchAngle = (pitcht * 2.0f - 1.0f) * bulletType.spreadAngle;
		Vector3 fragmentDirection = direction;
		Quaternion yaw;
		yaw.SetRotationDeg(Vector3::Up, yawAngle);	//真上を軸に回す → 左右に振れる。
		yaw.Apply(fragmentDirection);
		Quaternion pitch;
		pitch.SetRotationDeg(g_camera3D->GetRight(), pitchAngle);	//カメラの右向きを軸に回す → 上下に振れる。
		pitch.Apply(fragmentDirection);
		Bullet* bullet = m_bulletPool->Get(m_bulletType);
		if (bullet != nullptr)
		{
			bullet->Fire(firePosition, fragmentDirection);
		}
	}
	//弾の種類ごとの音を、1回撃つたびに1つだけ鳴らす。
	PlaySE(bulletType.fireSound);
	m_ammo -= bulletType.ammoCost;
	//撃ったので、次に撃てる時間までの時間をセットする
	m_fireTimer = bulletType.fireInterval;
	//撃ったので、しばらく照準の方を向く。
	m_aimTimer = AIM_FACE_TIME;
}
Vector3 Player::FindAimPosition(const Vector3& cameraPosition, const Vector3& cameraForward, float minDistance)
{
	//何も無ければ、弾が届く一番遠いところを狙う。
	float aimDistance = AIM_MAX_DISTANCE;

	//木や地面（当たり判定がある物）を光線で探す。
	//当たったら光線をその手前まで縮めてやり直し、一番近い当たりを見つける。
	Vector3 rayEnd = cameraPosition + cameraForward * aimDistance;
	for (int i = 0; i < AIM_RAY_RETRY; i++)
	{
		Vector3 hitPosition;
		if (!PhysicsWorld::GetInstance()->RayTest(cameraPosition, rayEnd, hitPosition))
		{
			break;
		}
		float hitDistance = (hitPosition - cameraPosition).Dot(cameraForward);
		if (hitDistance >= aimDistance)
		{
			break;
		}
		aimDistance = hitDistance;
		rayEnd = cameraPosition + cameraForward * (aimDistance - 0.1f);
	}
	//敵は当たり判定の形を持っていないので、照準の線との距離で探す。
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy)
		{
			if (enemy->IsDead())
			{
				return true;
			}
			Vector3 toEnemy = enemy->GetPosition() - cameraPosition;
			//照準の線の上で、敵と同じ奥行きの点までの長さ。
			float enemyDepth = toEnemy.Dot(cameraForward);
			if (enemyDepth <= 0.0f || enemyDepth >= aimDistance)
			{
				//カメラの後ろか、今見つけている物より遠い。
				return true;
			}
			Vector3 fromLine = toEnemy - cameraForward * enemyDepth;
			if (fromLine.Length() <= AIM_ENEMY_RADIUS)
			{
				aimDistance = enemyDepth;
			}
			return true;
		});

	//口より手前を狙うと横や後ろに撃ってしまうので、最低の距離より近くはしない。
	if (aimDistance < minDistance)
	{
		aimDistance = minDistance;
	}
	return cameraPosition + cameraForward * aimDistance;
}
void Player::Heal()
{
	if (!m_input.IsHealTrigger())
	{
		return;
	}
	//どんぐりが足りないときと、HPが満タンのときは使わない。満タンで押して、むだに減るのを防ぐ。
	if (m_ammo < HEAL_AMMO_COST || m_hp >= MAX_HP)
	{
		return;
	}
	m_ammo -= HEAL_AMMO_COST;
	m_hp += HEAL_AMOUNT;
	PlaySE(EnSoundType::Heal);
	//最大を超えないようにする。
	if (m_hp > MAX_HP)
	{
		m_hp = MAX_HP;
	}
}
void Player::Damage(int damage)
{

	if (m_invincibleTimer > 0.0f)
	{
		return;
	}
	m_hp -= damage;
	m_invincibleTimer = INVINCIBLE_TIME;
	PlaySE(EnSoundType::PlayerDamage);
	//当たったことが分かるように、火花を出す。
	PlayEffect(EnEffectType::HitSpark, m_position + Vector3::Up * HIT_SPARK_HEIGHT, HIT_SPARK_RADIUS);
	if (m_hp <= 0)
	{
		m_hp = 0;
	}
}
bool Player:: IsDead() const
{
	return m_hp <= 0;
}
//forwardの向きに壁があるか調べる。
//壁があったらwallNormalに壁の向き(壁からリスの方への向き)を入れてtrueを返す。
//RayTestは当たった位置しか返さないので、左右にずらしたレイを2本飛ばして、当たった2点から壁の向きを出す。
bool Player::FindWall(const Vector3& forward, Vector3& wallNormal)
{
	//上と前の外積でリスの右向きを出す。
	Vector3 right;
	right.Cross(Vector3::Up, forward);
	//レイの始点。体の真ん中から飛ばす。前に出すと、壁にくっついたときに始点が壁の中に入って当たらなくなる。
	Vector3 rayStart = m_position + Vector3::Up * WALL_RAY_HEIGHT;
	//左のレイ。始点を左にずらして前に伸ばす。
	Vector3 leftStart = rayStart - right * WALL_RAYS_SIDE;
	Vector3 leftEnd = leftStart + forward * WALL_CHECK_DISTANCE;
	//右のレイ。左と同じで右にずらす。
	Vector3 rightStart = rayStart +right * WALL_RAYS_SIDE;
	Vector3 rightEnd = rightStart + forward * WALL_CHECK_DISTANCE;
	//レイを飛ばす。当たったらtrueが返ってきて、当たった位置が入る。
	Vector3 leftHit;
	Vector3 rightHit;
	bool isLeftHit = PhysicsWorld::GetInstance()->RayTest(leftStart, leftEnd, leftHit);
	bool isRightHit=PhysicsWorld::GetInstance()->RayTest(rightStart,rightEnd,rightHit);
	//片方でも外れたら壁の端か登りきったとこなので、壁なしにする。
	if (!isLeftHit || !isRightHit)
	{
		return false;
	}
	//当たった2点の真ん中までの距離を、壁までの距離として覚えておく。
	Vector3 toHit = (leftHit + rightHit) * 0.5f - m_position;
	toHit.y = 0.0f;
	m_wallDistance = toHit.Dot(forward);
	//当たった2点を結ぶと壁に沿った向きになる。
	Vector3 side = rightHit - leftHit;
	//上と壁に沿った向きの外積で、壁からリスの方への向きになる。
	wallNormal.Cross(Vector3::Up, side);
	//縦の壁として扱うので上下の傾きは消して、長さを1にする。
	wallNormal.y = 0.0f;
	wallNormal.Normalize();
	//探した向きと同じ側を向いてたら逆なので反対にする(念のため)。
	if (wallNormal.Dot(forward) > 0.0f)
	{
		wallNormal *= -1.0f;
	}
	return true;
}
//周りの壁に近づきすぎていたら外へ押し出す。
//キャラコンは上下に動くときに横の壁を調べないので、下ほど太い幹の横を落ちると中へ入りこんでしまう。
void Player::PushOutFromWall()
{
	//地上を歩いているときは、キャラコンが壁を調べているので何もしない。
	if (characterController.IsOnGround())
	{
		return;
	}
	Vector3 center = m_position + Vector3::Up * WALL_RAY_HEIGHT;
	Vector3 pushed = m_position;
	for (int i = 0; i < PUSH_OUT_DIRECTIONS; i++)
	{
		float angle = Math::PI * 2.0f * i / PUSH_OUT_DIRECTIONS;
		Vector3 direction(cosf(angle), 0.0f, sinf(angle));
		Vector3 hit;
		if (PhysicsWorld::GetInstance()->RayTest(center, center + direction * PUSH_OUT_DISTANCE, hit))
		{
			Vector3 toHit = hit - center;
			pushed -= direction * (PUSH_OUT_DISTANCE - toHit.Length());
		}
	}
	m_position = pushed;
	characterController.SetPosition(m_position);
	modelRender.SetPosition(m_position + Vector3::Up * MODEL_FOOT_OFFSET);
}
//登り中の移動。壁を探し直して、見つからなければ登り終わる。
void Player::Climb()
{
	//壁の方向。
	Vector3 toWall = m_wallNormal * -1.0f;
	//壁を探し直す。丸い幹でも、今いる場所の壁の向きが分かる。
	Vector3 newNormal;
	//壁がなければ登りきったので、上に跳ねて地上の動きに戻す。
	if (!FindWall(toWall, newNormal))
	{
		ChangeState(EnPlayerState::Normal);
		moveSpeed.y = JUMP_SPEED;
		PlaySE(EnSoundType::Jump);
		rotation.SetRotationYFromDirectionXZ(toWall);
		modelRender.SetRotation(rotation);
		return;
	}
	//ジャンプボタンで壁から離れる。
	if (m_input.IsJumpTrigger())
	{
		moveSpeed.y = JUMP_SPEED;
		PlaySE(EnSoundType::Jump);
		ChangeState(EnPlayerState::Normal);
		rotation.SetRotationYFromDirectionXZ(toWall);
		modelRender.SetRotation(rotation);
		return;
	}
	//当たり判定が角ばっていて向きが毎フレーム振れるので、少しずつ新しい向きに近づけてガタつきを消す。
	m_wallNormal.Lerp(0.1f, m_wallNormal, newNormal);
	m_wallNormal.Normalize();
	//壁を見たときの右向きを出す。
	Vector3 side;
	side.Cross(m_wallNormal, Vector3::Up);
	Vector3 stickL;
	stickL.x = g_pad[0]->GetLStickXF();
	stickL.y = g_pad[0]->GetLStickYF();
	//スティックで上下左右に動く。壁までの距離がずれていたら、離れすぎなら近づき、近すぎなら離れる。
	//横の移動だけキャラコンに任せる。上下をキャラコンで動かすと、幹のでこぼこに「乗った」と判定されて止まってしまう。
	moveSpeed = side * stickL.x * CLIMB_SPEED + toWall * ((m_wallDistance - WALL_KEEP_DISTANCE) * WALL_KEEP_POWER);
	moveSpeed.y = CLIMB_AIR_SPEED;
	m_position = characterController.Execute(moveSpeed, DELTA_TIME);
	//上下は自分で動かす。
	m_position.y += stickL.y * CLIMB_SPEED * DELTA_TIME;
	characterController.SetPosition(m_position);
	//モデルの表示位置を更新する。体の真ん中の高さで、足が壁に付くように離す。
	modelRender.SetPosition(m_position + Vector3::Up * WALL_RAY_HEIGHT + m_wallNormal * MODEL_WALL_OFFSET);
	//下りていて足元に地面があったら、登り終わる。頭を下にして下りてきたので、壁と反対の方を向かせる。
	if (stickL.y < 0.0f)
	{
		Vector3 groundCheckEnd = m_position - Vector3::Up * CLIMB_GROUND_CHECK;
		Vector3 groundHit;
		if (PhysicsWorld::GetInstance()->RayTest(m_position + Vector3::Up, groundCheckEnd, groundHit))
		{
			m_position.y = groundHit.y;
			characterController.SetPosition(m_position);
			moveSpeed = Vector3::Zero;
			ChangeState(EnPlayerState::Normal);
			rotation.SetRotationYFromDirectionXZ(m_wallNormal);
			modelRender.SetRotation(rotation);
			return;
		}
	}
	//スティックを倒した向きに頭を向ける。0度で上、90度で右、180度で下。離しているときは今の向きのまま。
	float targetAngle = m_climbHeadAngle;
	if (fabsf(stickL.x) >= 0.001f || fabsf(stickL.y) >= 0.001f)
	{
		targetAngle = atan2f(stickL.x, stickL.y) * 180.0f / Math::PI;
	}
	//急に反対を向かないように、近い方の回り方で少しずつ回す。
	float angleDiff = targetAngle - m_climbHeadAngle;
	if (angleDiff > 180.0f)
	{
		angleDiff -= 360.0f;
	}
	else if (angleDiff < -180.0f)
	{
		angleDiff += 360.0f;
	}
	float maxTurn = CLIMB_TURN_SPEED * DELTA_TIME;
	if (fabsf(angleDiff) <= maxTurn)
	{
		m_climbHeadAngle = targetAngle;
	}
	else if (angleDiff > 0.0f)
	{
		m_climbHeadAngle += maxTurn;
	}
	else
	{
		m_climbHeadAngle -= maxTurn;
	}
	//壁の方を向いてから右向きを軸に倒して、頭を上・お腹を壁に向ける。
	rotation.SetRotationYFromDirectionXZ(toWall);
	Quaternion pitch;
	pitch.SetRotationDeg(side, -90.0f);
	rotation.Multiply(pitch);
	//お腹を壁に向けたまま、壁の向きを軸に回して頭の向きを変える。
	Quaternion headTurn;
	headTurn.SetRotationDeg(m_wallNormal, m_climbHeadAngle);
	rotation.Multiply(headTurn);
	modelRender.SetRotation(rotation);
}
void Player::UpdateDistanceMap()
{
	GridMap& gridMap = m_stage->GetGridMap();
	int x, z;
	//地図の外にいるときは作らない。
	if (!gridMap.ToCell(m_position, x, z))
	{
		return;
	}
	//前のマスにいるなら、地図は変わらないので作り直さない。
	if (x == m_lastCellX && z == m_lastCellZ)
	{
		return;
	}
	gridMap.BuildDistanceMap(EnDistanceMap::Player, m_position, PLAYER_GOAL_RADIUS);
	m_lastCellX = x;
	m_lastCellZ = z;
}
bool Player::IsClimbableAhead(const Vector3& moveDir)
{
	//少し前の位置が、地図で「登れる」マスかを調べる。
	Vector3 checkPosition = m_position + moveDir * CLIMB_CHECK_DISTANCE;
	return m_stage->GetGridMap().GetCellType(checkPosition) == EnCellType::Climbable;
}
void Player::SetStop(bool isStop)
{
	if (isStop)
	{
		//動ける状態のときだけ止める。止まる前の状態（地上か木の上か）を覚えておき、動けるようになったらもどす。
		if (m_state == EnPlayerState::Normal || m_state == EnPlayerState::Climb)
		{
			m_stateBeforeStop = m_state;
			ChangeState(EnPlayerState::Stop);
		}
	}
	else if (m_state == EnPlayerState::Stop)
	{
		ChangeState(m_stateBeforeStop);
	}
	//止まっている間に走るアニメが流れないように、横の速さを0にする。
	moveSpeed.x = 0.0f;
	moveSpeed.z = 0.0f;
}
void Player::StartDance()
{
	//木に登っている途中でも、ダンスの状態にすれば手をはなす。
	ChangeState(EnPlayerState::Dance);
	moveSpeed = Vector3::Zero;
	//ダメージの点滅の途中で始まると、リスが消えたままになることがあるので、点滅を終わらせる。
	m_invincibleTimer = 0.0f;
}
bool Player::IsDancing() const
{
	return m_state == EnPlayerState::Dance;
}
const Vector3& Player::GetPosition() const
{
	return m_position;
}
bool Player::IsStop() const
{
	return m_state == EnPlayerState::Stop;
}
void Player::UpdateDance()
{
	//地面にいなければ、重力で落とす。地面にいれば、その場から動かさない。
	if (characterController.IsOnGround())
	{
		moveSpeed.y = 0.0f;
	}
	else
	{
		moveSpeed.y -= GRAVITY * DELTA_TIME;
	}
	m_position = characterController.Execute(moveSpeed, DELTA_TIME);
	//木の幹の横を落ちるときに、幹の中へ入らないようにする。
	PushOutFromWall();

	//カメラの方を向く。一瞬で向くと不自然なので、少しずつ回す。
	Vector3 toCamera = g_camera3D->GetPosition() - m_position;
	toCamera.y = 0.0f;
	Quaternion targetRotation;
	targetRotation.SetRotationYFromDirectionXZ(toCamera);
	rotation.Slerp(DANCE_TURN_RATE, rotation, targetRotation);

	modelRender.SetPosition(m_position + Vector3::Up * MODEL_FOOT_OFFSET);
	modelRender.SetRotation(rotation);
}
