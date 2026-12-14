#include <M5Cardputer.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <NimBLEDevice.h>

WebServer server(80);
DNSServer dns;
Preferences prefs;
String business, offer, url, ssid, draft, statusText="Standby";
const char* service="b739a810-10ab-4c01-9a11-3e1a17ad0001";
const char* names[]={"Classic Haircut","Skin Fade","Haircut & Beard","Kids Haircut","Beard Trim","Line-up","Special: Haircut & Beard"};
const int defaults[]={60,80,100,40,30,25,80};
int prices[7], mode=0, editing=0, rotation=0, priceIndex=0;
bool wifiOn=false, bleOn=false, qr=false, priceMenu=false;
unsigned long lastDraw=0;
String esc(String s){s.replace("&","&amp;");s.replace("<","&lt;");s.replace(">","&gt;");s.replace("\"","&quot;");s.replace("'","&#39;");return s;}
void portal(){
 String p=R"HTML(<!doctype html><html lang='en'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>AirAdv | Local offer</title><style>*{box-sizing:border-box}body{margin:0;background:#111;color:#eee;font:16px system-ui}main{max-width:520px;margin:auto;padding:24px}header{text-align:center;border-bottom:1px solid #65552c;padding:20px 0}h1,h2,strong{color:#d4af37}h1{font-size:36px;margin:8px 0}small{color:#aaa}section{padding:16px 0}.item{display:flex;justify-content:space-between;gap:12px;padding:14px 0;border-bottom:1px solid #333}.special{background:#d4af37;color:#111;padding:20px;border-radius:12px;text-align:center}.special h2{color:#111}a{display:block;color:#d4af37;padding:14px;border:1px solid #d4af37;border-radius:8px;text-align:center;margin:16px 0}footer{text-align:center;padding:20px 0}</style></head><body><main><header><small>AIRADV | LOCAL OFFER</small><div style='font-size:42px;color:#d4af37'>&#9819;</div><h1>)HTML";
 p+=esc(business)+"</h1><p>Look sharp. Feel like a king.</p></header><section><p>"+esc(offer)+"</p><h2>Our services</h2>";
 for(int i=0;i<6;i++) p+="<div class='item'><span>"+esc(names[i])+"</span><strong>$"+String(prices[i])+" TTD</strong></div>";
 p+="</section><section class='special'><b>TODAY'S SPECIAL</b><h2>Haircut + Beard</h2><del>$"+String(prices[2])+"</del><h2>$"+String(prices[6])+" TTD</h2><p>Show this offer in-store.</p></section><p style='text-align:center'>Walk-ins welcome</p>";
 if(url.startsWith("https://"))p+="<a href='"+esc(url)+"'>Visit website (internet required)</a>";
 p+="<footer><small>Powered by AirAdv<br>Local promotional network. No internet access. Demo prices only.</small></footer></main></body></html>";
 server.sendHeader("Cache-Control","no-store");server.send(200,"text/html; charset=utf-8",p);
}
void redirectPortal(){server.sendHeader("Location","http://192.168.4.1/",true);server.sendHeader("Cache-Control","no-store");server.send(302,"text/plain","");}
void stopRadios(){if(bleOn){NimBLEDevice::getAdvertising()->stop();bleOn=false;}if(wifiOn){dns.stop();server.stop();WiFi.softAPdisconnect(true);WiFi.mode(WIFI_OFF);wifiOn=false;}statusText="Standby";}
void startMode(){stopRadios();statusText="Starting";if(mode!=1){WiFi.mode(WIFI_AP);WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));wifiOn=WiFi.softAP(ssid.c_str());if(wifiOn){dns.start(53,"*",WiFi.softAPIP());server.begin();}else WiFi.mode(WIFI_OFF);}if(mode!=0){auto a=NimBLEDevice::getAdvertising();bleOn=a->start();}statusText=((mode==0&&wifiOn)||(mode==1&&bleOn)||(mode==2&&wifiOn&&bleOn))?"Active":"Radio start failed";}
void orient(){auto &d=M5Cardputer.Display;d.setRotation(rotation);if(d.width()<d.height()){rotation=(rotation+1)%4;d.setRotation(rotation);}}
void lineAt(int y,String s,uint16_t color=TFT_WHITE){auto &d=M5Cardputer.Display;d.setTextColor(color);d.setCursor(5,y);d.print(s.substring(0,38));}
void draw(){auto &d=M5Cardputer.Display;d.fillScreen(TFT_BLACK);d.setTextSize(1);d.setTextWrap(false);d.fillRect(0,0,d.width(),18,0x2945);lineAt(5,"AirAdv 0.2 | Kings demo",TFT_YELLOW);
 if(qr){d.fillScreen(TFT_WHITE);int size=min((int)d.width(),(int)d.height())-8;d.qrcode(url.startsWith("https://")?url:"http://192.168.4.1/",(d.width()-size)/2,(d.height()-size)/2,size,3);return;}
 if(editing){lineAt(25,"Edit | Enter saves | Del erases",TFT_YELLOW);for(int i=0;i<4&&i*38<(int)draft.length();i++)lineAt(42+i*12,draft.substring(i*38,min((int)draft.length(),(i+1)*38)));return;}
 if(priceMenu){lineAt(24,"Select service 1-7; X back");for(int i=0;i<7;i++)lineAt(38+i*12,String(i+1)+" "+names[i]+" $"+String(prices[i]));return;}
 lineAt(23,business,TFT_YELLOW);lineAt(36,String("Mode: ")+(mode==0?"Wi-Fi":mode==1?"BLE":"Hybrid")+" | "+statusText);lineAt(49,String("WiFi:")+(wifiOn?"ON":"OFF")+" BLE:"+(bleOn?"ON":"OFF")+" Clients:"+String(wifiOn?WiFi.softAPgetStationNum():0));lineAt(62,ssid);lineAt(75,wifiOn?WiFi.softAPIP().toString():"1 WiFi  2 BLE  3 Hybrid");lineAt(88,wifiOn?"1 WiFi  2 BLE  3 Hybrid":"S Start/Stop");lineAt(101,"S Start/Stop B Name M Offer U URL");lineAt(114,"N SSID P Prices Q QR R Rotate",TFT_YELLOW);
}
void edit(int e,String value){editing=e;draft=value;}
void saveEdit(){if(editing==1&&draft.length()){business=draft;prefs.putString("business",draft);}if(editing==2){offer=draft;prefs.putString("offer",draft);}if(editing==3&&(draft.isEmpty()||draft.startsWith("https://"))){url=draft;prefs.putString("url",draft);}if(editing==4&&draft.length()&&draft.length()<=32){stopRadios();ssid=draft;prefs.putString("ssid",ssid);}if(editing==5&&draft.length()){bool valid=true;for(unsigned i=0;i<draft.length();i++)if(draft[i]<'0'||draft[i]>'9')valid=false;if(valid&&draft.toInt()<=99999){prices[priceIndex]=draft.toInt();String key="p"+String(priceIndex);prefs.putInt(key.c_str(),prices[priceIndex]);}}editing=0;}
void setup(){auto cfg=M5.config();M5Cardputer.begin(cfg,true);prefs.begin("airadv2",false);rotation=prefs.getInt("rotation",0)%4;orient();business=prefs.getString("business","Kings Barbershop");offer=prefs.getString("offer","Fresh cuts, clean fades and premium grooming. Come check us out!");url=prefs.getString("url","");ssid=prefs.getString("ssid","Kings Barbershop - Offers");for(int i=0;i<7;i++){String key="p"+String(i);prices[i]=prefs.getInt(key.c_str(),defaults[i]);}server.on("/",portal);server.on("/generate_204",redirectPortal);server.on("/gen_204",redirectPortal);server.on("/hotspot-detect.html",portal);server.on("/library/test/success.html",portal);server.on("/connecttest.txt",redirectPortal);server.on("/ncsi.txt",redirectPortal);server.onNotFound(redirectPortal);NimBLEDevice::init("AirAdv");auto a=NimBLEDevice::getAdvertising();a->addServiceUUID(service);a->setScanResponse(false);a->setAdvertisementType(BLE_HCI_ADV_TYPE_ADV_NONCONN_IND);draw();}
void loop(){M5Cardputer.update();if(wifiOn){dns.processNextRequest();server.handleClient();}if(M5Cardputer.Keyboard.isChange()&&M5Cardputer.Keyboard.isPressed()){auto k=M5Cardputer.Keyboard.keysState();if(qr){qr=false;}else if(editing){if(k.del&&draft.length())draft.remove(draft.length()-1);for(auto c:k.word)if(draft.length()<152)draft+=c;if(k.enter)saveEdit();}else if(priceMenu){for(auto c:k.word){if(c>='1'&&c<='7'){priceIndex=c-'1';edit(5,String(prices[priceIndex]));break;}if(c=='x'||c=='X')priceMenu=false;}}else{for(auto c:k.word){if(c>='1'&&c<='3'){stopRadios();mode=c-'1';}else if(c=='s'||c=='S'){if(wifiOn||bleOn)stopRadios();else startMode();}else if(c=='b'||c=='B')edit(1,business);else if(c=='m'||c=='M')edit(2,offer);else if(c=='u'||c=='U')edit(3,url);else if(c=='n'||c=='N')edit(4,ssid);else if(c=='p'||c=='P')priceMenu=true;else if(c=='q'||c=='Q')qr=true;else if(c=='r'||c=='R'){rotation=(rotation+2)%4;orient();prefs.putInt("rotation",rotation);}break;}}draw();lastDraw=millis();}if(!editing&&!qr&&!priceMenu&&millis()-lastDraw>1500){draw();lastDraw=millis();}delay(10);}
