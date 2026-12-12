#pragma once

#include <algorithm>
#include <cmath>

/** 正式小鬼飞行与数值推演共用的逻辑参数；动画锚点由主线程采样。 */
namespace ImpThrowRules {
inline constexpr int Health = 270; // 小鬼本体生命
inline constexpr float HorizontalSpeed = 300; // 小鬼脱手后的水平速度，像素/游戏秒
inline constexpr float Gravity = 500; // 飞行重力，像素/游戏秒平方
inline constexpr float OriginalAltitude = 88; // 确定既有飞行时长的原版高度，像素
inline constexpr float ReleaseOffsetX = 133; // 双方身体轨道对齐前的临时出生横距，像素
inline constexpr float ColliderLeft = -15, ColliderWidth = 40; // 小鬼碰撞框相对逻辑原点的左缘与宽度，像素
inline constexpr float ColliderCenter = ColliderLeft + ColliderWidth * .5f; // 预测使用的碰撞中心相对逻辑原点的横偏移，像素
inline constexpr float RoofReduction = 180; // 屋顶在通过投掷门槛后扣除的距离，像素
inline constexpr float MinimumDistance = 40; // 巨人超过半场锚点才可开始投掷的距离，像素

/** 输入投手逻辑原点与半场锚点的有符号距离，零表示不允许起手。 */
inline float ThrowDistance(float distance, bool roof) {
	return distance <= MinimumDistance ? 0.f : std::max(MinimumDistance, distance - (roof ? RoofReduction : 0.f));
}

/** 正式飞行时长；抬高显示起点不改变此时长。 */
inline float FlightSeconds(float distance) {
	const float vertical = .5f * (std::max(0.0f,distance)/HorizontalSpeed) * Gravity;
	return (vertical+std::sqrt(vertical*vertical+2*Gravity*OriginalAltitude))/Gravity;
}

/** 左行小鬼的预计落地逻辑原点；离手偏移已经按两套身体轨道对齐，不能再扣出生偏移。 */
inline float LandingX(float throwerX, float releaseOffsetX, float flight) {
	return throwerX - releaseOffsetX - HorizontalSpeed * flight;
}
}
