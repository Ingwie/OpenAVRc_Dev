#pragma once
#include <string>
#include <cstring>
namespace oavrc {
// A radio response can span notifications. Keep the NAK for XSendSub.
struct UploadStart {
    std::string line;
    int feed(unsigned char c) {
        if (c==21) return 1;
        if (c==24 || line.size()>=4096) return -1;
        line.push_back(char(c));
        if (c!='\n') return 0;
        size_t pos=line.rfind("uCLI>");
        if(pos!=std::string::npos) line.erase(0,pos+5);
        if (line=="-8\r\n" || line=="\xf8\r\n") return -8;
        if (line=="\r\n") { line.clear(); return 0; }
        return -1;
    }
};
template<class Transport>
int transmit(Transport& t, const unsigned char* data, int length, bool cli) {
    if (!data || length<=0 || length>255) return 0;
    if (!cli) {
        for(int pos=0;pos<length;pos+=20) {
            if (length==133 && t.cancelled()) return 0;
            t.write(data+pos,length-pos>20 ? 20 : length-pos);
        }
        return length;
    }
    if(length>=100) return 0;
    const unsigned char erase[10]={8,8,8,8,8,8,8,8,8,8};
    for(int i=0;i<11;++i) { t.write(erase,10); t.pause(20); }
    t.pause(150);
    t.drain();
    const unsigned char cr=13;
    for(int i=0;i<length;++i) { t.write(data+i,1); t.pause(12); }
    t.write(&cr,1);
    if(length>=8 && !memcmp(data,"cp xmdm ",8)) {
        int result=t.uploadStart();
        if(result!=1) return result==-8 ? -8 : 0;
    }
    return length;
}
}
