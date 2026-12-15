#pragma once
#include "camera/CameraCollisionSolver.h"
class Player;
class Bear;
//ゲーム中のカメラを制御する。
class GameCamera : public IGameObject
{
public:
	GameCamera();
	~GameCamera();
	bool Start();
	void Update();
	/** クマの登場を映し始める。ほえ終わったら、自動でリスのカメラにもどる。 */
	void StartBossCamera(Bear* bear);
	/** クマを正面から映す。 */
	void UpdateBossCamera();
	Bear* m_bear = nullptr;	//映しているクマ。映していないときは nullptr。
	Player* m_player;	//プレイヤー。
	Vector3 m_toCameraPos;	//注視点から視点に向かうベクトル。
	CameraCollisionSolver m_cameraCollisionSolver; //カメラが地形にめり込まないようにする。
};
