#include "esp32-hal-gpio.h"
#include "DevsbotEnergyLocal.h"



#define DEBUG_devsbot  // Devsbot debug console

#ifdef DEBUG_devsbot
#define debugLogln(x) Serial.println(x)
#define debugLog(x) Serial.print(x)
#else
#define debugLog(...)
#define debugLogln(...)
#endif


TaskHandle_t sdCardTaskHandle = NULL;
TaskHandle_t dataTaskHandle=NULL;
TaskHandle_t TaskHandle_PostData_Start_S1=NULL;  // Task handle
SemaphoreHandle_t xHttpMutex=NULL;
TaskHandle_t sesonalHandle=NULL;

// DynamicJsonDocument  doc(1024);
SocketIOclient socketIO;
Preferences preferences;
extern readMeterData energy;
meterParams mtrparam[12];
extern sdcard card;
AsyncWebServer myserver(80);
// extern RTC_DS3231 rtc;
RTC_DS3231 rtc;
// TwoWire myWire = TwoWire(0);


// NTP server details
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 19800;  // Offset for GMT in seconds
const int daylightOffset_sec = 0;  // Daylight savings time in seconds

void Devsbot::WiFiEvent(WiFiEvent_t event) 
{
  Serial.printf("[WiFi-event] event: %d\n", event);

  switch (event) 
    {

        //case SYSTEM_EVENT_STA_CONNECTED:
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            Serial.println("WiFi Connected ");
            break;

        //case SYSTEM_EVENT_STA_DISCONNECTED:
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            Serial.println("WiFi disconnected");
            dBot.wifiStatus = 0;
            break;
        //case SYSTEM_EVENT_STA_LOST_IP:
        case ARDUINO_EVENT_WIFI_STA_LOST_IP:
            Serial.println("Lost IP address");
            dBot.wifiStatus = 0;
            break;
       // case SYSTEM_EVENT_STA_GOT_IP:
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            Serial.println("Got IP address");
            Serial.print("device connected : ");Serial.println(WiFi.SSID());
            dBot.wifiStatus = 1;
            break;
        case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
            Serial.println("station got conneted to ESP32");
            break;
        case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
            Serial.println("Station got its ip");
            break;
        case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
            Serial.println("Station got disconnected");
            break;
        default:
            break;
    }
}

void Devsbot:: begin()
{
  WiFi.onEvent(std::bind(&Devsbot::WiFiEvent, this, std::placeholders::_1));
  debugLogln("Hello i am devsbot...!\n");
  debugLogln("passing only a macid\n");
  Serial.print("MAC ID : ");Serial.println(WiFi.macAddress());

  // Initialize the SPIFFS file system
  while(!SPIFFS.begin(true)){}
  debugLogln("SPIFFS was Successfully initialized\n");

  xHttpMutex = xSemaphoreCreateMutex();
    if (xHttpMutex == NULL) 
      Serial.println("xHttpMutexFailed to create mutex");

  // code include for migration for sem to enrgy ,proto to enrgy 
  // if((!devicePreProvisionData()) && (!SPIFFS.exists("/network_data.json")))
  // {
  //   Serial.printf("save the ssid and password from preprovison to network file\n");
  //   saveNetworkData(preSsid,prePassword,String(deviceconnectivity));
  // }

  if(SPIFFS.exists("/Devsbot_Widget.json"))
    widgetPinInitialize();

  if(pzemRelayFlag)
    readRelayDetails();


  EEPROMfirmwareVersion();
  
    // Store boot time for AP timeout
  bootTime = millis();
  apTimeoutActive = true;
  
  if(getNetworkDetails())
  {
    AuthToken(NULL);
  }
  else
  {
    if (!SPIFFS.exists("/network_data.json"))
      notConnetedtoNetwork=1;

    if (SPIFFS.exists("/meter_Address.json"))
    {
      meterAddressData();
      meterAddInSpiff=1;
    }
    return;
  }
}

// Add this function to check and handle AP timeout
void Devsbot::checkAPTimeout()
{
  const unsigned long AP_TIMEOUT_MS = 2 * 60 * 1000; // 2 minutes in milliseconds
  
  if (apTimeoutActive && (millis() - bootTime >= AP_TIMEOUT_MS))
  {
    Serial.println("AP timeout reached - disabling AP mode after 2 minutes");
    WiFi.softAPdisconnect(true);
    apTimeoutActive = false;
    
    // If connected to network via STA, switch to STA only mode
    if (WiFi.status() == WL_CONNECTED)
    {
      WiFi.mode(WIFI_STA);
      Serial.println("Switched to STA mode only - AP disabled");
    }
    else
    {
      Serial.println("AP disabled - device not connected to any network");
    }
  }
}

void Devsbot::rtcSeasonalInit()
{
  Serial.printf("rtc init\n");
  // myWire.begin(16,17);
  Wire.begin(16,17);
  Serial.printf("pzem flag is 1");
  if (!rtc.begin()) 
    Serial.println("Couldn't find RTC");
  // rtc.adjust(DateTime(__DATE__, __TIME__));
  // rtc.adjust(DateTime(2025, 7, 25, 11, 50, 20));
  delay(200);
}

// void Devsbot:: syncNtpTime() 
// {
//   configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);  // Configure time with NTP server
//   uint8_t attempts = 0;
//   struct tm timeinfo;
//   while (!getLocalTime(&timeinfo) && attempts < 10) 
//   {
//     Serial.print(".");
//     delay(1000);
//     attempts++;
//   }
//   Serial.println();
  
//   if (attempts >= 10) 
//   {
//     Serial.println("Failed to obtain time from NTP server!");
//     return;
//   }
//   Serial.println("\nESP32 Time synchronized with NTP server.");
//   Serial.print("Current time: ");
//   Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");

//   DateTime ntpTime(timeinfo.tm_year + 1900,timeinfo.tm_mon + 1,timeinfo.tm_mday,timeinfo.tm_hour,timeinfo.tm_min,timeinfo.tm_sec);

//   // Sync the RTC with the NTP time
//   // rtc.adjust(DateTime(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
//   //                     timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec));
//   rtc.adjust(ntpTime);
//   Serial.println("RTC successfully updated with NTP time!");
  
//   delay(200);
//   rtcSesonalTime();
// }

void Devsbot::setNTPSyncFlag(bool flag) 
{
    ntpSyncSuccessful = flag;
    Serial.printf("NTP sync flag set in library: %s\n", flag ? "true" : "false");
}



// Save NTP sync flag to SPIFFS
void Devsbot::saveNTPSyncFlag(bool flag) 
{
    File file = SPIFFS.open(NTP_FLAG_FILE, "w");
    if (!file) {
        Serial.println("Failed to open NTP flag file for writing");
        return;
    }
    
    file.print(flag ? "1" : "0");
    file.close();
    Serial.printf("NTP sync flag saved to SPIFFS: %s\n", flag ? "true" : "false");
}

// Load NTP sync flag from SPIFFS
bool Devsbot::loadNTPSyncFlag() 
{
    if (!SPIFFS.exists(NTP_FLAG_FILE)) {
        Serial.println("NTP flag file doesn't exist, defaulting to false");
        return false;
    }
    
    File file = SPIFFS.open(NTP_FLAG_FILE, "r");
    if (!file) {
        Serial.println("Failed to open NTP flag file for reading");
        return false;
    }
    
    String flagStr = file.readString();
    file.close();
    
    bool flag = (flagStr.toInt() == 1);
    Serial.printf("Loaded NTP sync flag: %s\n", flag ? "true" : "false");
    return flag;
}

// Time validation function
bool Devsbot::isTimeValid() 
{
    DateTime now = rtc.now();
    
    // Check if year is reasonable (after 2020 and before 2100)
    if (now.year() < 2020 || now.year() > 2100) {
        Serial.printf("Invalid year detected: %d\n", now.year());
        return false;
    }
    
    // Check if month is valid (1-12)
    if (now.month() < 1 || now.month() > 12) {
        Serial.printf("Invalid month detected: %d\n", now.month());
        return false;
    }
    
    // Check if day is valid (1-31, basic check)
    if (now.day() < 1 || now.day() > 31) {
        Serial.printf("Invalid day detected: %d\n", now.day());
        return false;
    }
    
    // Check if hour is valid (0-23)
    if (now.hour() > 23) {
        Serial.printf("Invalid hour detected: %d\n", now.hour());
        return false;
    }
    
    // Check if minute is valid (0-59)
    if (now.minute() > 59) {
        Serial.printf("Invalid minute detected: %d\n", now.minute());
        return false;
    }
    
    // Check if second is valid (0-59)
    if (now.second() > 59) {
        Serial.printf("Invalid second detected: %d\n", now.second());
        return false;
    }
    
    Serial.printf("Time validation passed: %04d-%02d-%02d %02d:%02d:%02d\n", 
                  now.year(), now.month(), now.day(), 
                  now.hour(), now.minute(), now.second());
    return true;
}

// Handle periodic NTP sync logic
void Devsbot::handlePeriodicNTPSync() 
{
    unsigned long currentTime = millis();
    
    // If NTP sync was never successful, check every minute (60000 ms)
    if (!ntpSyncSuccessful) 
    {
        const unsigned long RECOVERY_INTERVAL = 60000; // 1 minute
        
        if (currentTime - lastNTPSyncAttempt >= RECOVERY_INTERVAL) 
        {
            if (WiFi.status() == WL_CONNECTED) 
            {
                Serial.println("NTP not synced yet, attempting recovery sync...");
                syncNtpTime();
                
                // After sync attempt, check if it was successful
                if (isTimeValid() && ntpSyncSuccessful) 
                {
                    Serial.println("Recovery NTP sync successful! Switching to hourly sync mode.");
                }
                else 
                {
                    Serial.println("Recovery NTP sync failed, will retry in 1 minute.");
                }
            }
            else 
            {
                Serial.println("WiFi not connected, skipping NTP recovery attempt.");
            }
            lastNTPSyncAttempt = currentTime;
        }
    }
    // If NTP sync was successful, check every hour (3600000 ms)
    else 
    {
        const unsigned long HOURLY_SYNC_INTERVAL = 3600000; // 1 hour
        
        if (currentTime - lastNTPSyncAttempt >= HOURLY_SYNC_INTERVAL) 
        {
            if (WiFi.status() == WL_CONNECTED) 
            {
                Serial.println("Performing hourly NTP sync validation...");
                
                // Check if current time is still valid
                if (!isTimeValid()) 
                {
                    Serial.println("Time validation failed, performing NTP sync...");
                    syncNtpTime();
                    
                    // If sync fails, go back to recovery mode
                    if (!isTimeValid()) 
                    {
                        ntpSyncSuccessful = false;
                        saveNTPSyncFlag(false);  // Save to SPIFFS
                        Serial.println("Hourly NTP sync failed, switching back to recovery mode.");
                    }
                }
                else 
                {
                    Serial.println("Time is still valid, no sync needed.");
                }
            }
            else 
            {
                Serial.println("WiFi not connected, skipping hourly NTP sync.");
            }
            lastNTPSyncAttempt = currentTime;
        }
    }
}


// Modified syncNtpTime function
void Devsbot::syncNtpTime() 
{
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi not connected, skipping NTP sync");
        return;
    }
    
    Serial.println("Attempting NTP time synchronization...");
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);  // Configure time with NTP server
    uint8_t attempts = 0;
    struct tm timeinfo;
    
    while (!getLocalTime(&timeinfo) && attempts < 10) 
    {
        Serial.print(".");
        delay(1000);
        attempts++;
    }
    Serial.println();
    
    if (attempts >= 10) 
    {
        Serial.println("Failed to obtain time from NTP server!");
        ntpSyncSuccessful = false;  // Mark as failed
        saveNTPSyncFlag(false);     // Save to SPIFFS
        return;
    }
    
    Serial.println("\nESP32 Time synchronized with NTP server.");
    Serial.print("Current time: ");
    Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");

    DateTime ntpTime(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                     timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);

    // Sync the RTC with the NTP time
    rtc.adjust(ntpTime);
    Serial.println("RTC successfully updated with NTP time!");
    
    ntpSyncSuccessful = true;   // Mark as successful
    saveNTPSyncFlag(true);      // Save to SPIFFS
    delay(200);
    rtcSesonalTime();
}



// void Devsbot::rtcSesonalTime()
String Devsbot::rtcSesonalTime()
{   
  // memset(seasontime, 0, sizeof(seasontime));
  String seasontime="";
  // myWire.begin(16,17);
  // if (!rtc.begin(&myWire)) 
  // {
  //   Serial.println("Couldn't find RTC");
  //   return seasontime;
  // }
  DateTime now = rtc.now();
  Serial.print("rtc date and time: ");

  String yearStr = String(now.year(), DEC);
  String monthStr = (now.month() < 10 ? "0" : "") + String(now.month(), DEC);
  String dayStr = (now.day() < 10 ? "0" : "") + String(now.day(), DEC);
  String hourStr = (now.hour() < 10 ? "0" : "") + String(now.hour(), DEC);
  String minuteStr = (now.minute() < 10 ? "0" : "") + String(now.minute(), DEC);
  String secondStr = (now.second() < 10 ? "0" : "") + String(now.second(), DEC);

  // static uint8_t hourStr = 10;
  // static uint8_t minuteStr = 47;
  // static uint8_t secondStr = 5;
  // String yearStr ="2025";


  // minuteStr += 5;
  // secondStr+=2;
  // if (minuteStr >= 60) 
  // {
  //   minuteStr -= 60;
  //   hourStr += 1;
   
  //   if (hourStr >= 24) 
  //     hourStr = 0; // wrap around to 0 if it's midnight

  //   if(secondStr>=60)
  //     secondStr=0;
  // }

  // seasontime = yearStr + "-" + "07" + "-" + "24" + " " + hourStr + ":" + minuteStr + ":" + secondStr;

  seasontime = yearStr + "-" + monthStr + "-" + dayStr + " " + hourStr + ":" + minuteStr + ":" + secondStr;

  Serial.print("seasontime: ");Serial.println(seasontime);
  // // vTaskDelay(2000/portTICK_PERIOD_MS);
  // delay(2000);


  return seasontime;
}


void Devsbot:: RWToEEPROM(const char* authToken) //perform both read and write 
{
  bool checkval;
  preferences.begin("devsbot", false);
  if(!preferences.getBool("check",0)) // writing a authtoke to EEPROM once ,if check is not there in namespcae it will return a 0 ,while opening a eeprom for a first time it will return a 0
  {
    debugLogln("writing a authtoken to a EEPROM...\n"); //put devcie log here
    preferences.putBool("check",1); // check variable make a check key value to 1 again if we open a  namespce devsbot it value set to 1
    preferences.putString("authtoken",authToken);
  }
  checkval=preferences.getBool("check",defaultCheckVal);
  devsbotAuthToken=preferences.getString("authtoken","");
  debugLog("authtoken read from RWEEPROM :  ");debugLogln(devsbotAuthToken);
  debugLog("checkval :  ");debugLogln(checkval);
  preferences.end();
}

void Devsbot:: ReadOnlyEEPROM()
{
  preferences.begin("devsbot", true);
  devsbotAuthToken=preferences.getString("authtoken","");
  debugLog("authtoken read from Read only EEPROM :  ");debugLogln(devsbotAuthToken);
  preferences.end();
}





void Devsbot ::wifiConnectionChecking(String ssid,String passwrd)
{
  WiFi.begin(ssid.c_str(),passwrd.c_str());
  Serial.printf("wifi connection cheking begin..\n");
  uint64_t wifiStartMillis = millis();
  uint64_t wifiEndMillis = wifiStartMillis + wifiWating;
  if(wifiStatus != 1)
  {
    while(wifiStartMillis <= wifiEndMillis)
    {
      wifiStartMillis = millis();
      if (wifiStatus == 1)
      {
        debugLog("Device connected to: ");debugLogln(WiFi.SSID());
        delay(100);
        //vTaskDelay(200/portTICK_PERIOD_MS);
        debugLog("device local IP : ");debugLogln(WiFi.localIP());
        if(devsbotAuthToken!="")
          deviceLog("Device connected to:  " + String(WiFi.SSID()) + "password: " + String(WiFi.psk()));
       // deviceLog("Device connected to:  " + String(WiFi.SSID()));
        break;
      }
    }
  }
  Serial.printf("wifi connection End..\n");
}



void Devsbot::EEPROMfirmwareVersion()
{
  preferences.begin("version", false); //prefernece version .
  if(!preferences.getBool("tempVal",0))
  {
    Serial.printf("put a firmVersion to EEPROM\n");
    preferences.putBool("tempVal",1);
    preferences.putFloat("firmVersion",1.0);
  }
  deviceFirmwareVersion=preferences.getFloat("firmVersion",defaultFirmwareVersion); // it will return a defaultFirmwareVersion version if there is no key of firmwareVersion
  Serial.printf("read a firmware Version from a EEPROM\n");
  debugLog("device Frimware version : ");debugLogln(deviceFirmwareVersion);
  preferences.end();
}


// String Devsbot::sendHttpRequest(String endpoint,String payload, char *method) 
// {

//   String responseString="";
//   HTTPClient httpClient;

//   if(xSemaphoreTake(xHttpMutex, portMAX_DELAY) == pdTRUE)
//   {
//     httpMethodTaken=1; //flag to make a http post 
//     uint8_t provisionCnt=0;
//     int statusCode;
  
    
//     debugLog("jwtToken : ");debugLogln(jwtToken);
//     while(1)
//     {
//       if (strcmp(method, "POST") == 0) 
//       {
//         debugLogln("post method");
//         httpClient.begin(endpoint);
//         httpClient.addHeader("Authorization", "Bearer " + jwtToken);
//         httpClient.addHeader("Content-Type", "application/x-www-form-urlencoded");
//         statusCode=httpClient.POST(payload);
//       } 
//       else 
//       {
//         debugLogln("GET method");
//         httpClient.begin(endpoint);
//         httpClient.addHeader("Authorization","Bearer " + jwtToken);
//         statusCode=httpClient.GET();
//       }
//       // responseString = httpClient.getString();
//       if(statusCode!=200)
//       {
//         provisionCnt++;
//         debugLog("response code : ");debugLogln(statusCode);
//         httpClient.end();
//         if(wifiStatus==0)
//         {
//           httpMethodTaken=0;
//           xSemaphoreGive(xHttpMutex);
//           return String(statusCode);
//         }
//           // break;
//           //reconnectingToWifi();
        
//         if(provisionCnt==apiHitCnt)
//         {
//           debugLogln("fail to get a provision data ");
//           httpMethodTaken=0;
//           xSemaphoreGive(xHttpMutex);
//           return String(statusCode);
//           // deviceLog("fail to get a provision data ");
//           // break;
//         }
//       }
//       else if(statusCode==200)
//       {
//         break;
//       }
      
//     }
//     //httpClient.end();
//   if(strcmp(method, "OTA") == 0)
//   {
//     int contentLength = httpClient.getSize();
//     bool canBegin = Update.begin(contentLength);

//     if (!canBegin) 
//     {
//       Serial.println("Not enough space to begin OTA");
//       httpClient.end();
//       httpMethodTaken=0;
//       xSemaphoreGive(xHttpMutex);
//       return "0";
//     }

//     WiFiClient* stream = httpClient.getStreamPtr();
//     size_t written = 0;

//     const int chunkSize = 1024;
//     uint8_t buff[chunkSize] = {0};
//     uint64_t lastDataTime=millis();


//     while (httpClient.connected() && written < contentLength) 
//     {
//       Serial.println("inside a while of httpClient");
//       size_t available = stream->available();
//       Serial.print("available");Serial.println(available);
//       if (available) 
//       {
//         size_t len = stream->readBytes(buff, ((available > sizeof(buff)) ? sizeof(buff) : available));
//         Serial.print("len : ");Serial.println(len);
//         size_t writtenThisChunk = Update.write(buff, len);
//         Serial.print("writtenThisChunk");Serial.println(writtenThisChunk);
//         if (writtenThisChunk != len) 
//         {
//           Serial.println("Failed to write the received chunk to flash");
//           httpClient.end();
//           Update.end();
//           break;
//         }
//         written += writtenThisChunk;
//         Serial.printf("Written: %u/%u bytes\n", written, contentLength);
//         Serial.println();
//         lastDataTime=millis();

//       }
//       else
//       {
//         if (millis() - lastDataTime > (40*1000)) 
//         {
//           Serial.println("Timeout: No data received from server!");
//           httpClient.end();
//           break;
//         }
//       }
      
//       vTaskDelay(10/portTICK_PERIOD_MS); // Small delay to allow other tasks
//     }

//     if (Update.end(true)) 
//     {
//       Serial.println("OTA update completed successfully");
//       if (Update.isFinished()) 
//       {
//         // firmwareVersionSend();
//         Serial.println("Update successfully finished. need to sendFirwareVersion");
//         httpClient.end();
//         httpMethodTaken=0;
//         xSemaphoreGive(xHttpMutex);
//         return "1";
//         // ESP.restart();
//       } 
//       else 
//       {
//         Serial.println("Update not finished? Something went wrong!");
//         ESP.restart();
//       }
//     } 
//     else 
//     {
//       Serial.printf("Error Occurred. Error #: %u\n", Update.getError());
//       ESP.restart();
//     }
//   }
//   else
//     responseString = httpClient.getString();


//     httpClient.end();
//     httpMethodTaken=0;
//     xSemaphoreGive(xHttpMutex);

//     if(responseString!="")
//       return responseString;
//     else
//       return String(statusCode);
//   }
//   else
//   {
//     Serial.printf("xHttpMutex is taken ");
//     return responseString;
//   }
// }


// String Devsbot::sendHttpRequest(String endpoint, String payload, char *method) 
// {
//   String responseString = "";
//   HTTPClient httpClient;

//   if (xSemaphoreTake(xHttpMutex, portMAX_DELAY) == pdTRUE) 
//   {
//     // Check connectivity before proceeding
//     bool tempConnectivity = checkServerConnection(); // or dBot.checkServerConnection()
//     if (!tempConnectivity) 
//     {
//       Serial.println("Server not reachable. Skipping HTTP request.");
//       httpMethodTaken = 0;
//       xSemaphoreGive(xHttpMutex);
//       return "0"; // or return a specific error message
//     }

//     httpMethodTaken = 1;
//     uint8_t provisionCnt = 0;
//     int statusCode;

//     debugLog("jwtToken : "); debugLogln(jwtToken);

//     while (1) 
//     {
//       if (strcmp(method, "POST") == 0) 
//       {
//         debugLogln("post method");
//         httpClient.begin(endpoint);
//         httpClient.addHeader("Authorization", "Bearer " + jwtToken);
//         httpClient.addHeader("Content-Type", "application/x-www-form-urlencoded");
//         statusCode = httpClient.POST(payload);
//       } 
//       else 
//       {
//         debugLogln("GET method");
//         httpClient.begin(endpoint);
//         httpClient.addHeader("Authorization", "Bearer " + jwtToken);
//         statusCode = httpClient.GET();
//       }

//       if (statusCode != 200) 
//       {
//         provisionCnt++;
//         debugLog("response code : "); debugLogln(statusCode);
//         httpClient.end();

//         if (wifiStatus == 0) 
//         {
//           httpMethodTaken = 0;
//           xSemaphoreGive(xHttpMutex);
//           return String(statusCode);
//         }

//         if (provisionCnt == apiHitCnt) 
//         {
//           debugLogln("fail to get a provision data ");
//           httpMethodTaken = 0;
//           xSemaphoreGive(xHttpMutex);
//           return String(statusCode);
//         }
//       } 
//       else if (statusCode == 200) 
//       {
//         break;
//       }
//     }

//     // Handle OTA case
//     if (strcmp(method, "OTA") == 0) 
//     {
//       int contentLength = httpClient.getSize();
//       bool canBegin = Update.begin(contentLength);

//       if (!canBegin) 
//       {
//         Serial.println("Not enough space to begin OTA");
//         httpClient.end();
//         httpMethodTaken = 0;
//         xSemaphoreGive(xHttpMutex);
//         return "0";
//       }

//       WiFiClient* stream = httpClient.getStreamPtr();
//       size_t written = 0;
//       const int chunkSize = 1024;
//       uint8_t buff[chunkSize] = {0};
//       uint64_t lastDataTime = millis();

//       while (httpClient.connected() && written < contentLength) 
//       {
//         Serial.println("inside a while of httpClient");
//         size_t available = stream->available();
//         Serial.print("available: "); Serial.println(available);
        
//         if (available) 
//         {
//           size_t len = stream->readBytes(buff, ((available > sizeof(buff)) ? sizeof(buff) : available));
//           Serial.print("len : "); Serial.println(len);
//           size_t writtenThisChunk = Update.write(buff, len);
//           Serial.print("writtenThisChunk: "); Serial.println(writtenThisChunk);
          
//           if (writtenThisChunk != len) 
//           {
//             Serial.println("Failed to write the received chunk to flash");
//             httpClient.end();
//             Update.end();
//             break;
//           }

//           written += writtenThisChunk;
//           Serial.printf("Written: %u/%u bytes\n", written, contentLength);
//           lastDataTime = millis();
//         } 
//         else 
//         {
//           if (millis() - lastDataTime > (40 * 1000)) 
//           {
//             Serial.println("Timeout: No data received from server!");
//             httpClient.end();
//             break;
//           }
//         }

//         vTaskDelay(10 / portTICK_PERIOD_MS);
//       }

//       if (Update.end(true)) 
//       {
//         Serial.println("OTA update completed successfully");
//         if (Update.isFinished()) 
//         {
//           Serial.println("Update successfully finished.");
//           httpClient.end();
//           httpMethodTaken = 0;
//           xSemaphoreGive(xHttpMutex);
//           return "1";
//         } 
//         else 
//         {
//           Serial.println("Update not finished? Something went wrong!");
//           ESP.restart();
//         }
//       } 
//       else 
//       {
//         Serial.printf("Error Occurred. Error #: %u\n", Update.getError());
//         ESP.restart();
//       }
//     } 
//     else 
//     {
//       responseString = httpClient.getString();
//     }

//     httpClient.end();
//     httpMethodTaken = 0;
//     xSemaphoreGive(xHttpMutex);

//     return (responseString != "") ? responseString : String(statusCode);
//   } 
//   else 
//   {
//     Serial.printf("xHttpMutex is taken ");
//     return responseString;
//   }
// }


String Devsbot::sendHttpRequest(String endpoint, String payload, char *method) 
{
    String responseString = "";
    HTTPClient httpClient;

    // CRITICAL FIX: Use timeout instead of portMAX_DELAY
    const TickType_t mutexTimeout = pdMS_TO_TICKS(5000); // 5 second timeout
    
    if (xSemaphoreTake(xHttpMutex, mutexTimeout) == pdTRUE) 
    {
        // Check WiFi status immediately after acquiring mutex
        if (wifiStatus == 0) {
            Serial.println("WiFi disconnected - aborting HTTP request");
            httpMethodTaken = 0;
            xSemaphoreGive(xHttpMutex);
            return "WIFI_DISCONNECTED";
        }

        // Check connectivity before proceeding
        bool tempConnectivity = checkServerConnection();
        if (!tempConnectivity) 
        {
            Serial.println("Server not reachable. Skipping HTTP request.");
            httpMethodTaken = 0;
            xSemaphoreGive(xHttpMutex);
            return "SERVER_UNREACHABLE";
        }

        httpMethodTaken = 1;
        uint8_t provisionCnt = 0;
        int statusCode;

        debugLog("jwtToken : "); debugLogln(jwtToken);

        while (provisionCnt < apiHitCnt) 
        {
            // Check WiFi status before each attempt
            if (wifiStatus == 0) {
                Serial.println("WiFi disconnected during HTTP request");
                httpClient.end();
                httpMethodTaken = 0;
                xSemaphoreGive(xHttpMutex);
                return "WIFI_LOST";
            }

            // Set HTTP timeout to prevent hanging
            httpClient.setTimeout(10000); // 10 seconds
            
            if (strcmp(method, "POST") == 0) 
            {
                debugLogln("post method");
                httpClient.begin(endpoint);
                httpClient.addHeader("Authorization", "Bearer " + jwtToken);
                httpClient.addHeader("Content-Type", "application/x-www-form-urlencoded");
                statusCode = httpClient.POST(payload);
            } 
            else 
            {
                debugLogln("GET method");
                httpClient.begin(endpoint);
                httpClient.addHeader("Authorization", "Bearer " + jwtToken);
                statusCode = httpClient.GET();
            }

            if (statusCode != 200) 
            {
                provisionCnt++;
                debugLog("response code : "); debugLogln(statusCode);
                httpClient.end();

                if (wifiStatus == 0) 
                {
                    httpMethodTaken = 0;
                    xSemaphoreGive(xHttpMutex);
                    return String(statusCode);
                }

                if (provisionCnt >= apiHitCnt) 
                {
                    debugLogln("fail to get a provision data ");
                    httpMethodTaken = 0;
                    xSemaphoreGive(xHttpMutex);
                    return String(statusCode);
                }
                
                // Add delay between retries
                vTaskDelay(pdMS_TO_TICKS(1000));
            } 
            else if (statusCode == 200) 
            {
                break;
            }
        }

        // Handle OTA case (keep existing OTA code but add WiFi checks)
        if (strcmp(method, "OTA") == 0) 
        {
            int contentLength = httpClient.getSize();
            bool canBegin = Update.begin(contentLength);

            if (!canBegin) 
            {
                Serial.println("Not enough space to begin OTA");
                httpClient.end();
                httpMethodTaken = 0;
                xSemaphoreGive(xHttpMutex);
                return "OTA_NO_SPACE";
            }

            WiFiClient* stream = httpClient.getStreamPtr();
            size_t written = 0;
            const int chunkSize = 1024;
            uint8_t buff[chunkSize] = {0};
            uint64_t lastDataTime = millis();

            while (httpClient.connected() && written < contentLength) 
            {
                // Check WiFi status during OTA
                if (wifiStatus == 0) {
                    Serial.println("WiFi lost during OTA - aborting");
                    httpClient.end();
                    Update.end();
                    httpMethodTaken = 0;
                    xSemaphoreGive(xHttpMutex);
                    return "OTA_WIFI_LOST";
                }
                
                size_t available = stream->available();
                
                if (available) 
                {
                    size_t len = stream->readBytes(buff, ((available > sizeof(buff)) ? sizeof(buff) : available));
                    size_t writtenThisChunk = Update.write(buff, len);
                    
                    if (writtenThisChunk != len) 
                    {
                        Serial.println("Failed to write the received chunk to flash");
                        httpClient.end();
                        Update.end();
                        httpMethodTaken = 0;
                        xSemaphoreGive(xHttpMutex);
                        return "OTA_WRITE_FAIL";
                    }

                    written += writtenThisChunk;
                    Serial.printf("Written: %u/%u bytes\n", written, contentLength);
                    lastDataTime = millis();
                } 
                else 
                {
                    if (millis() - lastDataTime > (40 * 1000)) 
                    {
                        Serial.println("Timeout: No data received from server!");
                        httpClient.end();
                        Update.end();
                        httpMethodTaken = 0;
                        xSemaphoreGive(xHttpMutex);
                        return "OTA_TIMEOUT";
                    }
                }

                vTaskDelay(10 / portTICK_PERIOD_MS);
            }

            if (Update.end(true)) 
            {
                Serial.println("OTA update completed successfully");
                if (Update.isFinished()) 
                {
                    httpClient.end();
                    httpMethodTaken = 0;
                    xSemaphoreGive(xHttpMutex);
                    return "OTA_SUCCESS";
                } 
                else 
                {
                    Serial.println("Update not finished? Something went wrong!");
                    httpMethodTaken = 0;
                    xSemaphoreGive(xHttpMutex);
                    return "OTA_INCOMPLETE";
                }
            } 
            else 
            {
                Serial.printf("Error Occurred. Error #: %u\n", Update.getError());
                httpMethodTaken = 0;
                xSemaphoreGive(xHttpMutex);
                return "OTA_ERROR";
            }
        } 
        else 
        {
            responseString = httpClient.getString();
        }

        httpClient.end();
        httpMethodTaken = 0;
        xSemaphoreGive(xHttpMutex);

        return (responseString != "") ? responseString : String(statusCode);
    } 
    else 
    {
        // CRITICAL: This happens when mutex timeout occurs
        Serial.println("DEADLOCK DETECTED: HTTP mutex timeout after 5 seconds!");
        Serial.printf("httpMethodTaken status: %d\n", httpMethodTaken);
        Serial.printf("WiFi status: %d\n", wifiStatus);
        Serial.printf("Free heap: %d\n", ESP.getFreeHeap());
        
        // Force reset httpMethodTaken flag in case it's stuck
        httpMethodTaken = 0;
        
        return "MUTEX_TIMEOUT_DEADLOCK";
    }
}





bool Devsbot::postDataToServer(uint8_t slaveid,uint8_t virtualpin,bool Status)
{
  uint8_t postflag=0;
  if( xSemaphoreTake(xHttpMutex, portMAX_DELAY) == pdTRUE)
  {
    if(wifiStatus==1)
    {
      HTTPClient httpMadura;
      Serial.printf("##############post data to Server###############\n");
      Serial.printf("slave id : %d, virtualpin : %d , stautus : %d\n",slaveid,virtualpin,Status);
      //dBot.deviceLog("slave id :" + String(slaveid) + "status" + String(Status));
      String ledStatusResponse;
      int ledStausResponseCode;
      uint8_t apiJsonResponse;
      String ledStatusRequest= "slave_id=" + String(slaveid) + "&gateway_api_id=" + devsbotAuthToken + "&pin=" + String(virtualpin) + "&activity_status=" + Status;

      Serial.print("ledStatusRequest : ");Serial.println(ledStatusRequest);
      Serial.println(ledStartStopApiURL + ledStatusRequest);
      httpMadura.begin(ledStartStopApiURL);
      // httppost=1;
      httpMadura.addHeader("Authorization", "Bearer " + jwtToken);
      httpMadura.addHeader("Content-Type", "application/x-www-form-urlencoded");
      ledStausResponseCode=httpMadura.POST(ledStatusRequest);
      Serial.printf("led status posted to server\n\n");
      if(ledStausResponseCode!=200)
      {
        Serial.print("ledStatus Response code : ");Serial.println(ledStausResponseCode);
      // dBot.deviceLog("ledStatus Response code :  " + String(ledStausResponseCode));
        httpMadura.end();
        postflag=0;
      }
      else if(ledStausResponseCode==200)
      {
        ledStatusResponse=httpMadura.getString();
        Serial.print("ledStatusResponse String : ");Serial.println(ledStatusResponse);
        //dBot.deviceLog("ledStatusResponse String :  " + String(ledStatusResponse));
        JsonDocument madurDoc;
        DeserializationError error = deserializeJson(madurDoc,ledStatusResponse);
        if(!error)
        {
          apiJsonResponse  =madurDoc["status"].as<int>();
          if(apiJsonResponse==201 || apiJsonResponse==0)
          {
            httpMadura.end();
            postflag=1;
          }
          else
          {
            httpMadura.end();
            postflag=0;
          }
        }
      }
    }
    else
    {
      Serial.println("WifiState disconnected button state can't able to post to Server ");
      postflag=0;
    }

    if(postflag==1)
    {
      Serial.printf("led post data end\n");
      // httppost=0;
      xSemaphoreGive(xHttpMutex);
      return 1;
    }
    else if(postflag==0)
    {
      Serial.printf("led post data end\n");
      // httppost=0;
      xSemaphoreGive(xHttpMutex);
      return 0;
    }
  }
  else
    Serial.printf("postDataToServer xHttpMutex is occupied by some other task\n");
}

bool Devsbot::relayOfflineData(String &relyData)
{
  String rlyresponse="";
  String rlyoflineReq = "gateway_api_id=" + devsbotAuthToken + "&rlyoffline=" + relyData;

  // Serial.println("rlyoflineReq: " + rlyoflineReq);

  rlyresponse=sendHttpRequest(roomURL,rlyoflineReq,"POST");

  Serial.println("rlyresponse : " + String(rlyresponse));

  if(rlyresponse!="" && rlyresponse.startsWith("{"))
  {
    Serial.printf("relayOfflineData successfully posted to server \n");
    return 1;
  }
  else
  {
    Serial.printf("relayOfflineData fail to posted to server \n");
    return 0;
  }

}



// bool Devsbot::postRelayDetails()
// {
//   String time =rtcSesonalTime();
//   Serial.println("posting a relay status to server: ");
//   Serial.print("relyNum: " + String(relyNum));
//   bool roomstatus;
//   String roomresponse;


//   String roomReqBody = "gateway_api_id=" + devsbotAuthToken + "&relaycontrol=" + String(relyNum) + "&rtctime=" + time;
//   // String roomReqBody = "gateway_api_id=" + devsbotAuthToken + "&relaycontrol=" + String(relyNum);
//   // Serial.print("roomReqBody: ");Serial.println(roomReqBody);
//   if(relyNum==1)
//   {
//     roomstatus=mainRelayState;
//     Serial.println("mainrelay status: " + String(mainRelayState));
//     // post the relyNum=1 and mainRelayStatus
//     roomReqBody = roomReqBody + "&relaystatus=" +  String(mainRelayState);
//     // Serial.println(roomReqBody);
//     roomresponse=sendHttpRequest(roomURL,roomReqBody,"POST");
//   }
//   else if(relyNum==2)
//   {
//     roomstatus=subRelayState;
//     Serial.println("subrelay status: " + String(subRelayState));
//     //post the relyNum=2 and subRelayStatus
//     roomReqBody = roomReqBody + "&relaystatus=" +  String(subRelayState);
//     // Serial.println(roomReqBody);
//     roomresponse=sendHttpRequest(roomURL,roomReqBody,"POST");
//   }

//   Serial.print("roomResponse: ");Serial.println(roomresponse);

//   if(roomresponse!="" && roomresponse.startsWith("{"))
//   {
//     Serial.printf("postRelayDetails successfully posted to server \n");
//     return 0;
//   }
//   else
//   {
//     //save the date and time to a seson file
//     suits.suits_saveDataFile(roomstatus);
//     Serial.printf("postRelayDetails not posted to server ret 1\n");
//     return 1;
//   }
// }


// Modified postRelayDetails function in DevsbotEnergyLocal.cpp
bool Devsbot::postRelayDetails()
{
  String time = rtcSesonalTime();
  Serial.println("posting a relay status to server: ");
  Serial.print("relyNum: " + String(relyNum));
  bool roomstatus;
  String roomresponse;

  String roomReqBody = "gateway_api_id=" + devsbotAuthToken + "&relaycontrol=" + String(relyNum) + "&rtctime=" + time;
  
  if(relyNum==1)
  {
    roomstatus=mainRelayState;
    Serial.println("mainrelay status: " + String(mainRelayState));
    roomReqBody = roomReqBody + "&relaystatus=" +  String(mainRelayState);
    roomresponse=sendHttpRequest(roomURL,roomReqBody,"POST");
  }
  else if(relyNum==2)
  {
    roomstatus=subRelayState;
    Serial.println("subrelay status: " + String(subRelayState));
    roomReqBody = roomReqBody + "&relaystatus=" +  String(subRelayState);
    roomresponse=sendHttpRequest(roomURL,roomReqBody,"POST");
  }

  Serial.print("roomResponse: ");Serial.println(roomresponse);

  if(roomresponse!="" && roomresponse.startsWith("{"))
  {
    Serial.printf("postRelayDetails successfully posted to server \n");
    return 0; // Success
  }
  else
  {
    // Don't save to file here anymore - it's handled in handleRelayDataPosting
    Serial.printf("postRelayDetails failed to post to server\n");
    return 1; // Failed
  }
}

void Devsbot:: AuthToken(const char* authToken) // authtoken is sent form a macro hardcoded
{
  // deviceLog("Device connected to:  " + String(WiFi.SSID()) + "password: " + String(WiFi.psk()));

  if(authToken == NULL || SPIFFS.exists("/Devsbot_Document.json"))
  {
    if(SPIFFS.exists("/Devsbot_Document.json"))
    {
      debugLogln("Device file available...!\n");
      if (SPIFFS.exists("/meter_Address.json"))
      {
        meterAddressData();
        meterAddInSpiff=1;
      }
      else
      {
        debugLogln("meter Address json not exist in spiff");
        deviceLog("meter Address json not exist in spiff");
        meterAddressInit();
        meterAddressData();
      }
      // widgetPinInitialize();
      socketIOConnection();
      deviceLog("macid: "  + String(WiFi.macAddress()));
      
      Loop();
    }
    else // if authtoken is null device in developer mode .we need to pass the macid .from application we get a authtoken 
    {
      debugLogln("Device in developer mode...!\n");      
      debugLogln("Device provisioning initiates...!\n");
      if(AuthTokenAPI())
      { // get authtoken if cluster id alone given
        deviceProvision();
        deviceProvisionData();
        meterAddressInit();
        widgetBegin();
      }
      ESP.restart();
    }
  }

  else /** authtoken is given in device , device is provisioning for first time */
  {
    debugLogln("Authtoken exist...!");
    deviceProvision(); //make a provison request if no data present in spiff
    deviceProvisionData();
    widgetBegin();
    ESP.restart();
  }
}


void Devsbot::readRelayDetails()
{

  Serial.println("Read Relay details ");

  preferences.begin("relay",true);
  if(preferences.isKey("zemsw") || preferences.isKey("state1") || preferences.isKey("state2"))
  {
    
    subRelayState=preferences.getBool("state2",subRelayState);
    mainRelayState=preferences.getBool("state1",mainRelayState);
    relayOnPressed=preferences.getBool("onpress",relayOnPressed);
    relayOffPressed=preferences.getBool("offpress",relayOffPressed);
    notPostedToServer=preferences.getBool("post",0);
    relyNum=preferences.getUChar("relynum",relyNum);
    // pzemFlag=preferences.getBool("zemsw",0);
    preferences.end();

    Serial.println();
    Serial.print("mainRelayState: ");Serial.println(mainRelayState);
    Serial.print("subRelayState: ");Serial.println(subRelayState);
    Serial.print("relayOnPressed");Serial.println(relayOnPressed);
    Serial.print("relayOffPressed");Serial.println(relayOffPressed);
    Serial.print("notPostedToServer: ");Serial.println(notPostedToServer);
    // Serial.print("pzem Relay Flag: ");Serial.println(pzemFlag);
    Serial.print("relynum: ");Serial.println(relyNum);

  
    digitalWrite(relyPins[1],mainRelayState);
    digitalWrite(relyPins[2],subRelayState);
  }
}


void Devsbot::wifiAfterProvision()
{ 
  debugLogln("wifiAfterProvision begin");
  if(deviceSsid!=devsbotSsid || devicePassword!=devsbotPassword)
  {
    debugLogln("devicessid and devsbotssid is not same");
    deviceLog("devicessid and devsbotssid is not same");
    WiFi.disconnect(); //disconnected from previously connected network/
    //while(wifiStatus!=0){}
    //vTaskDelay(500/portTICK_PERIOD_MS);
    delay(100);
    while(wifiStatus==1)
    {
      debugLogln("disconnecting form a previous connected network");
    }
    debugLogln("device disconnected from previously connected network");
    deviceSsid=devsbotSsid; //got a value form provision webzone. 
    devicePassword=devsbotPassword;
    if(userSsid!=NULL && userPassword!=NULL)
    {
      wifiBegin(userSsid,userPassword);
    }
    else
    {
      wifiBegin(NULL,NULL);
    }
  }
  else
  {
    debugLogln("devicessid and devsbotssid is same continue with connected network");
  }
  debugLogln("wifiAfterProvision End");
}


bool Devsbot:: AuthTokenAPI()
{
 
  String authTokenRequest= "mac_id=" + WiFi.macAddress();
  // String authtokenResponse= sendHttpRequest(AuthTokenApiURL,authTokenRequest,postMethod);
  String authtokenResponse= sendHttpRequest(AuthTokenApiURL,authTokenRequest,"POST");
  debugLog("Authtoken response :");debugLogln(authtokenResponse);

  if(authtokenResponse!="")
  {
    JsonDocument authtokDoc;
    DeserializationError error = deserializeJson(authtokDoc, authtokenResponse);   
    if(!error)
    {
      String status= authtokDoc["status"];
      if(status=="201")
      {
        String authToken = authtokDoc["cluster_api_id"]; //here gataway ID
        //devsbotAuthToken= authToken;
        RWToEEPROM(authToken.c_str());
        debugLogln("Authentication token: "+ devsbotAuthToken+"\n");
        Wire.begin(16,17);
        if (!rtc.begin()) 
          Serial.println("Couldn't find RTC");
        else 
        {
            // Initial NTP sync attempt
            syncNtpTime();
            lastNTPSyncAttempt = millis(); // Initialize the timer

            // Check if the sync was actually successful and save flag
            if (ntpSyncSuccessful && isTimeValid()) {
                Serial.println("Initial NTP sync successful during provisioning");
                saveNTPSyncFlag(true);
            } else {
                Serial.println("Initial NTP sync failed during provisioning");
                saveNTPSyncFlag(false);
            }
        }
        return 1;
      }
      else
      {
        debugLogln("Authentication token not received...!\n");
        //deviceLog("Authentication token not received...!\n");
        ESP.restart();
      }
    }
    else
    {
      debugLogln("API response file error\n");
      deviceLog("deserialization error in authtokenapi ");
      return 0;
    }
  }
  else
  {
    debugLogln("Authtokenapi responsecode: " +  authtokenResponse);
    deviceLog("Authtokenapi responsecode: " + authtokenResponse);
    return 0;
  }
  debugLogln("AuthTokenAPI End");
}


bool Devsbot:: deviceProvision()
{
  uint8_t provisionCnt=0;
  int responseStatus;
  debugLogln("Device provision starts...!\n");debugLog("Authtoken => " + devsbotAuthToken + "\n");
  //deviceLog("Device provision starts...!\n");deviceLog("Authtoken : " + devsbotAuthToken + "\n");


  if(devsbotAuthToken.length() == 10)
  {
    String deviceProvisionAPI = deviceProvisionURL + "?gateway_api_Id=" + String(devsbotAuthToken); //may be here it will take it as null
    debugLogln("Device provision request => "+ deviceProvisionAPI + "\n");   

    // String provisionResponse= sendHttpRequest(deviceProvisionAPI,"",getMethod);
    String provisionResponse= sendHttpRequest(deviceProvisionAPI,"","GET");
    debugLog("apiresponse String : ");debugLogln(provisionResponse);

    if(provisionResponse!="" && provisionResponse.startsWith("{"))
    {
      JsonDocument proapidoc;
      DeserializationError error = deserializeJson(proapidoc, provisionResponse);
      if(!error)
      {
        responseStatus=proapidoc["status"].as<int>();

        if(responseStatus!=200)
        {
          
          debugLogln("device not provisioned response status is not 200 read a old spiff data");
          debugLogln("device provision API response : " + String(apiResponse) + "\n");
          deviceLog("device not provisioned response status is not 200 read a old spiff data");
          deviceLog("device provision API response :  " +  apiResponse + "\n");
          return 0;
        }
        if (SPIFFS.exists("/Devsbot_Document.json"))
          SPIFFS.remove("/Devsbot_Document.json"); 
        File file = SPIFFS.open("/Devsbot_Document.json", "w");
        if (!file) 
        {
          Serial.println("Failed to open a provision file for reading");
          return 0;
        }

        // while (!file){}
        file.print(provisionResponse);
        file.close();
        // while(!SPIFFS.exists("/Devsbot_Document.json")){}
        debugLogln("Device Provisioned...!\n");
        deviceLog("Device Provisioned...!\n");   
        return 1;
      }
      else
      {
        debugLogln("apiResponse data file error\n");
        deviceLog("DeserializationError in deviceProvision" + String(error.f_str()));
        return 0;
      }
    }
    else
    {
      debugLogln("deviceProvision responsecode: " + provisionResponse);
      deviceLog("deviceProvision responsecode: " + provisionResponse);
      return 0;
    }
    
  }
  else
  {
    debugLog("Error in parsing a devsbotAuthToken  length : ");debugLogln(devsbotAuthToken.length());
    deviceLog("Error in parsing a devsbotAuthToken  length : " +  devsbotAuthToken + "\n");
    return 0;
  }
}

void Devsbot:: deviceProvisionData()
{
  debugLogln("deviceProvisionData begin");

  if (SPIFFS.exists("/Devsbot_Document.json"))
  {
    File file = SPIFFS.open("/Devsbot_Document.json", "r");

    while (file.available())
    {
      provisionData= file.readStringUntil('\n');
    }    
    file.close();

    debugLogln("Read device provision data=> "+ provisionData+"\n");
    DynamicJsonDocument* provisonDoc = new DynamicJsonDocument(2048);

    DeserializationError error = deserializeJson(*provisonDoc, provisionData);

    if (!error)
    {
      
      jwtToken=(*provisonDoc)["jwttoken"].as<String>();
      //jwtToken=(*provisonDoc)["authtoken"].as<String>();

      devsbotconnectivity= (*provisonDoc)["Id"].as<uint8_t>();

      // String postSsid="";
      // postSsid=doc["SSID"].as<String>();
      devsbotSsid=(*provisonDoc)["SSID"].as<String>();
      debugLogln("Devsbot SSID=> "+ String(devsbotSsid)+ "\n");
      
      // String postPassword="";
      // postPassword=(*provisonDoc)["password"].as<String>();

      devsbotPassword=(*provisonDoc)["password"].as<String>();
      debugLogln("Devsbot password=> "+ String(devsbotPassword)+ "\n");

      // devsbotGprsApn = (*provisonDoc)["devsApn"].as<String>();

      String heartBeat=(*provisonDoc)["heartbeat"];
      heartBeatInterval=heartBeat.toInt();
      debugLogln("heartBeatInterval=> "+ String(heartBeatInterval)+ "\n");

      instantaneousReading= (*provisonDoc)["live_data"];
      debugLogln("instantaneousReading=> "+ String(instantaneousReading)+ "\n");

      String dataInterval=(*provisonDoc)["data_interval"];
      completeJsonReading=dataInterval.toInt();
      debugLogln("completeJsonReading=> "+ String(completeJsonReading)+ "\n");

      storeDataToSd=(*provisonDoc)["store_type"].as<bool>();

      pzemRelayFlag=(*provisonDoc)["relay"].as<bool>();
      debugLogln("relay=> "+ String(pzemRelayFlag)+ "\n");


      if(storeDataToSd)
        deviceLog("storeDataToSd is set to 1");

      delete provisonDoc;
      provisonDoc=nullptr;
    }
    else
    {
      delete provisonDoc;
      provisonDoc=nullptr;
      debugLogln("Provision data file error\n");
    }

  }
  debugLogln("deviceProvisionData End");
}

void Devsbot :: saveNetworkData(String ssid, String password,String type)
{
  String saveNetworkData="";
  StaticJsonDocument<200> netDoc;
  if (SPIFFS.exists("/network_data.json"))
      SPIFFS.remove("/network_data.json"); 


  Serial.print("ssid : ");Serial.println(ssid);
  Serial.print("pass : ");Serial.println(password);
  Serial.print("type : ");Serial.println(type);
  Serial.print("apssid : ");Serial.println(apSSID);


  File file = SPIFFS.open("/network_data.json", "w");
  if (!file)
  {
    Serial.println("Failed to open provision_data.txt for writing.");
    return;
  }

  Serial.println("Writing provisioning data to SPIFFS...");
 
  if(type == "" || ssid =="" || password == "" )
  {
    netDoc["ssid"]=cnfSsid;
    netDoc["password"]=cnfPass;
    netDoc["connectivity"]=connectivityType;

  }
  else
  {
    netDoc["ssid"]=ssid;
    netDoc["password"]=password;
    netDoc["connectivity"]=type;
  }
  netDoc["apssid"]=apSSID;

   // Serialize JSON to the file
  // if (serializeJson(doc, file) == 0) 
  if (serializeJson(netDoc, saveNetworkData) == 0) 
    Serial.println("Failed to write to file");
  else 
    Serial.println("JSON saved successfully");
  
  Serial.print("saveNetworkData : ");Serial.println(saveNetworkData);
  file.print(saveNetworkData);
  file.close();

  //delay(500); // Delay before restarting ESP32
  if(SPIFFS.exists("/Devsbot_Document.json") && ApNetworkFlag==0 )
  {
    readNetworkData();
    connectToNetwork();
  }
  else
  {
    debugLogln("Network data saved, restarting ESP32...");
    ESP.restart(); // Restart the ESP32 to apply new configurations for first time
  }
}



bool Devsbot:: devicePreProvisionData()
{
  bool provisionNotExist=1;

  if (SPIFFS.exists("/Devsbot_Document.json"))
  {
    DynamicJsonDocument* preDoc = new DynamicJsonDocument(2048);

    File file = SPIFFS.open("/Devsbot_Document.json", "r");

    while (file.available())
    {
      provisionData= file.readStringUntil('\n');
    }    
    file.close();

    debugLogln("Read device pre provision data=> "+ provisionData+"\n");

    DeserializationError error = deserializeJson(*preDoc, provisionData);
    
    if (!error)
    {
      if(devsbotAuthToken=="") //authtoken alredy readed form EEPROM
      {
        debugLogln("read authtoken from EEPROM");
        ReadOnlyEEPROM();
      }

      jwtToken = (*preDoc)["jwttoken"].as<String>();

      deviceconnectivity= (*preDoc)["Id"].as<uint8_t>();

      preSsid=(*preDoc)["SSID"].as<String>();
      debugLogln("deviceSsid=> "+ String(preSsid)+ "\n");

      prePassword=(*preDoc)["password"].as<String>();
      debugLogln("devicePassword=> "+ String(prePassword)+ "\n");

     
      heartBeatInterval=(*preDoc)["heartbeat"].as<int>();
      debugLogln("heartBeatInterval=> "+ String(heartBeatInterval) + "\n");


      instantaneousReading=(*preDoc)["live_data"].as<bool>();

      completeJsonReading=(*preDoc)["data_interval"].as<int>();//variable to read a modbusdata interval

      storeDataToSd=(*preDoc)["store_type"].as<bool>();

      pzemRelayFlag=(*preDoc)["relay"].as<bool>();
      debugLogln("relay=> "+ String(pzemRelayFlag)+ "\n");

      provisionNotExist=0;

      delete preDoc;
      preDoc = nullptr;

    }
    else
    {
      delete preDoc;
      preDoc = nullptr;
      debugLogln("Devsbot provisiondata file error\n");
    }

  }
  else
  {
    debugLogln("preprovision No file in spiff \n");
  }

  Serial.print("provisionNotExist ");Serial.println(provisionNotExist);

  return provisionNotExist;
}


// bool Devsbot::getNetworkDetails()
// {
//     /** initially start the device in AP and STA mode */
//   debugLogln("starting a device AP_STA mode");
//   if (SPIFFS.exists("/network_data.json"))
//     readNetworkData(); //get a AP ssid form here

//   WiFi.mode(WIFI_AP_STA);
//   // apSSID = apSSID + "-" + String(WiFi.macAddress());
//   Serial.println("AP ssid: " + apSSID + WiFi.macAddress());
//   WiFi.softAP((apSSID + WiFi.macAddress()).c_str(), apPassword);
//     // Serve the configuration page in esp32

//   /** Serve the configuration page runs in ESP32 */
//         //  { String html = R"rawliteral(<!DOCTYPE html><html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1.0"><title>NTS IoT Gateway</title><style>body { font-family: Arial, sans-serif; padding: 20px; background-color: #f4f4f4; } h2, h3 { color: #0056b3; } form { margin-bottom: 20px; } label { display: block; margin: 10px 0 5px; font-weight: bold; } input, select { margin: 5px 0; padding: 10px; width: 100%; border: 1px solid #ccc; border-radius: 5px; } .btn { margin-top: 10px; padding: 10px 20px; color: white; background-color: #0073e6; border: none; border-radius: 5px; cursor: pointer; } .btn:hover { background-color: #0056b3; } .container { max-width: 600px; margin: auto; background: white; padding: 20px; border-radius: 10px; box-shadow: 0 0 10px rgba(0, 0, 0, 0.1); } #serialMonitor { background-color: #1e1e1e; color: #00ff00; padding: 10px; border-radius: 5px; height: 200px; overflow-y: auto; font-family: monospace; margin-top: 20px; } .monitor-controls { margin-top: 10px; display: flex; gap: 10px; } .timestamp { color: #888; margin-right: 8px; }</style></head><body><div class="container"><h2>NTS IoT Gateway</h2><p>Hardware version-V1.0/Firmware version-V1.0</p><form action="/provision" method="post"><h3>Provision</h3><label for="connectivity">Connectivity Type:</label><select id="connectivity" name="connectivity" required><option value="wifi">Wi-Fi</option><option value="gprs">GPRS</option><option value="ethernet">Ethernet</option></select><h3>Wi-Fi Configuration</h3><label for="ssid">SSID:</label><input type="text" id="ssid" name="ssid" placeholder="Enter SSID"><label for="password">Password:</label><input type="text" id="password" name="password" placeholder="Enter Password"><h3>GPRS Configuration</h3><label for="apn">APN:</label><select id="apn" name="apn"><option value="">None</option><option value="airtelgprs.com">Airtel</option><option value="JioNet">Jio</option><option value="www">VI</option><option value="custom">Custom</option></select><input type="text" id="customApn" name="customApn" placeholder="Enter Custom APN" style="display: none;"><script>const apnDropdown = document.getElementById('apn');const customApnInput = document.getElementById('customApn');apnDropdown.addEventListener('change', function () {if (apnDropdown.value === 'custom') {customApnInput.style.display = 'block';customApnInput.required = true;} else {customApnInput.style.display = 'none';customApnInput.value = '';customApnInput.required = false;}});</script><h3>Ethernet Configuration</h3><label for="ip">IP Address:</label><input type="text" id="ip" name="ip" placeholder="Enter IP Address"><label for="gateway">Gateway:</label><input type="text" id="gateway" name="gateway" placeholder="Enter Gateway"><label for="subnet">Subnet:</label><input type="text" id="subnet" name="subnet" placeholder="Enter Subnet"><button type="submit" class="btn">Provision</button></form><form action="/remove" method="post"><button type="submit" class="btn">Remove Provision Data</button></form><h3>Debug Console</h3><div id="serialMonitor"></div><div class="monitor-controls"><button onclick="clearMonitor()" class="btn">Clear</button><button onclick="toggleAutoscroll()" id="autoscrollBtn" class="btn">Disable Autoscroll</button></div></div><script>const serialMonitor = document.getElementById('serialMonitor');let autoscroll = true;const wsProtocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';const ws = new WebSocket(wsProtocol + '//' + window.location.host + '/ws');function getTimestamp() {const now = new Date();return now.toLocaleTimeString();}function appendMessage(message, color = '#00ff00') {const newLine = document.createElement('div');const timestamp = document.createElement('span');timestamp.className = 'timestamp';timestamp.textContent = `[${getTimestamp()}]`;const messageSpan = document.createElement('span');messageSpan.textContent = message;messageSpan.style.color = color;newLine.appendChild(timestamp);newLine.appendChild(messageSpan);serialMonitor.appendChild(newLine);if (autoscroll) {serialMonitor.scrollTop = serialMonitor.scrollHeight;}while (serialMonitor.childNodes.length > 100) {serialMonitor.removeChild(serialMonitor.firstChild);}}function clearMonitor() {serialMonitor.innerHTML = '';appendMessage('Monitor cleared', '#ffff00');}function toggleAutoscroll() {autoscroll = !autoscroll;const btn = document.getElementById('autoscrollBtn');btn.textContent = autoscroll ? 'Disable Autoscroll' : 'Enable Autoscroll';appendMessage(`Autoscroll ${autoscroll ? 'enabled' : 'disabled'}`, '#ffff00');}ws.onmessage = function(event) {appendMessage(event.data);};ws.onclose = function() {appendMessage('WebSocket Connection Closed', '#ff0000');};ws.onerror = function() {appendMessage('WebSocket Error Occurred', '#ff0000');};document.querySelector('form[action="/provision"]').addEventListener('submit', function(e) {appendMessage('Submitting provision data...', '#00ffff');});document.querySelector('form[action="/remove"]').addEventListener('submit', function(e) {appendMessage('Removing provision data...', '#ff9900');});</script></body></html>)rawliteral";
//   myserver.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
//              { String html = R"rawliteral(<!DOCTYPE html>
// <html lang="en">
// <head>
//     <meta charset="UTF-8">
//     <meta name="viewport" content="width=device-width, initial-scale=1.0">
//     <title>ESP32 Configuration</title>
//     <style>
//         body {
//             font-family: Arial, sans-serif;
//             padding: 20px;
//             background-color: #f4f4f4;
//         }
//         .container {
//             max-width: 600px;
//             margin: auto;
//             background: white;
//             padding: 20px;
//             border-radius: 10px;
//             box-shadow: 0 0 10px rgba(0, 0, 0, 0.1);
//         }
//         h2, h3 { color: #0056b3; }
//         .btn {
//             margin-top: 10px;
//             padding: 10px 20px;
//             color: white;
//             background-color: #0073e6;
//             border: none;
//             border-radius: 5px;
//             cursor: pointer;
//         }
//         .btn:hover { background-color: #0056b3; }
//         input, select {
//             margin: 5px 0;
//             padding: 10px;
//             width: 100%;
//             border: 1px solid #ccc;
//             border-radius: 5px;
//         }
//         label {
//             display: block;
//             margin: 10px 0 5px;
//             font-weight: bold;
//         }
        
//           .heading-text h1{
//           display: flex;
//           align-items: center;
//           justify-content: center;
//           color: #3b52a6;
//           font-weight: 700;
//           text-transform: uppercase;
//         }

//     </style>
// </head>
// <body>
//     <div class="heading-text">
//         <h1>Niraltek Solutions Private Limited</h1>
//     </div>
  
//     <div class="container">
//         <h2>NTS IoT Gateway</h2>
//         <p>HW: V1.0 | FW: V1.0</p>
//         <div id="wifiStatusSection">
//             <h3>Wi-Fi Status</h3>
//             <p id="wifiStatus">Checking...</p>
//         </div>

//         <form action="/provision" method="post">
//             <h3>AP Configuration</h3>
//             <label for="ap_ssid">AP SSID:</label>
//             <input type="text" id="ap_ssid" name="ap_ssid">


//             <h3>Network Configuration</h3>
//             <label for="connectivity">Connectivity Type:</label>
//             <select id="connectivity" name="connectivity" required>
//                 <option value="0">Wi-Fi</option>
//                 <option value="1">GPRS</option>
//                 <option value="2">Ethernet</option>
//             </select>

//             <div id="wifi-config">
//                 <h3>Wi-Fi Settings</h3>
//                 <label for="ssid">SSID:</label>
//                 <input type="text" id="ssid" name="ssid">
//                 <label for="password">Password:</label>
//                 <input type="text" id="password" name="password">
//             </div>

//             <div id="gprs-config">
//                 <h3>GPRS Settings</h3>
//       <label for="apn">APN:</label>
//       <select id="apn" name="apn">
//         <option value="">None</option>
//         <option value="airtelgprs.com">Airtel</option>
//         <option value="JioNet">Jio</option>
//         <option value="www">VI</option>
//         <option value="custom">Custom</option>
//       </select><input type="text" id="customApn" name="customApn" placeholder="Enter Custom APN" style="display: none;">
//             </div>

//             <div id="ethernet-config">
//                 <h3>Ethernet Settings</h3>
//                 <label for="ip">IP Address:</label>
//                 <input type="text" id="ip" name="ip">
//                 <label for="gateway">Gateway:</label>
//                 <input type="text" id="gateway" name="gateway">
//                 <label for="subnet">Subnet:</label>
//                 <input type="text" id="subnet" name="subnet">
//             </div>

//             <button type="submit" class="btn">Save Configuration</button>
//         </form>

//         <form action="/remove" method="post">
//             <button type="submit" class="btn">ESP Restart</button>
//         </form>
//     </div>

//     <script>
//         function updateWifiStatus() {
//             fetch('/wifi/status')
//                 .then(response => response.json())
//                 .then(data => {
//                     const statusElement = document.getElementById('wifiStatus');
//                     if (data.status === "Online") {
//                         statusElement.innerHTML = `
//                             <strong>Status:</strong> ${data.status}<br>
//                             <strong>Network:</strong> ${data.network}<br>
//                             <strong>Signal:</strong> ${data.rssi} dBm<br>
//                             <strong>IP:</strong> ${data.ip}
//                         `;
//                     } else {
//                         statusElement.innerHTML = `<strong>Status:</strong> ${data.status}`;
//                     }
//                 })
//                 .catch(error => {
//                     console.error('Error:', error);
//                     document.getElementById('wifiStatus').textContent = 'Error fetching status';
//                 });
//         }

//         // Update status every 5 seconds
//         setInterval(updateWifiStatus, 5000);
//         updateWifiStatus();
        
//         const apnDropdown = document.getElementById('apn');
//         const customApnInput = document.getElementById('customApn');
//         apnDropdown.addEventListener('change',
//           function () {
//             if (apnDropdown.value === 'custom') {
//               customApnInput.style.display = 'block';
//               customApnInput.required = true;
//             } else {
//               customApnInput.style.display = 'none';
//               customApnInput.value = ''; customApnInput.required = false;
//             }
//           })
        
        
//     </script>
// </body>
// </html>)rawliteral";
//              request->send(200, "text/html", html); });
//   // Handle form submission
//   myserver.on("/wifi/status", HTTP_GET, [](AsyncWebServerRequest *request) {
//         StaticJsonDocument<128> doc;
//         if (WiFi.status() == WL_CONNECTED) 
//         {
//           doc["status"] = "Online";
//           doc["network"] = WiFi.SSID();
//           doc["rssi"] = WiFi.RSSI();
//           doc["ip"] = WiFi.localIP().toString();
//         } 
//         else 
//         {
//           doc["status"] = "Offline";
//           doc["network"] = "";
//           doc["rssi"] = "";
//           doc["ip"] = "";
//         }
//         String response;
//         serializeJson(doc, response);
//         request->send(200, "application/json", response);
//     });
//   myserver.on("/provision", HTTP_POST, handleProvision);
//   myserver.on("/remove", HTTP_POST, [](AsyncWebServerRequest *request) {
//     ESP.restart();
//     request->send(200, "text/plain", "Provision data removed.");
//   });

//   myserver.begin();

//   /** initialize a esp32 to act in AP mode  */
//   if (SPIFFS.exists("/network_data.json"))
//   {
//     /** this function won't return until it got connected to a network **/
//     return connectToNetwork();
//   }
//   else
//     return 0;
// }


bool Devsbot::getNetworkDetails()
{
    /** initially start the device in AP and STA mode */
  debugLogln("starting a device AP_STA mode");
  if (SPIFFS.exists("/network_data.json"))
    readNetworkData(); //get a AP ssid form here

  WiFi.mode(WIFI_AP_STA);
  // apSSID = apSSID + "-" + String(WiFi.macAddress());
  Serial.println("AP ssid: " + apSSID + WiFi.macAddress());
  WiFi.softAP((apSSID + WiFi.macAddress()).c_str(), apPassword);
  
  Serial.println("AP mode will be disabled after 2 minutes from boot");

    // Serve the configuration page in esp32

  /** Serve the configuration page runs in ESP32 */
  myserver.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
             { String html = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32 Configuration</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            padding: 20px;
            background-color: #f4f4f4;
        }
        .container {
            max-width: 600px;
            margin: auto;
            background: white;
            padding: 20px;
            border-radius: 10px;
            box-shadow: 0 0 10px rgba(0, 0, 0, 0.1);
        }
        h2, h3 { color: #0056b3; }
        .btn {
            margin-top: 10px;
            padding: 10px 20px;
            color: white;
            background-color: #0073e6;
            border: none;
            border-radius: 5px;
            cursor: pointer;
        }
        .btn:hover { background-color: #0056b3; }
        input, select {
            margin: 5px 0;
            padding: 10px;
            width: 100%;
            border: 1px solid #ccc;
            border-radius: 5px;
        }
        label {
            display: block;
            margin: 10px 0 5px;
            font-weight: bold;
        }
        
          .heading-text h1{
          display: flex;
          align-items: center;
          justify-content: center;
          color: #3b52a6;
          font-weight: 700;
          text-transform: uppercase;
        }
        
        .warning-box {
            background-color: #fff3cd;
            border: 1px solid #ffeaa7;
            color: #856404;
            padding: 10px;
            border-radius: 5px;
            margin: 10px 0;
        }

    </style>
</head>
<body>
    <div class="heading-text">
        <h1>Niraltek Solutions Private Limited</h1>
    </div>
  
    <div class="container">
        <h2>NTS IoT Gateway</h2>
        <p>HW: V1.0 | FW: V1.0</p>
        
        <div class="warning-box">
            <strong>Notice:</strong> AP mode will automatically disable after 2 minutes from boot time.
            <br><span id="countdown"></span>
        </div>
        
        <div id="wifiStatusSection">
            <h3>Wi-Fi Status</h3>
            <p id="wifiStatus">Checking...</p>
        </div>

        <form action="/provision" method="post">
            <h3>AP Configuration</h3>
            <label for="ap_ssid">AP SSID:</label>
            <input type="text" id="ap_ssid" name="ap_ssid">


            <h3>Network Configuration</h3>
            <label for="connectivity">Connectivity Type:</label>
            <select id="connectivity" name="connectivity" required>
                <option value="0">Wi-Fi</option>
                <option value="1">GPRS</option>
                <option value="2">Ethernet</option>
            </select>

            <div id="wifi-config">
                <h3>Wi-Fi Settings</h3>
                <label for="ssid">SSID:</label>
                <input type="text" id="ssid" name="ssid">
                <label for="password">Password:</label>
                <input type="text" id="password" name="password">
            </div>

            <div id="gprs-config">
                <h3>GPRS Settings</h3>
      <label for="apn">APN:</label>
      <select id="apn" name="apn">
        <option value="">None</option>
        <option value="airtelgprs.com">Airtel</option>
        <option value="JioNet">Jio</option>
        <option value="www">VI</option>
        <option value="custom">Custom</option>
      </select><input type="text" id="customApn" name="customApn" placeholder="Enter Custom APN" style="display: none;">
            </div>

            <div id="ethernet-config">
                <h3>Ethernet Settings</h3>
                <label for="ip">IP Address:</label>
                <input type="text" id="ip" name="ip">
                <label for="gateway">Gateway:</label>
                <input type="text" id="gateway" name="gateway">
                <label for="subnet">Subnet:</label>
                <input type="text" id="subnet" name="subnet">
            </div>

            <button type="submit" class="btn">Save Configuration</button>
        </form>

        <form action="/remove" method="post">
            <button type="submit" class="btn">ESP Restart</button>
        </form>
    </div>

    <script>
        let bootTime = Date.now();
        const AP_TIMEOUT_MS = 2 * 60 * 1000; // 2 minutes

        function updateCountdown() {
            const elapsed = Date.now() - bootTime;
            const remaining = AP_TIMEOUT_MS - elapsed;
            
            if (remaining > 0) {
                const minutes = Math.floor(remaining / (60 * 1000));
                const seconds = Math.floor((remaining % (60 * 1000)) / 1000);
                document.getElementById('countdown').innerHTML = 
                    `Time remaining: ${minutes}:${seconds.toString().padStart(2, '0')}`;
            } else {
                document.getElementById('countdown').innerHTML = 
                    '<strong style="color: red;">AP mode has been disabled!</strong>';
            }
        }
        
        // Update countdown every second
        setInterval(updateCountdown, 1000);
        updateCountdown();
        
        function updateWifiStatus() {
            fetch('/wifi/status')
                .then(response => response.json())
                .then(data => {
                    const statusElement = document.getElementById('wifiStatus');
                    if (data.status === "Online") {
                        statusElement.innerHTML = `
                            <strong>Status:</strong> ${data.status}<br>
                            <strong>Network:</strong> ${data.network}<br>
                            <strong>Signal:</strong> ${data.rssi} dBm<br>
                            <strong>IP:</strong> ${data.ip}
                        `;
                    } else {
                        statusElement.innerHTML = `<strong>Status:</strong> ${data.status}`;
                    }
                })
                .catch(error => {
                    console.error('Error:', error);
                    document.getElementById('wifiStatus').textContent = 'Error fetching status';
                });
        }

        // Update status every 5 seconds
        setInterval(updateWifiStatus, 5000);
        updateWifiStatus();
        
        const apnDropdown = document.getElementById('apn');
        const customApnInput = document.getElementById('customApn');
        apnDropdown.addEventListener('change',
          function () {
            if (apnDropdown.value === 'custom') {
              customApnInput.style.display = 'block';
              customApnInput.required = true;
            } else {
              customApnInput.style.display = 'none';
              customApnInput.value = ''; customApnInput.required = false;
            }
          })
        
        
    </script>
</body>
</html>)rawliteral";
             request->send(200, "text/html", html); });
             
  // Handle form submission
  myserver.on("/wifi/status", HTTP_GET, [](AsyncWebServerRequest *request) {
        StaticJsonDocument<128> doc;
        if (WiFi.status() == WL_CONNECTED) 
        {
          doc["status"] = "Online";
          doc["network"] = WiFi.SSID();
          doc["rssi"] = WiFi.RSSI();
          doc["ip"] = WiFi.localIP().toString();
        } 
        else 
        {
          doc["status"] = "Offline";
          doc["network"] = "";
          doc["rssi"] = "";
          doc["ip"] = "";
        }
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });
    
  myserver.on("/provision", HTTP_POST, handleProvision);
  myserver.on("/remove", HTTP_POST, [](AsyncWebServerRequest *request) {
    ESP.restart();
    request->send(200, "text/plain", "Provision data removed.");
  });

  myserver.begin();

  /** initialize a esp32 to act in AP mode  */
  if (SPIFFS.exists("/network_data.json"))
  {
    /** this function won't return until it got connected to a network **/
    return connectToNetwork();
  }
  else
    return 0;
}

void Devsbot :: disconnectFromNetwork() 
{
  Serial.println("Disconnecting from Network...");
  if(wifiStatus==1)
  {
    WiFi.disconnect();
    delay(200);
  }

}

bool Devsbot :: readNetworkData()
{
  bool networkReadSuccess=0;
  StaticJsonDocument<200> netDoc;
  // String cnfSsid="";
  // String cnfPass="";
  // String cnfApn="";
  String networkString="";
  Serial.println("reading network Data...");
  File file = SPIFFS.open("/network_data.json", "r");
  if (!file)
  {
    Serial.println("fail to open a networkData file ");
    file.close();
    return networkReadSuccess;
  }

  while (file.available())
  {
    networkString= file.readStringUntil('\n');
  } 

  Serial.print("networkString : ");Serial.print(networkString );


  // DeserializationError error = deserializeJson(doc,file);
  DeserializationError error = deserializeJson(netDoc,networkString);
  file.close();

  
  if(!error)
  {
   cnfSsid =netDoc["ssid"].as<String>();
   cnfPass =netDoc["password"].as<String>();
  //  cnfApn = netDoc["apn"].as<String>();
   connectivityType=netDoc["connectivity"].as<String>();
   apSSID=netDoc["apssid"].as<String>();
  

    Serial.println("connectivityType : " +  connectivityType);
    Serial.println("ssid : " + cnfSsid);
    Serial.println("pass : " + cnfPass);
    Serial.println("apssid: " + apSSID );
    // Serial.println("apn : " + cnfApn);
    networkReadSuccess=1;
  }
  else
    Serial.printf("deserialization error in storing a network credentials\n");

  return networkReadSuccess;
}

// bool Devsbot :: connectToNetwork()
// {
//   bool connectionSucess=0;
//   disconnectFromNetwork();
//   if (connectivityType == "0")
//   { 
//     Serial.println("Connecting via WiFi...");
//     Serial.println("SSID: " + cnfSsid);
//     if(cnfSsid!="" && cnfPass!="" )
//     {
//       while(wifiStatus!=1)
//       {
//         wifiConnectionChecking(cnfSsid,cnfPass);
//         connectionSucess=(wifiStatus==1)?1:0;
//         if(storeDataToSd || pzemRelayFlag)
//           break;
//       }
//     }

//   }
//   else 
//   {
//     /** Again start a AP mode */
//     Serial.println("conectivity is empty ");
//     WiFi.mode(WIFI_AP_STA);
//     WiFi.softAP(apSSID.c_str(), apPassword);
//   }
//   return connectionSucess;
// }


bool Devsbot :: connectToNetwork()
{
  bool connectionSucess=0;
  disconnectFromNetwork();
  if (connectivityType == "0")
  { 
    Serial.println("Connecting via WiFi...");
    Serial.println("SSID: " + cnfSsid);
    if(cnfSsid!="" && cnfPass!="" )
    {
      while(wifiStatus!=1)
      {
        // Check AP timeout during connection attempts
        checkAPTimeout();
        
        wifiConnectionChecking(cnfSsid,cnfPass);
        connectionSucess=(wifiStatus==1)?1:0;
        if(storeDataToSd || pzemRelayFlag)
          break;
      }
    }
  }
  else 
  {
    /** Again start a AP mode */
    Serial.println("conectivity is empty ");
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apSSID.c_str(), apPassword);
  }
  return connectionSucess;
}


void Devsbot :: handleProvision(AsyncWebServerRequest *request)
{
  // if (request->hasParam("connectivity", true))
  // {
    String connectivity = request->getParam("connectivity", true)->value();
    String ssid = request->hasParam("ssid", true) ? request->getParam("ssid", true)->value() : "";
    String password = request->hasParam("password", true) ? request->getParam("password", true)->value() : "";
    String ap_ssid = request->hasParam("ap_ssid", true) ? request->getParam("ap_ssid", true)->value() : "";
    // String ap_password = request->hasParam("ap_password", true) ? request->getParam("ap_password", true)->value() : "";

    // String apn = request->hasParam("apn", true) ? request->getParam("apn", true)->value() : "";
   // String ip = request->hasParam("ip", true) ? request->getParam("ip", true)->value() : "";
    // String gateway = request->hasParam("gateway", true) ? request->getParam("gateway", true)->value() : "";
    // String subnet = request->hasParam("subnet", true) ? request->getParam("subnet", true)->value() : "";

    Serial.println("Received provisioning data:");
    Serial.println("Connectivity Type: " + connectivity);
    Serial.println("SSID: " + ssid);
    Serial.println("Password: " + password);
    Serial.println("apssid: " + ap_ssid);
    // Serial.println("APN: " + apn);
    // Serial.println("IP Address: " + ip);
    // Serial.println("Gateway: " + gateway);
    // Serial.println("Subnet: " + subnet);

    dBot.ApNetworkFlag=1;
    if(ap_ssid!="")
    {
      dBot.apSSID="";
      dBot.apSSID=ap_ssid;
    }
    dBot.saveNetworkData(ssid,password,connectivity);

    // Respond with a success message
    // request->send(200, "text/plain", "Provisioning successful.");
    request->send(200, "text/html", "<h3>Saving configuration and restarting...</h3>");
    ESP.restart();
  // }
  // else
  // {
  //   request->send(400, "text/plain", "Missing connectivity type.");
  // }
}




void Devsbot::deviceFirmwareUpdate()
{
  if (devsbotFirmwareVersion > deviceFirmwareVersion)
  {
    debugLogln("The device is going to update the firmware\n");
    deviceLog("The device is going to update the firmware");
    firmwareUpdate();
  }

  else if (devsbotFirmwareVersion < deviceFirmwareVersion)
  {
    debugLogln("The device is going to rollback the firmware\n");
    deviceLog("The device is going to rollback the firmware");
    firmwareUpdate();
  }
}

void Devsbot:: widgetBegin()
{
  debugLogln("Widget begin=> Devsbot widget version are checking...!\n");
  widgetAPI();
  widgetPinInitialize();
}

bool Devsbot:: widgetAPI()
{
  debugLogln("widgetAPI begin");
  String devsbotWidgetAPI = devsbotWidgetURL + "?cluster_id=" + devsbotAuthToken;
  debugLogln(devsbotWidgetAPI+"\n");

  debugLogln("Widget Api GET requested to Server\n");
  String widgetResponse= sendHttpRequest(devsbotWidgetAPI,"","GET");
  if(widgetResponse!="" && widgetResponse.startsWith("["))
  {
    debugLogln("Widget API response=> "+ widgetResponse+"\n");
    if(SPIFFS.exists("/Devsbot_Widget.json"))
      SPIFFS.remove("/Devsbot_Widget.json"); 
    File file = SPIFFS.open("/Devsbot_Widget.json", "w");
    while (!file){}
    file.print(widgetResponse);
    file.close();

    while(!SPIFFS.exists("/Devsbot_Widget.json")){}
    debugLogln("Device widget data updated...!\n");
    deviceLog("Device widget data updated\n");
    debugLogln("widgetAPI End");
    return 1;
  }
  else
  {
    debugLogln("widget responsecode: " + widgetResponse);
    deviceLog("widget responsecode: " + widgetResponse);
    return 0;

  }
}

void Devsbot:: widgetPinInitialize()
{
  debugLogln("widgetPinInitialize begin");
  digitalInputPin= "";
  digitalInputPullupPin= "";
  analogInputPin= "";

  if(SPIFFS.exists("/Devsbot_Widget.json"))
  {
    File file = SPIFFS.open("/Devsbot_Widget.json", "r");

    while (file.available())
    {
      widgetData= file.readStringUntil('\n');
    }    
    file.close();
    debugLogln("Read devsbot widget data=> "+ widgetData+"\n");

    JsonDocument widgetDoc;
    DeserializationError error = deserializeJson(widgetDoc, widgetData);

    if (!error)
    {
      for (JsonVariant elem : widgetDoc.as<JsonArray>()) 
      {    
        String devsbotDatastreamName = elem["datastream_name"];
        String devsbotWidgetPinMode = elem["pinmode"];

        if (devsbotDatastreamName == "Digital" && devsbotWidgetPinMode == "INPUT")
        {
          JsonArray dI=elem["pin"];
          for(int i=0;i<dI.size() && i<10;i++) //upto 10 input pins it can able to support 
          {
            relybtPins[i] = dI[i].as<uint8_t>();
            Serial.print("relybuttonPins : ");  Serial.println(relybtPins[i]);
            pinMode(relybtPins[i],INPUT);
            
          }

          if(pzemRelayFlag==0)
          {
            maduraSteelOn=1;
            if(wifiStatus==1)
              deviceLog("maduraSteel flag is set to on");
          }
          else
          {
            relayOnButtonPin=relybtPins[0];
            relayOffButtonPin=relybtPins[1];
            Serial.print("relayOnButtonPin: ");Serial.println(relayOnButtonPin);
            Serial.print("relayOffButtonPin: ");Serial.println(relayOffButtonPin);
          }

          /*String dI = elem["pin"];
          digitalInputPin= dI;

          char setPin[digitalInputPin.length() + 1];
          digitalInputPin.toCharArray(setPin, digitalInputPin.length() + 1);
          const char* setDigitalInput = strtok(setPin, ",");
          while (setDigitalInput != NULL)
          {
            String digitalPin= String(setDigitalInput);
            pinMode(digitalPin.toInt(), INPUT);
            debugLogln("Digital Input=> "+ digitalPin+"\n");
            setDigitalInput = strtok(NULL, ",");
          }*/
        }

        if (devsbotDatastreamName == "Digital" && devsbotWidgetPinMode == "OUTPUT")
        {
          JsonArray dout=elem["pin"];
          JsonArray rlyn=elem["relay"];
          for(int i=0;i<dout.size() && i<10;i++) //upto 10 input pins it can able to support 
          {
            relyPins[rlyn[i].as<uint8_t>()] = dout[i].as<uint8_t>();
            Serial.print("relyPins : ");  Serial.println(relyPins[rlyn[i].as<uint8_t>()]);
            // pinMode(relyPins[i],OUTPUT);
            pinMode(relyPins[rlyn[i].as<uint8_t>()],OUTPUT);
          }
        }

        if (devsbotDatastreamName == "Digital" && devsbotWidgetPinMode  == "INPUT_PULLUP")
        {

          // JsonArray dIP=elem["pin"];
          // for(int i=0;i<dIP.size();i++)
          // {
          //   // pinMode(dIP[i].as<int>(),INPUT_PULLUP);
          //   // pinMode(dIP[i].as<uint8_t>(),INPUT_PULLUP);
          // }



          /*String dIP = elem["pin"];
          digitalInputPullupPin= dIP;

          char setPin[digitalInputPullupPin.length() + 1];
          digitalInputPullupPin.toCharArray(setPin, digitalInputPullupPin.length() + 1);
          const char* setDigitalInputPullup = strtok(setPin, ",");
          while (setDigitalInputPullup != NULL)
          {
            String digitalPullupPin= String(setDigitalInputPullup);
            pinMode(digitalPullupPin.toInt(), INPUT_PULLUP);
            debugLogln("Digital Input Pullup=> "+ digitalPullupPin+"\n");
            setDigitalInputPullup = strtok(NULL, ",");
          }*/
        }

        if (devsbotDatastreamName == "Analog" && devsbotWidgetPinMode  == "INPUT")
        {

          // JsonArray aI=elem["pin"];
          // for(int i=0;i<aI.size();i++)
            // pinMode(aI[i].as<uint8_t>(),INPUT);
        


          /*String aI = elem["pin"];
          analogInputPin= aI;

          char setPin[analogInputPin.length() + 1];
          analogInputPin.toCharArray(setPin, analogInputPin.length() + 1);
          const char* setAnalogInput = strtok(setPin, ",");
          while (setAnalogInput != NULL)
          {
            String analogPin= String(setAnalogInput);
            pinMode(analogPin.toInt(), INPUT);
            debugLogln("Analog Input=> "+ analogPin+"\n");
            setAnalogInput = strtok(NULL, ",");
          }*/
        }

      }
    }
    else
    {
      debugLogln("Widget data file error\n");
      if(wifiStatus==1)
        deviceLog("deserilization error in widgetpininitialization");
    }
    debugLogln("widgetPinInitialize End");
  }
}



void Devsbot::firmwareUpdate()
{
  String devsbotOTA= devsbotOTAUpdateURL+ "?cluster_api_Id=" + devsbotAuthToken + "&version="+ String(devsbotFirmwareVersion, 1);
  debugLogln("\nOTA Request=> "+ devsbotOTA+ "\n");
  Serial.println("Firmware version: " + String(devsbotFirmwareVersion, 1));
  Serial.println("OTA Request=> "+ devsbotOTA+ "\n");
  String firmwareResponse  =sendHttpRequest(devsbotOTA,"","OTA");

  Serial.print("firmwareResponse: ");Serial.println(firmwareResponse);

  //if(firmwareResponse == "1")
  if(firmwareResponse == "OTA_SUCCESS")
    firmwareVersionSend();
  else
    Serial.printf("firmwareupdate not success\n");

}




void Devsbot:: firmwareVersionSend()
{
  String firmwareVersion = "device_auth_token=" + String(devsbotAuthToken) + "&version=" + String(devsbotFirmwareVersion, 1);
  byte firmversionCnt=0;
  debugLogln("firmwareVersionSend Api post requested to Server\n");
  // String firmverSendResponse= sendHttpRequest(firmwareVersionURL,firmwareVersion,postMethod);
  String firmverSendResponse= sendHttpRequest(firmwareVersionURL,firmwareVersion,"POST");
  
  debugLog("firmwareVersionSend : ");debugLogln(firmverSendResponse);
  
  if(firmverSendResponse!="")
  {
    JsonDocument firmverDoc;
    DeserializationError error = deserializeJson(firmverDoc, firmverSendResponse);
    if (error)
    {
      debugLog(F("deserializeJson() failed: firmverSendResponse"));
      debugLogln(error.f_str());
      return;
    }

    int statusJson=firmverDoc["status"].as<int>();
    Serial.print("status key value in json response : ");Serial.println(statusJson);
    if(statusJson==201)
    {
      //Store a devsbotFrimware version to a EEPROM.when a device restarts it will get a deviceFrimwareVersion form EEPROM .
      preferences.begin("version", false);
      preferences.putFloat("firmVersion",devsbotFirmwareVersion);
      preferences.end();
      ESP.restart();
    }
  }
}

void Devsbot::socketIOConnection()
{
  //debugLogln("socketIOConnection begin");
  debugLogln("Devsbot connection initializing\n");
  socketIO.beginSSL(hostname,port,"/socket.io/?EIO=4");
  // socketIO.begin(hostname,port,"/socket.io/?EIO=4");
  socketIO.onEvent(socketIOEvent);
  //debugLogln("socketIOConnection End");
}


void Devsbot::socketIOEvent(socketIOmessageType_t type, uint8_t * payload, size_t length)
{

    // Check if server is reachable before continuing
  bool tempConnectivity = dBot.checkServerConnection();
  if (!tempConnectivity) 
  {
    Serial.println("Server not reachable. Skipping socketIOEvent execution.");
    return;
  }

  debugLogln("socketIOEvent begin");
  debugLogln("Devsbot connection status=> "+ String(type)+"\n");
  static String dbOutputPin;

  switch (type)
  {
    case sIOtype_DISCONNECT:  //49
      sIOConnectionStatus = type;
      debugLogln("Device disconnected with Devsbot API\n");
      dBot.deviceLog("Device disconnected with Devsbot API\n");
      dBot.sioDisconnect=1;
      break;

    case sIOtype_CONNECT:   // 48
      sIOConnectionStatus = type;
      debugLogln("Device connected with Devsbot API\n");
      dBot.deviceLog("Device connected with Devsbot API\n");
      socketIO.send(sIOtype_CONNECT, "/");
      dBot.sioDisconnectFlag=1;
      dBot.sioDisconnect=0;
      
      break;

    case sIOtype_EVENT:  //50
      {
        String dbPayloadContent = String((const char*)payload);
        dbPayloadContent.remove(0, 2);
        dbPayloadContent.remove((dbPayloadContent.length() - 2), 2);
        dbPayloadContent.replace("\\", "");
        JsonDocument sioDoc;
        DeserializationError error = deserializeJson(sioDoc, dbPayloadContent);

        if (error)
        {
          debugLog(F("deserializeJson() failed: socketio"));
          debugLogln(error.f_str());
          return;
        }

        String dbMethod = sioDoc["Method"];
        String dbPin = sioDoc["Pin"];
        String dbPinmode = sioDoc["Pinmode"];
        String dbPayload = sioDoc["Payload"];

        if(sioDoc.containsKey("Version"))
        {
          debugLogln("contains key of version");
          dBot.devsbotFirmwareVersion=sioDoc["Version"];
        }

        debugLogln("Method=> "+ dbMethod+ "\n");
        debugLogln("Pin=> "+ dbPin+ "\n");
        debugLog("Payload=> ");debugLogln(dbPayload+"\n");
        

        if (dbMethod == "Digital")
        {
          if(dbPin != dbOutputPin)
          {
            pinMode(dbPin.toInt(), OUTPUT);
            dbOutputPin= dbPin;
          }
          digitalWrite(dbPin.toInt(), dbPayload.toInt());
          debugLogln("Digital OUTPUT\n");
        }

        else if (dbMethod == "Analog")
        {
          analogWrite(dbPin.toInt(), dbPayload.toInt());
          debugLogln("Analog OUTPUT\n");
        }

        else if(dbMethod == "OTAUpdate")
        {
          debugLogln("firmware update");
          dBot.deviceFirmwareUpdate();
        }

        else if (dbMethod == "Restart")
        {
          debugLogln("Device restart\n");
          dBot.deviceLog("Device restart\n");
          ESP.restart();
        }

      }
  }
  debugLogln("socketIOEvent End");
}



bool Devsbot::checkServerConnection() 
{
  //Serial.println("**********************Checking server connection*********************");
  uint64_t checkServerStart = millis();

  // Create the WiFiClient object dynamically to ensure control over memory usage.
  WiFiClient* clientServer = new WiFiClient();
  if (!clientServer) 
  {
    // Handle memory allocation failure
    return 0;
  }

  while (!clientServer->connect(hostname, port)) 
  {
    if (millis() - checkServerStart > 3000) 
    { 
        // 3 seconds timeout
        clientServer->stop();
        delete clientServer; // Free heap memory
        return 0;
    }
    delay(100); // Small delay to prevent overwhelming the server with connection attempts
  }

  clientServer->stop(); // Close the connection if it was successful
  delete clientServer; // Free heap memory
  return 1;
}


// bool Devsbot::checkServerConnection() 
// {
//   uint32_t checkServerStart = millis();
  
//   // Use stack allocation instead of heap - faster and no memory fragmentation
//   WiFiClient client;
  
//   // Set connection timeout directly on the client if supported
//   client.setTimeout(5000); // 5 second timeout for individual operations
  
//   // Single connection attempt with timeout
//   if (client.connect(hostname, port)) {
//     client.stop();
//     return true;
//   }
  
//   // If first attempt fails, retry once after brief delay
//   delay(50);
//   if (client.connect(hostname, port)) {
//     client.stop();
//     return true;
//   }
  
//   return false;
// }

void Devsbot:: Loop()
{

      // Check AP timeout periodically
    static unsigned long lastAPCheck = 0;
    if (millis() - lastAPCheck >= 1000) { // Check every second
        checkAPTimeout();
        lastAPCheck = millis();
    }

    
    // Handle periodic NTP sync logic
    handlePeriodicNTPSync();
  //debugLogln("devsbotLoop begin");
  currentmillis=millis();
  bool tempConnectivity = dBot.checkServerConnection(); // added by @AAAAAAAA
  if(wifiStatus && tempConnectivity == 1)
  //if(wifiStatus)
  {
    if(card.tmrFlag==0)
    {
      devsbotStatus();
      socketIO.loop();
      while(sIOConnectionStatus!=48) // do a safty block of timeout if channel not connected perform timeout block
      {
        socketIO.loop();
        delay(100);
        if (millis() - currentmillis >= (20*1000)) 
          break;
    
        if(sIOConnectionStatus==48)
          Serial.printf("socketio is connected");
      }
      devsbotAuthentication(); //join channel
    }
  }
  else
  if(wifiStatus==0 && notConnetedtoNetwork==0 && millis()-previousmillis1>=(1000*60))
  {
    Serial.printf("***trying to connect with WIFI***\n");
    uint64_t premillis1=millis();
    while(wifiStatus!=1)
    {
      wifiConnectionChecking(cnfSsid,cnfPass);
      if(storeDataToSd || pzemRelayFlag)
        break;
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
    previousmillis1=currentmillis+(millis()-premillis1);
  }

  //debugLogln("devsbotLoop End\n");
}

/*!
 *    @brief Device verification to establish connection and initiate communication between device and devsbot app
*/
void Devsbot:: devsbotAuthentication()
{
  //debugLogln("devsbotAuthentication begin");
  uint64_t dbNow = millis();

  if (dbNow - dbMessageTimestamp > 2000)
  { 
    dbMessageTimestamp = dbNow;

    JsonDocument sockdoc;
    debugLogln("Device firmware version=> "+ String(deviceFirmwareVersion,1)+ "\n");
    
    
    JsonArray array = sockdoc.to<JsonArray>();

    array.add("joinchannel");

    JsonObject param1 = array.createNestedObject();
    //param1["devicelink"] = devsbotAuthToken;
    param1["clusterid"] = devsbotAuthToken;
    String dbInitalAuthentication;
    serializeJson(sockdoc, dbInitalAuthentication);

    debugLogln("Device authentication data=> "+ dbInitalAuthentication+ "\n");
    // if(sesonalHandle!=NULL)
    //   vTaskSuspend(sesonalHandle);
    bool tempConnectivity=checkServerConnection();
    // if(sesonalHandle!=NULL)
    //   vTaskResume(sesonalHandle);
    debugLog("checkInternetConnectivity : ");debugLogln(tempConnectivity);
    if(tempConnectivity==1)
    {
      if(socketIO.sendEVENT(dbInitalAuthentication))
      {
        debugLogln("dbInitalAuthentication was success");
      }
      else
      {
        debugLogln("dbInitalAuthentication was failed");
      }
    }
    else
    {
      debugLogln("devsbotAuthentication response code is -1\n");
      // if(wifiStatus==0)//internet connection is lost
        // reconnectingToWifi();
    }
 }
  //debugLogln("devsbotAuthentication End\n");

}



void Devsbot ::saveRelayDetails()
{
  Serial.println("saving a relay details to EEPROM");
  
  preferences.begin("relay",false);
  preferences.putBool("state2",subRelayState);
  
  preferences.putBool("onpress",relayOnPressed);
  preferences.putBool("offpress",relayOffPressed);
    
  preferences.putBool("post",notPostedToServer);
  preferences.putUChar("relynum",relyNum);
  preferences.putBool("state1",mainRelayState);

  preferences.end();
}



/*!
 *    @brief The device will send the live status to the devsbot app and get the widget version from the devsbot app server
*/


// Relay off operation for subrelay ie relay 2 ,from application (note : if we perform a On or OFF operation did from application is meant to turn off or On the relay2 not relay1)
void Devsbot ::turnOffRelay()
{
  Serial.printf("trun off relay function\n");
  if(mainRelayState==1) //main relay is ON
  {
    mainRelayState=0;//turn off the main relay
    relyNum=1;
    digitalWrite(relyPins[1],mainRelayState);//turn off the main relay 
    Serial.printf("11111111111111111111111111111\n");
  }
  else if(subRelayState==1 || (subRelayState==0 && btPressFrmApp)) // sub relay is ON
  {
    subRelayState=0;//turn off the sub relay
    relyNum=2;
    digitalWrite(relyPins[2],subRelayState);//turn off the main relay 
    Serial.printf("22222222222222222222222222222\n");
  }

  
  if(wifiStatus)
  {
    notPostedToServer=postRelayDetails(); //This function will return true if it posted to server successfully,save this NotPostedToserver to EEPROM , if no wiifi and power cut if power returns this state will be retrived form a eeprom
    if(notPostedToServer==0)
    {
      if(relayOnPressed==1 || btPressFrmApp==1) //  if on and off are done manually after off , reset the relayOnPressed=0 for next manual press
      {
        relayOnPressed=0;
        relayOffPressed=0;
        btPressFrmApp=0;
      }
    }
  }
  else
    notPostedToServer=1;
}



// void Devsbot::devsbotStatus()
// {
//   byte statusCnt=0;
//   //debugLogln("devsbotStatus begin");
//   uint8_t relaynumber;
//   bool rlyStatus;
//   JsonDocument alivedoc;
//   String statusResponse;
//   String devsbotAliveData;
//   int statusJson;

//   //relay on via button or off via button ,read the file
  
//   uint64_t devsbotStatus_now = millis();

//   if ((devsbotStatus_now - devsbotStatus_Time > (heartBeatInterval*1000)) || (aliveState==true))
//   {

//     if(sesonalHandle!=NULL)
//       vTaskSuspend(sesonalHandle);
//     if(pzemRelayFlag && notPostedToServer)
//     {
//       if(SPIFFS.exists(suits.seasonFile))
//       {
//         Serial.println("<<<<<<<<<<<<<<<func call to season read file>>>>>>>>>>>>>>>>>>");
//         suits.suits_ReadDataFile(); // read the offline data from  file and send the data to server
//       }
//     }
//         // 🟡 Check server connection before proceeding
//     bool tempConnectivity = checkServerConnection();
//     if (!tempConnectivity)
//     {
//       Serial.println("Server not reachable. Skipping devsbotStatus()");
//       return;
//     }

//     aliveState=false;
//     int8_t wifiSignal=WiFi.RSSI();
//     devsbotAliveData = "device_auth_token=" + devsbotAuthToken + "&status_Id=1" + "&wifi=" + String(wifiSignal);
//     debugLogln(devsbotAliveData);
//     devsbotStatus_Time = devsbotStatus_now;
//     debugLogln("AliveStatus Api post requested to Server\n");
//     // String statusResponse= sendHttpRequest(devsbotDeviceStatusURL,devsbotAliveData,postMethod);
//     if(httpMethodTaken==0 && card.tmrFlag==0)
//     {
//       statusResponse= sendHttpRequest(devsbotDeviceStatusURL,devsbotAliveData,"POST");
//       delay(200);
//       debugLogln("Device alive status API data=> "+ statusResponse+ "\n");

//       if(statusResponse!="")
//       {
//         DeserializationError error = deserializeJson(alivedoc, statusResponse);
//         if (error)
//         {
//           debugLog(F("deserializeJson() failed: devsbotstatus"));
//           debugLogln(error.f_str());
//           if(sesonalHandle!=NULL)
//             vTaskResume(sesonalHandle);
//           return;
//         }

//         statusJson=alivedoc["status"].as<int>();
//         // Serial.print("status key value in json response : ");Serial.println(statusJson);
//         if(statusJson==201)
//         {
//           if(alivedoc.containsKey("relay"))
//           {
//             Serial.println("relay key is found");
//             relaynumber=alivedoc["relay"].as<uint8_t>();
//             // rlyStatus=alivedoc["rlystatus"].as<bool>();

//             if(relaynumber==1)
//               mainRelayState=alivedoc["relay_status"].as<bool>();
//             else if(relaynumber==2)
//             {
//               btPressFrmApp=1;
//               subRelayState=alivedoc["relay_status"].as<bool>();
//             }

//             Serial.println("relay status and relay details obtained");


//             if(mainRelayState==1) // main relay is ON
//             {
//               Serial.println("main relay R1 is ON");
//               if(relayOffPressed==1) // if relayOn is pressed ie button is manually pressed ie subRelay is ON
//                 relayOffPressed=0;

//               if(relayOnPressed==1)
//                 relayOnPressed=0;
//             }
//             else //main relay is OFF
//             {
//               Serial.println("main relay R1 is OFF");
//               if(relayOnPressed==1) // if relayOn is pressed ie button is manually pressed ie subRelay is ON
//                 relayOnPressed=0;
//             }
           

            
//             if(btPressFrmApp==0)  //if button pressed form app 
//             {
//               Serial.println("btPressFrmApp is 0");
//               // digitalWrite(mainRelayPin,mainRelayState);
//               // digitalWrite(subRelayPin,subRelayState);
//               btPressFrmApp=0;
//               digitalWrite(relyPins[relaynumber],mainRelayState);
//               // digitalWrite(relyPins[relaynumber],subRelayState);
//               relyNum=1;
//               notPostedToServer=postRelayDetails();
//             }
//             // if button is pressed from application 
//             //btPressFrmApp=1 and subRelayState=1 --->
//             else if(btPressFrmApp && subRelayState) 
//             {
//               Serial.println("btPressFrmApp is 1 and subRelayState is 1");
//               btPressFrmApp=0;
//               digitalWrite(relyPins[relaynumber],subRelayState);
//               relyNum=2;
//               notPostedToServer=postRelayDetails();
//             }
//             else
//             {
//               Serial.println("btPressFrmApp is 1 and subRelayState is 0");
//               turnOffRelay();
//             }

//             Serial.print("notPostedToServer: ");Serial.println(notPostedToServer);
//             saveRelayDetails();
//           }

//           devsbotFirmwareVersion=alivedoc["device_version"].as<float>();
//           debugLogln("devsbotFirmwareVersion=> " + String(devsbotFirmwareVersion)+"\n");

//           SendDataToServer= alivedoc["active"];
//           debugLogln("SendData to server=> " + String(SendDataToServer)+"\n");

//           JsonArray jsonConfigArray = alivedoc["config"];
//           for (int i = 0; i < jsonConfigArray.size(); i++) 
//           {
//             configArray[i] = jsonConfigArray[i]; // Assuming values are within the byte range (0-255)
//             //Serial.println(slaveIdArray[i]); // Printing the values to the serial monitor
//           }
//           widgetUpdate();
//         }
//         else
//         {
//           debugLogln("device authtoken : "+ String(devsbotAuthToken)  +" device status API response : " + String(statusResponse) + "\n");
//           deviceLog("device status API response : " +  statusResponse + "\n");
//           debugLogln("status key value in json response is not equal to 201\n");
//           deviceLog("status key value in json response is not equal to 201 and response status :  " + String(statusJson));
//           deviceLog("device authtoken : "+ devsbotAuthToken + "\n");
//           //vTaskDelay(100/portTICK_PERIOD_MS);
//           delay(100);
//         }
//       }
//       else
//       {
//         debugLogln("aliveStatus api responsecode: " + statusResponse);
//         deviceLog("aliveStatus api responsecode: " + statusResponse);
//       }
//     }
//     else
//     {
//       Serial.printf("http fuction is already busy\n");
//     }
//   }

//   if(sesonalHandle!=NULL)
//     vTaskResume(sesonalHandle);
// }

// New helper function for app-triggered relay changes
void handleAppRelayDataPosting(bool relayState)
{
  // Check if there's offline data that needs to be sent first
  if(dBot.notPostedToServer && SPIFFS.exists(suits.seasonFile))
  {
    Serial.println("App command: Offline data detected, adding current data to file and sending all together immediately");
    suits.suits_saveDataFile(relayState);
    // Send all offline data immediately including the current app command
    suits.suits_ReadDataFile();
  }
  else
  {
    // No offline data, send app command immediately
    Serial.println("App command: No offline data, sending immediately");
    dBot.notPostedToServer = dBot.postRelayDetails();
  }
}

// Modified devsbotStatus function in DevsbotEnergyLocal.cpp
void Devsbot::devsbotStatus()
{
  byte statusCnt=0;
  uint8_t relaynumber;
  bool rlyStatus;
  JsonDocument alivedoc;
  String statusResponse;
  String devsbotAliveData;
  int statusJson;

  uint64_t devsbotStatus_now = millis();

  if ((devsbotStatus_now - devsbotStatus_Time > (heartBeatInterval*1000)) || (aliveState==true))
  {
    if(sesonalHandle!=NULL)
      vTaskSuspend(sesonalHandle);
      
    // Only send offline data if it exists AND wasn't already handled by button press
    if(pzemRelayFlag && notPostedToServer)
    {
      if(SPIFFS.exists(suits.seasonFile))
      {
        Serial.println("<<<<<<<<<<<<<<<Heartbeat: func call to season read file>>>>>>>>>>>>>>>>>>");
        suits.suits_ReadDataFile(); // This will send any remaining offline data
      }
    }

    // Check server connection before proceeding with heartbeat
    bool tempConnectivity = checkServerConnection();
    if (!tempConnectivity)
    {
      Serial.println("Server not reachable. Skipping devsbotStatus()");
      if(sesonalHandle!=NULL)
        vTaskResume(sesonalHandle);
      return;
    }

    aliveState=false;
    int8_t wifiSignal=WiFi.RSSI();
    devsbotAliveData = "device_auth_token=" + devsbotAuthToken + "&status_Id=1" + "&wifi=" + String(wifiSignal);
    debugLogln(devsbotAliveData);
    devsbotStatus_Time = devsbotStatus_now;
    debugLogln("AliveStatus Api post requested to Server\n");
    
    if(httpMethodTaken==0 && card.tmrFlag==0)
    {
      statusResponse= sendHttpRequest(devsbotDeviceStatusURL,devsbotAliveData,"POST");
      delay(200);
      debugLogln("Device alive status API data=> "+ statusResponse+ "\n");

      if(statusResponse!="")
      {
        DeserializationError error = deserializeJson(alivedoc, statusResponse);
        if (error)
        {
          debugLog(F("deserializeJson() failed: devsbotstatus"));
          debugLogln(error.f_str());
          if(sesonalHandle!=NULL)
            vTaskResume(sesonalHandle);
          return;
        }

        statusJson=alivedoc["status"].as<int>();
        
        if(statusJson==201)
        {
          if(alivedoc.containsKey("relay"))
          {
            Serial.println("relay key is found");
            relaynumber=alivedoc["relay"].as<uint8_t>();

            if(relaynumber==1)
              mainRelayState=alivedoc["relay_status"].as<bool>();
            else if(relaynumber==2)
            {
              btPressFrmApp=1;
              subRelayState=alivedoc["relay_status"].as<bool>();
            }

            Serial.println("relay status and relay details obtained");

            if(mainRelayState==1)
            {
              Serial.println("main relay R1 is ON");
              if(relayOffPressed==1)
                relayOffPressed=0;
              if(relayOnPressed==1)
                relayOnPressed=0;
            }
            else
            {
              Serial.println("main relay R1 is OFF");
              if(relayOnPressed==1)
                relayOnPressed=0;
            }

            if(btPressFrmApp==0)
            {
              Serial.println("btPressFrmApp is 0");
              btPressFrmApp=0;
              digitalWrite(relyPins[relaynumber],mainRelayState);
              relyNum=1;
              
              // For app-triggered relay changes, use the same logic as button press
              handleAppRelayDataPosting(mainRelayState);
            }
            else if(btPressFrmApp && subRelayState)
            {
              Serial.println("btPressFrmApp is 1 and subRelayState is 1");
              btPressFrmApp=0;
              digitalWrite(relyPins[relaynumber],subRelayState);
              relyNum=2;
              
              // For app-triggered relay changes, use the same logic as button press
              handleAppRelayDataPosting(subRelayState);
            }
            else
            {
              Serial.println("btPressFrmApp is 1 and subRelayState is 0");
              turnOffRelay();
            }

            Serial.print("notPostedToServer: ");Serial.println(notPostedToServer);
            saveRelayDetails();
          }

          devsbotFirmwareVersion=alivedoc["device_version"].as<float>();
          debugLogln("devsbotFirmwareVersion=> " + String(devsbotFirmwareVersion)+"\n");

          SendDataToServer= alivedoc["active"];
          debugLogln("SendData to server=> " + String(SendDataToServer)+"\n");

          JsonArray jsonConfigArray = alivedoc["config"];
          for (int i = 0; i < jsonConfigArray.size(); i++) 
          {
            configArray[i] = jsonConfigArray[i];
          }
          widgetUpdate();
        }
        else
        {
          debugLogln("device authtoken : "+ String(devsbotAuthToken)  +" device status API response : " + String(statusResponse) + "\n");
          deviceLog("device status API response : " +  statusResponse + "\n");
          debugLogln("status key value in json response is not equal to 201\n");
          deviceLog("status key value in json response is not equal to 201 and response status :  " + String(statusJson));
          deviceLog("device authtoken : "+ devsbotAuthToken + "\n");
          delay(100);
        }
      }
      else
      {
        debugLogln("aliveStatus api responsecode: " + statusResponse);
        deviceLog("aliveStatus api responsecode: " + statusResponse);
      }
    }
    else
    {
      Serial.printf("http function is already busy\n");
    }
    
    if(sesonalHandle!=NULL)
      vTaskResume(sesonalHandle);
  }
}

void Devsbot:: widgetUpdate()
{
 // debugLogln("widgetUpdate begin");
  if(devsbotFirmwareVersion!=deviceFirmwareVersion)
  {
    // vTaskSuspend(TaskHandle_PostData_Start_S1);
    deviceLog("devicefirmware: " + String(deviceFirmwareVersion) + "devsbotfirmware: " + String(devsbotFirmwareVersion) + "version is not same" );
    debugLogln("devicefirmware and devsbotfirmware version is not same");
    deviceFirmwareUpdate();
    // vTaskResume(TaskHandle_PostData_Start_S1);

  }

  for(uint8_t i=0 ;i<(sizeof(configArray)/sizeof(configArray[0]));i++)
  {
    if(configArray[i]==1)
    {
      switch(i)
      {
        case 0 : 
          deviceLog("widget flag got changed from 0->1");
          if(widgetAPI())
          {
            widgetPinInitialize();
            (acknowldgeApi(i))?configArray[i]=0:configArray[i]=1;//make a ack to change the bit in the server 
          }
          else
            configArray[i]=1;

          break;

        case 1:
          deviceLog("meterAddressInit flag got changed from 0->1");
          if(meterAddressInit())
          {
            meterAddressData();
            (acknowldgeApi(i))?configArray[i]=0:configArray[i]=1;//make a ack to change the bit in the server 
            // acknowldgeApi(i);//make a ack to change the bit in the server 
            // configArray[i]=0;
          }
          else
            configArray[i]=1;
          break;


        case 2:
          deviceLog("deviceProvision flag got changed from 0->1");
          devicePreProvisionData();
          if(deviceProvision())//make a device provision request on set of a 3rd bit 
          {
            deviceProvisionData();//update a global variable
            (acknowldgeApi(i))?configArray[i]=0:configArray[i]=1;//make a ack to change the bit in the server 
            //acknowldgeApi(i);//make a ack to change the bit in the server 
            // configArray[i]=0;
              /** check for reconnecting to network needed */
             /** store a ssid ,pass ,connectivity to a common file */
              if((devsbotSsid != "") && ((deviceconnectivity != devsbotconnectivity) || (preSsid != devsbotSsid) || (prePassword != devsbotPassword)))
              {
                deviceLog("wifi ssid password got chnaged form a webzone");
                saveNetworkData(devsbotSsid,devsbotPassword,String(devsbotconnectivity));
              }
          }
          else
            configArray[i]=1;
          break;
      }
    }
  }
 // debugLogln("widgetUpdate End\n");
}

bool Devsbot:: acknowldgeApi(uint8_t value)
{
  String ackAPI = "gateway_api_Id=" + devsbotAuthToken + "&config_type=" + String(value);
  
  debugLogln("acknowldgeApi post requested to Server\n");

  //String ackResponse= sendHttpRequest(reverseURL,ackAPI,"POST");
  String ackResponse= sendHttpRequest(reverseURL,ackAPI,"POST");
  debugLog("ackResponse : ");debugLogln(ackResponse);
  if(ackResponse!="" && ackResponse.startsWith("{"))
    return 1;
  else
    return 0;

}

bool Devsbot::meterAddressInit()
{
  Serial.printf("meter Address Init api\n");
  byte addressCnt=0;
  
  //String meterInitAPI = meterAddressURL + "?gateway_api_Id=" + String(devsbotAuthToken); //may be here it will take it as null
  String meterInitAPI = meterAddressURL + "?gateway_api_Id=" + String(devsbotAuthToken) ; //may be here it will take it as null

  debugLogln("meterInit Api  request to server => "+ meterInitAPI + "\n");   

  String meterAddResponse= sendHttpRequest(meterInitAPI,"","GET");
  if(meterAddResponse!="" && meterAddResponse.startsWith("{"))
  {
    File file = SPIFFS.open("/meter_Address.json", "w");
    if (!file) 
    {
      Serial.println("Failed to open meter_Address file for writing");
      return 0;
    }
    file.print(meterAddResponse);
    file.close();
    Serial.printf("meter addrs saved to file\n ");
    return 1;
  }
  else
  {
    debugLogln("meteraddr api responsecode: " + meterAddResponse);
    // deviceLog("meteraddr api responsecode: " + meterAddResponse);
    return 0;
  }
}

void Devsbot::meterAddressData()
{
    Serial.printf("meter Address data\n");
    Serial.print("notConnetedtoNetwork : ");Serial.println(notConnetedtoNetwork);

    String addressData="";
    // DynamicJsonDocument addrDoc(2048);
    uint8_t hardwareType;
    uint8_t noOfPhases;
    DynamicJsonDocument* addrDoc = new DynamicJsonDocument(2048);
    File file = SPIFFS.open("/meter_Address.json", "r");

    if (!file) 
    {
      delete addrDoc;
      addrDoc = nullptr;
      Serial.println("Failed to open meter_Address file for reading");
      if(!notConnetedtoNetwork || wifiStatus==1)
        deviceLog("Failed to open meter_Address file for reading");
      return;
    }

    while (file.available())
    {
      addressData= file.readStringUntil('\n');
    }    
    file.close();

    Serial.print("address data : ");Serial.println(addressData);
    DeserializationError error = deserializeJson(*addrDoc,addressData);

    if (error)
    {
      debugLog(F("deserializeJson() failed: meterAddressData"));debugLogln(error.f_str());
      if(!notConnetedtoNetwork || wifiStatus==1)
        deviceLog("deserializeJson() failed: meterAddressData" + String(error.f_str()));
      delete addrDoc;
      addrDoc = nullptr;
      return;
    }

    

    int statusMtrAdd = (*addrDoc)["status"].as<int>();
    
    if(statusMtrAdd == 200)
    {
      JsonArray jsonslaveid = (*addrDoc)["slave_id"];


      for (uint8_t i = 0; i < jsonslaveid.size(); i++) 
      {
        slaveIdArray[i] = jsonslaveid[i]; // Assuming values are within the byte range (0-255)
        Serial.println(slaveIdArray[i]); // Printing the values to the serial monitor
      }


      hardwareType  =(*addrDoc)["hardware_type"];
      noOfPhases =(*addrDoc)["phase"];

      if(hardwareType==5 && noOfPhases==3)
      {
        numSlave=3;
        pzemEnergyFlag=1;
        Serial.println("PZEM flag set to 1");
      }
      else if(hardwareType==5 && noOfPhases==1)
      {
        numSlave=jsonslaveid.size();
        pzemEnergyFlag=1;
      }
      else
      {
        numSlave=jsonslaveid.size();
        pzemEnergyFlag=0;
      }

      // preferences.begin("relay",false);
      // preferences.putBool("zemsw",pzemFlag);
      // preferences.end();

      Serial.print("pzem flag status: ");Serial.println(pzemEnergyFlag);
      Serial.print("no of slaves : ");Serial.println(numSlave);


      JsonArray conf = (*addrDoc)["conf"];
      int i;
      byte objIndex=0;
      for (JsonObject item : conf) 
      {
        Serial.print("objindex : ");Serial.println(objIndex);
        JsonArray mtrAdd = item["address"];
        JsonArray regLen= item["offset"];
        JsonArray pins=item["pin"];
        JsonArray type=item["datatype"];
        JsonArray rybVal=item["params"];
        JsonArray typeOfReg=item["holding_register"];
        JsonArray endianess=item["endianness"];
        JsonArray arrProgram=item["program"];


        energy.baudRate=item["baudrate"].as<unsigned long>();
        const char *tempch=item["parity"];
        if(tempch!=NULL)
        {
          energy.parityStopbit=strtoul(tempch,NULL,16);
          Serial.print("parity and stop bit : " );Serial.println(energy.parityStopbit);
          if(objIndex==0) //need to call only once
            energy.serialInit();
        }

        mtrparam[objIndex].size=mtrAdd.size();
        mtrparam[objIndex].sizevPins=pins.size();

        Serial.print("size of vpins : ");Serial.println(pins.size());
        Serial.print("size of rybVal : ");Serial.println(rybVal.size());
        Serial.print("no of address : ");Serial.println(mtrAdd.size());
        Serial.print("no of data type : ");Serial.println(type.size());

        for(i=0;i<type.size();i++)
        {
          mtrparam[objIndex].dataType[i]=type[i];
          Serial.print("data type : ");Serial.println(mtrparam[objIndex].dataType[i]);
        }

        for (i = 0; i < mtrAdd.size(); i++) 
        {
          mtrparam[objIndex].noRegToRead[i]=regLen[i];
          mtrparam[objIndex].regAddr[i] = mtrAdd[i]; // Assuming values are within the byte range (0-255)
          mtrparam[objIndex].regType[i] = typeOfReg[i];
          mtrparam[objIndex].endian[i] = endianess[i];
          mtrparam[objIndex].operation[i]=arrProgram[i];
          //Serial.println(energy.regAddr[i]); // Printing the values to the serial monitor
          Serial.print("regAdd : ");Serial.println( mtrparam[objIndex].regAddr[i]);
          Serial.print("noRegToRead : ");Serial.println( mtrparam[objIndex].noRegToRead[i]);
          Serial.print("RegType : ");Serial.println( mtrparam[objIndex].regType[i]);
          Serial.print("endianess : ");Serial.println( mtrparam[objIndex].endian[i]);
          Serial.print("operation : ");Serial.println( mtrparam[objIndex].operation[i]);
        }

        for (i = 0; i <pins.size(); i++) 
        {
          const char* ptrpin = pins[i];
          // mtrparam[objIndex].vPins[i]= strdup(ptrpin);
          strlcpy(mtrparam[objIndex].vPins[i], ptrpin, sizeof(mtrparam[objIndex].vPins[i]));  // safely copy to local array
          mtrparam[objIndex].noParam[i]  =rybVal[i];
          Serial.print("vpins : ");Serial.println(mtrparam[objIndex].vPins[i]);
          Serial.print("noofparams : ");Serial.println(mtrparam[objIndex].noParam[i]);
        }
        objIndex++;
        Serial.print("obj index at last :");Serial.println(objIndex);
        Serial.println();
      }
    }
    else
    {
      if(wifiStatus==1)
        deviceLog("meterAddrdata status key is not 200");
    }

    if(wifiStatus==1)
      deviceLog("meterAddrdata config successfully status key: " + String(statusMtrAdd));

    delete addrDoc;
    addrDoc = nullptr;
    Serial.printf("meter Address data end\n");
}





bool Devsbot::sentEnergyMeterData(String &EnergyString)
{
  // Check if server is reachable before continuing
  Serial.println("sentEnergyMeterData begin");
  bool tempConnectivity = checkServerConnection();
  if (!tempConnectivity) 
  {
    Serial.println("Server not reachable. Skipping sentEnergyMeterData.");
    return false;
  }
  httpMethodTaken=1;
  byte meterdataCount=0;
  uint32_t retVal=0;
  debugLogln("sentEnergyMeterData begin");
  String meterString = "device_auth_token=" + devsbotAuthToken + "&device_value=" + EnergyString;
  debugLogln("energymeterdata Api post requested to Server\n");

 // String meterResponse= sendHttpRequest(energymeterJsonURL,meterString,"POST");
  String meterResponse= sendHttpRequest(energymeterJsonURL,meterString,"POST");

  debugLog("meterResponse : ");debugLogln(meterResponse);

  JsonDocument meterDoc;
  DeserializationError error = deserializeJson(meterDoc, meterResponse);
  if (error)
  {
      Serial.print("Input JSON deserialization failed: ");
      Serial.println(error.c_str());
  }
  else
  {
    retVal=meterDoc["status"].as<int>();
  }

  if(retVal==201)
    return 1;
  else
    return 0;


  debugLogln("sentEnergyMeterData End");
}


/*!
 *    @brief The device logs data to the server to know what is happening with the device while it is running
 *    @param dbDeviceLogData, It contains information about the operational information of the device while the device is running
*/

// void Devsbot:: deviceLog(String dbDeviceLogData)
// {
//   // Serial.println(dbDeviceLogData);
//   String deviceLogapiResponse;
//   String devsbotData = "gateway_api_Id=" + devsbotAuthToken + "&device_log=" + dbDeviceLogData;
//   debugLogln("DeviceLog Api post requested to Server\n");
//   // deviceLogapiResponse= sendHttpRequest(devsbotDeviceLogURL,devsbotData,postMethod);
//   if(httpMethodTaken == 0)
//   {
//     deviceLogapiResponse= sendHttpRequest(devsbotDeviceLogURL,devsbotData,"POST");

//     debugLog("deviceLogapiResponse : ");debugLogln(deviceLogapiResponse);
//   }
//   else
//   {
//     Serial.printf("http function is already busy \n");
//   }

// }

void Devsbot::deviceLog(String dbDeviceLogData)
{
  // Check server connectivity before sending
  bool tempConnectivity = checkServerConnection();
  if (!tempConnectivity) 
  {
    Serial.println("Server not reachable. Skipping deviceLog HTTP request.");
    return;
  }

  String deviceLogapiResponse;
  String devsbotData = "gateway_api_Id=" + devsbotAuthToken + "&device_log=" + dbDeviceLogData;
  debugLogln("DeviceLog Api post requested to Server\n");

  if (httpMethodTaken == 0)
  {
    deviceLogapiResponse = sendHttpRequest(devsbotDeviceLogURL, devsbotData, "POST");

    debugLog("deviceLogapiResponse : "); debugLogln(deviceLogapiResponse);
  }
  else
  {
    Serial.println("HTTP function is already busy");
  }
}



void Devsbot::deviceContinue()
{
  if(card.tmrFlag==0)
  {
    socketIO.loop();
    devsbotStatus();
  }
}



/*!
 *    @brief Custom devsbot delay function to maintain stable connection between devsbot server and device
*/
void Devsbot::devsbotDelay(uint64_t dbMilliSeconds)
{
  uint64_t dbPauseNow = millis();
  uint64_t dbPauseDelay = dbPauseNow + dbMilliSeconds;
  while (dbPauseNow <= dbPauseDelay)
  {
    dbPauseNow = millis();
    socketIO.loop();
    devsbotStatus();
  }
}

Devsbot dBot;