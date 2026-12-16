#pragma once

namespace Atlas
{
	class ColorUtils
	{
	public:
		static float SRGBToLinearChannel(float value)
		{
			// IEC 61966-2-1 values
			if (value <= 0.04045f)
			{
				return value / 12.92f;
			}
			return std::pow((value + 0.055f) / 1.055f, 2.4f);
		}

		template <typename T>
		static T SRGBToLinear(float r, float g, float b, float a = 1.0f)
		{
			return T{
				SRGBToLinearChannel(r),
				SRGBToLinearChannel(g),
				SRGBToLinearChannel(b),
				a
			};
		}
	};
}