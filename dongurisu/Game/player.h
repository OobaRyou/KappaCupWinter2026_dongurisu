#pragma once
#include"InputHelper.h"
#include"Bullet.h"
class Nest;
class Stage;
class BulletPool;
class Player:public IGameObject
{
public:
	Player();
	~Player();
	bool Start();
	/** 更新処理。 */
	void Update();
	/** 描画処理。 */
	void Render(RenderContext& rc);
	/** ダメージ */
	void Damage(int damage);
	/** 弾薬を増やす */
	void AddAmmo(int amount);
	/** 弾薬を満タンにする */
	void RefillAmmo();
	/** 死亡判定 */
	bool IsDead()const;
	/** 操作を止める、または動けるように戻す。ボスの登場を見せるときに使う。 */
	void SetStop(bool isStop);
	/** 勝ったときに呼ぶ。操作を止めて、カメラの方を向いてダンスを始める。 */
	void StartDance();
	/** ダンス中か。UIを消すかどうかの判断に使う。 */
	bool IsDancing() const;
	/** 弾の最大数を取得する */
	int GetMaxAmmo();
	/** 現在の弾の数を取得する */
	int GetAmmo();
	/** 最大HPを取得する。 */
	int GetMaxHp();
	/** 現在のHPを取得する */
	int GetHp();
	/** 今の弾の種類を取得する。 */
	Bullet::EnBulletType GetBulletType() const;
	/** 使える弾の種類を1つ増やす。増やせたら true、もう全部使えるなら false を返す。 */
	bool UnlockNextBullet();
	/** 使える弾の種類の数を取得する。弾を選ぶカードの表示に使う。 */
	int GetUnlockedBulletNum() const;
	/** 座標を取得する。敵やカメラが、リスの場所を知るために使う。 */
	const Vector3& GetPosition() const;
	/** 操作を止めているか。UI が、ボスの登場中に隠れるために使う。 */
	bool IsStop() const;

private:
	enum EnAnimationClip {	//アニメーション。
		enAnimationClip_idle,
		enAnimationClip_idle2,
		enAnimationClip_run,
		enAnimationClip_dying,
		enAnimationClip_walk,
		enAnimationClip_jump,
		enAnimationClip_climbStop,	//登っている途中で止まったときの姿勢。
		enAnimationClip_dance,		//クマに勝ったときのダンス。
		enAnimationClip_Num,
	};
	/** リスの状態。 */
	enum class EnPlayerState : int
	{
		Normal,	//地面と空中を動く（待機・歩き・走り・ジャンプ）。
		Climb,	//木に張りついて登る。
		Stop,	//操作できない（ボスの登場中）。
		Dance,	//勝ってダンスしている。
		Dead,	//倒れた。
		Lose,	//巣が壊れて負けた。
	};

	/** 状態を変える。 */
	void ChangeState(EnPlayerState state);
	/** 地面と空中を動く状態の処理。 */
	void UpdateNormal();
	/** 木に張りついて登る状態の処理。 */
	void UpdateClimb();
	/** 動く前に毎フレームする処理（入力・回復・無敵時間）。 */
	void UpdateBeforeMove();
	/** 動いた後に毎フレームする処理（ヘビ用の地図・弾の発射）。 */
	void UpdateAfterMove();
	/** 今の状態で再生するアニメーションを決める。 */
	EnAnimationClip GetAnimationClip();
	/** 地面と空中を動く状態のアニメーションを決める。 */
	EnAnimationClip GetNormalAnimationClip();
	/** 登っている状態のアニメーションを決める。 */
	EnAnimationClip GetClimbAnimationClip();
	/** 移動処理。 */
	void Move();
	/** ジャンプの処理 */
	void Jump();
	/** 回転処理。 */
	void Rotation();
	/** アニメーションの再生。 */
	void PlayAnimation();
	/** 弾発射 */
	void Fire();
	/** 照準（画面のまん中）が指している点を探す。敵・木・地面のうち一番近いもの。 */
	Vector3 FindAimPosition(const Vector3& cameraPosition, const Vector3& cameraForward, float minDistance);
	/** ダンス中の処理。空中や木の上にいたら地面まで落として、カメラの方を向かせる。 */
	void UpdateDance();
	/** forward の向きに壁があるかを調べる。あったら wallNormal に壁の向きを入れて true を返す。 */
	bool FindWall(const Vector3& forward, Vector3& wallNormal);
	/** moveDirの少し前のマスが、登れるマスならtrue。見えない壁を登らないようにする。 */
	bool IsClimbableAhead(const Vector3& moveDir);
	/** 登り中の移動。 */
	void Climb();
	/** 壁に近づきすぎていたら外へ押し出す。 */
	void PushOutFromWall();
	/** 回復ボタンを押されたら、どんぐりを使ってHPを回復する。 */
	void Heal();
	/** 弾の種類を切り替える。direction が 1 なら次、-1 なら前の種類にする。端まで行ったら反対の端に回る。 */
	void SwitchBulletType(int direction);
	/** 別のマスに移ったらヘビが追いかけるためのリスとの距離の地図を作り直す。 */
	void UpdateDistanceMap();
	/** 地面の上を動いている間、足元から砂ぼこりを出す。 */
	void UpdateDust();

	/** メンバ変数。 */
	ModelRender modelRender;							//モデルレンダ―。
	AnimationClip animationClips[enAnimationClip_Num];	//アニメーションクリップ。

	/** 確認用：再生するアニメーションを固定する番号。-1なら自動(移動中はrun、止まっているとidle)。 */
	int previewAnimation = -1;
	Vector3 m_position;													//座標。
	CharacterController characterController;							//キャラクターコントローラー。
	Vector3 moveSpeed;													//移動速度。
	Quaternion rotation;												//クォータニオン。
	InputHelper m_input;												//操作の判定(パッドとキーボードの違いをまとめる)。
	float m_fireTimer = 0.0f;											//次に撃てるまでの時間
	float m_aimTimer = 0.0f;											//撃ったあと、照準の方を向いていられる残り時間（秒）。
	int m_ammo = 0;														//今の弾薬数
	Bullet::EnBulletType m_bulletType = Bullet::EnBulletType::Acorn;	//今の弾の種類。
	int m_hp = 0;														//体力
	float m_invincibleTimer = 0.0f;										//被弾後の無敵時間
	int m_blinkCount = 0;												//点滅用のフレーム数
	float m_dustTimer = 0.0f;											//次に砂ぼこりを出すまでの時間（秒）。
	Vector3 m_wallNormal;												//張りついている壁の向き(壁からリスの方へ向かう向き)。
	float m_wallDistance = 0.0f;										//壁までの距離。
	float m_climbHeadAngle = 0.0f;										//壁の上での頭の向き(0度で上、90度で右、180度で下)。
	EnPlayerState m_state = EnPlayerState::Normal;						//今の状態。
	EnPlayerState m_stateBeforeStop = EnPlayerState::Normal;			//止まる前の状態（止まるのが終わったらこれに戻す）。
	Nest* m_nest=nullptr;
	Stage* m_stage = nullptr;	//地図を持っているステージ。
	BulletPool* m_bulletPool = nullptr;
	int m_lastCellX = -1;	//最後に地図を作った時にいたマス。-1ならまだ作っていない。
	int m_lastCellZ = -1;
	int m_unlockedBulletNum = 1;	//使える弾の種類の数。最初はどんぐりだけ。弾は EnBulletType の並びの順に増える。
};
