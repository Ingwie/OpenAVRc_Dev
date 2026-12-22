#include "ble_native.h"
#include "ble_winrt.h"
#include "ble_protocol.h"
#include <process.h>
using namespace oavrc;

namespace {
// Windows.Devices.Bluetooth.IBluetoothLEDevice4 and
// Windows.Devices.Bluetooth.GenericAttributeProfile.IGattSessionStatics
const GUID idDevice4={0x2b605031,0x2248,0x4b2f,{0xac,0xf0,0x7c,0xee,0x36,0xfc,0x58,0x70}};
const GUID idSessionStatics={0x2e65b95c,0x539f,0x4db7,{0x82,0xa8,0x73,0xbd,0xbb,0xf7,0x3e,0xbf}};
void trace(const char *stage, long code=0) {
    wchar_t path[MAX_PATH];
    DWORD n=GetTempPathW(MAX_PATH,path);
    if(!n || n+18>=MAX_PATH)return;
    wcscat(path,L"OpenAVRc_BLE.log");
    FILE *f=_wfopen(path,L"ab");
    if(f) {
        SYSTEMTIME s;GetLocalTime(&s);
        fprintf(f,"%04u-%02u-%02u %02u:%02u:%02u BLE C++ %s (0x%08lx)\r\n",
            s.wYear,s.wMonth,s.wDay,s.wHour,s.wMinute,s.wSecond,stage,(unsigned long)code);
        fclose(f);
    }
}
}
struct BleNative::Impl {
    HANDLE wake=CreateEvent(NULL,FALSE,FALSE,NULL);
    HANDLE done=CreateEvent(NULL,FALSE,FALSE,NULL);
    HANDLE worker=NULL;
    volatile LONG cancel=0;
    enum Job { Scan, Open, Write, Quit } job;
    int result=0;
    bool connected=false,cli=false;
    const unsigned char *src=NULL;
    int len=0;
    Shared data;
    std::vector<Address> addresses;
    std::vector<std::wstring> labels;
    Address target=0;
    Obj device,session,service,rx,tx,buffers;
    Token token=0;
    bool listening=false,subscribed=false;
    ~Impl(){
        shutdown();
        if(wake)CloseHandle(wake);
        if(done)CloseHandle(done);
    }
    void pause(DWORD ms) {
        if(InterlockedCompareExchange(&cancel,0,0))throw Failure{E_ABORT,"Cancelled"};
        Sleep(ms);
    }
    template<class T> void awaitResult(Obj& op,T* result,const char* stage,DWORD timeout=6000) {
        Obj info=op.as(idAsync);
        DWORD start=GetTickCount();
        for(;;) {
            int status=0;
            info.call(7,"Async status",&status);
            if(status==1)break;
            if(status!=0) {
                HRESULT err=E_FAIL;
                info.call(8,"Async error",&err);
                throw Failure{FAILED(err)?err:E_ABORT,stage};
            }
            if(cancel || GetTickCount()-start>=timeout) {
                info.call(9,"Cancel");
                throw Failure{cancel?E_ABORT:HRESULT_FROM_WIN32(ERROR_TIMEOUT),stage};
            }
            Sleep(1);
        }
        op.call(8,stage,result);
    }
    int discover() {
        trace("Scan");
        addresses.clear();labels.clear();
        Obj w=watcher(),handler(new Handler(data,true));
        Token event=0;
        w.call(12,"Active scan",1);
        w.call(19,"Received",handler.p,&event);
        try {
            w.call(17,"Start scan");
            DWORD start=GetTickCount();
            while(GetTickCount()-start<4500)pause(50);
        }catch(...) {
            try {w.call(18,"Stop");}catch(...){}
            w.call(20,"RemoveReceived",event);throw;
        }
        w.call(18,"Stop scan");w.call(20,"RemoveReceived",event);
        Lock l(data->cs);
        for(auto& pair:data->peers) if(pair.second.uart) {
            const Address addr=pair.first;
            // Keep the MAC format independent of the MinGW wide printf ABI.
            static const wchar_t hex[] = L"0123456789ABCDEF";
            std::wstring mac = L"  [";
            for (int shift=40; shift>=0; shift-=8) {
                if (shift!=40) mac += L':';
                mac += hex[(addr >> (shift+4)) & 15];
                mac += hex[(addr >> shift) & 15];
            }
            mac += L']';
            labels.push_back((pair.second.name.empty()?L"BLE UART":pair.second.name)+mac);
            addresses.push_back(addr);
        }
        trace("UART devices",labels.size());
        return labels.empty()?92:0;
    }
    void maintainLink() {
        Obj id,op;
        device.as(idDevice4).call(6,"BluetoothDeviceId",&id.p);
        Obj stat=factory(L"Windows.Devices.Bluetooth.GenericAttributeProfile.GattSession",idSessionStatics);
        stat.call(6,"GattSession.FromDeviceIdAsync",id.p,&op.p);
        awaitResult(op,&session.p,"Create GATT session");
        unsigned char can=0;
        session.call(7,"CanMaintainConnection",&can);
        trace("CanMaintainConnection",can);
        if(!can)return;
        session.call(8,"MaintainConnection",static_cast<unsigned char>(1));
        // Some Windows stacks only finish establishing the session when
        // discovery begins. Do not require Active before starting discovery.
        DWORD start=GetTickCount();
        int state=0;
        do {
            session.call(11,"SessionStatus",&state);
            if(state==1)break;
            pause(50);
        }while(GetTickCount()-start<1800);
        trace("Session before discovery (1=active)",state);
    }
    // Enumerate the complete GATT table. BLE_SLAVE can also expose trainer
    // services. Select only the UART service and its own RX/TX characteristics.
    Obj enumerate(const Obj& parent,unsigned slot,const char* stage) {
        for(int attempt=0;attempt<2;++attempt) {
            try {
                Obj op,res,items;
                trace(stage,attempt);
                if(!attempt)parent.call(slot,stage,1,&op.p); // Uncached
                else parent.call(slot-1,stage,&op.p); // default Windows policy
                trace("GATT request submitted");
                awaitResult(op,&res.p,stage,8500);
                int status=0;res.call(6,stage,&status);
                if(status){
                    trace("GATT communication status",status);
                    Obj code;res.call(7,"GATT protocol error",&code.p);
                    if(code.p){
                        unsigned char att=0;code.call(6,"ATT code",&att);
                        trace("ATT discovery error",att);
                    }
                    if(status==1 && !attempt){pause(400);continue;}
                    throw Failure{E_FAIL,stage};
                }
                res.call(8,stage,&items.p);
                return items;
            }catch(Failure e){
                if(attempt || cancel || e.hr!=HRESULT_FROM_WIN32(ERROR_BAD_COMMAND))throw;
                trace("Discovery rejected, retry with default cache policy",e.hr);
                pause(400);
            }
        }
        throw Failure{E_FAIL,stage};
    }
    Obj selectUuid(const Obj& items,unsigned uuidSlot,const GUID& wanted,const char* stage){
        UINT32 n=0;items.call(7,stage,&n);
        trace(stage,n);
        Obj found;
        for(UINT32 i=0;i<n;++i){
            Obj item;GUID id;
            items.call(6,"GetAt",i,&item.p);
            item.call(uuidSlot,"Read UUID",&id);
            if(!IsEqualGUID(id,wanted))continue;
            if(found.p)throw Failure{E_UNEXPECTED,"Duplicate UART UUID"};
            found=item;
        }
        if(!found.p)throw Failure{E_NOINTERFACE,stage};
        return found;
    }
    void cccd(int mode) {
        Obj op;int status=-1;
        tx.call(19,"Write CCCD",mode,&op.p);
        awaitResult(op,&status,"CCCD",mode?5000:1200);
        if(status){trace("CCCD status",status);throw Failure{E_FAIL,"CCCD"};}
    }
    int open() {
        trace("Opening UART V2.1");
        Obj stat=factory(L"Windows.Devices.Bluetooth.BluetoothLEDevice",idBluetoothLEDeviceStatics),op;
        stat.call(7,"FromBluetoothAddressAsync",target,&op.p);
        awaitResult(op,&device.p,"BluetoothLEDevice");
        trace("BluetoothLEDevice obtained");
        try {maintainLink();}
        catch(Failure e){
            trace(e.stage,e.hr);
            if(cancel || (e.hr!=E_NOINTERFACE && e.hr!=REGDB_E_CLASSNOTREG))throw;
            trace("GattSession unavailable, direct discovery");
        }
        Obj services=enumerate(device.as(idBluetoothLEDevice3),9,"GetGattServices");
        service=selectUuid(services,9,uartService,"Find UART in services");
        Obj chars=enumerate(service.as(idGattDeviceService3),12,"GetCharacteristics");
        rx=selectUuid(chars,11,uartRx,"Find RX in characteristics");
        tx=selectUuid(chars,11,uartTx,"Find TX in characteristics");
        if(session.p){
            unsigned short mtu=0;
            session.call(10,"MaxPduSize",&mtu);
            trace("GATT MTU",mtu);
        }
        UINT32 rp=0,tp=0;
        rx.call(7,"RX properties",&rp);tx.call(7,"TX properties",&tp);
        if(!(rp&8) || !(tp&16))throw Failure{E_NOTIMPL,"Write/Notify required"};
        buffers=factory(L"Windows.Storage.Streams.Buffer",idBufferFactory);
        Obj handler(new Handler(data,false));
        tx.call(20,"ValueChanged",handler.p,&token);
        listening=true;cccd(1);subscribed=true;
        pause(150);
        trace("UART subscribed");return 0;
    }
    void close() {
        if(subscribed)try{cccd(0);}catch(...){trace("CCCD release failed");}
        if(listening)try{tx.call(21,"RemoveValueChanged",token);}catch(...){}
        listening=subscribed=false;
        tx=rx=buffers=Obj();
        service.close();
        if(session.p)try{session.call(8,"Release connection",static_cast<unsigned char>(0));}catch(...){}
        session.close();device.close();
    }
    void write(const unsigned char* bytes,int n) {
        Obj buf,op,res;
        buffers.call(6,"Create buffer",UINT32(n),&buf.p);
        buf.call(8,"Buffer length",UINT32(n));
        memcpy(storage(buf),bytes,n);
        // WriteWithResponse. Never repeat an ambiguous binary write.
        rx.as(idGattCharacteristic3).call(11,"WriteValueWithResult",buf.p,0,&op.p);
        awaitResult(op,&res.p,"GATT write",4000);
        int status=0;res.call(6,"Write status",&status);
        if(status) {
            Obj protocol;res.call(7,"ProtocolError",&protocol.p);
            if(protocol.p) {
                unsigned char error=0;protocol.call(6,"ATT",&error);
                trace("ATT write error",error);
            }
            throw Failure{E_FAIL,"GATT write rejected"};
        }
        Lock l(data->cs);
        if(data->broken)throw Failure{E_FAIL,"RX overflow or notification error"};
    }
    bool cancelled() {
        Lock l(data->cs);
        return std::find(data->bytes.begin(),data->bytes.end(),24)!=data->bytes.end();
    }
    void drain() {
        DWORD start=GetTickCount();
        do {
            {Lock l(data->cs);data->bytes.clear();}
            pause(150);
            Lock l(data->cs);
            if(data->bytes.empty())return;
        }while(GetTickCount()-start<600);
        throw Failure{E_FAIL,"UART busy before command (trainer?)"};
    }
    int uploadStart() {
        UploadStart parser;DWORD start=GetTickCount();
        while(GetTickCount()-start<8000) {
            {
                Lock l(data->cs);
                while(!data->bytes.empty()){
                    int rc=parser.feed(data->bytes.front());
                    if(rc==1)return 1;
                    data->bytes.pop_front();
                    if(rc)return rc;
                }
            }
            pause(2);
        }
        trace("Timeout waiting for NAK");return 0;
    }
    static unsigned __stdcall run(void* arg) {
        Impl& self=*static_cast<Impl*>(arg);
        try {
            Runtime rt;
            while(WaitForSingleObject(self.wake,INFINITE)==WAIT_OBJECT_0) {
                if(self.job==Quit)break;
                self.result=self.job==Write?0:93;
                try {
                    switch(self.job) {
                    case Scan:self.result=self.discover();break;
                    case Open:self.result=self.open();break;
                    case Write:self.result=transmit(self,self.src,self.len,self.cli);break;
                    default:break;
                    }
                }catch(Failure e){trace(e.stage,e.hr);}
                 catch(...){trace("Native BLE error");}
                SetEvent(self.done);
            }
            self.close();
        }catch(Failure e){trace(e.stage,e.hr);}
         catch(...){trace("Worker stopped");}
        return 0;
    }
    int perform(Job j,bool (*pulse)(void*)=NULL,void* user=NULL) {
        const int fail=j==Write?0:91;
        if(!wake || !done)return fail;
        if(!worker) {
            data=std::make_shared<Inbox>();
            worker=(HANDLE)_beginthreadex(NULL,0,run,this,0,NULL);
            if(!worker)return fail;
        }
        job=j;SetEvent(wake);
        HANDLE events[]={done,worker};
        for(;;){
            DWORD r=WaitForMultipleObjects(2,events,FALSE,pulse?65:INFINITE);
            if(r==WAIT_OBJECT_0)break;
            if(r!=WAIT_TIMEOUT)return fail;
            if(!cancel && !pulse(user))InterlockedExchange(&cancel,1);
        }
        if(InterlockedExchange(&cancel,0))return 94;
        return result;
    }
    void shutdown() {
        if(worker) {
            job=Quit;SetEvent(wake);WaitForSingleObject(worker,INFINITE);
            CloseHandle(worker);worker=NULL;
        }
        data.reset();connected=false;
    }
};
BleNative::BleNative():impl(new Impl){}
BleNative::~BleNative(){delete impl;}
bool BleNative::active() const{return impl->connected;}
void BleNative::stop(){impl->shutdown();}
int BleNative::scan(std::vector<std::wstring>& labels,bool (*pulse)(void*),void* user) {
    stop();int rc=impl->perform(Impl::Scan,pulse,user);
    labels=impl->labels;
    if(rc)stop();
    return rc;
}
int BleNative::openIndex(unsigned i,bool (*pulse)(void*),void* user) {
    if(i>=impl->addresses.size() || !impl->worker)return 92;
    int rc;
    impl->target=impl->addresses[i];
    rc=impl->perform(Impl::Open,pulse,user);
    if(rc)stop();else impl->connected=true;
    return rc;
}
int BleNative::start() {
    std::vector<std::wstring> labels;
    int rc=scan(labels,NULL,NULL);
    if(rc)return rc;
    if(labels.size()!=1){stop();return 95;}
    return openIndex(0,NULL,NULL);
}
int BleNative::sendBytes(const void *src,int len,bool cli) {
    if(!active())return 0;
    impl->src=static_cast<const unsigned char*>(src);impl->len=len;impl->cli=cli;
    return impl->perform(Impl::Write);
}
int BleNative::count() {
    if(!active())return 0;
    Lock l(impl->data->cs);
    return impl->data->broken?0:int(impl->data->bytes.size());
}
int BleNative::receive(char* dst,int len) {
    if(!active() || !dst || len<=0)return 0;
    Lock l(impl->data->cs);
    if(impl->data->broken)return 0;
    auto& q=impl->data->bytes;
    int n=0;
    while(n<len && !q.empty()){dst[n++]=char(q.front());q.pop_front();}
    return n;
}
