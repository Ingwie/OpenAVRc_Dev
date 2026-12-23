#pragma once
#include <stdint.h>
#include <cstring>

namespace oavrc {
// Stream reader. Notifications can split or concatenate packets anywhere.
// The first byte after the command may be the queued "uCLI>" prompt.
template<class IO> int download(IO& io,long expected) {
    unsigned char frame[133],previous[128];
    unsigned next=1,errors=0;
    long saved=0;
    bool initial=true;
    io.log("begin expected",expected);
    if(!io.put(21))return -4;
    for(;;) {
        int c=io.get(2000);
        if(initial && c=='u'){
            const char *tail="CLI>";
            while(*tail)if(io.get(750)!=*tail++)return -11;
            io.log("prompt consumed",5);
            c=io.get(2000);
        }
        if(c<0){
            io.log("timeout waiting for block",next);
            if(++errors>=4)return -12;
            if(!io.put(21))return -4;
            continue;
        }
        initial=false;
        if(c==24){io.log("radio CAN",next);return 1;}
        if(c==4){
            io.log("EOT bytes",saved);
            if(expected>=0 && saved!=expected)return -10;
            if(!io.put(6))return -4;
            return 0;
        }
        if(c!=1){io.log("unexpected marker",c);return -11;}
        frame[0]=1;
        for(int i=1;i<133;++i){
            int octet=io.get(1500);
            if(octet<0){io.log("short packet bytes",i);return -13;}
            frame[i]=(unsigned char)octet;
        }
        const unsigned seq=frame[1];
        const bool valid=(frame[1]^frame[2])==255 && io.crc(frame+3,frame+131);
        if(valid && next>1 && seq==((next-1)&255) && !memcmp(previous,frame+3,128)){
            io.log("duplicate ACK",next-1);
            if(++errors>=5)return -14;
            if(!io.put(6))return -4;
            continue;
        }
        if(!valid || seq!=(next&255)){
            io.log(valid?"bad sequence":"bad CRC/header",seq);
            io.log("NAK expected block",next);
            if(++errors>=5)return -14;
            if(!io.put(21))return -4;
            continue;
        }
        long n=(expected<0 || expected-saved>=128)?128:expected-saved;
        if(n<=0 || saved>2147483647L-n)return -10;
        if(!io.save(frame+3,n))return -2;
        memcpy(previous,frame+3,128);
        saved+=n;
        errors=0;
        if(!io.put(6))return -4;
        if(next<=3 || !(next%32))io.log("CRC OK ACK block",next);
        ++next;
        io.progress(saved,expected);
    }
}
}
