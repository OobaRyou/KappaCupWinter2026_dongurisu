#pragma once
#include "camera/CameraCollisionSolver.h"
class Player;
class Bear;
/** ゲーム中のカメラを制御する。 */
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
	/** 勝ったあとのダンスを映し始める。今のカメラの向きのまま、リスに近づいていく。 */
	void StartDanceCamera();
	/** ダンスしているリスに、カメラを少しずつ近づける。 */
	void UpdateDanceCamera();
	/**照準の近くに、生きている敵がいるかどうか調べる。*/
	bool IsEnemyNearAim();

	Bear* m_bear = nullptr;							//映しているクマ。映していないときは nullptr。
	Player* m_player=nullptr;						//プレイヤー。
	Vector3 m_toCameraPos;							//注視点から視点に向かうベクトル。
	float m_targetHeight = 0.0f;					//注視点の高さ（リスの足元から）。ダンス中は少しずつ下げる。
	bool m_isDanceCamera = false;					//ダンスを映しているか。
	CameraCollisionSolver m_cameraCollisionSolver;	//カメラが地形にめり込まないようにする。
};
