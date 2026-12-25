
#include <Arduino.h>

#include <WiFi.h>

class Network_ {
    bool paused = false;
    public:
        Network_() {};
        void begin();
        void handle();
        void pause();
        void resume();
};


extern Network_ TranceNetwork;