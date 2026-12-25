/*

Network managing module for the trance firmware

*/

#include <trance_network.h>

#include <trance_debug.h>

#include <trance_conf.h>

#include <WiFi.h>
#include <DNSServer.h>
static DNSServer dnsServer;


volatile bool staDisconnected = false;
volatile bool staGotIp = false;
bool apRunning = false;



Setting wifiSettings[] = {
  Setting("SSID", STRING, "changeme"),
  Setting("PASSWORD", STRING, "1234")
};

void wifi_settings_callback() {
  DEBUG_PRINTLN("Trance Wifi: Settings changed!");

  WiFi.disconnect();
  WiFi.mode(WIFI_AP_STA);
  //WiFi.setHostname(networkSettings[0].value.c_str());
  WiFi.begin(wifiSettings[0].value, wifiSettings[1].value);
}

Section WifiSection("Wifi", wifi_settings_callback, 2, wifiSettings);


Setting networkSettings[] = {
  Setting("hostname", STRING, "trance"),
};

void network_settings_callback() {
  DEBUG_PRINTLN("Trance Network: Settings changed!");

  WiFi.setHostname(networkSettings[0].value.c_str());
}

Section NetworkSection("Network", network_settings_callback, 1, networkSettings);

/*
// Open a AP when wifi connection is interrupted.
void wifi_fail(arduino_event_id_t wifi_event, WiFiEventInfo_t wifi_info) {
    DEBUG_PRINTLN("TRANCE NETWORK: Not able to connect, switching to AP STA mode");
    WiFi.disconnect(true);
  
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP("trance-config");
    //delay(2000);
    //WiFi.begin(wifiSettings[0].value, wifiSettings[1].value);
  
}

// Close AP when connection is successfull
void wifi_connected(arduino_event_id_t wifi_event, WiFiEventInfo_t wifi_info) {
  DEBUG_PRINTLN("TRANCE NETWORK: Connected to Wifi, siwtching to STA mode");
  WiFi.mode(WIFI_STA);
}

void ap_start(arduino_event_id_t wifi_event, WiFiEventInfo_t wifi_info) {
  DEBUG_PRINTLN("TRANCE NETWORK: Soft AP started, Starting DNS");
  //DEBUG_PRINTLN("WIFI: Soft AP IP is: %s", WiFi.softAPIP());
  dnsServer.start(53, "*", WiFi.softAPIP());
}
*/

/*
void Network_::begin() {
  // Register wifi configuration settings
  TranceConf.register_section(&WifiSection);

  // Register network configuration settings
  TranceConf.register_section(&NetworkSection);

  WiFi.onEvent(wifi_connected, ARDUINO_EVENT_WIFI_STA_GOT_IP);
  WiFi.onEvent(
    [this](arduino_event_id_t event, WiFiEventInfo_t info) {
      if (!paused) {
        wifi_fail(event, info);
      }
    },
    ARDUINO_EVENT_WIFI_STA_DISCONNECTED
  );
  WiFi.onEvent(ap_start, ARDUINO_EVENT_WIFI_AP_START);

  WiFi.mode(WIFI_STA);

  WiFi.setHostname(networkSettings[0].value.c_str());
  WiFi.begin(wifiSettings[0].value, wifiSettings[1].value);
}
*/

void Network_::begin() {
    // Register wifi configuration settings
  TranceConf.register_section(&WifiSection);

  // Register network configuration settings
  TranceConf.register_section(&NetworkSection);

  WiFi.setHostname(networkSettings[0].value.c_str());

  WiFi.onEvent(
    [](arduino_event_id_t, WiFiEventInfo_t) {
      staDisconnected = true;
    },
    ARDUINO_EVENT_WIFI_STA_DISCONNECTED
  );

  WiFi.onEvent(
    [](arduino_event_id_t, WiFiEventInfo_t) {
      staGotIp = true;
    },
    ARDUINO_EVENT_WIFI_STA_GOT_IP
  );

  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSettings[0].value, wifiSettings[1].value);
}

/*
void Network_::handle() {
  //if (WiFi.status() != WL_CONNECTED) {
  //  WiFi.begin("SSID", "PASSWORD");
  //}
  dnsServer.processNextRequest();
}*/


void Network_::handle() {
  if (paused) {
    return;
  }

  if (staDisconnected) {
    staDisconnected = false;

    if (!apRunning) {
      WiFi.mode(WIFI_AP_STA);
      apRunning = WiFi.softAP("trance-config");
      DEBUG_PRINTLN("Trance Network: Started SoftAp");

      if (apRunning) {
        dnsServer.start(53, "*", WiFi.softAPIP());
        DEBUG_PRINTLN("Trance Network: Started DNS Server");
      }
    }
  }

  if (staGotIp) {
    staGotIp = false;
    DEBUG_PRINTLN("Trance Network: Connected to network");

    if (apRunning) {
      dnsServer.stop();
      WiFi.softAPdisconnect(true);
      apRunning = false;
    }

    // Ensure station mode remains enabled after AP shutdown.
    WiFi.mode(WIFI_STA);
  }

  if (apRunning) {
    dnsServer.processNextRequest();
  }
}

void Network_::pause() {

  if (paused) {
    return;
  }

  paused = true;
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  apRunning = false;
  DEBUG_PRINTLN("Trance Network: Paused Networking");
}


void Network_::resume() {
  
  if (!paused) {
    return;
  }
  
  paused = false;
  WiFi.begin(wifiSettings[0].value, wifiSettings[1].value);
  WiFi.mode(WIFI_STA);
  DEBUG_PRINTLN("Trance Network: Resumed Networking");
}

Network_ TranceNetwork;
