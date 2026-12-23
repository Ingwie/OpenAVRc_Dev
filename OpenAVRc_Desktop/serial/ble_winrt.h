// Minimal Windows Runtime ABI for the 32-bit Code::Blocks/MinGW project.
// Interface layout and identifiers follow Windows.Devices.Bluetooth,
// GenericAttributeProfile, Windows.Foundation and Windows.Storage.Streams.
// No dependency on MSVC, WinMD tooling or a C++/WinRT projection.
#pragma once
#include <windows.h>
#include <unknwn.h>
#include <memory>
#include <string>
#include <map>
#include <deque>
#include <algorithm>
#include <stdexcept>
#include <cstdio>

namespace oavrc {
typedef unsigned long long Address;
typedef long long Token;
typedef void* StringHandle;
struct Failure { HRESULT hr; const char *stage; };
inline void check(HRESULT hr,const char* stage) {
    if(FAILED(hr)) throw Failure{hr,stage};
}
const GUID idBluetoothLEDevice3 = {0xaee9e493,0x44ac,0x40dc,{0xaf,0x33,0xb2,0xc1,0x3c,0x01,0xca,0x46}};
const GUID idBluetoothLEDeviceStatics = {0xc8cf1a19,0xf0b6,0x4bf0,{0x86,0x89,0x41,0x30,0x3d,0xe2,0xd9,0xf4}};
const GUID idBluetoothLEAdvertisementWatcher = {0xa6ac336f,0xf3d3,0x4297,{0x8d,0x6c,0xc8,0x1e,0xa6,0x62,0x3f,0x40}};
const GUID idGattDeviceService3 = {0xb293a950,0x0c53,0x437c,{0xa9,0xb3,0x5c,0x32,0x10,0xc6,0xe5,0x69}};
const GUID idGattCharacteristic3 = {0x3f3c663e,0x93d4,0x406b,{0xb8,0x17,0xdb,0x81,0xf8,0xed,0x53,0xb3}};
const GUID idBufferFactory = {0x71af914d,0xc10f,0x484b,{0xbc,0x50,0x14,0xbc,0x62,0x3b,0x3a,0x27}};
const GUID idScan = {0x90eb4eca,0xd465,0x5ea0,{0xa6,0x1c,0x03,0x3c,0x8c,0x5e,0xce,0xf2}};
const GUID idNotify = {0xc1f420f6,0x6292,0x5760,{0xa2,0xc9,0x9d,0xdf,0x98,0x68,0x3c,0xfc}};
const GUID idAsync = {0x00000036,0x0000,0x0000,{0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
const GUID idByteAccess = {0x905a0fef,0xbc53,0x11df,{0x8c,0x49,0x00,0x1e,0x4f,0xc6,0x86,0xda}};
const GUID idAgile = {0x94ea2b94,0xe9cc,0x49e0,{0xc0,0xff,0xee,0x64,0xca,0x8f,0x5b,0x90}};
const GUID idUnknown = {0x00000000,0x0000,0x0000,{0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
const GUID idClose = {0x30d5a829,0x7fa4,0x4026,{0x83,0xbb,0xd7,0x5b,0xae,0x4e,0xa9,0x9e}};
const GUID uartService = {0x6e400001,0xb5a3,0xf393,{0xe0,0xa9,0xe5,0x0e,0x24,0xdc,0xca,0x9e}};
const GUID uartRx = {0x6e400002,0xb5a3,0xf393,{0xe0,0xa9,0xe5,0x0e,0x24,0xdc,0xca,0x9e}};
const GUID uartTx = {0x6e400003,0xb5a3,0xf393,{0xe0,0xa9,0xe5,0x0e,0x24,0xdc,0xca,0x9e}};

// Slots 0..2 are IUnknown, 3..5 IInspectable. IBufferByteAccess derives
// directly from IUnknown. Pass GUIDs by value for GATT methods.
struct Obj {
    IUnknown *p;
    Obj():p(NULL){}
    explicit Obj(IUnknown *owned):p(owned){}
    Obj(const Obj& x):p(x.p){if(p)p->AddRef();}
    Obj& operator=(Obj x){std::swap(p,x.p);return *this;}
    ~Obj(){if(p)p->Release();}
    Obj as(const GUID& id) const {
        Obj out;
        check(p?p->QueryInterface(id,(void**)&out.p):E_POINTER,"QueryInterface");
        return out;
    }
    template<class... Args> void call(unsigned slot, const char* stage, Args... args) const {
        if(!p) throw Failure{E_POINTER,stage};
        typedef HRESULT (WINAPI *Fn)(IUnknown*,Args...);
        void **table;
        memcpy(&table,p,sizeof(table));
        check(reinterpret_cast<Fn>(table[slot])(p,args...),stage);
    }
    void close() {
        if(p) try { as(idClose).call(6,"Close"); } catch(...) {}
        *this=Obj();
    }
};
template<class T> T entry(const char* name) {
    HMODULE mod=GetModuleHandleW(L"combase.dll");
    if(!mod) mod=LoadLibraryW(L"combase.dll");
    FARPROC f=mod?GetProcAddress(mod,name):NULL;
    if(!f) throw Failure{E_NOTIMPL,name};
    T result;
    memcpy(&result,&f,sizeof(result));
    return result;
}
struct Runtime {
    Runtime(){check(entry<HRESULT(WINAPI*)(int)>("RoInitialize")(1),"RoInitialize MTA");}
    ~Runtime(){entry<void(WINAPI*)()>("RoUninitialize")();}
};
struct Text {
    StringHandle h;
    Text():h(NULL){}
    explicit Text(const wchar_t* s):h(NULL){
        check(entry<HRESULT(WINAPI*)(const wchar_t*,UINT32,StringHandle*)>("WindowsCreateString")
            (s,(UINT32)wcslen(s),&h),"WindowsCreateString");
    }
    ~Text(){if(h)entry<HRESULT(WINAPI*)(StringHandle)>("WindowsDeleteString")(h);}
    std::wstring str() {
        if(!h)return L"";
        UINT32 n=0;
        auto raw=entry<const wchar_t*(WINAPI*)(StringHandle,UINT32*)>("WindowsGetStringRawBuffer")(h,&n);
        return std::wstring(raw,n);
    }
};
inline Obj factory(const wchar_t* name,const GUID& id) {
    Text t(name); Obj obj;
    check(entry<HRESULT(WINAPI*)(StringHandle,REFIID,void**)>("RoGetActivationFactory")
        (t.h,id,(void**)&obj.p),"RoGetActivationFactory");
    return obj;
}
inline Obj watcher() {
    Text t(L"Windows.Devices.Bluetooth.Advertisement.BluetoothLEAdvertisementWatcher");
    Obj obj;
    check(entry<HRESULT(WINAPI*)(StringHandle,IUnknown**)>("RoActivateInstance")
        (t.h,&obj.p),"Create BLE watcher");
    return obj.as(idBluetoothLEAdvertisementWatcher);
}
struct Lock {
    CRITICAL_SECTION& cs;
    Lock(CRITICAL_SECTION& c):cs(c){EnterCriticalSection(&cs);}
    ~Lock(){LeaveCriticalSection(&cs);}
};
struct Peer { std::wstring name; bool uart=false; };
struct Inbox {
    CRITICAL_SECTION cs;
    std::map<Address,Peer> peers;
    std::deque<unsigned char> bytes;
    bool broken=false;
    Inbox(){InitializeCriticalSection(&cs);}
    ~Inbox(){DeleteCriticalSection(&cs);}
};
typedef std::shared_ptr<Inbox> Shared;
inline unsigned char *storage(const Obj& buf) {
    unsigned char* ptr=NULL;
    buf.as(idByteAccess).call(3,"Buffer bytes",&ptr);
    return ptr;
}
// Callbacks keep their own session alive. A late notification from a
// disconnected device cannot reach the next connection or any wxWindow.
struct Handler final : IUnknown {
    LONG refs;
    Shared data;
    bool scan;
    Handler(Shared d,bool s):refs(1),data(d),scan(s){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out) override {
        if(!out)return E_POINTER;
        *out=NULL;
        if(!IsEqualGUID(id,idUnknown) && !IsEqualGUID(id,idAgile) &&
           !IsEqualGUID(id,scan?idScan:idNotify))return E_NOINTERFACE;
        *out=this;AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override {return InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG n=InterlockedDecrement(&refs);if(!n)delete this;return n;
    }
    virtual HRESULT STDMETHODCALLTYPE Invoke(IUnknown*,IUnknown *args) {
        try {
            if(!args)return E_INVALIDARG;
            args->AddRef(); Obj ev(args),v;
            if(scan) {
                Address address=0; Text name; Obj ids;
                ev.call(7,"BluetoothAddress",&address);
                ev.call(10,"Advertisement",&v.p);
                v.call(8,"LocalName",&name.h);
                v.call(10,"ServiceUuids",&ids.p);
                UINT32 size=0; ids.call(7,"UUID count",&size);
                bool uart=false;
                for(UINT32 i=0;i<size;++i){
                    GUID id; ids.call(6,"UUID",i,&id);
                    if(IsEqualGUID(id,uartService))uart=true;
                }
                // BLE_SLAVE can split name and UUID across ad and scan response.
                Lock l(data->cs);
                Peer& peer=data->peers[address];
                if(name.h)peer.name=name.str();
                peer.uart|=uart;
            } else {
                ev.call(6,"CharacteristicValue",&v.p);
                UINT32 n=0; v.call(7,"Notification length",&n);
                if(!n)return S_OK;
                unsigned char* b=storage(v);
                Lock l(data->cs);
                if(data->bytes.size()+n>65536) data->broken=true;
                else data->bytes.insert(data->bytes.end(),b,b+n);
            }
            return S_OK;
        }catch(...){Lock l(data->cs);if(!scan)data->broken=true;return E_FAIL;}
    }
};
} // namespace oavrc
