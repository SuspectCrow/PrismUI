#pragma once

#include "CoreMinimal.h"

/**
 * When a busy indicator shows. Work that ends within the show delay never shows one, so quick work does not flash;
 * once shown, the indicator stays for the minimum show time even if the work ends sooner, so it does not flicker.
 *
 * Pure rules on a clock its owner passes in (seconds, any origin). The owner calls Update while NeedsUpdates is true.
 */
struct PRISMUI_API FPrismBusyGate
{
	/** Seconds of work before the indicator shows. 0 or less shows it at once. */
	float ShowDelay = 0.f;

	/** Seconds the indicator stays once shown, even if the work ends sooner. */
	float MinShowTime = 0.f;

	/** Starts (true) or ends (false) the work at time Now. Returns true when IsShown changed. */
	bool SetBusy(bool bInBusy, double Now);

	/** Moves the gate to time Now. Returns true when IsShown changed. */
	bool Update(double Now);

	/** Not busy and not shown, at once: for a widget being rebuilt or a designer preview. */
	void Reset();

	bool IsBusy() const { return bBusy; }
	bool IsShown() const { return bShown; }

	/** Waiting for the delay or for the minimum show time: the owner must keep calling Update until this is false. */
	bool NeedsUpdates() const { return bBusy != bShown; }

private:
	double BusySince = 0.0;
	double ShownSince = 0.0;
	bool bBusy = false;
	bool bShown = false;
};
