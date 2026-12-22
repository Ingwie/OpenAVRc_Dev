#ifndef OPENAVRC_BLE_NATIVE_H
#define OPENAVRC_BLE_NATIVE_H
#include <string>
#include <vector>

// The wx thread owns the UI, the worker owns the WinRT objects.
class BleNative {
    struct Impl;
    Impl *impl;
    BleNative(const BleNative&);
    BleNative& operator=(const BleNative&);
public:
    BleNative();
    ~BleNative();
    bool active() const;
    void stop();
    int start();
    int scan(std::vector<std::wstring>& labels, bool (*pulse)(void*), void* user);
    int openIndex(unsigned index, bool (*pulse)(void*), void* user);
    int sendBytes(const void *src,int len,bool cli=false);
    int count();
    int receive(char *dst,int len);
};
#endif
