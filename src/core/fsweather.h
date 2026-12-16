#ifndef FSWEATHER_IS_INCLUDED
#define FSWEATHER_IS_INCLUDED
/* { */

#include "fsdef.h"

// FS_FOG_VISIBILITY_MAX, FS_FOG_VISIBILITY_MIN, FSCLOUDLAYER_NONE, and FSCLOUDLAYER_OVERCAST are moved to fsdef.h


class FsWeatherCloudLayer
{
public:
	int cloudLayerType;
	double y0,y1;

	static const char *CloudLayerTypeString(int cloudLayerType);
	static int CloudLayerTypeFromString(const char str[]);
};



class FsWeather
{
protected:
	YsVec3 wind;
	YSBOOL fog;
	double fogVisibility;

	YsVec3 transWind;
	double transFogVisibility;

	YsArray <FsWeatherCloudLayer> cloudLayer;

	// Day/night cycle colours.  Ported from Skipper's ysce-day-night-cycle branch.
	// Brightness is controlled separately by GetLightIntensity().  These are tints.
	YsColor daylightColour;
	YsColor nightColour;
	YsColor dawnColour;

public:
	FsWeather();
	~FsWeather();

	void WeatherTransition(const double &dt);

	const YsVec3 &GetWind(void) const;
	YSRESULT SetWind(const YsVec3 &wind);
	YSRESULT SetTransWind(const YsVec3 &wind);

	const double &GetFogVisibility(void) const;
	YSRESULT SetFogVisibility(const double &visibility);
	YSRESULT SetTransFogVisibility(const double &visibility);

	void SetFog(YSBOOL f);
	void SetTransFog(YSBOOL f);
	YSBOOL GetFog(void) const;

	void SetCloudLayer(YSSIZE_T nLayer,const FsWeatherCloudLayer layer[]);
	void AddCloudLayer(const FsWeatherCloudLayer &layer);
	void GetCloudLayer(int &nLayer,const FsWeatherCloudLayer *&layer) const;
	int GetCloudLayerCount(void) const;
	YSBOOL IsInCloudLayer(const YsVec3 &pos) const;

	YSRESULT Save(FILE *fp) const;
	YSRESULT Load(FILE *fp);

	void DrawCloudLayer(const YsVec3 &cameraPos) const;


	// Day/night cycle functions.  Ported from Skipper's ysce-day-night-cycle branch.
	// dayTime is measured on a 2*PI scale.  0=noon, PI/2=dusk, PI=midnight, 3PI/2=dawn.

	/*! Returns the tint of the light (white at day, bluish at night, orange-ish at dusk/dawn).
	*/
	YsColor GetLightColour(const double dayTime) const;
	/*! Returns the given sky colour faded toward the dusk/dawn colour if dayTime is in dusk/dawn.
	*/
	YsColor GetLightColour(const YsColor &skyColour,const double dayTime) const;
	/*! Returns the light intensity.  1.0 at day, 0.1 at night, in-between at dusk/dawn.
	*/
	double GetLightIntensity(const double dayTime) const;
	double ColourInterpolate(const double colour2,const double colour1,const double i) const;
	YSBOOL IsDay(const double dayTime) const;
	YSBOOL IsDuskOrDawn(const double dayTime) const;
	double DuskIntensity(const double dayTime) const;
	/*! Advances dayTime by dt seconds where dayLength is the length of a full day in seconds,
	    and returns the environment (FSDAYLIGHT or FSNIGHT) for the new dayTime.
	*/
	FSENVIRONMENT GetDayTime(double &dayTime,const double dt,const double dayLength) const;
	FSENVIRONMENT GetEnvironmentFromDayTime(const double dayTime) const;
	/*! Sets the light direction (sun at day, moon at night) for the given dayTime.
	*/
	void SetSunPosition(YsVec3 &lightPosition,const double dayTime) const;
	/*! Converts dayTime to hours, minutes, and seconds.
	*/
	void GetDayTimeHours(int &hh,int &mm,int &ss,double dayTime) const;
	/*! Normalizes dayTime into [0,2PI).
	*/
	static double NormalizeDayTime(double dayTime);
};


/* } */
#endif
