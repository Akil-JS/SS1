#ifndef SEASONSAVETIME_H
#define SEASONSAVETIME_H

#define SUITS_BUFFER 4096

#include"DevsbotEnergyLocal.h"

class season
{
    public:
        const String seasonFile = "/season.txt";
        // bool suits_saveDataFile(char *dtTime,bool roomst);
        void spiffinit();
        bool suits_saveDataFile(bool roomst);
        void suits_ReadDataFile();
        void suits_findlenOfOneJson();
        uint8_t suits_appendDataTojson(char * tempBuff);
        uint32_t noOfLinesToSend;
        uint32_t lenOfOneJson;
        String seasonDtTm;
        uint32_t lastPosition=0;
        bool suits_sendToServer();
        bool deleteFrmFile();
        uint32_t seasonEnergy;
};

extern season suits;
#endif