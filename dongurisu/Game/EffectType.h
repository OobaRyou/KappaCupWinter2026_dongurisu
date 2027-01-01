#pragma once
/** エフェクトの番号。ResistEffect と Init で同じ番号を使う。 */
enum class EnEffectType : int
{
	DangerCircle,	//攻撃の範囲を見せる赤い円。
	DangerBox,		//クマのひっかきの範囲を見せる、前の四角。
	DangerBite,		//ヘビのかみつきの範囲を見せる、前の四角。
	DangerDive,		//カラスの急降下の範囲を見せる、うすい四角。
	DangerDiveFill,	//カラスの急降下の範囲の中でのびていく、濃い四角。
	HitSpark,		//リスに攻撃が当たったときの火花。
	Dust,			//歩いたときに足元から立つ砂ぼこり。
};
/** エフェクトを作ったときの大きさ。円は半径10、四角は横10・前へ10で作ってある。 */
const float EFFECT_BASE_SIZE = 10.0f;
/** 地面にうまらないように浮かせる高さ。 */
const float EFFECT_HEIGHT = 3.0f;
/**
 * 円いエフェクトを出す。radius は出したい半径。
 * 再生が終わるとエフェクトは自分で消える。後で動かしたり止めたりするときは、name を付けて FindGO で探す。
 */
inline EffectEmitter* PlayEffect(EnEffectType type, const Vector3& position, float radius, const char* name = nullptr)
{
	EffectEmitter* effect = NewGO<EffectEmitter>(0, name);
	effect->Init(static_cast<int>(type));
	effect->SetPosition(position + Vector3::Up * EFFECT_HEIGHT);
	effect->SetScale(Vector3::One * (radius / EFFECT_BASE_SIZE));
	effect->Play();
	return effect;
}
/** 四角いエフェクトを、横の幅 width・前への長さ length にする倍率を返す。横(x)と前(z)を別々の倍率にして、当たり判定と同じ大きさにする。 */
inline Vector3 GetBoxEffectScale(float width, float length)
{
	return Vector3(width / EFFECT_BASE_SIZE, 1.0f, length / EFFECT_BASE_SIZE);
}
/** 四角いエフェクトを、position から rotation の前の方へ出す。width は横の幅、length は前への長さ。 */
inline EffectEmitter* PlayBoxEffect(EnEffectType type, const Vector3& position, const Quaternion& rotation, float width, float length, const char* name = nullptr)
{
	EffectEmitter* effect = PlayEffect(type, position, EFFECT_BASE_SIZE, name);
	effect->SetScale(GetBoxEffectScale(width, length));
	effect->SetRotation(rotation);
	return effect;
}
/**
 * 歩いている間に呼ぶと、interval 秒ごとに足元へ砂ぼこりを出す。
 * timer は呼ぶ側のメンバ変数で、次に出すまでの残り時間を覚えておく。radius は砂ぼこりの広がる半径。
 */
inline void PlayDustByTimer(float& timer, float interval, const Vector3& position, float radius)
{
	//残り時間を減らして、まだ残っていれば出さない。
	timer -= g_gameTime->GetFrameDeltaTime();
	if (timer > 0.0f)
	{
		return;
	}
	//時間が来たので1つ出して、次までの時間をもどす。
	timer = interval;
	PlayEffect(EnEffectType::Dust, position, radius);
}
