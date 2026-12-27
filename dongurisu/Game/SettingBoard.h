#pragma once
/** 設定の看板。上から下りてきて、音量とカメラの速さを変えられる。 */
class SettingBoard : public IGameObject
{
public:
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	/** 看板が上がりきって、消してよいか。 */
	bool IsFinished() const { return m_isFinished; }
private:
	/** 設定の項目。 */
	enum class EnItem : int
	{
		BgmVolume,		//BGMの音量。
		SeVolume,		//効果音の音量。
		CameraSpeed,	//カメラの速さ。
		Num,			//項目の数。
	};
	static const int ITEM_NUM = static_cast<int>(EnItem::Num);
	static const int ACORN_NUM = 10;	//1つの項目に並べるどんぐりの数。

	/** 項目の今の値。書きかえると、設定が変わる。 */
	int& GetValue(EnItem item);
	/** 看板が下りているときの操作。 */
	void UpdateInput();
	/** 今選んでいる項目の値を、add だけ変える。 */
	void ChangeValue(int add);
	/** 看板と、その上の絵を、今の割合と値に合わせる。 */
	void UpdateSprites();

	SpriteRender m_boardRender;							//看板。
	SpriteRender m_labelRenders[ITEM_NUM];				//項目の名前。
	SpriteRender m_acornRenders[ITEM_NUM][ACORN_NUM];	//値の数だけ光るどんぐり。

	EnItem m_selectItem = EnItem::BgmVolume;	//今選んでいる項目。
	float m_boardRate = 0.0f;					//看板が下りている割合。0で画面の外、1で下りきっている。
	bool m_isClosing = false;					//看板を上げているところか。
	bool m_isFinished = false;					//上がりきったか。
};