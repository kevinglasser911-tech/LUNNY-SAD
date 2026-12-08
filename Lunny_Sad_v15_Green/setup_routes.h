#pragma once
// Included after the existing web helpers; all Wi-Fi changes run in loop().
bool setupAccessAllowed(){
  // In bench mode the fixed header is not a password; it rejects ordinary cross-site form posts.
  return BENCH_OPEN_ACCESS ? server.header("X-Lunny-Key")=="bench" : (cfg.apPass[0] && server.header("X-Lunny-Key")==cfg.apPass);
}
bool setupKeyOK(){
  if(!setupAccessAllowed()){errorApi(403,"Доступ к настройкам не разрешён");return false;}return true;
}
void setupJson(const String &s){server.sendHeader("Cache-Control","no-store");server.send(200,"application/json; charset=utf-8",s);}
void setupRoutes(){
  server.collectHeaders("X-Lunny-Key","X-Firmware-Size");
  server.on("/setup",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",SETUP_WEB);});
  server.on("/update",HTTP_GET,[]{if(!setupFinished){server.sendHeader("Location","/setup");server.send(302,"text/plain","Setup");return;}server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",UPDATE_WEB);});
  server.on("/service",HTTP_GET,[]{server.sendHeader("Location","/update");server.send(302,"text/plain","Update");});
  server.on("/api/setup/status",HTTP_GET,[]{
    if(!setupKeyOK())return;
    String s=F("{\"version\":\"16.3-beta\",\"state\":\"");s+=escJson(setupMessage.c_str());s+=F("\",\"result\":\"");s+=networkResult;s+=F("\",\"ip\":\"");s+=currentIp();s+=F("\",\"ap\":\"");s+=apActive?cfg.apSsid:"OFF";s+=F("\",\"testing\":");s+=networkTesting||networkRequested?"true":"false";s+=F(",\"station\":");s+=stationReady()?"true":"false";s+=F(",\"rtc\":");s+=rtcOK&&rtcTimeValid?"true":"false";s+=F(",\"rtcFound\":");s+=rtcOK?"true":"false";s+=F(",\"bh1750\":");s+=sensorOK?"true":"false";s+=F(",\"aht20\":");s+=ahtOK?"true":"false";s+=F(",\"bmp280\":");s+=bmpOK?"true":"false";s+=F(",\"oled\":");s+=oledOK?"true":"false";s+=F(",\"internet\":");s+=internetAvailable?"true":"false";s+=F(",\"bench\":");s+=BENCH_OPEN_ACCESS?"true":"false";s+=F(",\"finished\":");s+=setupFinished?"true":"false";s+=F(",\"free\":");s+=ESP.getFreeSketchSpace();s+="}";setupJson(s);
  });
  server.on("/api/setup/scan",HTTP_POST,[]{if(!setupKeyOK())return;if(networkTesting||networkRequested||offlineRequested||otaBusy){errorApi(409,"Контроллер занят");return;}scanRequested=true;setupJson("{\"ok\":true}");});
  server.on("/api/setup/networks",HTTP_GET,[]{
    if(!setupKeyOK())return;
    int n=WiFi.scanComplete();if(scanRequested||n==-1){setupJson("{\"busy\":true}");return;}if(n<0){setupJson("{\"busy\":false,\"failed\":true,\"networks\":[],\"next\":-1}");return;}
    int offset=server.arg("offset").toInt();if(offset<0||offset>n)offset=0;
    int next=offset+12;if(next>n)next=n;
    String j=F("{\"busy\":false,\"networks\":[");bool first=true;
    for(int i=offset;i<next;i++){if(!first)j+=",";first=false;j+=F("{\"ssid\":\"");j+=escJson(WiFi.SSID(i).c_str());j+=F("\",\"rssi\":");j+=WiFi.RSSI(i);j+=F(",\"open\":");j+=WiFi.encryptionType(i)==ENC_TYPE_NONE?"true":"false";j+=F(",\"ch\":");j+=WiFi.channel(i);j+="}";}
    j+=F("],\"next\":");j+=next<n?next:-1;j+="}";if(next>=n){WiFi.scanDelete();scanStarted=0;}setupJson(j);
  });
  server.on("/api/setup/connect",HTTP_POST,[]{
    if(!setupKeyOK())return;
    if(networkTesting||networkRequested||offlineRequested||otaBusy||scanRequested||WiFi.scanComplete()==-1){errorApi(409,"Дождитесь окончания операции");return;}
    String s=server.arg("ssid"),p=server.arg("pass");
    if(!s.length()||s.length()>32||p.length()>63||(p.length()&&p.length()<8)){errorApi(400,"Проверьте SSID и пароль (8–63 символа или пустой)");return;}
    candidateSsid=s;candidatePass=p;networkResult="connecting";networkRequested=true;setupMessage="Подключение запланировано";setupJson("{\"ok\":true}");
  });
  server.on("/api/setup/offline",HTTP_POST,[]{
    if(!setupKeyOK())return;if(otaBusy||networkTesting||networkRequested||offlineRequested){errorApi(409,"Контроллер занят");return;}
    scanRequested=false;networkResult="connecting";offlineRequested=true;setupJson("{\"ok\":true}");
  });
  server.on("/api/setup/finish",HTTP_POST,[]{
    if(!setupKeyOK())return;
    if(otaBusy||networkTesting||networkRequested||offlineRequested){errorApi(409,"Дождитесь завершения операции");return;}
    int yy=0,mo=0,dd=0,hh=0,mm=0;String s=server.arg("clock");
    String tz=server.arg("tz");
    if(tz!="CET-1CEST,M3.5.0/2,M10.5.0/3"&&tz!="MSK-3"&&tz!="UTC0"&&tz!="EET-2EEST,M3.5.0/3,M10.5.0/4"){errorApi(400,"Выберите часовой пояс");return;}
    if(server.arg("skip")=="1"&&!rtcOK){finishWithoutClock=true;pendingSetupTimezone=tz;finishRequested=true;setupJson("{\"ok\":true}");return;}
    if(!rtcOK){errorApi(409,"DS3231 не найден. Можно продолжить только в режиме мониторинга.");return;}
    if(sscanf(s.c_str(),"%d-%d-%dT%d:%d",&yy,&mo,&dd,&hh,&mm)!=5||yy<2024||yy>2099||mo<1||mo>12||dd<1||dd>31||hh<0||hh>23||mm<0||mm>59){errorApi(400,"Проверьте дату и время");return;}
    DateTime d(yy,mo,dd,hh,mm,0);if(!d.isValid()){errorApi(400,"Некорректная дата");return;}
    pendingSetupTimezone=tz;finishWithoutClock=false;pendingClockValue=d;pendingClockSet=true;finishRequested=true;setupJson("{\"ok\":true}");
  });
  server.on("/api/setup/ota",HTTP_POST,[]{
    if(!setupKeyOK())return;
    if(!otaSuccess){errorApi(400,otaMessage);return;}
    server.send(200,"text/plain; charset=utf-8","OK");pendingReboot=true;pendingRebootAt=millis()+1000UL;
  },[]{
    HTTPUpload &u=server.upload();
    if(u.status==UPLOAD_FILE_START){
      otaSuccess=false;otaMessage="Обновление отклонено";
      if(!setupAccessAllowed()||otaBusy||networkTesting||networkRequested||offlineRequested||scanRequested||WiFi.scanComplete()==-1||pendingReboot)return;
      otaExpected=server.header("X-Firmware-Size").toInt();otaWritten=0;
      if(otaExpected<4096||otaExpected>ESP.getFreeSketchSpace()){otaMessage="Недостаточно места или некорректный размер";return;}
      if(!Update.begin(otaExpected,U_FLASH)){otaMessage="Не удалось начать запись";return;}
      otaBusy=true;allOff();relayTestActive=false;relayTestRequestPending=false;clearManualOverride(0);clearManualOverride(1);
    }else if(u.status==UPLOAD_FILE_WRITE && otaBusy){
      if((!otaWritten&&(!u.currentSize||u.buf[0]!=0xe9))||otaWritten+u.currentSize>otaExpected||Update.write(u.buf,u.currentSize)!=u.currentSize){
        Update.end(false);otaBusy=false;otaMessage="Некорректный BIN или ошибка записи";return;
      }otaWritten+=u.currentSize;yield();
    }else if(u.status==UPLOAD_FILE_END && otaBusy){
      otaSuccess=otaWritten==otaExpected&&Update.end(false);
      if(!otaSuccess){Update.end(false);otaBusy=false;otaMessage="Запись не завершена";}else otaMessage="OK";
    }else if(u.status==UPLOAD_FILE_ABORTED && otaBusy){Update.end(false);otaBusy=false;otaSuccess=false;otaMessage="Загрузка прервана";}
  });
}
