#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"
#include"Bear.h"
#include "Setting.h"
namespace
{
	const float TARGET_HEIGHT = 40.0f;		//注視点の高さ（リスの足元から）。
	const float SHOULDER_OFFSET = 0.0f;	//肩越しにするため、注視点と視点を右へずらす量。
	const float CAMERA_ROTATE_SPEED = 1.3f;	//設定がふつうのときに、カメラが1フレームで回る角度（度）。
	const float BOSS_CAMERA_DISTANCE = 450.0f;	//クマからカメラまでの、前への距離。
	const float BOSS_CAMERA_SIDE = 150.0f;		//カメラを横へずらす量。少しななめから映す。
	const float BOSS_CAMERA_HEIGHT = 50.0f;		//カメラの高さ。低くして見上げると、大きく見える。
	const float BOSS_TARGET_HEIGHT = 120.0f;	//クマの足元から、見る所までの高さ。
	const float DANCE_CAMERA_DISTANCE = 60.0f;	//ダンス中の、リスからカメラまでの横の距離。
	const float DANCE_CAMERA_HEIGHT = 8.0f;		//ダンス中の、注視点から見たカメラの高さ。
	const float DANCE_TARGET_HEIGHT = 15.0f;	//ダンス中の注視点の高さ。リスの体のまん中くらい。
	const float DANCE_CAMERA_RATE = 0.05f;		//1フレームで、目標までの残りの何割を近づけるか。
}

GameCamera::GameCamera()
{
}


GameCamera::~GameCamera()
{
}
bool GameCamera::Start()
{
	//注視点から視点までのベクトルを設定。
	m_toCameraPos.Set(0.0f, 30.0f, -90.0f);
	m_targetHeight = TARGET_HEIGHT;
	//プレイヤーのインスタンスを探す。
	m_player = FindGO<Player>("player");

	//カメラのニアクリップとファークリップを設定する。
	g_camera3D->SetNear(1.0f);
	g_camera3D->SetFar(10000.0f);

	m_cameraCollisionSolver.Init(1.0f);

	return true;
}
void GameCamera::Update()
{
	//クマの登場中は、クマを映す。
	if (m_bear != nullptr)
	{
		if (m_bear->IsAppearing())
		{
			UpdateBossCamera();
			return;
		}
		//ほえ終わったので、リスのカメラにもどす。
		m_bear = nullptr;
	}
	//勝ったあとは、ダンスしているリスを映す。
	if (m_isDanceCamera)
	{
		UpdateDanceCamera();
		return;
	}
	//カメラを更新。
	//注視点を計算する。
	Vector3 target = m_player->position;
	//プレイヤの足元からちょっと上を注視点とする。
	target.y += TARGET_HEIGHT;

	Vector3 toCameraPosOld = m_toCameraPos;
	//パッドの入力を使ってカメラを回す。
	float x = g_pad[0]->GetRStickXF();
	float y = g_pad[0]->GetRStickYF();
	//設定のカメラの速さを、回す角度にかける。
	float rotateSpeed = CAMERA_ROTATE_SPEED * GetCameraSpeedRate();
	//Y軸周りの回転
	Quaternion qRot;
	qRot.SetRotationDeg(Vector3::AxisY, rotateSpeed * x);
	qRot.Apply(m_toCameraPos);
	//X軸周りの回転。
	Vector3 axisX;
	axisX.Cross(Vector3::AxisY, m_toCameraPos);
	axisX.Normalize();
	qRot.SetRotationDeg(axisX, rotateSpeed * y);
	qRot.Apply(m_toCameraPos);
	//カメラの回転の上限をチェックする。
	//注視点から視点までのベクトルを正規化する。
	//正規化すると、ベクトルの大きさが１になる。
	//大きさが１になるということは、ベクトルから強さがなくなり、方向のみの情報となるということ。
	Vector3 toPosDir = m_toCameraPos;
	toPosDir.Normalize();
	if (toPosDir.y < -0.2f) {
		//カメラが上向きすぎ。
		m_toCameraPos = toCameraPosOld;
	}
	else if (toPosDir.y > 0.9f) {
		//カメラが下向きすぎ。
		m_toCameraPos = toCameraPosOld;
	}

	//カメラから見た右向き（横だけ）を求めて、注視点を右へずらす。
	//リスが画面の左寄りに映り、画面のまん中（照準）の先が見えるようになる。
	Vector3 forward = m_toCameraPos * -1.0f;
	forward.y = 0.0f;
	forward.Normalize();
	Vector3 right;
	right.Cross(Vector3::AxisY, forward);
	target += right * SHOULDER_OFFSET;

	//視点を計算する。
	Vector3 pos = target + m_toCameraPos;
	//木や地形にめり込まないように、ぶつかったら手前に寄せる。
	Vector3 newpos;
	m_cameraCollisionSolver.Execute(newpos, pos, target);
	//メインカメラに注視点と視点を設定する。
	g_camera3D->SetTarget(target);
	g_camera3D->SetPosition(newpos);

	//カメラの更新。
	g_camera3D->Update();
}
void GameCamera::StartBossCamera(Bear* bear)
{
	m_bear = bear;
}
void GameCamera::UpdateBossCamera()
{
	Vector3 forward = m_bear->GetForward();
	//上向きと前向きの両方に直角な向きが、横の向きになる。
	Vector3 right;
	right.Cross(Vector3::AxisY, forward);

	Vector3 target = m_bear->GetPosition();
	target.y += BOSS_TARGET_HEIGHT;
	Vector3 cameraPosition = m_bear->GetPosition();
	cameraPosition += forward * BOSS_CAMERA_DISTANCE;
	cameraPosition += right * BOSS_CAMERA_SIDE;
	cameraPosition.y += BOSS_CAMERA_HEIGHT;

	g_camera3D->SetTarget(target);
	g_camera3D->SetPosition(cameraPosition);
	g_camera3D->Update();
}
void GameCamera::StartDanceCamera()
{
	m_isDanceCamera = true;
}
void GameCamera::UpdateDanceCamera()
{
	//今のカメラの横の向きはそのままで、距離と高さだけを変えた位置を目標にする。
	Vector3 goal = m_toCameraPos;
	goal.y = 0.0f;
	goal.Normalize();
	goal *= DANCE_CAMERA_DISTANCE;
	goal.y = DANCE_CAMERA_HEIGHT;
	//目標へ少しずつ近づけるので、カメラが急に飛ばない。
	m_toCameraPos.Lerp(DANCE_CAMERA_RATE, m_toCameraPos, goal);
	m_targetHeight += (DANCE_TARGET_HEIGHT - m_targetHeight) * DANCE_CAMERA_RATE;

	Vector3 target = m_player->position;
	target.y += m_targetHeight;
	//木や地形にめり込まないように、ぶつかったら手前に寄せる。
	Vector3 cameraPosition;
	m_cameraCollisionSolver.Execute(cameraPosition, target + m_toCameraPos, target);
	g_camera3D->SetTarget(target);
	g_camera3D->SetPosition(cameraPosition);
	g_camera3D->Update();
}
