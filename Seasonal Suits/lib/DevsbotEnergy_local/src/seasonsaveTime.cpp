// #include"seasonsaveTime.h"
// #include"DevsbotEnergyLocal.h"
// JsonDocument seasonData;
// season suits;
// extern readMeterData energy;

// void season::spiffinit()
// {
//     while(!SPIFFS.begin(true)){}
//     Serial.print("SPIFFS was Successfully initialized\n");
// }


// // bool season::suits_saveDataFile(char* dtTime, bool roomst)
// bool season::suits_saveDataFile(bool roomst)
// {
//     // if(dBot.meterAddInSpiff && seasonEnergy==0)
//     //     energy.readModbusJson(NULL,dBot.numSlave);
    
//     // dBot.rtcSesonalTime();
//     String dtTime= dBot.rtcSesonalTime();
//     // Serial.print("dtTime: ");Serial.println(dtTime);
//     // StaticJsonDocument<256> doc;
//     JsonDocument doc;
//     doc["rtctime"] = dtTime;
//     doc["rtctime"] = dBot.rtcSesonalTime();
//     doc["relaystatus"] = (uint8_t)roomst;
//     doc["relaycontrol"]=dBot.relyNum;
//     doc["energy"] = seasonEnergy;
//     Serial.print("packed to json  ");
//     File file = SPIFFS.open(seasonFile, FILE_APPEND);
//     Serial.print("fileopen  ");
//     if (!file) 
//     {
//         Serial.println("suits_saveDataFile Failed to open file for writing");
//         file.close();
//         delay(20);
//         suits.deleteFrmFile();
//         return 0;
//     }

//     if (serializeJson(doc, file) == 0) 
//     {
//         Serial.println("suits_saveDataFile Failed to write JSON to file");
//         file.close();
//         return 0;
//     }
    
//     file.println();  // Ensure newline after each JSON
//     Serial.println("  file written");
//     file.close();
//     Serial.println("suits_saveDataFile Appended JSON to file");
//     return 1;
// }

// void season::suits_ReadDataFile()
// {
//     uint32_t lineCount = 0;
//     bool dataNotSent=0;
//     suits_findlenOfOneJson();
//     Serial.print("lenOfOneJson : ");Serial.println(lenOfOneJson);
//     char buffer[lenOfOneJson+100];  
//     memset(buffer, 0, sizeof(buffer));
//     noOfLinesToSend=((uint32_t)SUITS_BUFFER/lenOfOneJson );
//     Serial.println("<<<<<<<<<<<<<<<<<>>>>>>>>>>>>>>>>>>");
//     Serial.print("noOfLinesToSend to server :");Serial.println(noOfLinesToSend);
//     // readFilePosition();

//     File file = SPIFFS.open(seasonFile, FILE_READ);
//     if (!file)
//     {
//         Serial.println("Failed to open file for reading");
//         return;
//     }

//     // Seek to the last position
//     // Serial.print("file last position : " );Serial.println (lastPosition);
//     // file.seek(lastPosition);


//     while (file.available())
//     {
//         int bytesRead = file.readBytesUntil('\n', buffer, lenOfOneJson);//sizeof(buffer));
//         Serial.printf("season no of bytes : %d\n",bytesRead);
//         Serial.print("last position : ");Serial.println(lastPosition);
//         buffer[bytesRead] = '\0'; // Null-terminate the buffer

//         if (lineCount < noOfLinesToSend)
//         {
//             Serial.print("season lineCount : ");Serial.println(lineCount);
//             suits_appendDataTojson(buffer); //if not append and sent to server successfully
//             memset(buffer, 0, sizeof(buffer)); // Clear send buffer
//             if((lineCount == noOfLinesToSend-1) || (!file.available())) //cond to check if all data are packed as a json as per a buffer size of 4096
//             {
//                 lastPosition = file.position();
//                 file.close();
//                 if(dBot.wifiStatus && dBot.checkServerConnection() && suits_sendToServer()) //if data send to sever successfully change the file pointer
//                 {
//                     Serial.printf("making a linecount 0 and continue\n");
//                     lineCount=0;
//                     // if(lastPosition!=4294967295)
//                         // saveFilePosition(lastPosition,fileRead);

//                     file = SPIFFS.open(seasonFile, FILE_READ);
//                     if (!file)
//                     {
//                         Serial.println("Failed to open file for reading");
//                         // tmrFlag=0;
//                         return;
//                     }
//                     file.seek(lastPosition);
//                     Serial.print("continue lastPosition: ");Serial.println(lastPosition);
//                 }
//                 else
//                 {
//                     Serial.printf("can't able to post data \n");
//                     dataNotSent=1;
//                     break;
//                 }
//             }
//         }
//         lineCount++;
//     }

//     if(dataNotSent==0)
//     {
//         if(deleteFrmFile()) // if the file is deleted successfully means all data stored in a file is sent to server now the file can be deleted
//         {
//             dBot.notPostedToServer=0; // make the not to posted to server flag need to be make it zero
//             lastPosition=0;
//         }
//     }
//     else
//         seasonData.clear();

//     file.close();
// }



// bool season :: deleteFrmFile()
// {
//     if (SPIFFS.remove(seasonFile))
//     {
//         delay(100);
//         Serial.println("file  " + String(seasonFile) + " deleted successfully");
//         return 1;
//     }
//     else
//     {
//         delay(100);
//         Serial.println("Delete failed");
//         return 0;
//     }
// }

// bool season :: suits_sendToServer()
// {
//     bool tempBool=0;
//     serializeJson(seasonData, seasonDtTm);
//     Serial.print("seasonDtTm : ");Serial.println(seasonDtTm);
//     // tempBool = dBot.sentEnergyMeterData(seasonDtTm); //replace with a api post the rtc date and time 
//     tempBool = dBot.relayOfflineData(seasonDtTm); //replace with a api post the rtc date and time 
//     // if(dBot.relayOfflineData(seasonDtTm))
//     // tempBool=1;
//     // if(tempBool==0)
//     seasonData.clear();
//     return tempBool;
// }

// uint8_t season :: suits_appendDataTojson(char * tempBuff)
// {
//     Serial.print("tempBuff : ");Serial.println(tempBuff);
//     Serial.printf("appending a data to form a json \n");
//     DynamicJsonDocument inputDoc(lenOfOneJson);
//     DeserializationError error = deserializeJson(inputDoc, tempBuff);
//     if (error)
//     {
//         Serial.print("Input JSON deserialization failed: ");
//         Serial.println(error.c_str());
//         return 3;
//     }
//     seasonData.add(inputDoc.as<JsonObject>());
//     return 0;
// }


// void season::suits_findlenOfOneJson()
// {
//     String line; 
//     File file = SPIFFS.open(seasonFile, FILE_READ);
//     if (!file)
//     {
//         Serial.println("suits_findlenOfOneJson Failed to open file for reading");
//         return;
//     }
//     Serial.println("<<<<<<<<<<<<<<<<>>>>>>>>>>>>>>>>>>>>");
//     Serial.println("Reading JSON lines from file:");
//     while (file.available())
//     {
//         line = file.readStringUntil('\n');
//         // Serial.println(line);
//         break;
//     }
//     Serial.print("len of one string: ");Serial.println(line.length());
//     lenOfOneJson=line.length()+1;
//     file.close();
// }










#include"seasonsaveTime.h"
#include"DevsbotEnergyLocal.h"
JsonDocument seasonData;
season suits;
extern readMeterData energy;

void season::spiffinit()
{
    while(!SPIFFS.begin(true)){}
    Serial.println("========================================");
    Serial.println("         SPIFFS INITIALIZED");
    Serial.println("========================================");
}

bool season::suits_saveDataFile(bool roomst)
{
    Serial.println("\n========================================");
    Serial.println("      SAVING DATA TO FILE");
    Serial.println("========================================");
    
    String dtTime = dBot.rtcSesonalTime();
    Serial.println("Time: " + dtTime);
    Serial.println("Relay Status: " + String(roomst ? "ON" : "OFF"));
    Serial.println("Relay Control: " + String(dBot.relyNum));
    Serial.println("Energy: " + String(seasonEnergy));
    
    JsonDocument doc;
    doc["rtctime"] = dtTime;
    doc["relaystatus"] = (uint8_t)roomst;
    doc["relaycontrol"] = dBot.relyNum;
    doc["energy"] = seasonEnergy;
    
    File file = SPIFFS.open(seasonFile, FILE_APPEND);
    if (!file) 
    {
        Serial.println(" ERROR: Cannot open file for writing");
        file.close();
        delay(20);
        suits.deleteFrmFile();
        Serial.println("========================================\n");
        return 0;
    }

    if (serializeJson(doc, file) == 0) 
    {
        Serial.println(" ERROR: Failed to write JSON");
        file.close();
        Serial.println("========================================\n");
        return 0;
    }
    
    file.println();
    file.close();
    
    Serial.println(" Data saved successfully to file");
    Serial.println("========================================\n");
    return 1;
}

void season::suits_ReadDataFile()
{
    Serial.println("\n########################################");
    Serial.println("      READING & SENDING FILE DATA");
    Serial.println("########################################");
    
    uint32_t lineCount = 0;
    bool dataNotSent = 0;
    
    // Analyze file structure
    suits_findlenOfOneJson();
    
    char buffer[lenOfOneJson+100];  
    memset(buffer, 0, sizeof(buffer));
    
    noOfLinesToSend = ((uint32_t)SUITS_BUFFER/lenOfOneJson);
    Serial.println("File Analysis:");
    Serial.println("  • JSON Length: " + String(lenOfOneJson) + " chars");
    Serial.println("  • Buffer Size: " + String(SUITS_BUFFER) + " bytes");
    Serial.println("  • Lines per batch: " + String(noOfLinesToSend));
    Serial.println("----------------------------------------");

    File file = SPIFFS.open(seasonFile, FILE_READ);
    if (!file)
    {
        Serial.println(" ERROR: Cannot open file for reading");
        Serial.println("########################################\n");
        return;
    }

    Serial.println(" Processing file data...");
    while (file.available())
    {
        int bytesRead = file.readBytesUntil('\n', buffer, lenOfOneJson);
        buffer[bytesRead] = '\0';

        if (lineCount < noOfLinesToSend)
        {
            Serial.println("  Line " + String(lineCount + 1) + ": " + String(bytesRead) + " bytes");
            suits_appendDataTojson(buffer);
            memset(buffer, 0, sizeof(buffer));
            
            // Check if batch is ready to send
            if((lineCount == noOfLinesToSend-1) || (!file.available()))
            {
                Serial.println("----------------------------------------");
                Serial.println(" Sending batch to server...");
                
                lastPosition = file.position();
                file.close();
                
                if(dBot.wifiStatus && dBot.checkServerConnection() && suits_sendToServer())
                {
                    Serial.println(" Batch sent successfully!");
                    lineCount = 0;

                    // Continue with remaining data
                    file = SPIFFS.open(seasonFile, FILE_READ);
                    if (!file)
                    {
                        Serial.println(" ERROR: Cannot reopen file");
                        Serial.println("########################################\n");
                        return;
                    }
                    file.seek(lastPosition);
                    Serial.println(" Continuing from position: " + String(lastPosition));
                }
                else
                {
                    Serial.println(" Failed to send batch");
                    dataNotSent = 1;
                    break;
                }
            }
        }
        lineCount++;
    }

    file.close();
    
    // Final status
    Serial.println("----------------------------------------");
    if(dataNotSent == 0)
    {
        Serial.println(" ALL DATA SENT SUCCESSFULLY!");
        if(deleteFrmFile())
        {
            dBot.notPostedToServer = 0;
            lastPosition = 0;
            Serial.println(" File deleted and flags reset");
        }
    }
    else
    {
        Serial.println(" Some data could not be sent");
        seasonData.clear();
    }
    
    Serial.println("########################################\n");
}

bool season::deleteFrmFile()
{
    Serial.println(" Deleting file: " + String(seasonFile));
    
    if (SPIFFS.remove(seasonFile))
    {
        delay(100);
        Serial.println(" File deleted successfully");
        return 1;
    }
    else
    {
        delay(100);
        Serial.println(" File deletion failed");
        return 0;
    }
}

bool season::suits_sendToServer()
{
    Serial.println("\n TRANSMITTING TO SERVER");
    Serial.println("----------------------------------------");
    
    serializeJson(seasonData, seasonDtTm);
    
    Serial.println("Payload Info:");
    Serial.println("  • Records: " + String(seasonData.size()));
    Serial.println("  • Size: " + String(seasonDtTm.length()) + " bytes");
    
    bool tempBool = dBot.relayOfflineData(seasonDtTm);
    
    if(tempBool)
    {
        Serial.println(" Server accepted data");
    }
    else
    {
        Serial.println(" Server rejected data");
    }
    
    seasonData.clear();
    Serial.println(" Buffer cleared");
    Serial.println("----------------------------------------");
    
    return tempBool;
}

uint8_t season::suits_appendDataTojson(char* tempBuff)
{
    DynamicJsonDocument inputDoc(lenOfOneJson);
    DeserializationError error = deserializeJson(inputDoc, tempBuff);
    
    if (error)
    {
        Serial.println(" JSON Parse Error: " + String(error.c_str()));
        Serial.println("   Bad data: " + String(tempBuff));
        return 3;
    }
    
    seasonData.add(inputDoc.as<JsonObject>());
    return 0;
}

void season::suits_findlenOfOneJson()
{
    File file = SPIFFS.open(seasonFile, FILE_READ);
    
    if (!file)
    {
        Serial.println(" ERROR: Cannot analyze file structure");
        return;
    }
    
    String line;
    while (file.available())
    {
        line = file.readStringUntil('\n');
        break;
    }
    
    lenOfOneJson = line.length() + 1;
    file.close();
}