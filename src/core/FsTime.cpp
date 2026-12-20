#include "FsTime.h"
#include <chrono>

// Portable replacement for Win32 FsTimeRawTick(): monotonic microseconds.
static long long int FsTimeRawTick(void)
{
	using namespace std::chrono;
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__==4 && __GNUC_MINOR__<7
	typedef monotonic_clock clock_type;  // gcc 4.6 (HP-UX): steady_clock is named monotonic_clock
#else
	typedef steady_clock clock_type;
#endif
	return (long long int)duration_cast<microseconds>(clock_type::now().time_since_epoch()).count();
}

FsTime::FsTime() : timeInitialized(YSFALSE),currentRawTime(0),clockList(FsClockAllocator)
{
	if (timeInitialized != YSTRUE)
	{
		InitializeTime();
	}
}

void FsTime::InitializeTime()
{
	currentRawTime = FsTimeRawTick();
	rawTimeOverflow = 0;
	currentRealTime = 0.0;
	realTimeStep = 0.0;
	timeInitialized = YSTRUE;
}

void FsTime::MakeMeAFuckingTimeHolder(FsTime *holder)
{
	FsTime *FuckityFuck = new FsTime();
	holder = FuckityFuck;
}

void FsTime::UpdateCurrentRawTime(void)
{
	long long int tickCount = FsTimeRawTick();

	if (timeInitialized != YSTRUE)
	{
		InitializeTime();
	}

	currentRawTime = tickCount;
}

long long int FsTime::GetCurrentRawTime()
{
	return rawTimeOverflow + currentRawTime;
}

void FsTime::UpdateRealTime()
{

	double prev = currentRealTime;
	UpdateCurrentRawTime();
	currentRealTime = GetCurrentRawTime() / 1000000.0;
	realTimeStep = currentRealTime - prev;
}

double FsTime::GetRealTime()
{
	return currentRealTime;
}

double FsTime::GetRealTimeStep()
{
	return realTimeStep;
}

void FsTime::IncrementAllClocks()
{
	UpdateRealTime();
	programClock.Increment(realTimeStep);
	worldClock.Increment(realTimeStep);
	loadingClock.Increment(realTimeStep);

	/*for (int i = 0; i < clockList.GetN(); i++)
	{
		YsListItem <YsClock>* neo;
		neo = clockList.GetItemFromId(i);
		IncrementThisClock(neo->dat);
	}*/
}

void FsTime::IncrementThisClock(YsClock& clk)
{
	switch (clk.state)
	{
	case YsClock::CLOCKSTATE::START:
		clk.startTime = GetRealTime();
		clk.currTime = clk.startTime;
		clk.prevTime = clk.startTime;
		clk.endTime = -1;
		clk.elapsedTime = 0;
		clk.timeStep = 0;
		clk.tickSpeed = 1.0;
		clk.state = YsClock::CLOCKSTATE::RUN;
		break;

	case YsClock::CLOCKSTATE::RUN:
		clk.prevTime = clk.currTime;
		clk.currTime += realTimeStep * clk.tickSpeed;
		clk.elapsedTime = clk.currTime - clk.startTime;
		clk.timeStep = clk.currTime - clk.prevTime;
		break;

	case YsClock::CLOCKSTATE::STOP:
		clk.endTime = GetRealTime();
		clk.elapsedTime = clk.endTime - clk.startTime;
		clk.currTime = clk.endTime;
		clk.state = YsClock::CLOCKSTATE::STOPPED;
		break;

	case YsClock::CLOCKSTATE::RESET:
		clk.startTime = 0;
		clk.currTime = 0;
		clk.prevTime = 0;
		clk.endTime = -1;
		clk.elapsedTime = 0;
		clk.timeStep = 0;
		clk.tickSpeed = 1.0;
		clk.state = YsClock::CLOCKSTATE::IDLE;
		break;

	case YsClock::CLOCKSTATE::PAUSE:
	case YsClock::CLOCKSTATE::IDLE:
		break;
	}

}

YSBOOL FsTime::CompareClocks(YsClock clk1, YsClock clk2)
{
	if (clk1.startTime == clk2.startTime &&
		clk1.currTime == clk2.currTime &&
		clk1.prevTime == clk2.prevTime &&
		clk1.endTime == clk2.endTime &&
		clk1.elapsedTime == clk2.elapsedTime &&
		clk1.timeStep == clk2.timeStep &&
		clk1.tickSpeed == clk2.tickSpeed &&
		clk1.state == clk2.state &&
		clk1.name == clk2.name)
	{
		return YSTRUE;
	}
	return YSFALSE;
}

//--------------------------------------
YsClock FsTime::CreateClock(YsString name)
{
	YsClock clk{};

	clk.name = name;

	return clk;
}

YSRESULT FsTime::AddClock(YsClock& clk, int& idx)
{
	YsListItem <YsClock>* item;
	item = clockList.Create();
	if (item != NULL)
	{
		item->dat = clk;
		idx = clockList.GetIdFromItem(item);
		return YSOK;
	}

	return YSERR;
}

YSRESULT FsTime::DeleteClock(YsClock* clkPtr)
{
	/*
	if (clkPtr->thisInTheList->GetContainer() == &clockList)
	{
		int listIdx;
		listIdx = clkPtr->thisInTheList->GetContainer()->GetIdFromItem(clkPtr->thisInTheList);
		clockList.Delete(clockList.GetItemFromId(listIdx));

		if (clkPtr->thisInTheList->GetContainer() != &clockList)
		{
			return YSOK;
		}
	}
	return YSERR;
	*/

	return YSOK;
}

YSRESULT FsTime::GetClockByIndex(int idx, YsClock& clk)
{
	YsClock nullclock;
	nullclock.InitializeClock();
	YsString nullstr = "";
	YsListItem <YsClock>* neo;

	neo = clockList.GetItemFromId(idx);
	if (neo->dat.name != nullstr)
	{
		clk = neo->dat;
		return YSOK;
	}
	return YSERR;
}

YSRESULT FsTime::GetClockByName(YsString name, YsClock& clk)
{
	for (int i = 0; i < clockList.GetN(); i++)
	{
		YsListItem <YsClock>* neo;
		neo = clockList.GetItemFromId(i);

		if (neo->dat.name == name)
		{
			clk = neo->dat;
			return YSOK;
		}
	}
	return YSERR;
}

YSRESULT FsTime::GetIndexByClock(YsClock& clk, int idx)
{
	for (int i = 0; i < clockList.GetN(); i++)
	{
		YsListItem <YsClock>* neo;
		neo = clockList.GetItemFromId(i);

		if (CompareClocks(neo->dat, clk) == YSTRUE)
		{
			idx = i;
			return YSOK;
		}
	}
	return YSERR;
}

TimeUtil::TimeUtil()
{
	printf("------------------------------TimeUtil init\n");
	SetUp();
}

void TimeUtil::SetUp()
{
	printf("FUUUUUUUUUUUUCK\n");
	timelink->MakeMeAFuckingTimeHolder(asd);
	asd->InitializeTime();
	//timelink = asd;
	printf("------------------------------TimeUtil SetUp\n");
	//fstime->InitializeTime();
	
}

FsTime TimeUtil::GetTimeSys(FsTime *holder)
{
	//FsTime fuckThis = new FsTime();
	//SetUp();
	//fuckThis->InitializeTime();
	//holder = fuckThis;
	//return holder;
	FsTime fuck;
	return fuck;
}