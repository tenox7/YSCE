

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <math.h>

#include <ysclass.h>

#include "fs.h"





const char *FsWeatherCloudLayer::CloudLayerTypeString(int cloudLayerType)
{
	switch(cloudLayerType)
	{
	default:
	case FSCLOUDLAYER_NONE:
		return "CLR";
	case FSCLOUDLAYER_OVERCAST:
		return "OVC";
	};
}

int FsWeatherCloudLayer::CloudLayerTypeFromString(const char str[])
{
	if(strcmp(str,"OVC")==0 || strcmp(str,"ovc")==0)
	{
		return FSCLOUDLAYER_OVERCAST;
	}
	return FSCLOUDLAYER_NONE;
}





FsWeather::FsWeather()
{
	wind.Set(0.0,0.0,0.0);
	fog=YSTRUE;
	fogVisibility=20000;

	transWind.Set(0.0,0.0,0.0);
	transFogVisibility=20000;

	daylightColour.SetDoubleRGB(1.0,1.0,1.0);
	nightColour.SetDoubleRGB(0.8,0.8,1.0);
	dawnColour.SetDoubleRGB(1.0,0.5,0.0);
}

FsWeather::~FsWeather()
{
}

void FsWeather::WeatherTransition(const double &dt)
{
	if(wind!=transWind)
	{
		YsVec3 d;
		double l,chg;

		chg=4.0*dt;

		d=transWind-wind;
		l=d.GetLength();
		if(l<chg)
		{
			wind=transWind;
		}
		else
		{
			d/=l;
			wind+=d*chg;
		}
	}

	if(YsEqual(fogVisibility,transFogVisibility)!=YSTRUE)
	{
		double d,chg;

		d=transFogVisibility-fogVisibility;
		chg=10000.0*dt;

		if(fabs(d)<chg)
		{
			fogVisibility=transFogVisibility;
		}
		else
		{
			if(d>0)
			{
				fogVisibility+=chg;
			}
			else
			{
				fogVisibility-=chg;
			}
		}
	}
}

const YsVec3 &FsWeather::GetWind(void) const
{
	return wind;
}

YSRESULT FsWeather::SetWind(const YsVec3 &w)
{
	wind=w;
	transWind=w;
	return YSOK;
}

YSRESULT FsWeather::SetTransWind(const YsVec3 &w)
{
	transWind=w;
	return YSOK;
}

const double &FsWeather::GetFogVisibility(void) const
{
	return fogVisibility;
}

YSRESULT FsWeather::SetFogVisibility(const double &visibility)
{
	fogVisibility=YsBound(visibility,FS_FOG_VISIBILITY_MIN,FS_FOG_VISIBILITY_MAX);
	transFogVisibility=fogVisibility;
	return YSOK;
}

YSRESULT FsWeather::SetTransFogVisibility(const double &vis)
{
	transFogVisibility=vis;
	return YSOK;
}

void FsWeather::SetFog(YSBOOL f)
{
	fog=f;
}

YSBOOL FsWeather::GetFog(void) const
{
	return fog;
}

void FsWeather::SetCloudLayer(YSSIZE_T nLayer,const FsWeatherCloudLayer layer[])
{
	cloudLayer.Set(nLayer,layer);
}

void FsWeather::AddCloudLayer(const FsWeatherCloudLayer &layer)
{
	cloudLayer.Append(layer);
}

void FsWeather::GetCloudLayer(int &nLayer,const FsWeatherCloudLayer *&layer) const
{
	nLayer=(int)cloudLayer.GetN();
	layer=cloudLayer;
}

int FsWeather::GetCloudLayerCount(void) const
{
	return (int)cloudLayer.GetN();
}

YSBOOL FsWeather::IsInCloudLayer(const YsVec3 &pos) const
{
	int i;
	forYsArray(i,cloudLayer)
	{
		if(cloudLayer[i].y0<=pos.y() && pos.y()<=cloudLayer[i].y1)
		{
			return YSTRUE;
		}
	}
	return YSFALSE;
}

////////////////////////////////////////////////////////////
// Day/night cycle.  Ported from Skipper's ysce-day-night-cycle branch.
// dayTime is measured on a 2*PI scale.  0=noon, PI=midnight.

YsColor FsWeather::GetLightColour(const double dayTime) const
{
	YsColor lightColour=(YSTRUE==IsDay(dayTime) ? daylightColour : nightColour);
	if(YSTRUE==IsDuskOrDawn(dayTime))
	{
		// Fade from day or night colour toward the dawn colour.
		const double i=DuskIntensity(dayTime);
		lightColour.SetDoubleRGB(
		    ColourInterpolate(lightColour.Rd(),dawnColour.Rd(),i),
		    ColourInterpolate(lightColour.Gd(),dawnColour.Gd(),i),
		    ColourInterpolate(lightColour.Bd(),dawnColour.Bd(),i));
	}
	return lightColour;
}

YsColor FsWeather::GetLightColour(const YsColor &skyColour,const double dayTime) const
{
	YsColor lightColour=skyColour;
	if(YSTRUE==IsDuskOrDawn(dayTime))
	{
		const double i=DuskIntensity(dayTime);
		lightColour.SetDoubleRGB(
		    ColourInterpolate(skyColour.Rd(),dawnColour.Rd(),i),
		    ColourInterpolate(skyColour.Gd(),dawnColour.Gd(),i),
		    ColourInterpolate(skyColour.Bd(),dawnColour.Bd(),i));
	}
	return lightColour;
}

double FsWeather::GetLightIntensity(const double dayTime) const
{
	double lightIntensity=1.0;
	if(YSTRUE==IsDuskOrDawn(dayTime))
	{
		lightIntensity=DuskIntensity(dayTime);
	}
	if(YSTRUE!=IsDay(dayTime))
	{
		lightIntensity=0.1;
	}
	return lightIntensity;
}

double FsWeather::ColourInterpolate(const double colour2,const double colour1,const double i) const
{
	// i=1 -> colour2,  i=0 -> colour1
	return colour1+(colour2-colour1)*i;
}

YSBOOL FsWeather::IsDay(const double dayTime) const
{
	const double t=NormalizeDayTime(dayTime);
	if(t<YsPi/2.0 || t>3.0*YsPi/2.0)
	{
		return YSTRUE;
	}
	return YSFALSE;
}

YSBOOL FsWeather::IsDuskOrDawn(const double dayTime) const
{
	// sin(t+PI/2)=cos(t).  Dusk/dawn is where the sun is close to the horizon.
	const double c=cos(dayTime);
	if(-0.2<c && c<0.2)
	{
		return YSTRUE;
	}
	return YSFALSE;
}

double FsWeather::DuskIntensity(const double dayTime) const
{
	// Dusk is between cos(dayTime)=0.2 and -0.2.  Scaled to 0.1 to 1.0.
	double lightIntensity=fabs(cos(dayTime))*5.0;
	if(lightIntensity<=0.1)
	{
		lightIntensity=0.1;
	}
	if(1.0<lightIntensity)
	{
		lightIntensity=1.0;
	}
	return lightIntensity;
}

FSENVIRONMENT FsWeather::GetDayTime(double &dayTime,const double dt,const double dayLength) const
{
	if(0.0<dayLength)
	{
		dayTime+=2.0*YsPi*dt/dayLength;
	}
	dayTime=NormalizeDayTime(dayTime);
	return GetEnvironmentFromDayTime(dayTime);
}

FSENVIRONMENT FsWeather::GetEnvironmentFromDayTime(const double dayTime) const
{
	return (YSTRUE==IsDay(dayTime) ? FSDAYLIGHT : FSNIGHT);
}

void FsWeather::SetSunPosition(YsVec3 &lightPosition,const double dayTime) const
{
	// Sun during the day, moon during the night.  Both rise in one side and set in the other.
	if(YSTRUE==IsDay(dayTime))
	{
		lightPosition.Set(cos(dayTime+YsPi/2.0),fabs(sin(dayTime+YsPi/2.0)),0.0);
	}
	else
	{
		lightPosition.Set(-cos(dayTime+YsPi/2.0),fabs(sin(dayTime+YsPi/2.0)),0.0);
	}
}

void FsWeather::GetDayTimeHours(int &hh,int &mm,int &ss,double dayTime) const
{
	// 0 is noon.  Shift by 12 hours so that 0 becomes 00:00.
	dayTime=NormalizeDayTime(dayTime+YsPi);
	const double h=dayTime*24.0/(2.0*YsPi);
	hh=(int)h;
	mm=(int)((h-(double)hh)*60.0);
	ss=(int)((((h-(double)hh)*60.0)-(double)mm)*60.0);
	hh=YsBound(hh,0,23);
	mm=YsBound(mm,0,59);
	ss=YsBound(ss,0,59);
}

double FsWeather::NormalizeDayTime(double dayTime)
{
	if(dayTime!=dayTime) // NaN
	{
		return 0.0;
	}
	dayTime=fmod(dayTime,2.0*YsPi);
	if(dayTime<0.0)
	{
		dayTime+=2.0*YsPi;
	}
	return dayTime;
}

YSRESULT FsWeather::Save(FILE *fp) const
{
	fprintf(fp,"WEATHERX\n");

	fprintf(fp,"CONSTWIND %lfm/s %lfm/s %lfm/s\n",wind.x(),wind.y(),wind.z());
	fprintf(fp,"VISIBILIT %lfm\n",fogVisibility);

	int i;
	forYsArray(i,cloudLayer)
	{
		fprintf(fp,"CLOUDLAYER %s %lfm %lfm\n",
		    FsWeatherCloudLayer::CloudLayerTypeString(cloudLayer[i].cloudLayerType),
		    cloudLayer[i].y0,
		    cloudLayer[i].y1);
	}

	fprintf(fp,"ENDWEATHER\n");

	return YSOK;
}

static const char *const weatherCmd[]=
{
	"ENDWEATHER",
	"CONSTWIND",
	"VISIBILIT",
	"CLOUDLAYER",
	NULL
};

YSRESULT FsWeather::Load(FILE *fp)
{
	// Keyword WEATHER is already read by FsWorld
	char buf[256];
	int ac;
	char *av[16];

	while(fgets(buf,256,fp)!=NULL)
	{
		if(YsArguments(&ac,av,16,buf)==YSOK)
		{
			int cmd;
			if(YsCommandNumber(&cmd,av[0],weatherCmd)==YSOK)
			{
				switch(cmd)
				{
				case 0:  // ENDWEATHER
					goto ENDWEATHER;
				case 1:  // CONSTWIND
					if(ac>=4)
					{
						double x,y,z;
						if(FsGetSpeed(x,av[1])==YSOK &&
						   FsGetSpeed(y,av[2])==YSOK &&
						   FsGetSpeed(z,av[3])==YSOK)
						{
							wind.Set(x,y,z);
							transWind.Set(x,y,z);  // 2009/04/28
						}
					}
					break;
				case 2:  // VISIBILIT
					if(ac>=2)
					{
						double l;
						if(FsGetLength(l,av[1])==YSOK)
						{
							fogVisibility=l;
							transFogVisibility=l;  // 2009/04/28
						}
					}
					break;
				case 3: // 	"CLOUDLAYER",
					if(ac>=4)
					{
						FsWeatherCloudLayer lyr;
						lyr.cloudLayerType=FsWeatherCloudLayer::CloudLayerTypeFromString(av[1]);
						FsGetLength(lyr.y0,av[2]);
						FsGetLength(lyr.y1,av[3]);
						cloudLayer.Append(lyr);
					}
					break;
				}
			}
		}
	}

ENDWEATHER:
	return YSOK;
}


