#include "Core/PrismBusyGate.h"

namespace PrismBusyGatePrivate
{
	/** Seconds of slack in the comparisons: a delay reached to the frame must count even after float rounding. */
	constexpr double TimeTolerance = 1e-4;
}

bool FPrismBusyGate::SetBusy(bool bInBusy, double Now)
{
	if (bBusy == bInBusy)
	{
		return false;
	}
	bBusy = bInBusy;
	if (bBusy)
	{
		BusySince = Now;
	}
	return Update(Now);
}

bool FPrismBusyGate::Update(double Now)
{
	using namespace PrismBusyGatePrivate;
	if (bBusy && !bShown && Now - BusySince + TimeTolerance >= ShowDelay)
	{
		bShown = true;
		// Measured from when it actually appeared, so the player sees it for the whole minimum time.
		ShownSince = Now;
		return true;
	}
	if (!bBusy && bShown && Now - ShownSince + TimeTolerance >= MinShowTime)
	{
		bShown = false;
		return true;
	}
	return false;
}

void FPrismBusyGate::Reset()
{
	bBusy = false;
	bShown = false;
}
