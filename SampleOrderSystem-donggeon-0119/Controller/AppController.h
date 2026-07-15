#pragma once
#include "../Model/SampleRepository.h"
#include "../View/ConsoleView.h"

class AppController
{
public:
    AppController(SampleRepository& sampleRepository, ConsoleView& view);

    void Run();

private:
    void HandleSampleMenu();
    void HandleRegisterSample();
    void HandleListSample();
    void HandleSearchSample();

    SampleRepository& sampleRepository;
    ConsoleView& view;
};
