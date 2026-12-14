#include <M5Cardputer.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <NimBLEDevice.h>

WebServer server(80);
DNSServer dns;
Preferences prefs;
String business, offer, url;
const char* ssid = "AirAdv - Local Offers";
const char* service = "b739a810-10ab-4c01-9a11-3e1a17ad0001";
bool wifiOn=false, bleOn=false;
int mode=0, editing=0;
String draft;
String escapeHtml(String s){s.replace("&","&amp;");s.replace("<","&lt;");s.replace(">","&gt;");s.replace("\"","&quot;");s.replace("'","&#39;");return s;}
void portal(){
 String page="<!doctype html><html><meta name='viewport' content='width=device-width,initial-scale=1'><title>AirAdv</title><style>body{font:20px system-ui;background:#eef2f5;padding:24px}main{background:white;padding:24px;border-radius:18px;max-width:480px;margin:auto}h1{color:#125b62}</style><main><small>AirAdv | Local promotion</small><h1>"+escapeHtml(business)+"</h1><p>"+escapeHtml(offer)+"</p>";
 if(url.startsWith("https://")) page += "<p><a href='"+escapeHtml(url)+"'>Visit business website</a> (internet required)</p>";
 page += "<small>Voluntary promotional network. No internet access or personal data collection.</small></main></html>";
 server.send(200,"text/html; charset=utf-8",page);
}
void stopRadios(){if(bleOn){NimBLEDevice::getAdvertising()->stop();bleOn=false;}if(wifiOn){dns.stop();server.stop();WiFi.softAPdisconnect(true);WiFi.mode(WIFI_OFF);wifiOn=false;}}
void startMode(){stopRadios();if(mode==0||mode==2){WiFi.mode(WIFI_AP);wifiOn=WiFi.softAP(ssid);if(wifiOn){dns.start(53,"*",WiFi.softAPIP());server.begin();}}if(mode==1||mode==2){auto a=NimBLEDevice::getAdvertising();a->start();bleOn=true;}}
void draw(){auto &d=M5Cardputer.Display;d.fillScreen(TFT_BLACK);d.setTextSize(1);d.setTextColor(TFT_GREEN);d.setCursor(4,4);d.println("AirAdv 0.1 | Cardputer ADV");d.setTextColor(TFT_WHITE);if(editing){d.println("Edit: Enter saves, Del erases");d.println(draft);return;}d.println(business);d.println(offer.substring(0,75));d.printf("Mode: %s | WiFi:%s BLE:%s\n",mode==0?"WiFi":mode==1?"BLE":"Hybrid",wifiOn?"ON":"OFF",bleOn?"ON":"OFF");d.println("1 WiFi  2 BLE  3 Hybrid");d.println("S Start/Stop  B Business");d.println("M Message  U URL  Q QR");}
void setup(){auto cfg=M5.config();M5Cardputer.begin(cfg,true);M5Cardputer.Display.setRotation(1);prefs.begin("airadv",false);business=prefs.getString("business","Demo Store");offer=prefs.getString("offer","Hey! We have a sale today!");url=prefs.getString("url","");server.onNotFound(portal);server.on("/",portal);NimBLEDevice::init("AirAdv");auto a=NimBLEDevice::getAdvertising();a->addServiceUUID(service);a->setScanResponse(false);a->setAdvertisementType(BLE_HCI_ADV_TYPE_ADV_NONCONN_IND);draw();}
void loop(){M5Cardputer.update();if(wifiOn){dns.processNextRequest();server.handleClient();}if(M5Cardputer.Keyboard.isChange()&&M5Cardputer.Keyboard.isPressed()){auto k=M5Cardputer.Keyboard.keysState();if(editing){if(k.del&&draft.length())draft.remove(draft.length()-1);for(auto c:k.word)if(draft.length()<180)draft+=c;if(k.enter){if(editing==1){business=draft;prefs.putString("business",draft);}if(editing==2){offer=draft;prefs.putString("offer",draft);}if(editing==3){url=draft;prefs.putString("url",draft);}editing=0;}draw();}else{for(auto c:k.word){if(c=='1'||c=='2'||c=='3'){stopRadios();mode=c-'1';}if(c=='s'||c=='S'){if(wifiOn||bleOn)stopRadios();else startMode();}if(c=='b'||c=='B'){editing=1;draft=business;}if(c=='m'||c=='M'){editing=2;draft=offer;}if(c=='u'||c=='U'){editing=3;draft=url;}draw();if(c=='q'||c=='Q'){auto &d=M5Cardputer.Display;d.fillScreen(TFT_WHITE);d.qrcode(url.startsWith("https://")?url:"http://192.168.4.1/",65,0,130,3);}}}}delay(10);}
