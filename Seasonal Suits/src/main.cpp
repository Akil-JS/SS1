#include<readmodbusdata.h>
#include<DevsbotEnergyLocal.h>
#include"sdcard.h"
// #include "esp_ota_ops.h"


// #define DBOT_GATEWAY_ID "TnjkHaPYYx"

//connecting to a office Wifi
// #define WIFI_SSID "prakash"
// #define WIFI_PASSWORD "prakash@123"

// #define WIFI_SSID "OTAINDIA"
// #define WIFI_PASSWORD "otaindia@2018"


TimerHandle_t myTimer1=NULL;
TimerHandle_t myTimer2=NULL;
TimerHandle_t rlyReadtmr=NULL;
// TaskHandle_t sesonalHandle=NULL;
SemaphoreHandle_t fileMutex=NULL;


unsigned long previousmillis=0;
unsigned long previousmillis1=0;
unsigned long currentmillis;
bool previousmillisFlag=0;

int modbusTimeOut=2000;

const uint8_t ledPins[4]={13,23,25,4};//change 
const uint8_t buttonPins[4]={26,27,22,21};

bool ledPinsState[4]={0};
bool buttonPinsStatus[4]={1,1,1,1};// initially all pins are enabed before reading eeprom value;
uint64_t debounceDelay=5000;
uint64_t lastDebounce=0;
uint64_t lastDebounce1=0;
bool firstGoVal=0;
uint64_t pastMillis=0;

Preferences ledState;

extern readMeterData energy;
extern sdcard card;

bool ntpSyncSuccessful = false; 

void writeLedStatusToEEPROM(uint8_t tempVal)
{
  for(uint8_t i=0;i<(sizeof(ledPins)/sizeof(ledPins[0]));i++)
  {
    if(i==tempVal && tempVal%2 !=0)
    //if(tempVal%2 == 1)
    {
      Serial.println("odd operation");
      ledPinsState[i]=1;
      ledPinsState[i-1]=0;
    }
    else if(i==tempVal && tempVal%2 ==0)
    //if(tempVal%2 == 0)
    {
      Serial.println("even operation");
      ledPinsState[i]=1;
      ledPinsState[i+1]=0;
    }

  }

  ledState.begin("ledState",false);
  for(uint8_t i=0;i<4;i++)
    ledState.putBool(String("LED"+ String(i)).c_str(),ledPinsState[i]);
  ledState.end();
}

void readLedStatusEEPROM()
{
  ledState.begin("ledState", false);
  for (uint8_t i = 0; i < (sizeof(ledPins)/sizeof(ledPins[0])); i++) 
  {
    ledPinsState[i] = ledState.getBool(String("LED" + String(i)).c_str(), 0); // Read as bool
    Serial.print("led pin ");Serial.print(":" + String(i) );Serial.println(ledPinsState[i]);
    digitalWrite(ledPins[i], ledPinsState[i]);  // Set LED to stored state
    if(ledPinsState[i]==1)
      buttonPinsStatus[i]=0;
      //detachInterrupt(buttonPins[i]);
  }

  if(!ledState.getBool("checkState",0))
  {
    ledState.putBool("checkState",1);
    ledState.putBool("firstgo",1);
    firstGoVal=ledState.getBool("firstgo",0);
    ledState.putBool("LED1",1);
    ledState.putBool("LED3",1);
    Serial.print("firstGoVal : ");Serial.println(firstGoVal);
    Serial.print("firstGoVal : ");Serial.println(firstGoVal);
  }
  
  ledState.end();
}

void buttonReadTask(void * parameter) 
{
  while(1)
  {
      // Get the remaining stack size (high water mark)
      UBaseType_t stackHighWaterMark = uxTaskGetStackHighWaterMark(NULL);

      // Print the remaining stack size
      Serial.print("Remaining stack space: ");
      Serial.println(stackHighWaterMark);Serial.println();

      if(dBot.wifiStatus==1)
      {

        // if(buttonPinsStatus[0] && digitalRead(26)==LOW && (millis()-lastDebounce)>debounceDelay)
        if(buttonPinsStatus[0] && digitalRead(buttonPins[0])==LOW && (millis()-lastDebounce)>debounceDelay)
        {
          // if(dBot.postDataToServer(1,20,1))
          if(dBot.postDataToServer(1,20,1))
          {
            Serial.printf("****** button Start S1 ******\n\n");
            writeLedStatusToEEPROM(0);
            buttonPinsStatus[0]=0;
            buttonPinsStatus[1]=1;
            digitalWrite(ledPins[0],1);
            digitalWrite(ledPins[1],0);
            lastDebounce=millis();
            Serial.printf("****** button Start S1 finished ******\n\n");
          }
          else
          {
            Serial.printf("fail to post data to server Start S1 \n");
            //dBot.deviceLog("fail to post data to server Start S1");
          }
        } 
        // else if (buttonPinsStatus[1] && digitalRead(27)==LOW && (millis()-lastDebounce)>debounceDelay) //for NO push button 
        // else if (buttonPinsStatus[1] && digitalRead(buttonPins[1])==HIGH && (millis()-lastDebounce)>debounceDelay) //for NC push button
        else if (buttonPinsStatus[1] && digitalRead(buttonPins[1])==LOW && (millis()-lastDebounce)>debounceDelay) //for NO push button 
        {
          // if(dBot.postDataToServer(1,20,0))
          if(dBot.postDataToServer(1,20,0))
          {
            Serial.printf("****** button Stop S1 ******\n\n");
            writeLedStatusToEEPROM(1);
            buttonPinsStatus[1]=0;
            buttonPinsStatus[0]=1;
            digitalWrite(ledPins[0],0);
            digitalWrite(ledPins[1],1);
            lastDebounce=millis();
            Serial.printf("****** button Stop S1 finished******\n\n");
          }
          else
          {
            Serial.printf("fail to post data to server stop S1 \n");
            //dBot.deviceLog("fail to post data to server stop S1");
          }
        }
        // else if (buttonPinsStatus[2]  && digitalRead(22)==LOW && (millis()-lastDebounce1)>debounceDelay)
        else if (buttonPinsStatus[2]  && digitalRead(buttonPins[2])==LOW && (millis()-lastDebounce1)>debounceDelay)
        {
          if(dBot.postDataToServer(2,21,1))
          // if(dBot.postDataToServer(2,21,1))
          {
            Serial.printf("###### button Start S2 #####\n\n");
            writeLedStatusToEEPROM(2);
            buttonPinsStatus[2]=0;
            buttonPinsStatus[3]=1;
            digitalWrite(ledPins[2],1);
            digitalWrite(ledPins[3],0);
            lastDebounce1=millis();
            Serial.printf("###### button Start S2 finished #####\n\n");
          }
          else
          {
            Serial.printf("fail to post data to server start S2 \n");
            //dBot.deviceLog("fail to post data to server start S2");
          }
        }
        // else if (buttonPinsStatus[3] && digitalRead(21)==LOW && (millis()-lastDebounce1)>debounceDelay) //for NO push button 
        // else if (buttonPinsStatus[3] && digitalRead(buttonPins[3])==HIGH && (millis()-lastDebounce1)>debounceDelay) //for NC push button
        else if (buttonPinsStatus[3] && digitalRead(buttonPins[3])==LOW && (millis()-lastDebounce1)>debounceDelay) //for NO push button 
        {
          // if(dBot.postDataToServer(2,21,0))
          if(dBot.postDataToServer(2,21,0))
          {
            Serial.printf("###### button Stop S2 #####\n\n");
            writeLedStatusToEEPROM(3);
            buttonPinsStatus[3]=0;
            buttonPinsStatus[2]=1;
            digitalWrite(ledPins[2],0);
            digitalWrite(ledPins[3],1);
            lastDebounce1=millis();
            Serial.printf("###### button Stop S2 finished #####\n\n");
          }
          else
          {
            Serial.printf("fail to post data to server stop S2 \n");
          //dBot.deviceLog("fail to post data to server stop S2");
          }
        }
      }
      else
      {
        Serial.printf("No wifi connection or some other task is posting \n\n");
      }

      vTaskDelay(300/portTICK_PERIOD_MS);
    }

}


// void sesonalTask(void *pvParameters) 
// {
//   // Serial.print("relay sw callback relayOnPressed: ");Serial.println(dBot.relayOnPressed);
//   while(1)
//   {
//     Serial.print("Remaining stack space: ");Serial.println(uxTaskGetStackHighWaterMark(NULL));
//     if((dBot.mainRelayState==0 && dBot.subRelayState==0) && digitalRead(dBot.relayOnButtonPin) == LOW && dBot.relayOnPressed==0)//|| dBot.btPressFrmApp
//     {
//       // Serial.println("rlyOnbt pressed");
//       dBot.relayOnPressed=1;

//       dBot.subRelayState=1;
//       dBot.relyNum=2;
//       digitalWrite(dBot.relyPins[2],dBot.subRelayState); // turn on the sub relay or relay2
//       digitalWrite(dBot.relyPins[1],0);//turn off the main relay or relay1

//       if(dBot.wifiStatus)
//         dBot.notPostedToServer=dBot.postRelayDetails();
//       else
//       {
//         //save the room status,rtctime,energy to file
//         suits.suits_saveDataFile(1);
//         dBot.notPostedToServer=1;
//       }

//       dBot.saveRelayDetails(); //save the subRelayState to eeprom
//     }
//     else if((dBot.mainRelayState==1||dBot.subRelayState==1) && (digitalRead(dBot.relayOffButtonPin) == LOW) && dBot.relayOffPressed==0) 
//     {
//       // Serial.println("rlyOffbt pressed");

//       // dBot.relayOffPressed=1;
//       if(dBot.mainRelayState==1) //main relay is ON
//       {
//         dBot.mainRelayState=0;//turn off the main relay
//         dBot.relyNum=1;
//         digitalWrite(dBot.relyPins[1],dBot.mainRelayState);//turn off the main relay 
//       }
//       else if(dBot.subRelayState==1) // sub relay is ON
//       {
//         dBot.subRelayState=0;//turn off the sub relay
//         dBot.relyNum=2;
//         digitalWrite(dBot.relyPins[2],dBot.subRelayState);//turn off the main relay 
//       }

//       if(dBot.relayOnPressed==1) //  if on and off are done manually after off , reset the relayOnPressed=0 for next manual press
//       {
//         dBot.relayOnPressed=0;
//         dBot.relayOffPressed=0;
//       }
      
//       if(dBot.wifiStatus)
//         dBot.notPostedToServer=dBot.postRelayDetails(); //This function will return true if it posted to server successfully,save this NotPostedToserver to EEPROM , if no wiifi and power cut if power returns this state will be retrived form a eeprom
//       else
//       {
//         //save the room status,rtctime,energy to file
//         suits.suits_saveDataFile(0);
//         dBot.notPostedToServer=1;
//       }

//       dBot.saveRelayDetails(); //save the subRelayState to eeprom
//     }
//     vTaskDelay(400/portTICK_PERIOD_MS);
    
//   }
// }


// void sesonalTask(void *pvParameters) 
// {
//   // Serial.print("relay sw callback relayOnPressed: ");Serial.println(dBot.relayOnPressed);
//   while(1)
//   {
//     Serial.print("Remaining stack space: ");Serial.println(uxTaskGetStackHighWaterMark(NULL));
//     if((dBot.mainRelayState==0 && dBot.subRelayState==0) && digitalRead(dBot.relayOnButtonPin) == LOW && dBot.relayOnPressed==0)//|| dBot.btPressFrmApp
//     {
//       // Serial.println("rlyOnbt pressed");
//       dBot.relayOnPressed=1;

//       dBot.subRelayState=1;
//       dBot.relyNum=2;
//       digitalWrite(dBot.relyPins[2],dBot.subRelayState); // turn on the sub relay or relay2
//       digitalWrite(dBot.relyPins[1],0);//turn off the main relay or relay1

//       // Check both WiFi status AND server connectivity before posting
//       if(dBot.wifiStatus)
//       {
//         bool tempConnectivity = dBot.checkServerConnection(); // 3 seconds
//         if(tempConnectivity == 1)
//         {
//           dBot.notPostedToServer = dBot.postRelayDetails();
//         }
//         else
//         {
//           // WiFi connected but no server connectivity - save to file
//           Serial.println("^^^^^^^^^^^^^No server/internet connectivity, saving to file.^^^^^^^^^^^^^^");
//           suits.suits_saveDataFile(1);
//           dBot.notPostedToServer = 1;
//         }
//       }
//       else
//       {
//         //save the room status,rtctime,energy to file
//         Serial.println("^^^^^^^^^^^^^No WiFi connectivity, saving to file.^^^^^^^^^^^^^^");
//         suits.suits_saveDataFile(1);
//         dBot.notPostedToServer=1;
//       }

//       dBot.saveRelayDetails(); //save the subRelayState to eeprom
//     }
//     else if((dBot.mainRelayState==1||dBot.subRelayState==1) && (digitalRead(dBot.relayOffButtonPin) == LOW) && dBot.relayOffPressed==0) 
//     {
//       // Serial.println("rlyOffbt pressed");

//       // dBot.relayOffPressed=1;
//       if(dBot.mainRelayState==1) //main relay is ON
//       {
//         dBot.mainRelayState=0;//turn off the main relay
//         dBot.relyNum=1;
//         digitalWrite(dBot.relyPins[1],dBot.mainRelayState);//turn off the main relay 
//       }
//       else if(dBot.subRelayState==1) // sub relay is ON
//       {
//         dBot.subRelayState=0;//turn off the sub relay
//         dBot.relyNum=2;
//         digitalWrite(dBot.relyPins[2],dBot.subRelayState);//turn off the main relay 
//       }

//       if(dBot.relayOnPressed==1) //  if on and off are done manually after off , reset the relayOnPressed=0 for next manual press
//       {
//         dBot.relayOnPressed=0;
//         dBot.relayOffPressed=0;
//       }
      
//       // Check both WiFi status AND server connectivity before posting
//       if(dBot.wifiStatus)
//       {
//         bool tempConnectivity = dBot.checkServerConnection();
//         if(tempConnectivity == 1)
//         {
//           dBot.notPostedToServer = dBot.postRelayDetails();
//         }
//         else
//         {
//           Serial.println("^^^^^^^^^^^^^No server/internet connectivity, saving to file.^^^^^^^^^^^^^^");
//           // WiFi connected but no server connectivity - save to file
//           suits.suits_saveDataFile(0);
//           dBot.notPostedToServer = 1;
//         }
//       }
//       else
//       {
//         //save the room status,rtctime,energy to file
//         Serial.println("^^^^^^^^^^^^^No WiFi connectivity, saving to file.^^^^^^^^^^^^^^");
//         suits.suits_saveDataFile(0);
//         dBot.notPostedToServer=1;
//       }

//       dBot.saveRelayDetails(); //save the subRelayState to eeprom
//     }
//     vTaskDelay(400/portTICK_PERIOD_MS);
    
//   }
// }

// New helper function to handle relay data posting logic
void handleRelayDataPosting(bool relayState)
{
  if(dBot.wifiStatus)
  {
    bool tempConnectivity = dBot.checkServerConnection();
    if(tempConnectivity == 1)
    {
      // Check if there's offline data that needs to be sent first
      if(dBot.notPostedToServer && SPIFFS.exists(suits.seasonFile))
      {
        Serial.println("Offline data detected, adding current data to file and sending all together immediately");
        suits.suits_saveDataFile(relayState);
        // Send all offline data immediately including the current button press
        suits.suits_ReadDataFile();
      }
      else
      {
        // No offline data, send immediately
        Serial.println("No offline data, sending immediately");
        dBot.notPostedToServer = dBot.postRelayDetails();
        // ---- START OF NEW CODE ----
        // If the post failed, save the current event to the file
        if(dBot.notPostedToServer) 
        {
            Serial.println("!!! Send failed! Saving event to offline file. !!!");
            suits.suits_saveDataFile(relayState);
        }
        // ---- END OF NEW CODE ----
      }
    }
    else
    {
      Serial.println("^^^^^^^^^^^^^No server/internet connectivity, saving to file.^^^^^^^^^^^^^^");
      suits.suits_saveDataFile(relayState);
      dBot.notPostedToServer = 1;
    }
  }
  else
  {
    Serial.println("^^^^^^^^^^^^^No WiFi connectivity, saving to file.^^^^^^^^^^^^^^");
    suits.suits_saveDataFile(relayState);
    dBot.notPostedToServer = 1;
  }
}


// // Modified sesonalTask function in main.cpp
// void sesonalTask(void *pvParameters) 
// {
//   while(1)
//   {
//     //Serial.print("Remaining stack space: ");Serial.println(uxTaskGetStackHighWaterMark(NULL));
    
//     if((dBot.mainRelayState==0 && dBot.subRelayState==0) && digitalRead(dBot.relayOnButtonPin) == LOW && dBot.relayOnPressed==0)
//     {
//       Serial.println("---------------------------------------- ON button pressed ---------------------------------------- ");
//       dBot.relayOnPressed=1;
//       dBot.subRelayState=1;
//       dBot.relyNum=2;
//       vTaskDelay(100 / portTICK_PERIOD_MS); // Pre-relay debounce delay
//       digitalWrite(dBot.relyPins[2],dBot.subRelayState);
//       digitalWrite(dBot.relyPins[1],0);
//       vTaskDelay(300 / portTICK_PERIOD_MS); // Post-relay delay
//       // Check WiFi and handle data posting
//       handleRelayDataPosting(1); // 1 for relay ON
//       dBot.saveRelayDetails();
//     }
//     else if((dBot.mainRelayState==1||dBot.subRelayState==1) && (digitalRead(dBot.relayOffButtonPin) == LOW) && dBot.relayOffPressed==0) 
//     {
//       Serial.println("---------------------------------------- OFF button pressed ---------------------------------------- ");
//       vTaskDelay(100 / portTICK_PERIOD_MS); // Pre-relay debounce delay
//       if(dBot.mainRelayState==1)
//       {
//         dBot.mainRelayState=0;
//         dBot.relyNum=1;
//         digitalWrite(dBot.relyPins[1],dBot.mainRelayState);
//       }
//       else if(dBot.subRelayState==1)
//       {
//         dBot.subRelayState=0;
//         dBot.relyNum=2;
//         digitalWrite(dBot.relyPins[2],dBot.subRelayState);
//       }

//       if(dBot.relayOnPressed==1)
//       {
//         dBot.relayOnPressed=0;
//         dBot.relayOffPressed=0;
//       }
//       vTaskDelay(300 / portTICK_PERIOD_MS); // Post-relay delay
//       // Check WiFi and handle data posting
//       handleRelayDataPosting(0); // 0 for relay OFF
//       dBot.saveRelayDetails();
//     }
//     vTaskDelay(400/portTICK_PERIOD_MS);
//   }
// }

void sesonalTask(void *pvParameters) 
{
  while(1)
  {
    if((dBot.mainRelayState==0 && dBot.subRelayState==0) && 
       digitalRead(dBot.relayOnButtonPin) == LOW && 
       dBot.relayOnPressed==0)
    {
      Serial.println("---------------------------------------- ON button pressed ---------------------------------------- ");
      dBot.relayOnPressed = 1;
      dBot.subRelayState = 1;
      dBot.relyNum = 2;
      vTaskDelay(100 / portTICK_PERIOD_MS); // Pre-relay debounce delay

      digitalWrite(dBot.relyPins[2], dBot.subRelayState);
      Serial.print("Relay 2 (pin "); Serial.print(dBot.relyPins[2]);
      Serial.println(") turned ON");

      digitalWrite(dBot.relyPins[1], 0);
      Serial.print("Relay 1 (pin "); Serial.print(dBot.relyPins[1]);
      Serial.println(") turned OFF");

      vTaskDelay(300 / portTICK_PERIOD_MS); // Post-relay delay
      handleRelayDataPosting(1); // Relay ON
      dBot.saveRelayDetails();
    }
    else if((dBot.mainRelayState==1 || dBot.subRelayState==1) && 
            (digitalRead(dBot.relayOffButtonPin) == LOW) && 
            dBot.relayOffPressed==0) 
    {
      Serial.println("---------------------------------------- OFF button pressed ---------------------------------------- ");
      vTaskDelay(100 / portTICK_PERIOD_MS); // Pre-relay debounce delay

      if(dBot.mainRelayState == 1)
      {
        dBot.mainRelayState = 0;
        dBot.relyNum = 1;
        digitalWrite(dBot.relyPins[1], dBot.mainRelayState);
        Serial.print("Relay 1 (pin "); Serial.print(dBot.relyPins[1]);
        Serial.println(") turned OFF");
      }
      else if(dBot.subRelayState == 1)
      {
        dBot.subRelayState = 0;
        dBot.relyNum = 2;
        digitalWrite(dBot.relyPins[2], dBot.subRelayState);
        Serial.print("Relay 2 (pin "); Serial.print(dBot.relyPins[2]);
        Serial.println(") turned OFF");
      }

      if(dBot.relayOnPressed == 1)
      {
        dBot.relayOnPressed = 0;
        dBot.relayOffPressed = 0;
      }
      vTaskDelay(300 / portTICK_PERIOD_MS); // Post-relay delay
      handleRelayDataPosting(0); // Relay OFF
      dBot.saveRelayDetails();
    }
    vTaskDelay(400 / portTICK_PERIOD_MS);
  }
}




/*********************************Running a Task energydataRead and sdCardRaed as a seperate Threads ************************************/
// Task to handle SD card operations
void sdCardTask(void *pvParameters)
{
  while (1)
  {
    // Wait for notification
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    UBaseType_t stackHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
    Serial.print("Remaining stack space in sdCardTask: ");Serial.println(stackHighWaterMark);
    // Perform SD card operation
    Serial.println("SD card task running...");
    card.readFromSd(fileMutex);
    Serial.println("SD card task completed.");
    sdCardTaskHandle=NULL;
    Serial.println("sdCardTask task handle is NULL.");
    vTaskDelete(NULL);
  }
}

// Task to handle another operation
void readEnergyData(void *pvParameters)
{
  while (1)
  {
    // Wait for notification
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    UBaseType_t stackHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
    Serial.print("Remaining stack space in readEnergyDataTask: ");Serial.println(stackHighWaterMark);
    // Perform another operation
    Serial.println("Energy operation task running...");
    energy.readModbusJson(fileMutex,dBot.numSlave);
    Serial.println("Energy operation task completed.");
    dataTaskHandle=NULL;
    vTaskDelete(NULL);
  }
}

// Timer callback for SD card operation
void timerCallback2(TimerHandle_t xTimer)
{
  if(SD.cardType() != CARD_NONE)
  {
    if (dBot.wifiStatus && card.tmrFlag==0)
    {
      if(sdCardTaskHandle==NULL)
      {
        Serial.printf("timer2 is called \n");
        BaseType_t result2= xTaskCreatePinnedToCore(sdCardTask, "SDCardTask",1024*6, NULL, 1, &sdCardTaskHandle, 1);
        if(result2==pdPASS)
        {
          if((card.file1Insd||card.file2Insd) && card.tmrFlag==0)
          {
            Serial.println("Notifying SD card task.");
            xTaskNotifyGive(sdCardTaskHandle);
          }
          else
          {
            Serial.printf("data read and send not completed tmrFlag=0 \n");
          }
        }
        else
        {
          Serial.printf("sdcard task creation failed \n");
        }
      }
      else
      {
        Serial.printf("sdcard task is still running, skipping task creation\n");
      }
    }
    else
      Serial.printf("There is no internet connectivity \n");
  }
  else
    Serial.printf("!!No SD card present in SD card slot!!");
}

// Timer callback for read a energy data operation
void timerCallback1(TimerHandle_t xTimer)
{
  // Create the task for energy operation
  if(dataTaskHandle==NULL)
  {
    Serial.printf("timer1 is called \n");
    BaseType_t result1=xTaskCreatePinnedToCore(readEnergyData, "OtherFuncTask",1024*4, NULL, 1, &dataTaskHandle, 0);
    if(result1==pdPASS)
    {
      Serial.printf("readEnergyData task creation successful \n");
      if(energy.readDataFlag==0 && dBot.meterAddInSpiff)
      {
        Serial.println("Notifying energy operation task.");
        xTaskNotifyGive(dataTaskHandle);
      }
    }
    else
      Serial.printf("data read Task creation Failed\n");
  }
  else
  {
    Serial.printf("data read task is still running, skipping task creation\n");
  }

}



void setup()
{
  Serial.begin(115200);
  delay(200);
  
  Serial.println("This is new firmware for Devsbot Energy Local");
  suits.spiffinit();
    // Load NTP sync flag from SPIFFS
    bool loadedNTPFlag = dBot.loadNTPSyncFlag();
    Serial.printf("Loaded NTP sync flag from SPIFFS: %s\n", loadedNTPFlag ? "true" : "false");
    
    // SET THE FLAG IN THE LIBRARY OBJECT
    dBot.setNTPSyncFlag(loadedNTPFlag);  // Add this line
    if(!dBot.devicePreProvisionData())
  {
    if(dBot.pzemRelayFlag)
    {
      dBot.rtcSeasonalInit();
      dBot.rtcSesonalTime();
    }
  }

  dBot.begin();
  energy.serialInit();
  if(dBot.meterAddInSpiff)
    energy.readModbusJson(NULL,dBot.numSlave);


  if(dBot.pzemRelayFlag && SPIFFS.exists("/Devsbot_Document.json"))
  {
    if(xTaskCreatePinnedToCore(sesonalTask,"sesoanlTask",1024*8,NULL,1,&sesonalHandle,0) == pdPASS)
    Serial.println("sesonal task is created successfully");
  }

// for(uint8_t i=0;i<5;i++)
//   suits.suits_saveDataFile("2025-07-09 16:22:16",1);

//   if(SPIFFS.exists(suits.seasonFile))
//     suits.suits_ReadDataFile();
//   else
//     Serial.printf("season file not exsist\n");



  if(dBot.maduraSteelOn)
  {
    for(uint8_t i=0;i<sizeof(ledPins)/sizeof(ledPins[0]);i++)
    {
      pinMode(ledPins[i],OUTPUT);
      pinMode(buttonPins[i],INPUT);
      digitalWrite(ledPins[i],0);
    }

    readLedStatusEEPROM();

    if(firstGoVal==1)
    {
      Serial.println("disable a interrupt"); 
      digitalWrite(ledPins[1],1);
      digitalWrite(ledPins[3],1);
      buttonPinsStatus[1]=0;
      buttonPinsStatus[3]=0;
    }

    xTaskCreatePinnedToCore(
      buttonReadTask,    // Task function
      "button press",  // Name of the task
      1024*5,           // Stack size (in bytes)
      NULL,         // Task input parameter
      1,               // Task priority
      &TaskHandle_PostData_Start_S1,  // Task handle
      0                // Core where the task should run
    );
  }
  
  /** below is section of code for storing a data to a sd card */
  if(dBot.storeDataToSd) //This condition will decide whether to store a data to sdcard
  {
    while(dBot.notConnetedtoNetwork); //wait until a network credentials are configured correctly
    Serial.printf("Data need to Stored in SD\n");
    card.sdInit();
    
    // energy.rtcInit();
    if(SD.exists(card.sdFile1) || SD.exists(card.sdFile2)) //if this cond is false then device boots for first time 
    {
      card.file1Insd=1;
      card.readFilePosition();
    }


    if(SD.exists(card.sdFile1) && SD.exists(card.sdFile2) )
    {
      card.file1Insd=1;
      card.file2Insd=1;
      if(card.fileRead == card.sdFile1)
        card.fileSave=card.sdFile2;
      else if(card.fileRead == card.sdFile2)
        card.fileSave=card.sdFile1;
    }
    else
    {
      if(card.fileRead == card.sdFile1)
        card.fileSave=card.sdFile1;
      else if(card.fileRead == card.sdFile2)
        card.fileSave=card.sdFile2;
    }

      Serial.print("save to file : ");Serial.println(card.fileSave);
      Serial.print("Read from a file : ");Serial.println(card.fileRead);

    myTimer1 = xTimerCreate("MyTimer1", pdMS_TO_TICKS(1000*60), pdTRUE, NULL, timerCallback1);
    if (myTimer1 == NULL) 
      Serial.println("Failed to create timer!");

    //  Start the timer
    if (xTimerStart(myTimer1, 0) != pdPASS) 
      Serial.println("Failed to start timer1!");

    myTimer2 = xTimerCreate("MyTimer2", pdMS_TO_TICKS(1000*90), pdTRUE, NULL, timerCallback2);

    if (myTimer2 == NULL) 
      Serial.println("Failed to create timer2!");
    
    // Start the timer
    if (xTimerStart(myTimer2, 0) != pdPASS) 
      Serial.println("Failed to start timer2!");

    fileMutex = xSemaphoreCreateMutex();
    if (fileMutex == NULL) 
      Serial.println("Failed to create mutex");

    Serial.print("free heap in setup : ");Serial.println(ESP.getFreeHeap());
    
    Serial.println("Timer started!");
    
  }
  else
    Serial.printf("No need to Stored in SD\n");
}



void loop()
{
  if(dBot.storeDataToSd)
  {
    vTaskDelay(pdMS_TO_TICKS(200));
    xSemaphoreTake(fileMutex, portMAX_DELAY);
    dBot.Loop();
    //  if(dataTaskHandle==NULL)
    //   Serial.println("In loop readEnergyData task handle is NULL.");
    // else
    //   Serial.println("In loop readEnergyData task handle is **Not  NULL.");

    Serial.print("free heap in LOOP : ");Serial.println(ESP.getFreeHeap());
    xSemaphoreGive(fileMutex);
  }
  else
  {
    if(!dBot.notConnetedtoNetwork)
    {
    // // Check AP timeout periodically
    // static unsigned long lastAPCheck = 0;
    // if (millis() - lastAPCheck >= 1000) { // Check every second
    //     checkAPTimeout();
    //     lastAPCheck = millis();
    // }
      dBot.Loop();
      // if(millis()-pastMillis>=3000)
      // {
      //   Serial.print("free heap in LOOP : ");Serial.println(ESP.getFreeHeap());
      //   pastMillis=millis();
      // }
      currentmillis=millis();
      if(previousmillisFlag==0)
      {
        previousmillisFlag=1;
        previousmillis=millis();
      }
      // Serial.print("currentmillis-previousmillis : ");Serial.println((currentmillis-previousmillis)/1000);
      if(currentmillis-previousmillis>=(1000*dBot.completeJsonReading))
      // if(currentmillis-previousmillis>=(1000*10))
      {
        uint64_t premillis=millis();
        // if(dBot.wifiStatus && dBot.notPostedToServer)
        //   dBot.notPostedToServer=dBot.postRelayDetails();
        if(dBot.meterAddInSpiff)
        {
          vTaskSuspend(sesonalHandle);delay(50);
          energy.readModbusJson(NULL,dBot.numSlave);
          vTaskResume(sesonalHandle);
        }
        previousmillis=currentmillis+(millis()-premillis);
        Serial.print("free heap in LOOP : ");Serial.println(ESP.getFreeHeap());

        //uint64_t postmillis=millis();
        //Serial.print("time for data acquire from multiple slaves : ");Serial.println((postmillis-premillis)/1000);
        //Serial.print("difference of millis-currentmillis : ");Serial.println(previousmillis/1000);
      }
    }
  }
}



