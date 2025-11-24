// #include<readmodbusdata.h>
// #include<sdcard.h>

// ModbusMaster node;
// byte keyValThree=0;
// const char* values[]={"R","Y","B"};
// extern meterParams mtrparam[12];
// extern sdcard card;
// // TaskHandle_t sesonalHandle = NULL;

// // RTC_DS3231 rtc;
// // DateTime now;
// // TwoWire myWire = TwoWire(0);



// typedef struct 
// {
//   uint16_t pzem_voltage[3];
//   uint32_t pzem_current[3];
//   uint32_t pzem_power[3];
//   uint32_t pzem_pf[3];
//   uint32_t pzem_energy[3];
// }pzem_t;



// void readMeterData::serialInit()
// {
//   Serial.printf("serialinit begin\n");
//   Serial.print("baudRate : ");Serial.println(baudRate); 
//   Serial.print("parity and stop bit : ");Serial.println(parityStopbit);

//   if(!dBot.storeDataToSd)
//   {
//     if(dBot.pzemRelayFlag==0)
//     {
//       pinMode(MAX485_RE_NEG, OUTPUT);
//       pinMode(MAX485_DE, OUTPUT);
//     // pinMode(22, OUTPUT);

//     //Init in receive mode
//       digitalWrite(MAX485_RE_NEG, LOW);
//       digitalWrite(MAX485_DE, LOW);
//     // digitalWrite(22,LOW);
//       node.preTransmission(preTransmission);
//       node.postTransmission(postTransmission);
//       Serial2.begin(baudRate,parityStopbit); // Niraltek OEM gateway
//     }
//     else
//       Serial2.begin(baudRate,parityStopbit,26,25);// season suits thirdparty  
//   }
//   else
//     Serial2.begin(baudRate,parityStopbit,32,33);

//   // Serial2.begin(baudRate,parityStopbit); //serial 2: RX2 and TX2 in Arduino Mega, SERIAL_8E1 8bit data,evenparity,1stopbit
//   //  Serial2.begin(9600,SERIAL_8E1); //serial 2: RX2 and TX2 in Arduino Mega, SERIAL_8E1 8bit data,evenparity,1stopbit
//   // Serial2.begin(9600,  SERIAL_8N1, 32, 33);
//   delay(200);
//   while(!Serial2){}
//   // node.begin(1,Serial2);
//   Serial.printf("Serial init completed \n");
// }

// void postTransmission()   //Set up call back function9
// {
//   digitalWrite(MAX485_RE_NEG, LOW);
//   digitalWrite(MAX485_DE, LOW);
//   // digitalWrite(22, LOW);
// }

// void preTransmission()  //Set up call back function
// {
//   digitalWrite(MAX485_RE_NEG, HIGH);
//   digitalWrite(MAX485_DE, HIGH);
//   // digitalWrite(22, HIGH);
// }


// // Add this function after the existing helper functions
// void printRawDataTable(uint16_t lowAddr, uint16_t diffAddr, ModbusMaster& node)
// {
//   Serial.println("\n================= RAW DATA TABLE =================");
//   Serial.println("| Address | Raw Value | Hex Value |");
//   Serial.println("|---------|-----------|-----------|");
  
//   for(uint16_t i = 0; i < diffAddr; i++)
//   {
//     uint16_t currentAddr = lowAddr + i;
//     uint16_t rawValue = node.getResponseBuffer(i);
    
//     Serial.printf("| %7d | %9d | 0x%04X    |\n", currentAddr, rawValue, rawValue);
//   }
//   Serial.println("==================================================\n");
// }

// void readMeterData:: conversion(void* ptr,uint8_t dataType,uint8_t program)
// {
//   float pfVal=0.0;
//   if(program == 1)
//   {
//     Serial.println("multiply by 1000 program 1 ");

//     if(dataType==1)
//       *(uint16_t*)ptr*=1000;
//     else if (dataType == 2) 
//       *(float*)ptr *= 1000;
//     else if (dataType == 3)
//       *(uint32_t*)ptr *= 1000;
//     else if (dataType == 4)
//       *(uint64_t*)ptr *= 1000;
//   }
//   else if(program == 2)
//   {
//     if (dataType == 2)
//       powerfactorcalculation(ptr);
//   }
//   else if (program == 3)
//   {
//     Serial.println("div by 10 program 3 ");
//     if(dataType==1)
//       *(uint16_t*)ptr/=10;
//     else if (dataType == 2) 
//       *(float*)ptr/= 10;
//     else if (dataType == 3)
//       *(uint32_t*)ptr/= 10;
//     else if (dataType == 4)
//       *(uint64_t*)ptr/= 10;
//   }
//   /** div by 100 for PZEM power factor conversion */
//   else if (program == 4)
//   {
//     Serial.println("div by 100 program 4 ");
//     if(dataType==1)
//       *(uint16_t*)ptr/=100;
//     else if (dataType == 2) 
//       *(float*)ptr/= 100;
//     else if (dataType == 3)
//       *(uint32_t*)ptr/= 100;
//     else if (dataType == 4)
//       *(uint64_t*)ptr/= 100;
//   }
//   /** div by 1000 for PZEM current conversion */
//   else if (program == 5)
//   {
//     Serial.println("div by 1000 program 5 ");
//     if(dataType==1)
//       *(uint16_t*)ptr/=1000;
//     else if (dataType == 2) 
//       *(float*)ptr/= 1000;
//     else if (dataType == 3)
//       *(uint32_t*)ptr/= 1000;
//     else if (dataType == 4)
//       *(uint64_t*)ptr/= 1000;
//   }
// }


// void readMeterData::powerfactorcalculation(void *vdrptr) //power factor calculation for each phase as per IEEE
// {
//   Serial.println("pf cal function for schenider meter");

//   // float tempfloat=*(float*)vdrptr;
//   // float tempfloat=*(float*)vdrptr;
//   float tempfloat=0.0;
//   Serial.print("tempfloat :"); Serial.println(tempfloat);


//   if (*(float*)vdrptr > 1)
//   {
//     tempfloat = 2 - *(float*)vdrptr;
//   }
//   else if (*(float*)vdrptr < -1)
//   {
//     tempfloat = -2 - *(float*)vdrptr;
//     //PF is leading
//   }

//   Serial.print("temp float val: ");Serial.println(tempfloat);

//   *(float*)vdrptr = tempfloat;
// }


// uint16_t returnIndex(uint16_t addr,uint8_t slaveId)
// {
//   // Serial.print("addr: ");Serial.println(addr);
//   for(uint8_t i=0;i<mtrparam[slaveId].size;i++) 
//   {
//     if(mtrparam[slaveId].regAddr[i] == addr)
//       return i;
//   }
//   return 0; // this return -1 is wrong change if it is 
// }


// void sortArrayAccending(uint8_t slaveId,uint16_t tempArray[])
// {
//   uint8_t i,j;
//   uint16_t tempVal=0;

//   //for debuging
//   // Serial.printf("before sorting a array: ");
//   // for(i=0;i<mtrparam[slaveId].size;i++)
//   // {
//   //   Serial.print(mtrparam[slaveId].regAddr[i]);Serial.print(" ");
//   // }

//   for(i=0;i<mtrparam[slaveId].size;i++)
//     tempArray[i]= mtrparam[slaveId].regAddr[i];

//   for(i=0;i<mtrparam[slaveId].size;i++)
//   {
//     for(j=i+1;j<mtrparam[slaveId].size;j++)
//     {
//       if(tempArray[i] > tempArray[j])
//       {
//         tempVal=tempArray[j];
//         tempArray[j]=tempArray[i];
//         tempArray[i]=tempVal;
//       }
//     }
//   }

//   Serial.printf("sorted array: ");
//   for(i=0;i<mtrparam[slaveId].size;i++)
//   {
//     Serial.print(tempArray[i]);Serial.print(" ");
//   }

//   for(i=0;i<mtrparam[slaveId].size;i++)
//     tempArray[i]=returnIndex(tempArray[i],slaveId);

// }



// void reverseArray(uint8_t jarray[], uint8_t size)
// {
//   uint8_t temp;
//   Serial.print("reverse array size: ");Serial.println(size);
//   Serial.printf("array before sort: ");
//   for(uint8_t i=0;i<size;i++)
//   {
//     Serial.print(jarray[i]);Serial.print(" ");
//   }

//   for(uint8_t i=0;i<size/2;i++)
//   {
//     temp = jarray[i];
//     jarray[i] = jarray[size - 1 - i];//1
//     jarray[size - 1 -i] = temp;//
//   }

//   Serial.print("reverse array: ");
//   for(uint8_t i=0;i<size;i++)
//     Serial.print(jarray[i]);
  
// }


// /** pzem module with different api from the server(sesonal suits)  */
// void readMeterData ::readModbusJson(SemaphoreHandle_t fileMutex,uint8_t slaveNum=1)
// {
//   Serial.printf("readModbusJson begin\n");
//   readDataFlag=1;
//   bool pzemFlag=dBot.pzemEnergyFlag;
//   Serial.print("pzemFlag: ");Serial.println(pzemFlag);
//   // Serial.print("pzemFlag: ");Serial.println(dBot.pzemFlag);
//   // bool pzemFlag=1;
//   DynamicJsonDocument docJson1(2048);
//   JsonObject meterData;
//   JsonObject phaseQty;
//   JsonArray metersArray;

//   uint8_t result;
//   // uint8_t noOfSuccessCnt=0;
//   uint8_t numRegToRead=0;
//   bool modpollError=0;
//   void *vp;
//   float floatValue;
//   uint8_t slaveFailCount=0;
//   byte count;
//   bool onceSetFlag=1;
//   const uint8_t noOfTimeout=2;
//   bool cnt=true;
//   uint16_t plcData=0;
//   uint32_t value_32;
//   uint64_t value_64;
//   /** variable for a new development */
//   bool nxtPollReq=0;
//   uint16_t lowAddr;
//   uint16_t highAddr;
//   uint16_t diffAddr;
//   uint16_t sizeNewSrt;
//   uint16_t sortedArrindx[50]={0};
//   uint8_t indxGreater_128[50]={0};
//   uint8_t vPinArray[50]={0};
//   char * localVpins[50];
//   pzem_t pzem;
//   uint8_t pzemslave=0;
//   bool failedslave[3]={0};
//   uint8_t sizeToIterate;
//   uint8_t sizeofAddr;
//   uint8_t decNxt;
//   bool firstSlave=1;
  

//   uint8_t inc_128=0;
//   uint8_t dec;
//   uint8_t sizeOfSrtArr;
//   uint8_t indx_128=0;
//   uint8_t incVpin=0;
//   bool allAddrGreat_128=0;
//   uint8_t addrInc=0;
//   uint8_t i=0;
//   uint8_t j=0;
//   uint8_t nxtPollCnt=0;


//   metersArray = docJson1.to<JsonArray>();
//   // for (byte slave = 0; slave < slaveNum; slave++)
//   for (byte slave = 0;(pzemFlag==1)?pzemslave < slaveNum :slave < slaveNum ;(pzemFlag==1)?pzemslave=(nxtPollReq)?pzemslave:pzemslave+1:slave =(nxtPollReq || pzemFlag==1)?slave:slave+1)
//   {
//     Serial.printf("slave : %d\n",dBot.slaveIdArray[slave]);
//     if(nxtPollReq==0)
//     {
//       i=0;j=0;
//       nxtPollCnt=0;
//       onceSetFlag=1;
//       count=0;
//       indx_128=0;
//       incVpin=0;
//       decNxt=0;
//       //Serial.printf("slave : %d\n",slave);
//       if(pzemFlag)
//       {
//         Serial.println("pzem : " + String(pzemslave+1));
//         node.begin(pzemslave+1,Serial2);
//       }
//       else
//         node.begin(dBot.slaveIdArray[slave],Serial2);

//       if(dBot.wifiStatus)
//         dBot.deviceContinue();

//       sizeofAddr=mtrparam[slave].size;
//       sizeToIterate=sizeofAddr-1;
//       Serial.print("sizeofAddr: ");Serial.println(sizeofAddr);
//       uint8_t l=0,m=0,lpc=0;

//       while(l<mtrparam[slave].sizevPins)
//       {
//         if(pzemFlag!=1) //pzemflag ==0
//         {
//           if(mtrparam[slave].noParam[l] == 3)
//           {
//               lpc=0;
//               while(lpc<3)
//               {
//                   vPinArray[m++]=3;
//                   lpc++;
//               }
//           }
//           else
//           {
//               vPinArray[m++]=1;
//           }
//         }
//         else
//          vPinArray[m++]=mtrparam[slave].noParam[l]; 

//         l++;
//       }

//       l=0,m=0,lpc=0;
//       while(l<mtrparam[slave].sizevPins)
//       {
//         if(pzemFlag!=1)
//         {
//           if(mtrparam[slave].noParam[l] == 3)
//           {
//               lpc=0;
//               while(lpc<3)
//               {
//                 localVpins[m++]= mtrparam[slave].vPins[l];
//                   lpc++;
//               }
//           }
//           else
//             localVpins[m++]=mtrparam[slave].vPins[l];
//         }
//         else
//         {
//           Serial.print("debugg vpins: ");Serial.println(mtrparam[slave].vPins[l]);
//           localVpins[m++]=mtrparam[slave].vPins[l];
//         }

//           l++;
//       }

//       /** To find the start address vs end address */
//       if(mtrparam[slave].size>1)
//         sortArrayAccending(slave,sortedArrindx);

//       Serial.print("print the sorted array index: ");
//       for(uint8_t i=0;i<mtrparam[slave].size;i++)
//       {
//         Serial.print(sortedArrindx[i]);
//         Serial.print(" ");
//       }
//       Serial.println();

//       Serial.println("local param pins : ");
//       for(uint8_t i=0;i<mtrparam[slave].size;i++)
//       {
//         // Serial.print(vPinArray[i]);
//         Serial.print(localVpins[i]);
//         Serial.print(" ");
//       }
//       Serial.println();

//       Serial.println("local virtual pins : ");
//       for(uint8_t i=0;i<mtrparam[slave].size;i++)
//       {
//         // Serial.print(vPinArray[i]);
//         Serial.print(vPinArray[i]);
//         Serial.print(" ");
//       }
//       Serial.println();
//     }

//     Serial.print("decNxt: ");Serial.println(decNxt);
//     for(dec=0;dec<mtrparam[slave].size;dec++)
//     {
//       // Serial.print("differ: ");Serial.print(mtrparam[slave].regAddr[sortedArrindx[(sizeofAddr-1)-dec]]);Serial.print("-");Serial.println(mtrparam[slave].regAddr[sortedArrindx[decNxt]]);
//       if(mtrparam[slave].regAddr[sortedArrindx[(sizeofAddr-1)-dec]]-mtrparam[slave].regAddr[sortedArrindx[decNxt]] < 128)
//       {
//         // Serial.print("dec: ");Serial.println(dec);
//         sizeToIterate= (sizeofAddr-1)-dec;
//         Serial.print("sizeToIterate: "); Serial.println(sizeToIterate);
//         break;
//       }
//     }

//     lowAddr=mtrparam[slave].regAddr[sortedArrindx[decNxt]];
//     highAddr=mtrparam[slave].regAddr[sortedArrindx[sizeToIterate]];
//     diffAddr= highAddr-lowAddr + (mtrparam[slave].dataType[returnIndex(highAddr,slave)]);

//     Serial.print("start Addr : "); Serial.println(lowAddr);
//     Serial.print("end Addr : "); Serial.println(highAddr);
//     Serial.print("diff Addr : "); Serial.println(diffAddr);

//     if(mtrparam[slave].regType[sortedArrindx[i]]==1)
//     {
//       Serial.printf("coil Reg\n");
//       result = node.readCoils(lowAddr,diffAddr); // Read two registers starting at address 0x0000
//       delay(200);
//     }
//     if(mtrparam[slave].regType[sortedArrindx[i]]==2)
//     {
//       Serial.printf("readDiscrete Reg\n");
//       result = node.readDiscreteInputs(lowAddr,diffAddr); // Read two registers starting at address 0x0000
//       delay(200);
//     }
//     else if(mtrparam[slave].regType[sortedArrindx[i]]==3)
//     {
//       Serial.printf("holding Reg\n");
//       result = node.readHoldingRegisters(lowAddr,diffAddr); // Read two registers starting at address 0x0000
//       delay(200);
//     }
//     else if(mtrparam[slave].regType[sortedArrindx[i]]==4)
//     {
//       Serial.printf("Input Reg\n");
//       result = node.readInputRegisters(lowAddr,diffAddr); // Read two registers starting at address 0x0000
//       delay(200);
//     }


    
//     // if(1) // for test purpose 
//     if(sizeofAddr!=0 && result==node.ku8MBSuccess)
//     {
//       //Serial.printf("successfully read the data\n");
//       Serial.println("\n------------------------------");
//       Serial.println(" successfully read the data");
//       Serial.println("------------------------------\n");

//       bool tempEndian=0;
//       uint16_t forIncVal=0;
//       i=decNxt;
//       // for(;i<=sizeToIterate;i++)
//       for(;i<sizeToIterate+1;i++)
//       {
//         Serial.print("i= ");Serial.print(i);Serial.print(" j= ");Serial.print(j);

//         tempEndian=(mtrparam[slave].endian[sortedArrindx[i]])?0:1; //temp endian = little endian=0,big endian =1
        
//         if(allAddrGreat_128==0)
//           forIncVal= mtrparam[slave].regAddr[sortedArrindx[i]] - lowAddr ;
//         else
//           forIncVal=0;
        
//         Serial.print("forIncVal: ");Serial.println(forIncVal);

//         if(mtrparam[slave].dataType[sortedArrindx[i]]==1) 
//         {
//           plcData=node.getResponseBuffer(forIncVal); //read a 16 bit data (LSB)
//           vp=&plcData;
//           if(mtrparam[slave].operation[sortedArrindx[i]]!=0)
//             conversion(vp,mtrparam[slave].dataType[sortedArrindx[i]],mtrparam[slave].operation[sortedArrindx[i]]);
//           Serial.print("addr val : ");Serial.print(mtrparam[slave].regAddr[sortedArrindx[i]]);Serial.print("val : ");Serial.println(*(uint16_t*)vp);
//           Serial.println();
//         }
//         else if(mtrparam[slave].dataType[sortedArrindx[i]]==2)//float
//         {
//           value_32=0;
//           value_32=((uint32_t)node.getResponseBuffer((forIncVal+1)-tempEndian) << 16) + node.getResponseBuffer((forIncVal)+tempEndian); //selec little indian
//           memcpy(&floatValue, &value_32, sizeof(floatValue));
//           vp=&floatValue;
//           if(mtrparam[slave].operation[i]!=0)
//             conversion(vp,mtrparam[slave].dataType[sortedArrindx[i]],mtrparam[slave].operation[sortedArrindx[i]]);
//           Serial.print("addr val : ");Serial.print(mtrparam[slave].regAddr[sortedArrindx[i]]);Serial.print("val : ");Serial.println(*(float*)vp);
//           Serial.println();
//         }
//         else if(mtrparam[slave].dataType[sortedArrindx[i]]==3)//uint32_t
//         {
//           value_32=0;
//           value_32=((uint32_t)node.getResponseBuffer((forIncVal+1)-tempEndian) << 16) + node.getResponseBuffer((forIncVal)+tempEndian); //selec little indian
//           vp=&value_32;
//           if(mtrparam[slave].operation[i]!=0)
//             conversion(vp,mtrparam[slave].dataType[sortedArrindx[i]],mtrparam[slave].operation[sortedArrindx[i]]);
//           Serial.print("addr val : ");Serial.print(mtrparam[slave].regAddr[sortedArrindx[i]]);Serial.print("val : ");Serial.println(*(uint32_t*)vp);
//           Serial.println();
//         }
//         else if(mtrparam[slave].dataType[sortedArrindx[i]]==4)//uint64_t
//         {
//           value_64=0;
//           for(uint8_t ind;ind<4;ind++)
//           {
//             value_64=value_64 + ((uint64_t)node.getResponseBuffer(forIncVal+(3*!tempEndian)) << (48-16*ind));
//             forIncVal++;
//           }
//           vp=&value_64;
//           if(mtrparam[slave].operation[i]!=0)
//             conversion(vp,mtrparam[slave].dataType[sortedArrindx[i]],mtrparam[slave].operation[sortedArrindx[i]]);
//         }

//         if (onceSetFlag && firstSlave)
//         {
//           firstSlave=0;
//           onceSetFlag=0;
//           meterData=metersArray.createNestedObject();
//           if(dBot.storeDataToSd)
//           {
//             // DateTime now = rtc.now();
//             // // Format the date as YYYY-MM-DD HH:MM:SS
//             // char updatetime[20]={0}; //init
//             // sprintf(updatetime, "%04d-%02d-%02d %02d:%02d:%02d", now.year(), now.month(), now.day(),now.hour(), now.minute(), now.second());
//             // meterData["updatetime"]=updatetime;
//           }

//           meterData["slave_id"]=dBot.slaveIdArray[slave];
//         }

//       if(pzemFlag)
//       {
//       //  if(vPinArray[sortedArrindx[j]]==3 && slave<slaveNum-1)  //change the slave cnt to 2 
//        if(vPinArray[sortedArrindx[j]]==3 && pzemslave<slaveNum-1)  //change the slave cnt to 2 
//        {
//           Serial.print("storing a data of a slave in pzem structure: "); Serial.println(localVpins[sortedArrindx[j]]);
//           if(strcmp (localVpins[sortedArrindx[j]],"V2")==0)
//           {
//             pzem.pzem_voltage[pzemslave]=*(uint16_t*)vp;
//             Serial.print("volt: ");Serial.println(pzem.pzem_voltage[pzemslave]);
//           }
//           else if(strcmp (localVpins[sortedArrindx[j]],"V8")==0)
//           {
//             pzem.pzem_current[pzemslave]=*(uint32_t*)vp;
//             Serial.print("current: ");Serial.println(pzem.pzem_current[pzemslave]);
//           }
//           else if(strcmp (localVpins[sortedArrindx[j]],"V11")==0)
//           {
//             pzem.pzem_power[pzemslave]=*(uint32_t*)vp;
//             Serial.print("power: ");Serial.println(pzem.pzem_power[pzemslave]);
//           }
//           else if(strcmp (localVpins[sortedArrindx[j]],"V12")==0)
//           {
//             pzem.pzem_pf[pzemslave]=*(uint16_t*)vp;
//             Serial.print("power factor: ");Serial.println(pzem.pzem_pf[pzemslave]);
//           }
//           else if(strcmp (localVpins[sortedArrindx[j]],"V9")==0)
//           {
//             pzem.pzem_energy[pzemslave]=*(uint32_t*)vp;
//             Serial.print("energy : ");Serial.println(pzem.pzem_energy[pzemslave]);
//             suits.seasonEnergy=*(uint32_t*)vp;
//           }
//         }
//       }

      
//         // if(mtrparam[slave].noParam[j]==3)
//         if(vPinArray[sortedArrindx[j]]==3) 
//         {
//           // if(pzemFlag!=1 || (slave==slaveNum-1 || failedslave[slaveNum-1]==1)) //change the slave cnt to 2
//           if(pzemFlag!=1 || (pzemslave==slaveNum-1 || failedslave[slaveNum-1]==1)) //change the slave cnt to 2
//           {
//             Serial.println("This is last slave");
//             if(cnt==true)
//             {
//               Serial.println("new nested object craeted");
//               cnt=false;
//               phaseQty=meterData[localVpins[sortedArrindx[j]]].to<JsonObject>();
//             }



//             if(pzemFlag)
//             {
//               for(int i=0;i<slaveNum-1;i++)
//               {
//                 if(failedslave[i]==0)
//                 {
//                   if(strcmp (localVpins[sortedArrindx[j]],"V2")==0)
//                     phaseQty[values[count]]=pzem.pzem_voltage[i];
//                   else if(strcmp (localVpins[sortedArrindx[j]],"V8")==0)
//                     phaseQty[values[count]]=pzem.pzem_current[i];
//                   else if(strcmp (localVpins[sortedArrindx[j]],"V11")==0)
//                     phaseQty[values[count]]=pzem.pzem_power[i];
//                   else if(strcmp (localVpins[sortedArrindx[j]],"V12")==0)
//                     phaseQty[values[count]]=pzem.pzem_pf[i];
//                   else if(strcmp (localVpins[sortedArrindx[j]],"V9")==0)
//                     phaseQty[values[count]]=pzem.pzem_energy[i];
//                 }

//                 count++;
//               }
//             }
            
//             Serial.printf("count : %d\n",count); //expected to be 2 here .
//             if(pzemFlag!=1 || failedslave[slaveNum-1]!=1)
//             {
//               if(mtrparam[slave].dataType[sortedArrindx[i]]==1)
//                 phaseQty[values[count]]=String(*(uint16_t*)vp);
//               else if(mtrparam[slave].dataType[sortedArrindx[i]]==2)
//                 phaseQty[values[count]]=String(*(float*)vp,2);
//               else if(mtrparam[slave].dataType[sortedArrindx[i]]==3)
//                 phaseQty[values[count]]=String(*(uint32_t*)vp);
//               else
//                 phaseQty[values[count]]=(*(uint64_t*)vp);
              
//               if(pzemFlag!=1)
//                 count++;
//             }
              
//               if(count < sizeof(values)/sizeof(values[0])) //fix the != to <
//               {
//                 // Serial.printf("count : %d\n",count);
//                 Serial.printf("continue\n");
//                 if(pzemFlag)
//                 {
//                   j++;
//                   count=0;
//                   cnt=true;
//                 }
//                 continue;
//               }
//               else
//               {
//                 Serial.printf("count is 0 and cnt is true\n");
//                 count=0;
//                 cnt=true;
//                 j=j+2;
//               }
            
//           }
//         }
//         else
//         {
//           Serial.print("vpins : ");Serial.println(localVpins[sortedArrindx[j]]);
//           Serial.print( mtrparam[slave].regAddr[sortedArrindx[i]]); Serial.println("addr Add to json");
//           Serial.println();
//           if(dBot.pzemEnergyFlag && strcmp (localVpins[sortedArrindx[j]],"V1")==0)
//           {
//             suits.seasonEnergy = *(uint32_t*)vp;
//             Serial.print("season suits energy: ");Serial.println(suits.seasonEnergy);
//           }

//           if(mtrparam[slave].dataType[sortedArrindx[i]]==1)
//             meterData[localVpins[sortedArrindx[j]]]=String(*(uint16_t*)vp);
//           else if(mtrparam[slave].dataType[sortedArrindx[i]]==2)
//             meterData[localVpins[sortedArrindx[j]]]=String(*(float*)vp,2);
//           else if(mtrparam[slave].dataType[sortedArrindx[i]]==3)
//             meterData[localVpins[sortedArrindx[j]]]=String(*(uint32_t*)vp);
//           else
//             meterData[localVpins[sortedArrindx[j]]]=(*(uint64_t*)vp);
//         }
//         j++;
//       }

//       if(pzemFlag && failedslave[slaveNum-1])
//       {
//         failedslave[slaveNum-1]=0; // erase the past value 
//         pzemslave=slaveNum; // making pzemslave to slave 3 ,nxt contorl move to a for loop pzemslave increment to 4 condition becomes false here
//       }

//       if(sizeToIterate!=sizeofAddr-1)
//       {
//         Serial.printf("sizeToIterate!=sizeofAddr \n");
//         nxtPollReq=1;
//         decNxt=i; //for a nxt poll
//       }
//       else
//         nxtPollReq=0;
//     }
//     else
//     {
//       Serial.println("can't able to read data");
//       if(pzemFlag )
//       {
//         // slaveFailCount++;
//         failedslave[pzemslave]=1; 
//         // if(slaveFailCount==slaveNum)
//         if(failedslave[0] && failedslave[slaveNum-1] && failedslave[slaveNum-2]) // all slaves are in off state
//         {
//           // slaveFailCount=0;
//           Serial.println("*All slaves are off*");
//           break;
//         }
//         else if(failedslave[0] && failedslave[slaveNum-1])
//         {
//           pzemslave=0;
//           Serial.print("pzem slave 1 and 3 are in off state ,slave: ");Serial.println(pzemslave);
//         }
//         else if(failedslave[slaveNum-1] && failedslave[slaveNum-2]) // slave 2 and 3 are in off state
//         {
//           pzemslave =255;
//           Serial.print("pzem slave 2 and 3 are in off state ,slave: ");Serial.println(pzemslave);
//         }
//         else if(failedslave[slaveNum-1]) 
//         {
//           pzemslave=pzemslave-2;
//           Serial.print("pzem last slave failed ,slave: ");Serial.println(pzemslave);
//         }
        
//       }

//       switch (result) 
//       {
//         case node.ku8MBIllegalFunction:
//           Serial.println("Illegal function.");
//           dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Illegal function" + String(mtrparam[slave].regAddr[i]));
//           modpollError=1;
//           break;
//         case node.ku8MBIllegalDataAddress:
//           Serial.println("Illegal data address.");
//           dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Illegal data address" + String(mtrparam[slave].regAddr[i]));
//           modpollError=1;
//           break;
//         case node.ku8MBIllegalDataValue:
//           Serial.println("Illegal data value.");
//           dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Illegal data value" + String(mtrparam[slave].regAddr[i]));
//           modpollError=1;
//           break;
//         case node.ku8MBSlaveDeviceFailure:
//           Serial.println("Slave device failure.");
//           dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Slave device failure" + String(mtrparam[slave].regAddr[i]));
//           modpollError=1;
//           break;
//         case node.ku8MBInvalidSlaveID:
//           Serial.println("Invalid Slave ID.");
//           dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Invalid Slave ID" + String(mtrparam[slave].regAddr[i]));
//           modpollError=1;
//           break;
//         case node.ku8MBInvalidFunction:
//           Serial.println("Invalid function.");
//           dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Invalid function" + String(mtrparam[slave].regAddr[i]));
//           modpollError=1;
//           break;
//         case node.ku8MBResponseTimedOut:
//           Serial.println("Response timed out.");
//           // dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Response timed out " + String(mtrparam[slave].regAddr[i]));
//           break;
//         case node.ku8MBInvalidCRC:
//           Serial.println("Invalid CRC.");
//           dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Invalid CRC" + String(mtrparam[slave].regAddr[i]));
//           modpollError=1;
//           break;
//         default:
//           Serial.println("Unknown error.");
//           dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Unknown error" + String(mtrparam[slave].regAddr[i]));
//           modpollError=1;
//           break;
//       }
//     }
//   }


  



//   String jsonString="";
//   serializeJson(docJson1,jsonString);

//   Serial.println("\n--------------------------------------- JSON STRING START -----------------------------------------");
//   Serial.println("json String : " + jsonString);
//   Serial.println("----------------------------------------- JSON STRING END -----------------------------------------\n");

//   Serial.println();
//   if(jsonString.length()>0 )
//   {
//     if(dBot.SendDataToServer)
//     {
//       if(!dBot.storeDataToSd)
//       {
//         if(dBot.wifiStatus)
//           dBot.sentEnergyMeterData(jsonString);
//       }
//       else 
//       {
//         if(SD.cardType()!= CARD_NONE && jsonString != "[]")
//         {
//           if(card.saveToSd(jsonString,fileMutex))
//             card.file1Insd=1;
//         }
//         else
//         {
//           Serial.printf("!!No SD card present in SD card slot!!");
//         }
//       }
//     }
//     else
//       Serial.printf("!!sending data to server is blocked!!");
//   }

//   jsonString.reserve(0);
//   docJson1.clear();
//   Serial.printf("readModbusJson End\n");
//   Serial.println();

//   readDataFlag=0;
// }





// // void readMeterData::rtcInit()
// // {
// //   Serial.printf("rtc init\n");
// //   if(dBot.pzemFlag)
// //   {
// //     Serial.printf("pzem flag is 1");
// //     myWire.begin(16, 17);
// //     if (!rtc.begin(&myWire)) 
// //       Serial.println("Couldn't find RTC");
// //     delay(200);
// //   }
// //   else
// //   {
// //     if (!rtc.begin()) 
// //     {
// //       Serial.println("Couldn't find RTC");
// //     }
// //   }

// //   rtc.adjust(DateTime(__DATE__, __TIME__));
// //   // Check if the RTC lost power and if so, set the time
// //   // if (rtc.lostPower()) 
// //   // {
// //   //   Serial.println("RTC lost power, let's set the time!");
// //   //   rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
// //   // }
// // }

// readMeterData energy;






#include<readmodbusdata.h>
#include<sdcard.h>

ModbusMaster node;
byte keyValThree=0;
const char* values[]={"R","Y","B"};
extern meterParams mtrparam[12];
extern sdcard card;
// TaskHandle_t sesonalHandle = NULL;

// RTC_DS3231 rtc;
// DateTime now;
// TwoWire myWire = TwoWire(0);

typedef struct 
{
  uint16_t pzem_voltage[3];
  uint32_t pzem_current[3];
  uint32_t pzem_power[3];
  uint32_t pzem_pf[3];
  uint32_t pzem_energy[3];
}pzem_t;

void readMeterData::serialInit()
{
  Serial.printf("serialinit begin\n");
  Serial.print("baudRate : ");Serial.println(baudRate); 
  Serial.print("parity and stop bit : ");Serial.println(parityStopbit);

  if(!dBot.storeDataToSd)
  {
    if(dBot.pzemRelayFlag==0)
    {
      pinMode(MAX485_RE_NEG, OUTPUT);
      pinMode(MAX485_DE, OUTPUT);
    // pinMode(22, OUTPUT);

    //Init in receive mode
      digitalWrite(MAX485_RE_NEG, LOW);
      digitalWrite(MAX485_DE, LOW);
    // digitalWrite(22,LOW);
      node.preTransmission(preTransmission);
      node.postTransmission(postTransmission);
      Serial2.begin(baudRate,parityStopbit); // Niraltek OEM gateway
    }
    else
      Serial2.begin(baudRate,parityStopbit,26,25);// season suits thirdparty  
  }
  else
    Serial2.begin(baudRate,parityStopbit,32,33);

  // Serial2.begin(baudRate,parityStopbit); //serial 2: RX2 and TX2 in Arduino Mega, SERIAL_8E1 8bit data,evenparity,1stopbit
  //  Serial2.begin(9600,SERIAL_8E1); //serial 2: RX2 and TX2 in Arduino Mega, SERIAL_8E1 8bit data,evenparity,1stopbit
  // Serial2.begin(9600,  SERIAL_8N1, 32, 33);
  delay(200);
  while(!Serial2){}
  // node.begin(1,Serial2);
  Serial.printf("Serial init completed \n");
}

void postTransmission()   //Set up call back function9
{
  digitalWrite(MAX485_RE_NEG, LOW);
  digitalWrite(MAX485_DE, LOW);
  // digitalWrite(22, LOW);
}

void preTransmission()  //Set up call back function
{
  digitalWrite(MAX485_RE_NEG, HIGH);
  digitalWrite(MAX485_DE, HIGH);
  // digitalWrite(22, HIGH);
}

// Updated conversion function - keep it simple, just do the math
void readMeterData::conversion(void* ptr, uint8_t dataType, uint8_t program)
{
  if(program == 1)
  {
    Serial.println("Applying Program 1: Multiply by 1000");
    if(dataType == 1)
      *(uint16_t*)ptr *= 1000;
    else if (dataType == 2) 
      *(float*)ptr *= 1000;
    else if (dataType == 3)
      *(uint32_t*)ptr *= 1000;
    else if (dataType == 4)
      *(uint64_t*)ptr *= 1000;
  }
  else if(program == 2)
  {
    Serial.println("Applying Program 2: Power Factor Calculation");
    if (dataType == 2)
      powerfactorcalculation(ptr);
  }
  else if (program == 3)
  {
    Serial.println("Applying Program 3: Divide by 10");
    if(dataType == 1)
      *(uint16_t*)ptr /= 10;
    else if (dataType == 2) 
      *(float*)ptr /= 10.0f;
    else if (dataType == 3)
      *(uint32_t*)ptr /= 10;
    else if (dataType == 4)
      *(uint64_t*)ptr /= 10;
  }
  else if (program == 4)
  {
    Serial.println("Applying Program 4: Divide by 100 (PZEM Power Factor)");
    if(dataType == 1)
      *(uint16_t*)ptr /= 100;
    else if (dataType == 2) 
      *(float*)ptr /= 100.0f;
    else if (dataType == 3)
      *(uint32_t*)ptr /= 100;
    else if (dataType == 4)
      *(uint64_t*)ptr /= 100;
  }
  else if (program == 5)
  {
    Serial.println("Applying Program 5: Divide by 1000 (PZEM Current)");
    if(dataType == 1)
      *(uint16_t*)ptr /= 1000;
    else if (dataType == 2) 
      *(float*)ptr /= 1000.0f;
    else if (dataType == 3)
      *(uint32_t*)ptr /= 1000;
    else if (dataType == 4)
      *(uint64_t*)ptr /= 1000;
  }
}


// Helper function to get the proper decimal value for display and JSON
float getDecimalValue(void* vp, uint8_t dataType, uint8_t programNum, uint16_t rawValue)
{
  float decimalValue = 0.0f;
  
  if(programNum == 0)
  {
    // No conversion program applied
    if(dataType == 1)
      decimalValue = (float)(*(uint16_t*)vp);
    else if(dataType == 2)
      decimalValue = *(float*)vp;
    else if(dataType == 3)
      decimalValue = (float)(*(uint32_t*)vp);
    else if(dataType == 4)
      decimalValue = (float)(*(uint64_t*)vp);
  }
  else if(programNum == 1)
  {
    // Multiply by 1000 - show as decimal
    if(dataType == 1)
      decimalValue = (float)(*(uint16_t*)vp);
    else if(dataType == 2)
      decimalValue = *(float*)vp;
    else if(dataType == 3)
      decimalValue = (float)(*(uint32_t*)vp);
    else if(dataType == 4)
      decimalValue = (float)(*(uint64_t*)vp);
  }
  else if(programNum == 3)
  {
    // Divide by 10 - calculate proper decimal from raw value
    decimalValue = (float)rawValue / 10.0f;
  }
  else if(programNum == 4)
  {
    // Divide by 100 - calculate proper decimal from raw value
    decimalValue = (float)rawValue / 100.0f;
  }
  else if(programNum == 5)
  {
    // Divide by 1000 - calculate proper decimal from raw value
    decimalValue = (float)rawValue / 1000.0f;
  }
  else
  {
    // Other programs, use converted value
    if(dataType == 1)
      decimalValue = (float)(*(uint16_t*)vp);
    else if(dataType == 2)
      decimalValue = *(float*)vp;
    else if(dataType == 3)
      decimalValue = (float)(*(uint32_t*)vp);
    else if(dataType == 4)
      decimalValue = (float)(*(uint64_t*)vp);
  }
  
  return decimalValue;
}


void readMeterData::powerfactorcalculation(void *vdrptr) //power factor calculation for each phase as per IEEE
{
  Serial.println("Power Factor Calculation for Schneider Meter");

  float tempfloat=*(float*)vdrptr;
  Serial.printf("Input PF value: %.3f\n", tempfloat);

  if (*(float*)vdrptr > 1)
  {
    tempfloat = 2 - *(float*)vdrptr;
    Serial.println("PF > 1: Applied formula (2 - PF)");
  }
  else if (*(float*)vdrptr < -1)
  {
    tempfloat = -2 - *(float*)vdrptr;
    Serial.println("PF < -1: Applied formula (-2 - PF) - Leading PF");
  }
  else
  {
    Serial.println("PF within normal range [-1, 1]");
  }

  Serial.printf("Final PF value: %.3f\n", tempfloat);
  *(float*)vdrptr = tempfloat;
}

uint16_t returnIndex(uint16_t addr,uint8_t slaveId)
{
  // Serial.print("addr: ");Serial.println(addr);
  for(uint8_t i=0;i<mtrparam[slaveId].size;i++) 
  {
    if(mtrparam[slaveId].regAddr[i] == addr)
      return i;
  }
  return 0; // this return -1 is wrong change if it is 
}

void sortArrayAccending(uint8_t slaveId,uint16_t tempArray[])
{
  uint8_t i,j;
  uint16_t tempVal=0;

  //for debuging
  // Serial.printf("before sorting a array: ");
  // for(i=0;i<mtrparam[slaveId].size;i++)
  // {
  //   Serial.print(mtrparam[slaveId].regAddr[i]);Serial.print(" ");
  // }

  for(i=0;i<mtrparam[slaveId].size;i++)
    tempArray[i]= mtrparam[slaveId].regAddr[i];

  for(i=0;i<mtrparam[slaveId].size;i++)
  {
    for(j=i+1;j<mtrparam[slaveId].size;j++)
    {
      if(tempArray[i] > tempArray[j])
      {
        tempVal=tempArray[j];
        tempArray[j]=tempArray[i];
        tempArray[i]=tempVal;
      }
    }
  }

  Serial.printf("sorted array: ");
  for(i=0;i<mtrparam[slaveId].size;i++)
  {
    Serial.print(tempArray[i]);Serial.print(" ");
  }

  for(i=0;i<mtrparam[slaveId].size;i++)
    tempArray[i]=returnIndex(tempArray[i],slaveId);

}

void reverseArray(uint8_t jarray[], uint8_t size)
{
  uint8_t temp;
  Serial.print("reverse array size: ");Serial.println(size);
  Serial.printf("array before sort: ");
  for(uint8_t i=0;i<size;i++)
  {
    Serial.print(jarray[i]);Serial.print(" ");
  }

  for(uint8_t i=0;i<size/2;i++)
  {
    temp = jarray[i];
    jarray[i] = jarray[size - 1 - i];//1
    jarray[size - 1 -i] = temp;//
  }

  Serial.print("reverse array: ");
  for(uint8_t i=0;i<size;i++)
    Serial.print(jarray[i]);
  
}

// Add raw data table printing function
void printRawDataTable(uint16_t lowAddr, uint16_t diffAddr, ModbusMaster& node)
{
  Serial.println("\n================= RAW DATA TABLE =================");
  Serial.println("| Address | Raw Value | Hex Value |");
  Serial.println("|---------|-----------|-----------|");
  
  for(uint16_t i = 0; i < diffAddr; i++)
  {
    uint16_t currentAddr = lowAddr + i;
    uint16_t rawValue = node.getResponseBuffer(i);
    
    Serial.printf("| %7d | %9d | 0x%04X    |\n", currentAddr, rawValue, rawValue);
  }
  Serial.println("==================================================\n");
}

/** pzem module with different api from the server(sesonal suits)  */
void readMeterData ::readModbusJson(SemaphoreHandle_t fileMutex,uint8_t slaveNum=1)
{
  Serial.printf("readModbusJson begin\n");
  readDataFlag=1;
  bool pzemFlag=dBot.pzemEnergyFlag;
  Serial.print("pzemFlag: ");Serial.println(pzemFlag);
  // Serial.print("pzemFlag: ");Serial.println(dBot.pzemFlag);
  // bool pzemFlag=1;
  DynamicJsonDocument docJson1(2048);
  JsonObject meterData;
  JsonObject phaseQty;
  JsonArray metersArray;

  uint8_t result;
  // uint8_t noOfSuccessCnt=0;
  uint8_t numRegToRead=0;
  bool modpollError=0;
  void *vp;
  float floatValue;
  uint8_t slaveFailCount=0;
  byte count;
  bool onceSetFlag=1;
  const uint8_t noOfTimeout=2;
  bool cnt=true;
  uint16_t plcData=0;
  uint32_t value_32;
  uint64_t value_64;
  /** variable for a new development */
  bool nxtPollReq=0;
  uint16_t lowAddr;
  uint16_t highAddr;
  uint16_t diffAddr;
  uint16_t sizeNewSrt;
  uint16_t sortedArrindx[50]={0};
  uint8_t indxGreater_128[50]={0};
  uint8_t vPinArray[50]={0};
  char * localVpins[50];
  pzem_t pzem;
  uint8_t pzemslave=0;
  bool failedslave[3]={0};
  uint8_t sizeToIterate;
  uint8_t sizeofAddr;
  uint8_t decNxt;
  bool firstSlave=1;
  

  uint8_t inc_128=0;
  uint8_t dec;
  uint8_t sizeOfSrtArr;
  uint8_t indx_128=0;
  uint8_t incVpin=0;
  bool allAddrGreat_128=0;
  uint8_t addrInc=0;
  uint8_t i=0;
  uint8_t j=0;
  uint8_t nxtPollCnt=0;


  metersArray = docJson1.to<JsonArray>();
  // for (byte slave = 0; slave < slaveNum; slave++)
  for (byte slave = 0;(pzemFlag==1)?pzemslave < slaveNum :slave < slaveNum ;(pzemFlag==1)?pzemslave=(nxtPollReq)?pzemslave:pzemslave+1:slave =(nxtPollReq || pzemFlag==1)?slave:slave+1)
  {
    Serial.printf("slave : %d\n",dBot.slaveIdArray[slave]);
    if(nxtPollReq==0)
    {
      i=0;j=0;
      nxtPollCnt=0;
      onceSetFlag=1;
      count=0;
      indx_128=0;
      incVpin=0;
      decNxt=0;
      //Serial.printf("slave : %d\n",slave);
      if(pzemFlag)
      {
        Serial.println("pzem : " + String(pzemslave+1));
        node.begin(pzemslave+1,Serial2);
      }
      else
        node.begin(dBot.slaveIdArray[slave],Serial2);

      if(dBot.wifiStatus)
        dBot.deviceContinue();

      sizeofAddr=mtrparam[slave].size;
      sizeToIterate=sizeofAddr-1;
      Serial.print("sizeofAddr: ");Serial.println(sizeofAddr);
      uint8_t l=0,m=0,lpc=0;

      while(l<mtrparam[slave].sizevPins)
      {
        if(pzemFlag!=1) //pzemflag ==0
        {
          if(mtrparam[slave].noParam[l] == 3)
          {
              lpc=0;
              while(lpc<3)
              {
                  vPinArray[m++]=3;
                  lpc++;
              }
          }
          else
          {
              vPinArray[m++]=1;
          }
        }
        else
         vPinArray[m++]=mtrparam[slave].noParam[l]; 

        l++;
      }

      l=0,m=0,lpc=0;
      while(l<mtrparam[slave].sizevPins)
      {
        if(pzemFlag!=1)
        {
          if(mtrparam[slave].noParam[l] == 3)
          {
              lpc=0;
              while(lpc<3)
              {
                localVpins[m++]= mtrparam[slave].vPins[l];
                  lpc++;
              }
          }
          else
            localVpins[m++]=mtrparam[slave].vPins[l];
        }
        else
        {
          Serial.print("debugg vpins: ");Serial.println(mtrparam[slave].vPins[l]);
          localVpins[m++]=mtrparam[slave].vPins[l];
        }

          l++;
      }

      /** To find the start address vs end address */
      if(mtrparam[slave].size>1)
        sortArrayAccending(slave,sortedArrindx);

      Serial.print("print the sorted array index: ");
      for(uint8_t i=0;i<mtrparam[slave].size;i++)
      {
        Serial.print(sortedArrindx[i]);
        Serial.print(" ");
      }
      Serial.println();

      Serial.println("local param pins : ");
      for(uint8_t i=0;i<mtrparam[slave].size;i++)
      {
        // Serial.print(vPinArray[i]);
        Serial.print(localVpins[i]);
        Serial.print(" ");
      }
      Serial.println();

      Serial.println("local virtual pins : ");
      for(uint8_t i=0;i<mtrparam[slave].size;i++)
      {
        // Serial.print(vPinArray[i]);
        Serial.print(vPinArray[i]);
        Serial.print(" ");
      }
      Serial.println();
    }

    Serial.print("decNxt: ");Serial.println(decNxt);
    for(dec=0;dec<mtrparam[slave].size;dec++)
    {
      // Serial.print("differ: ");Serial.print(mtrparam[slave].regAddr[sortedArrindx[(sizeofAddr-1)-dec]]);Serial.print("-");Serial.println(mtrparam[slave].regAddr[sortedArrindx[decNxt]]);
      if(mtrparam[slave].regAddr[sortedArrindx[(sizeofAddr-1)-dec]]-mtrparam[slave].regAddr[sortedArrindx[decNxt]] < 128)
      {
        // Serial.print("dec: ");Serial.println(dec);
        sizeToIterate= (sizeofAddr-1)-dec;
        Serial.print("sizeToIterate: "); Serial.println(sizeToIterate);
        break;
      }
    }

    lowAddr=mtrparam[slave].regAddr[sortedArrindx[decNxt]];
    highAddr=mtrparam[slave].regAddr[sortedArrindx[sizeToIterate]];
    diffAddr= highAddr-lowAddr + (mtrparam[slave].dataType[returnIndex(highAddr,slave)]);

    Serial.print("start Addr : "); Serial.println(lowAddr);
    Serial.print("end Addr : "); Serial.println(highAddr);
    Serial.print("diff Addr : "); Serial.println(diffAddr);

    if(mtrparam[slave].regType[sortedArrindx[i]]==1)
    {
      Serial.printf("coil Reg\n");
      result = node.readCoils(lowAddr,diffAddr); // Read two registers starting at address 0x0000
      delay(200);
    }
    if(mtrparam[slave].regType[sortedArrindx[i]]==2)
    {
      Serial.printf("readDiscrete Reg\n");
      result = node.readDiscreteInputs(lowAddr,diffAddr); // Read two registers starting at address 0x0000
      delay(200);
    }
    else if(mtrparam[slave].regType[sortedArrindx[i]]==3)
    {
      Serial.printf("holding Reg\n");
      result = node.readHoldingRegisters(lowAddr,diffAddr); // Read two registers starting at address 0x0000
      delay(200);
    }
    else if(mtrparam[slave].regType[sortedArrindx[i]]==4)
    {
      Serial.printf("Input Reg\n");
      result = node.readInputRegisters(lowAddr,diffAddr); // Read two registers starting at address 0x0000
      delay(200);
    }

    
    // if(1) // for test purpose 
    if(sizeofAddr!=0 && result==node.ku8MBSuccess)
    {
      //Serial.printf("successfully read the data\n");
      Serial.println("\n------------------------------");
      Serial.println(" successfully read the data");
      Serial.println("------------------------------\n");

      // Print raw data table
      printRawDataTable(lowAddr, diffAddr, node);

      // Print processing table header
      Serial.println("=================== DATA PROCESSING TABLE ===================");
      Serial.println("| Index | VPin | Address | Raw Val | Program | Final Val |");
      Serial.println("|-------|------|---------|---------|---------|-----------|");

      bool tempEndian=0;
      uint16_t forIncVal=0;
      i=decNxt;
      // for(;i<=sizeToIterate;i++)
      for(;i<sizeToIterate+1;i++)
      {
        tempEndian=(mtrparam[slave].endian[sortedArrindx[i]])?0:1; //temp endian = little endian=0,big endian =1
        
        if(allAddrGreat_128==0)
          forIncVal= mtrparam[slave].regAddr[sortedArrindx[i]] - lowAddr ;
        else
          forIncVal=0;

        uint16_t currentAddr = mtrparam[slave].regAddr[sortedArrindx[i]];
        uint8_t programNum = mtrparam[slave].operation[sortedArrindx[i]];
float displayValue = 0.0f;

// For uint16_t (dataType == 1):
if(mtrparam[slave].dataType[sortedArrindx[i]]==1) 
{
  plcData=node.getResponseBuffer(forIncVal);
  uint16_t rawData = plcData;
  vp=&plcData;
  
  if(programNum!=0)
    conversion(vp,mtrparam[slave].dataType[sortedArrindx[i]],programNum);
  
  // Get decimal value for display
  displayValue = getDecimalValue(vp, mtrparam[slave].dataType[sortedArrindx[i]], programNum, rawData);
  
  Serial.printf("| %5d | %4s | %7d | %7d | %7d | %9.2f |\n", 
                i, localVpins[sortedArrindx[j]], currentAddr, 
                rawData, programNum, displayValue);
}

// For float (dataType == 2):
else if(mtrparam[slave].dataType[sortedArrindx[i]]==2)
{
  value_32=0;
  value_32=((uint32_t)node.getResponseBuffer((forIncVal+1)-tempEndian) << 16) + node.getResponseBuffer((forIncVal)+tempEndian);
  uint32_t rawData = value_32;
  memcpy(&floatValue, &value_32, sizeof(floatValue));
  vp=&floatValue;
  
  if(programNum!=0)
    conversion(vp,mtrparam[slave].dataType[sortedArrindx[i]],programNum);
  
  displayValue = *(float*)vp;
  
  Serial.printf("| %5d | %4s | %7d | %7d | %7d | %9.2f |\n", 
                i, localVpins[sortedArrindx[j]], currentAddr, 
                rawData, programNum, displayValue);
}

// For uint32_t (dataType == 3):
else if(mtrparam[slave].dataType[sortedArrindx[i]]==3)
{
  value_32=0;
  value_32=((uint32_t)node.getResponseBuffer((forIncVal+1)-tempEndian) << 16) + node.getResponseBuffer((forIncVal)+tempEndian);
  uint32_t rawData = value_32;
  vp=&value_32;
  
  if(programNum!=0)
    conversion(vp,mtrparam[slave].dataType[sortedArrindx[i]],programNum);
  
  // Get decimal value for display
  displayValue = getDecimalValue(vp, mtrparam[slave].dataType[sortedArrindx[i]], programNum, rawData);
  
  Serial.printf("| %5d | %4s | %7d | %7d | %7d | %9.2f |\n", 
                i, localVpins[sortedArrindx[j]], currentAddr, 
                rawData, programNum, displayValue);
}

// For uint64_t (dataType == 4):
else if(mtrparam[slave].dataType[sortedArrindx[i]]==4)
{
  value_64=0;
  uint64_t rawData = 0;
  for(uint8_t ind=0;ind<4;ind++)
  {
    uint16_t regValue = node.getResponseBuffer(forIncVal+(3*!tempEndian));
    value_64=value_64 + ((uint64_t)regValue << (48-16*ind));
    rawData = value_64;
    forIncVal++;
  }
  vp=&value_64;
  
  if(programNum!=0)
    conversion(vp,mtrparam[slave].dataType[sortedArrindx[i]],programNum);
  
  // Get decimal value for display
  displayValue = getDecimalValue(vp, mtrparam[slave].dataType[sortedArrindx[i]], programNum, rawData);
  
  Serial.printf("| %5d | %4s | %7d | %7lld | %7d | %9.2f |\n", 
                i, localVpins[sortedArrindx[j]], currentAddr, 
                rawData, programNum, displayValue);
}



        if (onceSetFlag && firstSlave)
        {
          firstSlave=0;
          onceSetFlag=0;
          meterData=metersArray.createNestedObject();
          if(dBot.storeDataToSd)
          {
            // DateTime now = rtc.now();
            // // Format the date as YYYY-MM-DD HH:MM:SS
            // char updatetime[20]={0}; //init
            // sprintf(updatetime, "%04d-%02d-%02d %02d:%02d:%02d", now.year(), now.month(), now.day(),now.hour(), now.minute(), now.second());
            // meterData["updatetime"]=updatetime;
          }

          meterData["slave_id"]=dBot.slaveIdArray[slave];
        }

      if(pzemFlag)
      {
      //  if(vPinArray[sortedArrindx[j]]==3 && slave<slaveNum-1)  //change the slave cnt to 2 
       if(vPinArray[sortedArrindx[j]]==3 && pzemslave<slaveNum-1)  //change the slave cnt to 2 
       {
          Serial.print("storing a data of a slave in pzem structure: "); Serial.println(localVpins[sortedArrindx[j]]);
          if(strcmp (localVpins[sortedArrindx[j]],"V2")==0)
          {
            pzem.pzem_voltage[pzemslave]=*(uint16_t*)vp;
            Serial.print("volt: ");Serial.println(pzem.pzem_voltage[pzemslave]);
          }
          else if(strcmp (localVpins[sortedArrindx[j]],"V8")==0)
          {
            pzem.pzem_current[pzemslave]=*(uint32_t*)vp;
            Serial.print("current: ");Serial.println(pzem.pzem_current[pzemslave]);
          }
          else if(strcmp (localVpins[sortedArrindx[j]],"V11")==0)
          {
            pzem.pzem_power[pzemslave]=*(uint32_t*)vp;
            Serial.print("power: ");Serial.println(pzem.pzem_power[pzemslave]);
          }
          else if(strcmp (localVpins[sortedArrindx[j]],"V12")==0)
          {
            pzem.pzem_pf[pzemslave]=*(uint16_t*)vp;
            Serial.print("power factor: ");Serial.println(pzem.pzem_pf[pzemslave]);
          }
          else if(strcmp (localVpins[sortedArrindx[j]],"V9")==0)
          {
            pzem.pzem_energy[pzemslave]=*(uint32_t*)vp;
            Serial.print("energy : ");Serial.println(pzem.pzem_energy[pzemslave]);
            suits.seasonEnergy=*(uint32_t*)vp;
          }
        }
      }

      
        // if(mtrparam[slave].noParam[j]==3)
        if(vPinArray[sortedArrindx[j]]==3) 
        {
          // if(pzemFlag!=1 || (slave==slaveNum-1 || failedslave[slaveNum-1]==1)) //change the slave cnt to 2
          if(pzemFlag!=1 || (pzemslave==slaveNum-1 || failedslave[slaveNum-1]==1)) //change the slave cnt to 2
          {
            Serial.println("This is last slave");
            if(cnt==true)
            {
              Serial.println("new nested object craeted");
              cnt=false;
              phaseQty=meterData[localVpins[sortedArrindx[j]]].to<JsonObject>();
            }



            if(pzemFlag)
            {
              for(int i=0;i<slaveNum-1;i++)
              {
                if(failedslave[i]==0)
                {
                  if(strcmp (localVpins[sortedArrindx[j]],"V2")==0)
                    phaseQty[values[count]]=pzem.pzem_voltage[i];
                  else if(strcmp (localVpins[sortedArrindx[j]],"V8")==0)
                    phaseQty[values[count]]=pzem.pzem_current[i];
                  else if(strcmp (localVpins[sortedArrindx[j]],"V11")==0)
                    phaseQty[values[count]]=pzem.pzem_power[i];
                  else if(strcmp (localVpins[sortedArrindx[j]],"V12")==0)
                    phaseQty[values[count]]=pzem.pzem_pf[i];
                  else if(strcmp (localVpins[sortedArrindx[j]],"V9")==0)
                    phaseQty[values[count]]=pzem.pzem_energy[i];
                }

                count++;
              }
            }
            
            Serial.printf("count : %d\n",count); //expected to be 2 here .
            if(pzemFlag!=1 || failedslave[slaveNum-1]!=1)
            {
              if(mtrparam[slave].dataType[sortedArrindx[i]]==1)
                phaseQty[values[count]]=String(*(uint16_t*)vp);
              else if(mtrparam[slave].dataType[sortedArrindx[i]]==2)
                phaseQty[values[count]]=String(*(float*)vp,2);
              else if(mtrparam[slave].dataType[sortedArrindx[i]]==3)
                phaseQty[values[count]]=String(*(uint32_t*)vp);
              else
                phaseQty[values[count]]=(*(uint64_t*)vp);
              
              if(pzemFlag!=1)
                count++;
            }
              
              if(count < sizeof(values)/sizeof(values[0])) //fix the != to <
              {
                // Serial.printf("count : %d\n",count);
                Serial.printf("continue\n");
                if(pzemFlag)
                {
                  j++;
                  count=0;
                  cnt=true;
                }
                continue;
              }
              else
              {
                Serial.printf("count is 0 and cnt is true\n");
                count=0;
                cnt=true;
                j=j+2;
              }
            
          }
        }
        // Update JSON serialization section - use the displayValue:
        else // for non-phase quantities
        {
          Serial.print("vpins : ");Serial.println(localVpins[sortedArrindx[j]]);
          Serial.print( mtrparam[slave].regAddr[sortedArrindx[i]]); Serial.println("addr Add to json");
          Serial.println();
          
          if(dBot.pzemEnergyFlag && strcmp (localVpins[sortedArrindx[j]],"V1")==0)
          {
            suits.seasonEnergy = *(uint32_t*)vp;
            Serial.print("season suits energy: ");Serial.println(suits.seasonEnergy);
          }

          // Use the same displayValue that was calculated for the debug table
          meterData[localVpins[sortedArrindx[j]]] = String(displayValue, 2);
        }
        j++;
      }

      Serial.println("===========================================================\n");

      if(pzemFlag && failedslave[slaveNum-1])
      {
        failedslave[slaveNum-1]=0; // erase the past value 
        pzemslave=slaveNum; // making pzemslave to slave 3 ,nxt contorl move to a for loop pzemslave increment to 4 condition becomes false here
      }

      if(sizeToIterate!=sizeofAddr-1)
      {
        Serial.printf("sizeToIterate!=sizeofAddr \n");
        nxtPollReq=1;
        decNxt=i; //for a nxt poll
      }
      else
        nxtPollReq=0;
    }
    else
    {
      Serial.println("can't able to read data");
      if(pzemFlag )
      {
        // slaveFailCount++;
        failedslave[pzemslave]=1; 
        // if(slaveFailCount==slaveNum)
        if(failedslave[0] && failedslave[slaveNum-1] && failedslave[slaveNum-2]) // all slaves are in off state
        {
          // slaveFailCount=0;
          Serial.println("*All slaves are off*");
          break;
        }
        else if(failedslave[0] && failedslave[slaveNum-1])
        {
          pzemslave=0;
          Serial.print("pzem slave 1 and 3 are in off state ,slave: ");Serial.println(pzemslave);
        }
        else if(failedslave[slaveNum-1] && failedslave[slaveNum-2]) // slave 2 and 3 are in off state
        {
          pzemslave =255;
          Serial.print("pzem slave 2 and 3 are in off state ,slave: ");Serial.println(pzemslave);
        }
        else if(failedslave[slaveNum-1]) 
        {
          pzemslave=pzemslave-2;
          Serial.print("pzem last slave failed ,slave: ");Serial.println(pzemslave);
        }
        
      }

      switch (result) 
      {
        case node.ku8MBIllegalFunction:
          Serial.println("Illegal function.");
          dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Illegal function" + String(mtrparam[slave].regAddr[i]));
          modpollError=1;
          break;
        case node.ku8MBIllegalDataAddress:
          Serial.println("Illegal data address.");
          dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Illegal data address" + String(mtrparam[slave].regAddr[i]));
          modpollError=1;
          break;
        case node.ku8MBIllegalDataValue:
          Serial.println("Illegal data value.");
          dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Illegal data value" + String(mtrparam[slave].regAddr[i]));
          modpollError=1;
          break;
        case node.ku8MBSlaveDeviceFailure:
          Serial.println("Slave device failure.");
          dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Slave device failure" + String(mtrparam[slave].regAddr[i]));
          modpollError=1;
          break;
        case node.ku8MBInvalidSlaveID:
          Serial.println("Invalid Slave ID.");
          dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Invalid Slave ID" + String(mtrparam[slave].regAddr[i]));
          modpollError=1;
          break;
        case node.ku8MBInvalidFunction:
          Serial.println("Invalid function.");
          dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Invalid function" + String(mtrparam[slave].regAddr[i]));
          modpollError=1;
          break;
        case node.ku8MBResponseTimedOut:
          Serial.println("Response timed out.");
          // dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Response timed out " + String(mtrparam[slave].regAddr[i]));
          break;
        case node.ku8MBInvalidCRC:
          Serial.println("Invalid CRC.");
          dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Invalid CRC" + String(mtrparam[slave].regAddr[i]));
          modpollError=1;
          break;
        default:
          Serial.println("Unknown error.");
          dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Unknown error" + String(mtrparam[slave].regAddr[i]));
          modpollError=1;
          break;
      }
    }
  }

  String jsonString="";
  serializeJson(docJson1,jsonString);

  Serial.println("\n--------------------------------------- JSON STRING START -----------------------------------------");
  Serial.println("json String : " + jsonString);
  Serial.println("----------------------------------------- JSON STRING END -----------------------------------------\n");

  Serial.println();
  if(jsonString.length()>0 )
  {
    if(dBot.SendDataToServer)
    {
      if(!dBot.storeDataToSd)
      {
        if(dBot.wifiStatus)
          dBot.sentEnergyMeterData(jsonString);
      }
      else 
      {
        if(SD.cardType()!= CARD_NONE && jsonString != "[]")
        {
          if(card.saveToSd(jsonString,fileMutex))
            card.file1Insd=1;
        }
        else
        {
          Serial.printf("!!No SD card present in SD card slot!!");
        }
      }
    }
    else
      Serial.printf("!!sending data to server is blocked!!");
  }

  jsonString.reserve(0);
  docJson1.clear();
  Serial.printf("readModbusJson End\n");
  Serial.println();

  readDataFlag=0;
}

// void readMeterData::rtcInit()
// {
//   Serial.printf("rtc init\n");
//   if(dBot.pzemFlag)
//   {
//     Serial.printf("pzem flag is 1");
//     myWire.begin(16, 17);
//     if (!rtc.begin(&myWire)) 
//       Serial.println("Couldn't find RTC");
//     delay(200);
//   }
//   else
//   {
//     if (!rtc.begin()) 
//     {
//       Serial.println("Couldn't find RTC");
//     }
//   }

//   rtc.adjust(DateTime(__DATE__, __TIME__));
//   // Check if the RTC lost power and if so, set the time
//   // if (rtc.lostPower()) 
//   // {
//   //   Serial.println("RTC lost power, let's set the time!");
//   //   rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
//   // }
// }

readMeterData energy;
