#include <iostream>

#include "microphones.h"
#include "plot.h"
#include "menu1.h"

void microphones::replace(std::vector<MIC_POSITION> newMics)
{
    std::lock_guard<std::mutex> lock(dataLock_);
    Microphones_ = std::move(newMics);
}

std::vector<MIC_POSITION> microphones::snapshot() const
{
    std::lock_guard<std::mutex> lock(dataLock_);
    return Microphones_;
}

void microphones::inputMics()
{
      std::cout << "How many microphones? \n";
        int AmountOfMic;
        std::cin >> AmountOfMic;
        while (AmountOfMic < 0)
        {
            std::cout << "Amount of mics can't be negative number! Try again \n";
            std::cin >> AmountOfMic;
        }

        AmountOfMic = (static_cast<int>(AmountOfMic));

        std::vector<MIC_POSITION> tempVector;
        double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;

        for (int i = 0; i < AmountOfMic; i++)
        {
            MIC_POSITION tempMicPos;
            std::cout << "What is the x position of microphone " << i << "?: \n";
            double temp_x_y{};
            std::cin >> temp_x_y;
            while (temp_x_y < 0)
            {
                std::cout << "Position can't be a negative number! Try again \n";
                std::cin >> temp_x_y;
            }
            tempMicPos.x_m = temp_x_y;
            std::cout << "What is the y position of microphone " << i << "?: \n";
            std::cin >> temp_x_y;
            while (temp_x_y < 0)
            {
                std::cout << "Position can't be a negative number! Try again \n";
                std::cin >> temp_x_y;
            }
            tempMicPos.y_m = temp_x_y;
            if (i < 2)
            {
                tempMicPos.channel = 0;
                tempMicPos.node_id = 0;
                if (i == 1)
                {
                    tempMicPos.channel = 1;
                    tempMicPos.node_id = 0;
                }
            }
            else
            {
                tempMicPos.channel = 0;
                tempMicPos.node_id = 1;
                if (i == 3)
                {
                    tempMicPos.channel = 1;
                    tempMicPos.node_id = 1;
                }
            }
            minX = std::min(minX, tempMicPos.x_m);
            maxX = std::max(maxX, tempMicPos.x_m);
            minY = std::min(minY, tempMicPos.y_m);
            maxY = std::max(maxY, tempMicPos.y_m);


            tempVector.push_back(tempMicPos);
        }
        if (maxX - minX < 1.0 || maxY - minY < 1.0)   // NEW
        {
            std::cout << "Microphones must span at least 1 x 1 m. Try again\n";
            return inputMics();   // ask again from the start
        }

        this->replace(tempVector);
}