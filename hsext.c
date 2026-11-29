/*
 * $Id: status.c,v 1.3 2009/01/01 00:02:16 rramirez Exp $
 */
#include "Hs.h"
#include "hsExt.h"

Boolean hsEx = false;
Boolean hsExGadget = false;

void hsExSetCapability(void)
{
	UInt32 hsStatusVersion;

	hsExGadget = FtrGet (hsFtrCreator, hsFtrIDStatusGadgetRev, &hsStatusVersion) == 0;

	FtrGet (hsFtrCreator, hsFtrIDVersion, &hsStatusVersion);
	if (hsStatusVersion >= 0x05000000){
		hsEx = true;
	}
}

Boolean hsExtGadgetCapability(void)
{
	return hsExGadget;
}

void hsExtStatusGadget(FormPtr pForm)
{
	if (hsExGadget){
		if (pForm == NULL){
			HsStatusUpdateGadgets();
		} else {
			HsStatusSetGadgetType(pForm, MainBatteryLevelGadget, pmSysGadgetStatusGadgetBattery);
			HsStatusSetGadgetType(pForm, MainSignalLevelGadget, pmSysGadgetStatusGadgetSignal);
			HsStatusSetGadgetType(pForm, MainBluetoothGadget, pmSysGadgetStatusGadgetBt);
		}
	}
}

#define KeyLightAreOn() (!(HsCurrentLightCircumstance() & hsLightCircumstanceKeylightOffFlagBit))

static int KeyboardBacklight = 0;

Boolean GetKeyboardBacklight()
{
	if (hsEx){
		return (HsCurrentLightCircumstance() & hsLightCircumstanceKeylightOffFlagBit)==0;
	}
	return 0;
}

static int _SetKeyboardBacklight(Boolean State)
{
	if (hsEx && HsLightCircumstance((Boolean)(State==0),hsLightCircumstanceKeylightOff)==errNone)
		return -1;
}

int SetKeyboardBacklight(Boolean State)
{
	int Result = -1;

	if (!State) {
		if (GetKeyboardBacklight()){
			Result = _SetKeyboardBacklight(0);
			++KeyboardBacklight;
		}
	} else {
		for (; KeyboardBacklight > 0; --KeyboardBacklight){
			Result = _SetKeyboardBacklight(1);
		}
    }

	return Result;
}


static Boolean isLighter = false;

void SaveLightSate(Boolean *keylight, UInt16 *lightModeP)
{
	if (hsEx){

		HsLightMode (false, lightModeP);
		*keylight = GetKeyboardBacklight();
/*
		{
			Char s[ 55 ];
			StrPrintF( s, "%s %s", *keylight ? "On": "Off", GetKeyboardBacklight() ? "On": "Off");
			FrmCustomAlert(1998, s, "", "");
		}
*/
	}
}

void LightModeOff(void)
{
	if (hsEx){
		UInt16 mode;

		// SetKeyboardBacklight(1);
		// return;

		isLighter = true;

		// Save the current light state
		//HsLightMode (false, lightModeP);
		//*keylight = KeyLightAreOn();

		// Light mode as night-mode
		mode = hsLightModeNight;
		HsLightMode (true, &mode);

		// Turn the keylight off
		while(!KeyLightAreOn()){
			HsLightCircumstance(false, hsLightCircumstanceKeylightOff);
		}

		if( KeyLightAreOn() ){
			HsLightCircumstance(true, hsLightCircumstanceKeylightOff);
		}
	}
}


void LightModeOn(Boolean keylight, UInt16 lightModeP)
{
	if (hsEx && isLighter){
		isLighter = !isLighter;

		// SetKeyboardBacklight(1);
		// return ;

		// lightModeP = hsLightModeNormal;
		HsLightMode (true, &lightModeP);
		// HsLightCircumstance(false, hsLightCircumstanceKeylightOff);
/*
		{
			Char s[ 55 ];
			StrPrintF( s, "%s", keylight? "On": "Off");
			FrmCustomAlert(1998, s, "", "");
		}
*/
		if (keylight){
			while(KeyLightAreOn()){
				HsLightCircumstance(true, hsLightCircumstanceKeylightOff);
			}
		}
	}
}

