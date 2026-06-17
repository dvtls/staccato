#pragma once

// CD74HC4067, one per board and responsible for switching local sensor outputs onto M7 output
class LocalMux {
private:
    int address_ {};
    bool initialized_ {false};
public: 
    void init();
    int getAddress() const;
    void setAddress(int channel);
};

// MCP3008, one on master board only and responsible for routing outputs from each board to MCU
class GlobalMux {
private:
    bool initialized_ {false};
    void csSelect();
    void csDeselect();
public:
    void init();
    int readChannel(int channel);
};