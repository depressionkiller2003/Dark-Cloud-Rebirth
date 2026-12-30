#include "RebirthPad.h"
#include "CoreMinimal.h"
#include "Misc/App.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include "Windows/PreWindowsApi.h"
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include "Windows/PostWindowsApi.h"
#include "Windows/HideWindowsPlatformTypes.h"
namespace RebirthPad
{
struct Reader
{
    IDirectInput8W* Api=nullptr;
    IDirectInputDevice8W* Device=nullptr;
    HWND Window=nullptr;
    double Retry=0;
    Edges Buttons;
    void Reset()
    {
        if(Device){Device->Unacquire(); Device->Release(); Device=nullptr;}
        Buttons={};
    }
    ~Reader(){Reset(); if(Api) Api->Release();}
    static BOOL CALLBACK Find(const DIDEVICEINSTANCEW* Info,void* Context)
    {
        auto& Self=*static_cast<Reader*>(Context);
        if(!Sony(Info->guidProduct.Data1)) return DIENUM_CONTINUE;
        IDirectInputDevice8W* Pad=nullptr;
        if(FAILED(Self.Api->CreateDevice(Info->guidInstance,&Pad,nullptr))) return DIENUM_CONTINUE;
        if(FAILED(Pad->SetDataFormat(&c_dfDIJoystick2)) ||
           FAILED(Pad->SetCooperativeLevel(Self.Window,DISCL_FOREGROUND|DISCL_NONEXCLUSIVE)) ||
           FAILED(Pad->Acquire()))
        { Pad->Release(); return DIENUM_CONTINUE; }
        Self.Device=Pad;
        return DIENUM_STOP;
    }
    Frame Read()
    {
        const double Now=FPlatformTime::Seconds();
        HWND Active=::GetActiveWindow();
        if(Window!=Active){Reset();Window=Active;Retry=0;}
        if(!Active || !FApp::HasFocus()){Buttons={};return {};}
        if(!Device)
        {
            if(Now<Retry) return {};
            Retry=Now+2;
            if(!Api && FAILED(DirectInput8Create(::GetModuleHandleW(nullptr),DIRECTINPUT_VERSION,IID_IDirectInput8W,reinterpret_cast<void**>(&Api),nullptr))) return {};
            Api->EnumDevices(DI8DEVCLASS_GAMECTRL,Find,this,DIEDFL_ATTACHEDONLY);
            if(!Device) return {};
        }
        DIJOYSTATE2 S{};
        Device->Poll();
        if(FAILED(Device->GetDeviceState(sizeof(S),&S))){Reset();return {};}
        auto F=Decode(S.lX,S.lY,S.lZ,S.lRz,S.rgdwPOV[0],S.rgbButtons);
        Buttons.Update(F,Now);
        return F;
    }
};
static Frame Current;
bool Native(){return Current.Connected;}
Frame Poll()
{
    static Reader Pad;
    static uint64 LastFrame=MAX_uint64;
    if(LastFrame!=GFrameCounter){LastFrame=GFrameCounter;Current=Pad.Read();}
    return Current;
}
}
#else
bool RebirthPad::Native(){return false;}
RebirthPad::Frame RebirthPad::Poll(){return {};}
#endif
