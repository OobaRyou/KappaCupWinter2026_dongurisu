#pragma once
struct SettingData
{
	int bgmVolume = 10;		//BGMの音量。
	int seVolume = 10;		//効果音の音量。
	int cameraSpeed = 5;	//カメラの速さ。
};
const int SETTING_MAX = 10;			//設定の一番大きい値。
const int CAMERA_SPEED_DEFAULT = 5;	//ふつうのカメラの速さ。
/** 設定を取得する。ゲーム全体で1つだけ。 */
inline SettingData& GetSetting()
{
	static SettingData setting;
	return setting;
}
/** BGMの音量の倍率（0～1）を取得する。 */
inline float GetBGMVolumeRate()
{
	return static_cast<float>(GetSetting().bgmVolume) / SETTING_MAX;
}
/** 効果音の音量の倍率（0～1）を取得する。 */
inline float GetSEVolumeRate()
{
	return static_cast<float>(GetSetting().seVolume) / SETTING_MAX;
}
/** カメラの速さの倍率を取得する。ふつうの速さが1。 */
inline float GetCameraSpeedRate()
{
	return static_cast<float>(GetSetting().cameraSpeed) / CAMERA_SPEED_DEFAULT;
}
class Setting
{
};

